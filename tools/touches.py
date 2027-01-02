"""Compares what two functions touch, whatever the registers and the order: of a function that works but does not match,
which fields are read, written and changed, with which size, widened with or without sign, and what is done with each value.
  python tools/touches.py FILE [NAME]    every difference, with the places in the code: first ours, then the original's
  python tools/touches.py --parked       one line for each row `works` of config/parked.csv that has any
  python tools/touches.py --check 1/2    half of the part of the full check: a row with differences needs the mark of its reading
  python tools/touches.py FILE NAME --read    writes that mark into the row, once every line is explained
jumps.py compares questions, constants and which fields occur at all; this one what it leaves out.

  FIELD    a place of this size is read, written on one side only
  MOVED    of two fields of one thing one is used more often here, the other there, by the same number
  ROLE     a field that both use is multiplied, divided, shifted, asked, pushed or stored on one side only
  SIGN     a comparison as signed and as unsigned; or sar, shr (by so many), idiv, div, jl or jb on one side only
  WIDENED  read with its sign (movsx) on one side only
  CALL     another number of calls of one function, but not of those that the compiler takes in place now and then
  FLOAT    another number of additions, multiplications and so on of floating-point numbers

What can hide from it: a field at the same offset of another thing when one of the two cannot be followed to where it
comes from; a field read once more or less often, if no other field makes up for it; an exchange of two uses of the same
kind (a - b for b - a); everything that stands on the stack (slots.py); the order of what is done. Measured with faults put into the exe's own
code of the functions marked `works` (2027-01-02): of 720 fields exchanged or one further jumps.py finds 432, this 646,
both together 693; of 319 signs 239, 295 and 310. Constants are for jumps.py (305 of 368; most others number the states
of exceptions).
"""
import argparse
import collections
import re
import sys

import jumps
from jumps import INNER, WIDE, show, vague

SIGNED = {**dict.fromkeys(('jl', 'jge', 'jg', 'jle'), 'signed'), **dict.fromkeys(('jb', 'jae', 'ja', 'jbe'), 'unsigned')}
SIZES = {'byte': 1, 'word': 2, 'dword': 4, 'qword': 8, 'xword': 10, 'tbyte': 10}
SHIFTS = 'sar', 'shr', 'idiv', 'div'
WRITES = 'mov', 'fst', 'fstp', 'fist', 'fistp', 'pop'
CHANGES = 'add', 'sub', 'and', 'or', 'xor', 'sar', 'shr', 'shl', 'adc', 'sbb', 'inc', 'dec', 'neg', 'not'


def places(v):
    """The fields that a value is a sum of."""
    return [t for t, _ in v[0] if t[0] == '[' and whole(t)]


def whole(t):
    """Is it one pair of brackets, [[this+0x14]+0x8], and not [a]+[b]?"""
    d = 0
    for i, c in enumerate(t):
        d += {'[': 1, ']': -1}.get(c, 0)
        if d == 0:
            return i == len(t) - 1
    return False


