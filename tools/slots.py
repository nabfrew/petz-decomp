"""Do two pieces of code that look alike mean the same places on the stack?

    python tools/slots.py src/Unknown/Obj097.cpp [NAME]     every function that differs, or those with NAME

`[esp + 0x10]` is another place after each push and pop, so two listings can agree in every instruction and
still read different variables (`BehaviorDescriptor::Similarity`: the sum behind a `pop`, taken for the
count). Here the height of the stack is followed through all branches and every place is named by its
distance from the return address: `[arg+4]` the first parameter, `[loc-14]` a local. Then the lines are
paired and each place of ours gets the place of the original it is paired with most often.

Shown: places that are paired in two ways, lines with a place on the stack that one side alone has, and
parameters that stand against something else. None of it is a verdict: the compiler lets variables share a
place, and what lies in registers is not followed. A function whose height is lost is said to be so.
Exit code 0: nothing to look at, 1: something, 2: not compiled or a height was lost.
"""
import argparse
import collections
import difflib
import functools
import itertools
import re
import sys

import funcdiff
from check import object_number
from compare import MATCHED, Comparison
from compile import build, relative
from demangle import parse
from objflow import by_name, is_class, strip
from original import original

SLOT = re.compile(r'\[esp(?: \+ ([^\]]*?))?(?: ([+-]) (0x[0-9a-f]+|\d+))?\]')
MOST = 3_000_000    # lines walked through in the search for the heights of one function
VIRTUAL_BASE = re.compile(r'\?\?0(i|o|io|istr|ostr|str|if|of|f)stream(_withassign)?@@')
HOLDS = re.compile(r'mov (e[a-ds][xip]), (?:dword ptr \[\{(__imp_[^}]+)\}\]|\{(\?[^?][^}]*Z|_\w+)\})$')
SAVED = 'ebx', 'ebp', 'esi', 'edi'


@functools.lru_cache(None)
def popped(o, name):
    """Bytes a function takes from the stack itself, None if not known."""
    if name.startswith('__imp_'):
        name = name[6:]
    if name in o.named:
        f = o.named[name][0]
        for _, _, text in funcdiff.theirs(o, f):
            if text.startswith('ret'):
                return int(text[4:] or '0', 0)
    m = re.search(r'@(\d+)$', name)
    if m and not name.startswith('?'):
        return int(m[1])
    if not name.startswith('?'):
        return 0
    if name.startswith('??_7'):     # through a virtual table named outright
        return None
    n = parse(name)
    if not n or n.kind != 'function':
        return None
    pop = by_name(n)
    if VIRTUAL_BASE.match(name):    # one argument more: whether to make the base, which stands once in the whole object
        pop += 4
    return pop + 4 if pop is not None and n.conv != '__cdecl' and n.ret and is_class(strip(n.ret)) else pop


def gives_an_object(lines, i):
    """Whether the call in front of line i has a place for its result as last argument: `lea eax, [esp + 0x20]; push eax`
    before it, and behind it eax is an address (`mov ecx, dword ptr [eax]`)."""
    for q in range(i - 2, max(-1, i - 8), -1):
        m = re.match(r'push (e[a-ds][xip])$', lines[q][2])
        if m:
            place = next((t for _, _, t in reversed(lines[max(0, q - 4):q]) if re.match(rf'\w+ {m[1]}\b', t)), '')
            if not re.match(r'lea \w+, \[(esp|ebp - )', place):
                return False
            break
        if lines[q][2].startswith(('push', 'call', 'j', 'ret')):
            return False
    else:
        return False
    for _, _, t in lines[i:i + 6]:
        if '[eax' in t or t.startswith('mov') and t.endswith(', eax') and '[' not in t:
            return True
        if t.startswith(('call', 'j', 'ret')) or re.match(r'(?!cmp|test|push)\w+ eax\b', t):
            return False
    return False


