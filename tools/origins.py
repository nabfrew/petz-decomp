"""Where does each value come from? The one question that jumps.py and touches.py leave out: they do not tell places on the
stack apart, so two locals can be exchanged at one use and both are silent (gravity and weight in DoDefaultPhysics).
  python tools/origins.py FILE [NAME]    each difference, with the places in the code: first ours, then the original's
  python tools/origins.py --parked       the rows `works` of config/parked.csv that have any
  ... FILE NAME --read                   each line is explained in both listings: writes `origins read` and a hash into the row
  python tools/origins.py --check [1/2]  fails for a row with lines that were not read, or that have changed since
Not in the full check before all rows are read: see docs/checker.md for what it finds and what it misses.

Every value carries the set of what it was made from: the call whose result it is, the field, the parameter, the global,
the number, or the call that was given its address ({?Get@X.1}: written by the second argument of Get). Registers and the
stack are treated alike, calculating joins the sets, and where ways meet the sets are joined too. Compared is what reaches
each use: a question (with its constant), an argument, the object of a call, what is stored in a field, what is returned.
A flag that is set to 1 carries what was asked last before (?[this+0x10]); without that two flags could not be told apart.
&{a} is the address of a place on the stack that holds a; [a+0x8] is what stands 8 bytes behind a.
Reported are only uses that both sides have, and only if each side has an origin there more often than the other.
WAY: a jump that both sides have, where behind its target one side first stores or calls something that is not among the
next things of the other: a statement jumped over, or not.
"""
import argparse
import collections
import csv
import difflib
import functools
import re
import sys

import funcdiff
import jumps
import slots
from demangle import parse
from jumps import WIDE, REGS
from objflow import arg_size, is_class, pointee, strip
from pecoff import ROOT

NONE = frozenset()
MOST = 24       # so many origins of one value, then it is not known
DEEP = 4        # [[[a]+4]+8]: so many steps, then it is not known
LOST = frozenset({('~', 0)})
JUMP1 = 'jle', 'jg', 'jbe', 'ja', 'setle', 'setg', 'setbe', 'seta'
BASIC = {'char': 1, 'bool': 1, 'short': 2, 'double': 8, '__int64': 8, 'float': 4, 'int': 4, 'long': 4}
SHIFT = re.compile(r'([+-]?)\s*(\{[^}]*\}|[^\s+*-]+)(?:\*(\d+))?')


@functools.lru_cache(None)
def sizes():
    with open(ROOT / 'docs' / 'classes' / 'classes.csv', newline='', encoding='utf-8') as h:
        out = {r['class']: int(r['size'] or r['at_most'] or r['at_least'] or 0) for r in csv.DictReader(h)}
    return {**out, 'XTRect<int,long>': 16, 'XTPoint<int>': 8, 'XTPoint<double>': 16}


def const(n):
    return frozenset({('#', n)})


def number(v):
    """The constant that a value is, or None."""
    if len(v) == 1:
        (b, n), = v
        if b == '#':
            return n
    return None


def offset(v):
    off = {n for _, n in v}
    return off.pop() if len(off) == 1 else None


def moved(v, n):
    return frozenset((b, None if k is None or n is None else k + n) for b, k in v)


def plus(a, b):
    x, y = number(a), number(b)
    if x is not None:
        return moved(b, x)
    if y is not None:
        return moved(a, y)
    a, b = (frozenset(t for t in v if t[0] != '#') for v in (a, b))
    at = [t for v in (a, b) for t in v if t[0] == '&']
    if at:          # a place in an array on the stack
        return frozenset(('&', None) if t[0] == '&' else t for t in a | b)
    n = offset(a), offset(b)
    n = None if None in n else sum(n)
    return frozenset((t, n) for t, _ in a | b)


def both(a, b):
    """Calculated from both"""
    if number(a) is not None and number(b) is not None:
        return const(None)
    return frozenset((t, None) for t, _ in a | b if t != '#') or const(None)


def join(a, b):
    if a == b:
        return a
    c = collections.defaultdict(set)
    for t, n in a | b:
        c[t].add(n)
    out = frozenset((t, n) for t, s in c.items() for n in (s if t in '#&' and len(s) < 6 and None not in s else {s.pop()} if len(s) == 1 else {None}))
    return LOST if len(out) > MOST else out