class Touched:
    """What a piece of code touches: {(kind, what): [places in the code]}"""
    def __init__(self, o, lines):
        self.found = collections.defaultdict(list)
        r = jumps.Reader(o, lines)
        frame = any(t == 'mov ebp, esp' for _, _, t in lines[:12])
        blocks = r.blocks
        for s in sorted(r.entry):
            st = r.entry[s].copy()
            for i in range(s, blocks[s]):
                self.at, _, text = r.lines[i]
                self.next = i + 1
                self.line(r, st, text, frame)
                r.blocks = {i: i + 1}
                r._run(i, st)
            r.blocks = blocks

    def add(self, kind, what):
        self.found[kind, what].append(self.at)

    def role(self, v, role):
        for t in places(v):
            if not vague(t):
                self.add('role', (t, role))

    def line(self, r, st, text, frame):
        op, _, rest = text.partition(' ')
        args = re.split(r',\s*(?![^{]*\})', rest) if rest else []
        follows = r.lines[self.next][2] if self.next < len(r.lines) else ''
        if op in SHIFTS or op in SIGNED and not follows.startswith('jmp dword ptr ['):  # the limit of a switch: jumps.py
            self.add('sign', ('', SIGNED[op] if op in SIGNED else op))
            if op in ('sar', 'shr') and args[1] != '0x1f':  # by 31: from a division by a constant
                self.add('sign', ('', f'{op} by {args[1]}'))
        if op in SIGNED and st.flags and st.flags[0] == 'cmp':
            for v in st.flags[1:]:
                for t in places(v):
                    not vague(t) and self.add('sign', (t, SIGNED[op]))
        if op[0] == 'f':
            n = 'fcom' if op == 'fcompp' else re.sub(r'(?<=b|v)r$', '', re.sub(r'p$', '', op))
            if n not in ('fxch', 'fnstsw', 'fst', 'fld'):
                self.add('float', n)
        if op == 'call':
            m = re.search(r'\{([^}]*)\}', rest)
            n = m[1] if m else show(r._value(st, rest))
            n = re.sub(r'^\[?\{(.*)\}\]?$', r'\1', n)
            n = re.sub(r'^\[\[.*\]([+-]0x[0-9a-f]+)?\]$', lambda m: 'virtual ' + (m[1] or '+0x0'), n)
            self.add('call', n)
            return
        if op == 'lea' or op.startswith(('j', 'dd', 'db', 'rep', 'movsd', 'movsb', 'movsw', 'stos', 'scas', 'cmps')):
            return
        for k, x in enumerate(args):
            if '[' not in x or 'fs:' in x or frame and '[ebp' in x or '{__imp_' in x:
                continue
            v = r._place(st, x)
            if any(t.startswith('&') for t, _ in v[0]) or r.lost and '[esp' in x:
                continue
            size, p = SIZES.get(x.split()[0], 4), show(v)
            what = ('?', v[1]) if vague(p) else (p, v[1])
            how = 'w' if k == 0 and op in WRITES else 'rw' if k == 0 and op in CHANGES else 'r'
            for h in how:
                self.add('field', (what, size, h))
            if op == 'movsx' and k == 1:
                self.add('widened', (what, size, 'signed'))
        value = lambda n: r._value(st, args[n])
        if op in ('cmp', 'test'):
            self.role(value(0), 'asked'), self.role(value(1), 'asked')
        elif op in ('imul', 'mul'):
            for n in range(len(args)):
                if n or len(args) < 3:
                    self.role(value(n), 'times')
            if len(args) == 1:
                self.role(st.regs['eax'], 'times')
        elif op in ('idiv', 'div'):
            self.role(st.regs['eax'], 'divided'), self.role(value(0), 'divisor')
        elif op in ('sar', 'shr', 'and', 'or', 'xor') and args[0] != args[-1] and args[-1] != '0xffffffff':  # or eax, -1 sets it
            self.role(value(0), op if op in SHIFTS else 'bits'), self.role(value(-1), 'bits')
        elif op == 'push' and '[' not in rest and rest in WIDE or op == 'push' and '[' in rest:
            self.role(value(0), 'pushed')
        elif op == 'mov' and '[' in args[0] and 'fs:' not in args[0] and not (frame and '[ebp' in args[0]):
            if not any(t.startswith('&') for t, _ in r._place(st, args[0])[0]):
                self.role(value(1), 'stored')
        elif op[0] == 'f' and args and '[' in args[0] and op not in WRITES:
            self.role(value(0), 'float')


KINDS = {'field': 'FIELD', 'role': 'ROLE', 'sign': 'SIGN', 'widened': 'WIDENED', 'call': 'CALL', 'float': 'FLOAT'}