def walk(o, lines, known):
    """({offset: height before it}, problems, {offset: bytes pending} of calls through tables or pointers,
    {number of a problem: the calls of that kind that it can hang on}).
    0 is the height at the start, below it negative. known: what such a call takes, where that is settled."""
    index = {x[0]: i for i, x in enumerate(lines)}
    seen, bad, open_, work = {}, [], {}, [(0, 0, 0, frozenset(), True, frozenset(), ())]
    tables, ways, suspects = [], {}, []
    kept = 0        # the height that a function with try has kept for its catch blocks
    settled = {}    # what a call through a pointer took, by what was needed behind it
    frame = None    # the height in ebp: functions that set the stack straight for a double (and esp, -8) end with mov esp, ebp
    while work or tables:
        if not work:    # a catch block: whatever stands behind a jump and was not reached otherwise
            h, pend, written, way, held = tables[-1]
            i = next((i for i in range(1, len(lines)) if lines[i][0] not in seen and lines[i - 1][2].startswith(('jmp', 'ret'))
                      and not lines[i][2].startswith('.')), None)
            if i is None:
                break
            work.append((i, h, pend, written, False, way, held))
        i, h, pend, written, start, way, held = work.pop()
        trail, took = [], []    # the lines since the way began; the calls with unknown arguments in it: [place, line, bytes taken, the least of them]
        def missing(n):
            """n bytes more are needed than are pending: the last such call did not take them."""
            nonlocal h, pend
            for c in reversed(took):    # first without the places for results, which such a call takes whatever comes later
                less = min(n, c[2] - c[3])
                if c[0] in known or n <= 0:
                    break
                if less > 0:
                    for x in trail[c[1]:]:
                        seen[x] -= less
                    h, pend, n, c[2] = h - less, pend + less, n - less, c[2] - less
                    settled[c[0]] = c[2]
            while n > 0 and took:
                c = took[-1]
                less = min(n, c[2])
                if c[0] in known:
                    return
                if less:
                    for x in trail[c[1]:]:
                        seen[x] -= less
                    h, pend, n, c[2] = h - less, pend + less, n - less, c[2] - less
                    settled[c[0]] = c[2]
                if n > 0:
                    took.pop()
        while i < len(lines):
            at, _, text = lines[i]
            if at in seen:
                if seen[at] != h:
                    bad.append(f'{at:#x}: reached with {h:#x} and {seen[at]:#x}')
                    suspects.append(way ^ ways[at])
                break
            seen[at], ways[at] = h, way
            trail.append(at)
            op, _, rest = text.partition(' ')
            i += 1
            m = HOLDS.match(text)       # mov esi, dword ptr [{__imp__rand}]: later on call esi
            if held and (op == 'pop' or m or op not in ('cmp', 'test', 'push', 'call')):
                held = tuple(x for x in held if x[0] != rest[:3])
            if m:
                held += (m[1], m[2] or m[3]),
            if op == 'push':
                h -= 4
                if (rest not in SAVED or rest in written) and not (start and rest == 'ecx'):  # room for a local
                    pend += 4
            elif op == 'pop':
                h += 4
                pend = max(0, pend - 4)
            elif op in ('sub', 'add') and rest.startswith('esp, '):
                n = int(rest[5:], 0) * (1 if op == 'add' else -1)
                if n > pend and i < len(lines) and not lines[i][2].startswith('ret'):
                    missing(n - pend)
                h, pend = h + n, max(0, pend - n) if n > 0 else pend if start else pend - n   # room for an object given by value
            elif text == 'mov dword ptr [ebp - 0x10], esp':
                kept = h
            elif text == 'mov ebp, esp':
                frame = h
            elif text == 'mov esp, ebp' and frame is not None:
                h, pend = frame, 0
            elif op == 'call' and rest in ('{__chkstk}', '{__alloca_probe}'):   # room for more than a page, the number in eax
                m = next((m for _, _, t in reversed(lines[max(0, i - 6):i]) for m in [re.match(r'mov eax, (0x[0-9a-f]+|\d+)$', t)] if m), None)
                h -= int(m[1], 0) if m else 0
            elif op == 'call':
                start = False
                m = re.search(r'\{([^}]*)\}', rest)
                name = m[1] if m else dict(held).get(rest)
                pop = popped(o, name) if name else None
                if pop is None:     # takes all, unless we do it here or the heights later on say otherwise
                    nxt = lines[i][2] if i < len(lines) else ''
                    ours = nxt.startswith('add esp, ') and int(nxt[9:], 0) >= pend or nxt == 'pop ecx' and pend == 4
                    # `pet.GetPersonality()->Match(a, b)`: a and b are pushed before the first call, for the second
                    for q in range(i, min(i + 4, len(lines))):
                        t = lines[q][2]
                        if t.startswith(('push', 'j', 'ret')):
                            break
                        if t.startswith('call'):
                            m = re.search(r'\{([^}]*)\}', t)
                            ours |= bool(m and pend and popped(o, m[1]) == pend and lines[q - 1][2] == 'mov ecx, eax')
                            break
                    open_[at] = pend
                    way |= {at}
                    pop = known.get(at, settled.get(at, 0 if ours else pend))
                    took.append([at, len(trail), pop, 4 if pop >= 4 and gives_an_object(lines, i) else 0])
                elif pop > pend:
                    missing(pop - pend)
                h, pend = h + pop, max(0, pend - pop)
            elif text.startswith('mov') and 'fs:[' in text and text.endswith(', esp'):
                pend = 0    # what was pushed is the record for exceptions, no argument
            elif op == 'ret':
                m = re.match(r'mov eax, \{@(0x[0-9a-f]+|\d+)\}$', lines[i - 2][2])
                if m and int(m[1], 0) in index:     # the end of a catch block: eax says where it goes on
                    work.append((index[int(m[1], 0)], kept, 0, written, False, frozenset(), ()))
                elif h:
                    bad.append(f'{at:#x}: returns with {h:#x}')
                    suspects.append(way)
                break
            elif op[0] == 'j':
                start = False
                m = re.search(r'@(0x[0-9a-f]+|\d+)$', rest)
                to = index.get(int(m[1], 0)) if m else None
                if to is not None:
                    work.append((to, h, pend, written, False, way, held))
                if op == 'jmp':
                    if to is None and '[' in rest:
                        m = re.search(r'\{@(0x[0-9a-f]+|\d+)\}$', rest)
                        k = index.get(int(m[1], 0)) if m else None
                        while k is not None and k < len(lines) and (m := re.match(r'dd \{@(0x[0-9a-f]+|\d+)', lines[k][2])):
                            if int(m[1], 0) in index:
                                work.append((index[int(m[1], 0)], h, pend, written, False, way, held))
                            k += 1
                        tables.append((h, pend, written, way, held))
                    break
            elif rest[:3] in SAVED and op not in ('cmp', 'test'):
                written |= {rest[:3]}
            elif rest.startswith('ecx') and op not in ('cmp', 'test'):
                start = False
    return seen, bad, open_, suspects