@functools.lru_cache(None)
def words(name):
    """(demangled name, [type of each word pushed for it], hidden) of a call"""
    n = name[6:] if name.startswith('__imp_') else name
    f = parse(n) if n.startswith('?') and not n.startswith('??_7') else None
    if not f or f.kind != 'function':
        return None, None, False
    out = []
    hidden = bool(f.ret and is_class(strip(f.ret)))
    if hidden:
        out.append(('ptr', '', strip(f.ret)))
    for t in f.args:
        t = strip(t)
        w = max(1, (sizes().get(t[1], 4) + 3) // 4) if is_class(t) else arg_size(t) // 4
        out += [t] + [None] * (w - 1)
    return f, out, hidden


@functools.lru_cache(None)
def at_slot():
    """{offset in a table of virtual functions: [(words pushed, type given back through a hidden argument or None)]}"""
    out = collections.defaultdict(set)
    with open(ROOT / 'docs' / 'classes' / 'slots.csv', newline='', encoding='utf-8') as h:
        for r in csv.DictReader(h):
            if r['name'] and r['slot'].isdigit():
                f, types, hidden = words(r['name'])
                if f and f.conv == '__thiscall':
                    out[4 * int(r['slot'])].add((len(types), types[0][2] if hidden else None))
    return out


def virtual(text):
    """The offset in the table for a call through one, or None"""
    m = re.fullmatch(r'call dword ptr \[(e[a-ds][a-z])(?: \+ (0x[0-9a-f]+|\d+))?\]', text)
    return int(m[2] or '0', 0) if m and m[1] != 'esp' else None


def heights(o, lines):
    """As slots.heights, but first with what the tables of the classes say about the calls through them."""
    known = {}
    for at, _, t in lines:
        v = virtual(t)
        n = {w for w, _ in at_slot().get(v, ())} if v is not None else ()
        if len(n) == 1:
            known[at] = 4 * n.copy().pop()
    if known:
        seen, bad, *_ = slots.walk(o, lines, known)
        if not bad:
            return seen, bad
    return slots.heights(o, lines, 1_000_000)


def size_of(t):
    t = strip(t) if t else None
    if is_class(t):
        return sizes().get(t[1], 0)
    return BASIC.get(t[0].replace('unsigned ', ''), 4) if t and t[0] not in ('void', 'char') else 0


def is_const(t):
    t = strip(t)
    return bool(t and t[0] in ('ptr', 'ref') and t[2] and t[2][0] == 'cv' and 'const' in t[2][1])


class State:
    __slots__ = 'regs', 'slots', 'fpu', 'flags', 'last'

    def __init__(self, regs, slots_, fpu, flags, last=NONE):
        self.regs, self.slots, self.fpu, self.flags, self.last = regs, slots_, fpu, flags, last

    def copy(self):
        return State(dict(self.regs), dict(self.slots), list(self.fpu), self.flags, self.last)

    def meet(self, other):
        change = False
        for r, v in other.regs.items():
            w = join(self.regs[r], v)
            if w != self.regs[r]:
                self.regs[r], change = w, True
        for s, v in other.slots.items():
            w = join(self.slots.get(s, NONE), v)
            if w != self.slots.get(s, NONE):
                self.slots[s], change = w, True
        if len(self.fpu) != len(other.fpu):
            if self.fpu and len(other.fpu) < len(self.fpu):
                self.fpu, change = self.fpu[:len(other.fpu)], True
        for i, (a, b) in enumerate(zip(self.fpu, other.fpu)):
            w = join(a, b)
            if w != a:
                self.fpu[i], change = w, True
        w = join(self.flags, other.flags)
        if w != self.flags:
            self.flags, change = w, True
        w = self.last | other.last if len(self.last | other.last) <= MOST else frozenset({'?'})
        if w != self.last:
            self.last, change = w, True
        return change


class Origins:
    def __init__(self, o, lines, alike=()):
        self.o, self.alike = o, alike
        self.seen, self.lost = heights(o, lines)
        r = jumps.Reader.__new__(jumps.Reader)      # only its blocks
        self.lines = r.lines = lines
        r.index = {x[0]: i for i, x in enumerate(lines)}
        r._blocks()
        self.r = r
        self.used = None
        self.kept = collections.defaultdict(set)     # {field: what is stored in it}
        first = State({x: frozenset({('saved', 0)}) for x in REGS}, {}, [], NONE)
        first.regs['ecx'] = frozenset({('this', 0)})
        entry, work, turns = {0: first}, [0], collections.Counter()
        orphans = [s for s in r.blocks if s and not lines[s][2].startswith(('dd ', 'db '))]
        while work or orphans:
            if not work:        # catch blocks: what the stack held at the end of every other
                s = orphans.pop(0)
                if s in entry:
                    continue
                entry[s] = first.copy()
                for e in list(entry.values()):
                    entry[s].meet(State(first.regs, e.slots, [], NONE))
                work.append(s)
            s = work.pop(0)
            turns[s] += 1
            if turns[s] > 60:
                continue
            st = entry[s].copy()
            self.run(s, st)
            for n, _ in r._next(s):
                if n not in entry:
                    entry[n] = st.copy()
                elif not entry[n].meet(st):
                    continue
                if n not in work:
                    work.append(n)
        self.used = collections.defaultdict(list)
        for s in entry:
            self.run(s, entry[s].copy())

    # --- values
    def address(self, st, x, h):
        inner = re.search(r'\[(.*)\]', x)[1]
        v, n = None, 0
        parts = []
        for sign, t, k in SHIFT.findall(inner):
            k = int(k or 1) * (-1 if sign == '-' else 1)
            if t in WIDE:
                parts.append((st.regs[WIDE[t]], k))
            elif t == 'esp':
                parts.append((frozenset({('&', h)}), 1))
            elif re.fullmatch(r'0x[0-9a-f]+|\d+', t):
                n += int(t, 0) * k
            else:
                parts.append((frozenset({(t, 0)}), 1))
        for p, k in parts:
            if k != 1:
                p = frozenset((t, None if m is None else m * k) for t, m in p)
            v = p if v is None else plus(v, p)
        return const(n) if v is None else moved(v, n)

    def load(self, st, v):
        out = set()
        for t, n in v:
            if t == '&':
                if n is None:
                    out.add(('array', 0))
                elif n in st.slots:
                    out |= st.slots[n]
                else:
                    out.add((f'arg{n}', 0) if n > 0 else ('new', 0))
            elif t == '#' or t == '~' or t.count('[') >= DEEP or len(t) > 150:
                out.add(('~', 0))
            else:
                out.add((f'[{t}{"+*" if n is None else f"{n:+#x}" if n else ""}]', 0))
        return frozenset(out) if len(out) <= MOST else LOST

    def value(self, st, x, h):
        x = x.strip()
        if x in WIDE:
            return st.regs[WIDE[x]]
        if re.fullmatch(r'-?\s?(0x[0-9a-f]+|\d+)', x):
            n = int(x.replace(' ', ''), 0) & 0xffffffff
            return const(n - (1 << 32) if n >> 31 else n)
        if '[' in x:
            return self.load(st, self.address(st, x, h))
        if x == 'esp':
            return frozenset({('&', h)})
        return LOST if x.startswith('{@') else frozenset({(x, 0)})      # {@0x496}: where a catch block goes on

    def store(self, st, x, v, h):
        a = self.address(st, x, h)
        self.put(st, a, v)
        if 'qword' in x and any(t == '&' for t, _ in a):    # both halves of a double
            self.put(st, moved(a, 4), v)

    def put(self, st, a, v):
        at = [n for t, n in a if t == '&']
        if at:
            for n in at:
                if n is not None:
                    st.slots[n] = v if len(a) == 1 else join(st.slots.get(n, NONE), v)
            return
        for f in self.load(st, a):
            self.use(st, 'stored in ' + f[0], v)
            if self.used is not None:
                self.kept[f[0]] |= self.plain(st, v)

    def plain(self, st, v, deep=True):
        """What both sides can share: without places on the stack, of which the content is told."""
        out = set()
        for t, n in v:
            if t == '&':
                inside = self.plain(st, st.slots.get(n, frozenset({('new', 0)})), False) if deep and n is not None else ('..',)
                out |= {'&' + x for x in inside}
            elif t == '#':
                out.add('#' if n is None else f'#{n}')
            else:
                out.add(t)
        return frozenset(out)

    def use(self, st, how, v, *more):
        if how.startswith('asked'):
            st.last = frozenset('?' + t for t in frozenset().union(self.plain(st, v), *(self.plain(st, m) for m in more))
                                if t[0] not in '?#' and t not in WEAK and '~' not in t and len(t) < 60)
        if self.used is not None and not how.endswith('taken in place'):
            self.used[how, frozenset().union(self.plain(st, v), *(self.plain(st, m) for m in more))].append(self.at)

    # --- calls
    def call(self, st, rest, i, h):
        m = re.search(r'\{([^}]*)\}', rest)
        name = m[1] if m else None
        if not name:
            v = self.value(st, rest, h)
            if rest in WIDE and len(v) == 1:
                (t, _), = v
                m = re.fullmatch(r'\[?\{([^}]*)\}\]?', t)
                name = m[1] if m else None
        f, types, hidden = words(name) if name else (None, None, False)
        if name and name.startswith('__imp_'):
            name = name[6:]
        if name in ('__chkstk', '__alloca_probe'):
            return
        if name == '__ftol':
            st.regs['eax'] = frozenset((t, None) for t, _ in (st.fpu.pop(0) if st.fpu else LOST))
            return
        after = self.lines[i + 1] if i + 1 < len(self.lines) else (None, 0, '')
        count = (self.seen.get(after[0], h) - h) // 4
        if not count and after[2].startswith('add esp, '):
            count = int(after[2][9:], 0) // 4
        if types is not None and f.conv == '__cdecl' and not f.text.endswith('ZZ'):
            count = len(types)
        elif not count and after[2] == 'pop ecx':
            count = 1
        args = [st.slots.get(h + 4 * k, LOST) for k in range(max(0, min(count, 20)))]
        if name is None:
            v = re.search(r'\+ (0x[0-9a-f]+|\d+)\]$', rest)
            label = 'virtual ' + (v[1] if v else '0')
        else:
            label = name.split('@@')[0]
        numbers = [str(n) for v in args for n in [number(v)] if n is not None]
        label += '(' + ','.join(numbers) + ')' if numbers else ''
        inner = name and INNER.search(name)
        if inner:
            label = 'taken in place'
        if name in self.alike and self.as_in_place(st, name, args, st.regs['ecx']):
            return
        back = None
        if not name and rest not in WIDE:       # a table of virtual functions: is there a place for the result?
            back = next((t for n, t in at_slot().get(virtual('call ' + rest), ()) if t and n == len(args)), None)
            hidden = bool(back)
        member = f.conv == '__thiscall' if f else name is None and rest not in WIDE
        this = st.regs['ecx']
        if member:
            self.use(st, f'this of {label}', this)
        for k, v in enumerate(args):
            if hidden and k == 0:
                continue
            self.use(st, f'argument {k} of {label}', v)
        # what it may write
        targets = [(v, types[k] if types and k < len(types) else ('ptr', '', back) if back and k == 0 else None, k) for k, v in enumerate(args)]
        for v, t, k in targets:
            if t is not None and is_const(t):
                continue
            self.written(st, v, size_of(pointee(t)) if t else 0, f'{label}.{k}')
        if member and not (f and 'const' in (f.const or '')):
            self.written(st, this, sizes().get('::'.join(f.scope), 0) if f else 0, f'{label}.this')
        out = frozenset({(label, 0)})
        if f and f.special == 'ctor' or name and name.startswith('??4'):
            out = this
        elif hidden and args:
            out = args[0]
        st.fpu = [out] if f and strip(f.ret) in (('double',), ('float',)) else []
        st.regs.update(eax=out, edx=out, ecx=frozenset({('left', 0)}))
        st.flags = NONE
        if self.returns_float(i):
            st.fpu = [out]

    def as_in_place(self, st, name, args, this):
        """Small functions that one side calls and the other has in place: what they do, so that both look the same"""
        part = lambda v, k: self.load(st, moved(v, 4 * k))
        if name.startswith('??Y?$XTRect@HJ@@') and len(args) == 1:
            d = part(args[0], 0), part(args[0], 1)
            for k in range(4):
                self.put(st, moved(this, 4 * k), plus(part(this, k), d[k % 2]))
            out = this
        elif name.startswith('??G?$XTPoint@H@@') and len(args) == 2:
            for k in range(2):
                self.put(st, moved(args[0], 4 * k), both(part(this, k), part(args[1], k)))
            out = args[0]
        elif name.startswith('?GetCenter@?$XTRect@HJ@@') and len(args) == 1:
            for k, v in enumerate([plus(part(this, k), part(this, k + 2)) for k in range(2)]):
                self.put(st, moved(args[0], 4 * k), frozenset((t, None) for t, _ in v))
            out = args[0]
        elif name.startswith('?GrowSize@') and len(args) == 1:
            grown = frozenset((t, n and 2 * n) for t, n in part(this, 2))
            out = join(join(args[0], grown), const(1))
        else:
            return False
        st.regs.update(eax=out, edx=frozenset({('left', 0)}), ecx=frozenset({('left', 0)}))
        st.fpu, st.flags = [], NONE
        return True

    def returns_float(self, i):
        for _, _, t in self.lines[i + 1:i + 6]:
            if t.startswith(('call', 'j', 'ret', 'fld', 'fild')):
                return False
            if t[0] == 'f' and not t.startswith('fs'):
                return True
        return False

    def written(self, st, v, size, label):
        at = [n for t, n in v if t == '&' and n is not None]
        for n in at:
            if size:
                for k in range(0, min(size, 400), 4):
                    if n + k < 0 or n > 0:
                        st.slots[n + k] = frozenset({(f'{label}+{k:x}' if label[:5] != 'taken' else 'taken in place', 0)})
            else:
                st.slots[n] = join(st.slots.get(n, NONE), frozenset({(label if label[:5] != 'taken' else 'taken in place', 0)}))

    # --- one block
    def run(self, s, st):
        for i in range(s, self.r.blocks[s]):
            self.at, _, text = self.lines[i]
            h = self.seen.get(self.at, 0)
            op, _, rest = text.partition(' ')
            args = re.split(r',\s*(?![^{]*\})', rest) if rest else []
            if 'fs:' in text:
                continue
            if op[0] == 'f':
                self.float(st, op, args, h)
            elif op in ('mov', 'movsx', 'movzx'):
                v = self.value(st, args[1], h)
                if args[1] == '1' and (args[0] in WIDE and args[0][-1] in 'lh' or args[0].startswith('byte')):
                    v |= self.why(st)
                if args[0] in WIDE:
                    st.regs[WIDE[args[0]]] = v
                elif '[' in args[0]:
                    self.store(st, args[0], v, h)
            elif op == 'lea':
                st.regs[WIDE[args[0]]] = self.address(st, args[1], h)
            elif op in ('xor', 'sub') and args[0] == args[1]:
                st.regs[WIDE[args[0]]], st.flags = const(0), NONE
            elif op == 'sbb' and args[0] == args[1]:
                st.regs[WIDE[args[0]]] = frozenset({('#', 0), ('#', -1)})
            elif op.startswith('set'):
                if args[0] in WIDE:
                    st.regs[WIDE[args[0]]] = frozenset({('#', 0), ('#', 1)}) | self.why(st)
                else:
                    self.store(st, args[0], frozenset({('#', 0), ('#', 1)}) | self.why(st), h)
            elif op in ('idiv', 'div', 'mul') or op == 'imul' and len(args) == 1:
                b = self.value(st, rest, h)
                st.regs['eax'] = st.regs['edx'] = both(st.regs['eax'], b)
            elif op in ('add', 'sub', 'inc', 'dec', 'neg', 'not', 'imul', 'shl', 'and', 'or', 'xor', 'sar', 'shr', 'sbb', 'adc'):
                if args[0] == 'esp':
                    continue
                a = self.value(st, args[-2] if len(args) == 3 else args[0], h)
                b = self.value(st, args[-1], h) if len(args) > 1 else const(1)
                n = number(b)
                if op in ('add', 'inc'):
                    r = plus(a, b)
                elif op in ('sub', 'dec'):
                    r = plus(a, const(-n)) if n is not None else both(a, b)
                elif op in ('and', 'imul') and n == 0:
                    r = b
                elif op == 'or' and n == -1:
                    r = b
                elif n is not None and op in ('shl', 'imul') and len(a) == 1 and number(a) is None:
                    k = n if op == 'imul' else 1 << (n & 31)
                    r = frozenset((t, None if m is None else m * k) for t, m in a)
                elif len(args) == 1:
                    r = frozenset((t, None) for t, _ in a)
                elif n is not None:
                    r = frozenset((t, None) for t, _ in a)
                else:
                    r = both(a, b)
                if args[0] in WIDE:
                    st.regs[WIDE[args[0]]] = r
                else:
                    self.store(st, args[0], r, h)
                st.flags = r
                follows = self.lines[i + 1][2].split()[0] if i + 1 < len(self.lines) else ''
                if follows in jumps.JCC or follows.startswith('set'):
                    self.use(st, 'asked', r)
            elif op in ('cmp', 'test'):
                a, b = (self.value(st, x, h) for x in args)
                n = number(b)
                if op == 'test':
                    if args[0] == 'ah':
                        continue
                    n = 0 if args[0] == args[1] else None
                if n is None:
                    self.use(st, 'asked', frozenset(t for t in a if t[0] != '#'), frozenset(t for t in b if t[0] != '#'))
                else:
                    follows = self.lines[i + 1][2].split()[0] if i + 1 < len(self.lines) else ''
                    self.use(st, f'asked {n + (follows in JUMP1)}' if n else 'asked', a)
            elif op == 'call':
                self.call(st, rest, i, h)
            elif op == 'push':
                st.slots[h - 4] = self.value(st, rest, h)
            elif op == 'pop':
                if rest in WIDE:
                    st.regs[WIDE[rest]] = st.slots.get(h, LOST)
            elif op == 'cdq':
                st.regs['edx'] = st.regs['eax']
            elif op == 'ret':
                self.use(st, 'returned', st.regs['eax'])
            elif op.startswith('rep') or op in ('movsd', 'movsb', 'movsw', 'stosd', 'stosb', 'stosw'):
                self.copy(st, op, rest, h)
            elif op == 'xchg' and all(x in WIDE for x in args):
                a, b = (WIDE[x] for x in args)
                st.regs[a], st.regs[b] = st.regs[b], st.regs[a]

    def why(self, st):
        """Two flags are both made of 0 and 1: what was asked last before tells them apart"""
        return frozenset((t, 0) for t in st.last)

    def copy(self, st, op, rest, h):
        whole = op if not rest else op + ' ' + rest
        n = number(st.regs['ecx']) if op.startswith('rep') else 1
        to, src = st.regs['edi'], st.regs['esi']
        if 'movs' in whole or 'stos' in whole:
            step = 4 if 'sd' in whole or 'dword' in whole else 1
            for k in range(0, min((n or 1) * step, 400), 4):
                v = self.load(st, moved(src, k)) if 'movs' in whole else st.regs['eax']
                at = [m for t, m in to if t == '&' and m is not None]
                for m in at:
                    st.slots[m + k] = v
                if not at:
                    for f in self.load(st, moved(to, k)):
                        self.use(st, 'stored in ' + f[0], v)
            by = n * step if n else None
            if not op.startswith('rep') or n:
                st.regs['edi'] = moved(to, by)
                if 'movs' in whole:
                    st.regs['esi'] = moved(src, by)
            else:
                st.regs['edi'] = moved(to, None)
                st.regs['esi'] = moved(src, None) if 'movs' in whole else src
        if op.startswith('rep'):
            st.regs['ecx'] = const(0)

    def float(self, st, op, args, h):
        f = st.fpu
        reg = lambda x: int(re.search(r'st\((\d)\)', x)[1]) if 'st(' in x else 0
        get = lambda n: f[n] if n < len(f) else LOST

        def put(n, v):
            while len(f) <= n:
                f.append(LOST)
            f[n] = v
        mem = lambda x: get(reg(x)) if 'st(' in x else self.value(st, x, h)
        if op in ('fld', 'fild'):
            f.insert(0, mem(args[0]))
        elif op in ('fld1', 'fldz', 'fldpi'):
            f.insert(0, const(1 if op == 'fld1' else 0))
        elif op in ('fst', 'fstp', 'fist', 'fistp'):
            v = get(0)
            if 'st(' in args[0]:
                put(reg(args[0]), v)
            else:
                self.store(st, args[0], v, h)
            if op.endswith('p') and f:
                f.pop(0)
        elif op.startswith(('fcom', 'fucom', 'ficom', 'ftst')):
            b = const(0) if op == 'ftst' else get(1) if op.endswith('pp') or not args else mem(args[0])
            self.use(st, 'asked', get(0), b)
            for _ in range(len(op) - len(op.rstrip('p'))):
                if f:
                    f.pop(0)
        elif op == 'fxch':
            n = reg(args[0]) if args else 1
            a, b = get(0), get(n)
            put(0, b), put(n, a)
        elif op == 'fpatan':
            v = both(get(0), get(1))
            if f:
                f.pop(0)
            put(0, v)
        elif m := re.match(r'fi?(add|mul|sub|div)(r?)(p?)$', op):
            if m[3]:
                to = reg(args[0]) if args else 1
                v = both(get(to), get(0))
            elif len(args) == 2:
                to = reg(args[0])
                v = both(get(to), get(reg(args[1])))
            else:
                to, v = 0, both(get(0), mem(args[0]))
            put(to, v)
            if m[3] and f:
                f.pop(0)
        elif op == 'fprem':
            put(0, both(get(0), get(1)))


INNER = re.compile(r'_destruct|_construct|_deallocate|_allocate|SafeDelete|Allocate@|\?\?[13_]')
WEAK = {'new', 'left', 'saved', '#', 'taken in place'}


def summary(x):
    """{how used: {origins: [places in the code]}}; what is not known is left out"""
    by = collections.defaultdict(lambda: collections.defaultdict(list))
    for (how, v), at in x.used.items():
        if '~' not in how and not any('~' in t or 'saved' in t or t[:2] == '#&' for t in v):
            by[how][frozenset(t for t in v if t.lstrip('&') not in WEAK and not t.lstrip('&').startswith('{??_7'))] += at
    return by


def differ(x, y):
    """[(how used, [origins more often here], [origins more often there])]: only where both have some"""
    out = []
    for how in sorted(x.keys() & y.keys()):
        a, b = x[how], y[how]
        more = {v: len(a.get(v, ())) - len(b.get(v, ())) for v in {*a, *b}}
        p, q = [v for v in a if v not in b], [v for v in b if v not in a]
        if not (p and q):
            p, q = [v for v in a if more[v] > 0 and -more[v] in more.values()], [v for v in b if more[v] < 0 and -more[v] in more.values()]
        if p and q:
            out.append((how, p, q))
    return out


EFFECT = re.compile(r'(?:mov|fi?stp?|add|sub|inc|dec|and|or|xor|shl|shr|sar|neg|not|set\w+|adc|sbb) (\w+ ptr (?!\[esp)\[[^,]*\])')


FIELD = re.compile(r'\[(?!esp)e\w\w \+ 0x[0-9a-f]{2,}\]')


def next_things(lines, index, at, most=4):
    """What is stored or called next behind a place, as far as no question is asked; registers do not count"""
    out, i, seen = [], index.get(at), set()
    while i is not None and i < len(lines) and i not in seen and len(out) < most:
        seen.add(i)
        t = lines[i][2]
        m = EFFECT.match(t)
        if t.startswith('jmp @'):
            i = index.get(int(t[5:], 0))
            continue
        if t.startswith(('j', 'ret')):
            asked = next((m[0] for k in range(i - 1, max(-1, i - 6), -1) for m in [FIELD.search(lines[k][2])] if m and lines[k][2].startswith(('cmp', 'test', 'mov'))), None)
            if t[0] == 'j' and asked:
                out.append('question ' + funcdiff._blind(asked, 'reg'))
            break
        if t.startswith('call') and not INNER.search(t):
            out.append('a call' if re.fullmatch(r'call e\w\w', t) or 'imp_' in t else funcdiff._blind(t, 'reg'))
        elif t.startswith('rep') or t.startswith(('movsd ', 'stosd ')):
            out.append(t.split(' dword')[0].split(' byte')[0])
        elif m and 'fs:' not in t:
            out.append('store ' + funcdiff._blind(m[1].split(' ptr ')[1], 'reg'))
        i += 1
    return out



def ways(ours, theirs):
    """Jumps that both have, whose targets are not the same place and do not do the same next"""
    blind = lambda l: [funcdiff._blind(slots.SLOT.sub('[S', t), 'target', 'reg', 'number') for _, _, t in l]
    a, b = blind(ours), blind(theirs)
    twin = {i + k: j + k for i, j, n in difflib.SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks() for k in range(n)}
    p, q = ({x[0]: i for i, x in enumerate(l)} for l in (ours, theirs))
    out = []
    for i, j in sorted(twin.items()):
        t, u = (re.fullmatch(r'(j\w+) @(0x[0-9a-f]+|\d+)', x[2]) for x in (ours[i], theirs[j]))
        if not t or not u or t[1] != u[1]:
            continue
        to, goal = int(t[2], 0), int(u[2], 0)
        if to not in p or goal not in q or twin.get(p[to]) == q[goal]:
            continue
        x, y = next_things(ours, p, to), next_things(theirs, q, goal)
        if x and y and 'a call' not in (x[0], y[0]) and (x[0] not in y or y[0] not in x):
            out.append(f'WAY      a jump leads to: {"; ".join(x)} (at {ours[i][0]:x}) | original {"; ".join(y)} (at {theirs[j][0]:x})')
    return out


def gives_back(name):
    """Whether the function gives something back in eax; True if the name does not say so"""
    f = words(name or '')[0]
    return not f or not (f.special in ('ctor', 'dtor') or strip(f.ret) in (None, ('void',), ('double',), ('float',)))


def compare(o, ours, theirs):
    small = alike(ours, theirs)
    a, b = Origins(o, ours, small), Origins(o, theirs, small)
    x, y = summary(a), summary(b)
    for s in x, y:          # one `ret` or several: all together
        if 'returned' in s:
            s['returned'] = {frozenset(t for v in s['returned'] for t in v if t[0] != '?'): sorted(n for l in s['returned'].values() for n in l)}
    return ['LOST     the height of the stack'] * bool(a.lost or b.lost) + \
        [f'ORIGIN   {how}: {text(p, x[how])} | original {text(q, y[how])}' for how, p, q in differ(x, y)] + \
        ways(ours, theirs)


def text(sets, by):
    return '; '.join('{' + ', '.join(sorted(v)) + '} (at ' + ' '.join(f'{n:x}' for n in by[v]) + ')' for v in sorted(sets, key=sorted))


def one_sided(note):
    """[(side, values)] of a line ORIGIN: what reaches the place on one side alone. In two long sets of nearly the same
    values it is easily overlooked (`FixupAddBalls`: [arg4+0x4] and [this+0x118fc], the factor of x, missing in ours)."""
    m = re.match(r'ORIGIN +.*?: (\{.*) \| original (.*)$', note)
    if not m:
        return []
    a, b = ({v for s in re.findall(r'\{(.*?)\} \(at ', t) for v in re.split(r', (?![^(]*\))', s) if v} for t in m.groups())
    return [(who, ', '.join(sorted(x))) for who, x in (('ours', a - b), ('original', b - a)) if x]


SMALL = '??Y?$XTRect@HJ@@', '??G?$XTPoint@H@@', '?GetCenter@?$XTRect@HJ@@', '?GrowSize@'


def alike(ours, theirs):
    """The small functions that one side calls more often than the other. Only these are followed as if they were in place:
    what they do joins the corners of a rectangle, and then top for bottom (Draw of both closets, 2027-01-02) is not seen."""
    a, b = (collections.Counter(m[1] for _, _, t in l for m in [re.match(r'call \{([^}]*)\}', t)] if m and m[1].startswith(SMALL)) for l in (ours, theirs))
    return frozenset(n for n in a.keys() | b.keys() if a[n] != b[n])


def verdict(o, ours, theirs, caught=None):
    notes = compare(o, ours, theirs)
    return 'other' if notes else 'same', notes


def one_file(job):
    path, out = jumps.one_file(job, 'origins', verdict)
    for name, (_, notes) in (out or {}).items():    # not in compare(), which does not know the name
        if not gives_back(name):
            notes = [n for n in notes if not n.startswith('ORIGIN   returned:')]
        out[name] = 'other' if notes else 'same', notes
    return path, out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('file', nargs='?')
    ap.add_argument('name', nargs='?', default='')
    ap.add_argument('--parked', nargs='?', const='works', choices=('works', 'open'))
    ap.add_argument('--read', action='store_true', help='mark the row in config/parked.csv: each line is explained in both listings')
    ap.add_argument('--check', nargs='?', const=(1, 1), type=jumps.part_of, metavar='1/2', help='fail if a `works` row has lines that are not marked as read')
    ap.add_argument('--jobs', type=int, help='side by side; else what is free now, 8 at most')
    a = ap.parse_args()
    if a.check:
        return jumps.check(a.check, a.jobs, 'origins', one_file)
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
            jumps.read(path, a.name, 'origins', one_file)
    for (path, name), r in sorted(results.items(), key=lambda r: r[0]):
        if r is None:
            print(f'{path} {name}: not compiled, or not in the source')
        elif r[1] or not a.parked:
            print(f'{r[0]:6} {path} {name}   {len(r[1]) or ""}'.rstrip())
            if not a.parked:
                for n in r[1]:
                    print('    ' + n)
                    for who, extra in one_sided(n):
                        print(f'{"":13}only {who}: {extra}')
    print(f'{len(results)} functions, {sum(bool(r and r[1]) for r in results.values())} with differences')
    return int(any(r is None or r[1] for r in results.values()))


if __name__ == '__main__':
    sys.exit(main())