def compare(o, ours, theirs):
    """[line of text]: empty if nothing differs"""
    a, b = Touched(o, ours).found, Touched(o, theirs).found
    notes = []

    def count(key):
        return len(a.get(key, ())), len(b.get(key, ()))

    def note(word, text, key):
        places = ' | '.join(' '.join(f'{x:x}' for x in side.get(key, ())) or '-' for side in (a, b))
        n, m = count(key)
        notes.append(f'{word:8} {text}: {n}, original {m} (at {places})')

    def name(what):
        (p, at), size, how = what
        return f'{p if p != "?" else f"?{at:+#x}"} {size} {how}'

    for key in sorted({*a, *b}, key=str):
        (kind, what), (n, m) = key, count(key)
        if n == m:
            continue
        lone, other = (a, b) if n else (b, a)
        if kind in ('call', 'float'):
            if kind == 'float' or not INNER.search(what):
                note(KINDS[kind], what, key)
        elif n and m:
            if kind == 'field' and n > m:
                (p, at), *rest = what
                base = show_base(p)
                for k in sorted({*a, *b}, key=str):
                    if k[0] == 'field' and list(k[1][1:]) == rest and show_base(k[1][0][0]) == base:
                        x, y = count(k)
                        if x and y and y - x == n - m:
                            note('MOVED', f'{name(what)}, not {name(k[1])}', key)
                            break
        elif kind == 'field':
            (p, at), size, how = what
            twins = [k[1][0][0] for k in other if k[0] == 'field' and k[1][0][1] == at and k[1][1:] == (size, how)]
            if not twins or p != '?' and '?' not in twins:
                note('FIELD', name(what), key)
        elif kind == 'role':
            if any(k[0] == 'role' and k[1][0] == what[0] for k in other):
                note('ROLE', ' '.join(what), key)
        elif kind == 'sign':
            if not what[0] or any(k[0] == 'sign' and k[1][0] == what[0] for k in other):
                note('SIGN', ' '.join(what).strip(), key)
        else:
            note('WIDENED', name(what), key)
    return notes


def show_base(p):
    return re.sub(r'\+0x[0-9a-f]+$', '', p)


def verdict(o, ours, theirs, caught=None):
    """In the form of jumps.compare"""
    notes = compare(o, ours, theirs)
    return 'other' if notes else 'same', notes


def one_file(job):
    return jumps.one_file(job, 'touches', verdict)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('file', nargs='?')
    ap.add_argument('name', nargs='?', default='')
    ap.add_argument('--parked', nargs='?', const='works', choices=('works', 'open'))
    ap.add_argument('--read', action='store_true', help='mark the row in config/parked.csv: each difference is explained')
    ap.add_argument('--check', nargs='?', const=(1, 1), type=jumps.part_of, metavar='1/2', help='fail if a `works` row has differences that are not marked as read')
    ap.add_argument('--jobs', type=int, help='side by side; else what is free now, 8 at most')
    a = ap.parse_args()
    if a.check:
        return jumps.check(a.check, a.jobs, 'touches', one_file)
    if a.parked:
        results = jumps.all_parked((a.parked,), a.jobs, one=one_file)
    else:
        if not a.file:
            ap.error('a file, or --parked, or --check')
        path, out = one_file((jumps.relative_to_root(a.file), [a.name + '*']))
        if out is None:
            print(f'{path}: not compiled')
            return 2
        results = {(path[4:], n): r for n, r in out.items()}
        if a.read:
            jumps.read(path, a.name, 'touches', one_file)
    for (path, name), r in sorted(results.items(), key=lambda r: r[0]):
        if r is None:
            print(f'{path} {name}: not compiled, or not in the source')
        elif r[1] or not a.parked:
            words = dict(collections.Counter(n.split()[0] for n in r[1]))
            print(f'{r[0]:6} {path} {name}   {words or ""}'.rstrip())
            if not a.parked:
                print('\n'.join('    ' + n for n in r[1]))
    print(f'{len(results)} functions, {sum(bool(r and r[1]) for r in results.values())} with differences')
    return int(any(r is None or r[1] for r in results.values()))


if __name__ == '__main__':
    sys.exit(main())