def heights(o, lines, most=None):
    """({offset: height}, problems). Where a call's arguments are not known, the number is taken with which
    all branches meet at the same height and every return is right. most: so many lines are walked through in the
    search for it, then it ends, and the last problem says so. A count and no time: what comes out must not hang on how busy the computer is."""
    known, walked = {}, 0
    seen, bad, open_, suspects = walk(o, lines, known)
    better = True
    while bad and better:
        better = False
        # the calls that only one of two meeting ways has, or all on the way to a return that is not right: the shortest list
        # first, and of each the last call first
        lists = [[{at: n} for at in sorted(l, reverse=True) for n in range(0, open_[at] + 4, 4)] for l in sorted(dict.fromkeys(suspects), key=len)]
        two = ({**x, **y} for l in lists for x, y in itertools.combinations(l, 2) if x.keys() != y.keys())
        for change in itertools.chain(*lists, two):
            if most and walked > most:
                return seen, bad + [f'search given up after {walked:,} lines: too many calls whose arguments are not known']
            walked += len(lines)
            r = walk(o, lines, {**known, **change})
            if len(r[1]) < len(bad):
                known.update(change)
                seen, bad, open_, suspects = r
                better = True
                break
    return seen, bad


def named(lines, seen):
    """The lines with the places named by their distance from the return address."""
    out = []
    for at, size, text in lines:
        h = seen.get(at)
        if h is not None:
            def place(m):
                n = int(m[3] or '0', 0) * (-1 if m[2] == '-' else 1)
                index = m[1]
                if index and re.fullmatch(r'0x[0-9a-f]+|\d+', index):
                    n, index = int(index, 0), None
                n += h
                return '[' + (f'arg+{n:x}' if n >= 0 else f'loc-{-n:x}') + (f' + {index}' if index else '') + ']'
            text = SLOT.sub(place, text)
        out.append((at, size, text))
    return out


PLACE = re.compile(r'\[((?:arg\+|loc-)[0-9a-f]+)')


def pairs(a, b):
    blind = lambda t: funcdiff._blind(PLACE.sub('[S', t), 'target', 'reg', 'number')
    x, y = [blind(i[2]) for i in a], [blind(i[2]) for i in b]
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, x, y, autojunk=False).get_opcodes():
        if tag == 'equal':
            yield from zip(a[i1:i2], b[j1:j2])
        else:
            yield from ((i, None) for i in a[i1:i2])
            yield from ((None, j) for j in b[j1:j2])


def look(o, ours, theirs, most=MOST):
    """(problems with the height, things to look at)"""
    lost, lists = [], []
    for who, l in ('ours', ours), ('original', theirs):
        seen, bad = heights(o, l, most)
        lost += [f'{who} {x}' for x in bad]
        lists.append(named(l, seen))
    both = list(pairs(*lists))
    votes = collections.defaultdict(collections.Counter)
    for x, y in both:
        p, q = x and PLACE.search(x[2]), y and PLACE.search(y[2])
        if p and q:
            votes[p[1]][q[1]] += 1
    first = {k: v.most_common(1)[0][0] for k, v in votes.items()}
    back = collections.defaultdict(set)
    for k, v in first.items():
        back[v].add(k)
    notes = []
    for x, y in both:
        p, q = x and PLACE.search(x[2]), y and PLACE.search(y[2])
        l, r = (f'{z[0]:x} {z[2]}' if z else '-' for z in (x, y))
        if p and q:
            if first[p[1]] != q[1] or len(back[q[1]]) > 1 or 'arg' in p[1] + q[1] and p[1] != q[1]:
                notes.append(f'two ways   {l:60} | {r}')
        elif p or q:
            notes.append(f'one side   {l:60} | {r}')
    return lost, notes


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('file')
    ap.add_argument('name', nargs='?', default='')
    a = ap.parse_args()
    r = build(a.file)
    if not r.ok:
        print(r.output)
        return 2
    o = original()
    c = Comparison(o, r.object, object_number(relative(a.file)))
    code = later = 0
    for v in c.verdicts:
        if v.theirs is None or a.name not in v.name or not a.name and v.state == MATCHED:
            continue
        if not a.name and v.theirs.obj != c.obj:
            later += 1
            continue
        lost, notes = look(o, funcdiff.ours(c, v.ours), funcdiff.theirs(o, v.theirs))
        print(f'{v.name}: ' + ('height lost' if lost else 'nothing to look at' if not notes else f'{len(notes)} lines to look at'))
        for x in lost[:6] + [x for x in lost[6:] if 'given up' in x]:
            print('  LOST ' + x)
        for x in notes:
            print('  ' + x)
        code = max(code, 2 if lost else 1 if notes else 0)
    if later:
        print(f'{later} left out: copies of inline functions that belong to another object')
    return code


if __name__ == '__main__':
    sys.exit(main())
