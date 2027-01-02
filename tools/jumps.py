"""Do two pieces of code that do not match ask the same questions?

    python tools/jumps.py src/Petz/AlpoSprite.cpp NAME     one function (every one whose name holds NAME)
    python tools/jumps.py --parked [works|open]            all rows of config/parked.csv, side by side
    python tools/jumps.py --parked works --full            and what is found, line by line

`if (a == b)` written for `if (a != b)` is one `je` in the place of a `jne`, easily taken for a matter of
registers (`AlpoSprite::RunClicks`). Here every register is followed back to where its value comes from
(`[this+0x24]`, the result of a call), so that a question can be read without the registers: `[this+0x24] <= 2`,
which is also what `< 3` asks. For each way of a jump the calls, stores and returned values up to the next
question are noted. Then the questions of both sides are paired by what they ask and by what follows.

    TURNED    the same question, but the ways are exchanged
    OTHER     another question at the same place: another relation, limit or thing compared
    ONE SIDE  a question that has no partner
    UNSURE    paired, but where the ways lead does not tell which is which
    ARGUMENT  the same call with another constant in the same place
    ONLY      constants, fields, calls and returned values that one side alone has
    NUMBER    a constant that one side uses more often: what it is used for, and how often on either side
    STEP      in a loop something moves by a number that nothing in the loops of the other side moves by: a fault until that
              loop is read (`HitColorGroupTest`: the exe steps the counter, but not the place)
    SWITCH    a `switch` through a table in which a value leads to another place, or which the other side has not
    WAY       a jump, the same on both sides, leads to other calls or constants (up to the next question)
    CATCH     a `catch` catches something else (tools/catches.py); a `works` row with it is wrong, read or not

A condition turned round together with its ways is the same and not shown. The places a `switch` leads to are paired by
the values that lead there; values that part where the other side has them together are shown, unless the places do the same. Values that differ by the way one came are `?`, places on the stack without a known
value `L`; they stand for anything, and a question with them is paired by the rest.

For NUMBER a constant counts where it is used, not where it is loaded: `push ebx` with 0 in ebx is a pushed 0. Used is:
pushed, stored and chosen (loaded on one way, while another way brings something else), which count as one, since the same
value goes one way or the other; compared (of `< 3` and `<= 2` the 2); added; bits (and, or, xor) and large factors.
What `neg, sbb, and, add` or `setcc` make without a jump are two chosen values. Places on the stack, addresses and the state
for exceptions do not count. `and dl, 0x36` beside `and edx, 0x36` leaves the upper bits and is another number.

Verdict of a function: `same` every question has its partner and asks the same, nothing ONLY on one side but
what the order of the code makes; `look` something above; `not compared` nothing could be paired.
None of it is a proof. Exit code 0: all the same, 1: something to look at, 2: not compiled.
"""
import argparse
import collections
import csv
import difflib
import difflib
import functools
import hashlib
import json
import os
import re
import sys
import time
from concurrent.futures import ProcessPoolExecutor

import catches
import funcdiff
import slots
import store
from check import object_number
from compare import Comparison
from compile import build, relative
from original import original
from room import Processors, free_memory
from pecoff import ROOT

PARKED = ROOT / 'config' / 'parked.csv'
WIDE = {}
for _r in 'abcd':
    WIDE.update({f'e{_r}x': f'e{_r}x', f'{_r}x': f'e{_r}x', f'{_r}l': f'e{_r}x', f'{_r}h': f'e{_r}x'})
for _r in 'si', 'di', 'bp':
    WIDE.update({'e' + _r: 'e' + _r, _r: 'e' + _r})
REGS = tuple(sorted(set(WIDE.values())))
LONG = 160


# A value is a sum: ({atom: factor} as sorted pairs, constant)
def const(n):
    n &= 0xffffffff
    return (), n - (1 << 32) if n >> 31 else n


def atom(text):
    return ((text if len(text) < LONG else '?', 1),), 0


ANY = atom('?')


def plus(a, b, k=1):
    if k < 0 and any(vague(t) and t in dict(b[0]) for t, _ in a[0]):
        return ANY      # two unknown values do not take each other away
    c = collections.Counter(dict(a[0]))
    for t, n in b[0]:
        c[t] += n * k
    return tuple(sorted((t, n) for t, n in c.items() if n)), const(a[1] + k * b[1])[1]


def times(a, n):
    return tuple((t, k * n) for t, k in a[0]), const(a[1] * n)[1]


def show(v):
    s = '+'.join(t if n == 1 else f'{n}*{t}' for t, n in v[0])
    return s + (f'{v[1]:+#x}' if v[1] else '') if s else f'{v[1]:#x}' if abs(v[1]) > 9 else str(v[1])


def vague(text):
    return '?' in text or bool(re.search(r'\bL\b', text))


def choice(v):
    """(a, b) if the value is one of two constants, by a condition: is() is 0 or 1, mask() 0 or -1."""
    if len(v[0]) == 1:
        (text, n), m = v[0][0], v[1]
        for word, one in ('is(', 1), ('mask(', -1), ('low(is(', 1):
            if text.startswith(word) and closed(text, len(word) if word[0] != 'l' else 4):
                return tuple(sorted((const(m)[1], const(m + one * n)[1]), key=lambda x: (x != 0, x)))
    return None


def closed(text, at):
    """Whether the bracket in front of `at` is closed by the last one of the text."""
    depth = 1 if text[at - 1] == '(' else 0
    for i in range(at, len(text)):
        depth += {'(': 1, ')': -1}.get(text[i], 0)
        if depth == 0:
            return i == len(text) - 1
    return False


def counts(v):
    """Whether a sum with a constant is a number of the source: not the address of a field, nor the step of a pointer
    that a loop of the compiler's own making moves on."""
    return bool(v[0]) and v != ANY and not choice(v) and not any(t == 'this' or t[0] == '&' for t, _ in v[0])


def narrow(place):
    """The bits that an operation with this place leaves alone."""
    if place in WIDE:
        return 0 if place[0] == 'e' else 0xffff0000 if place[-1] in 'xip' else 0xffffff00
    return {'byte': 0xffffff00, 'word': 0xffff0000}.get(place.split()[0], 0)


def small(v, place):
    """A constant that is stored in one or two bytes, with a sign."""
    bits = 8 if place.startswith('byte') else 16 if place.startswith('word') else 32
    if v[0] or bits == 32:
        return v
    n = v[1] & (1 << bits) - 1
    return const(n - (1 << bits) if n >> bits - 1 else n)


def reads_writes(text):
    """({registers that are read}, {registers that are written}), as far as it matters for what is used later"""
    op, _, rest = text.partition(' ')
    regs = lambda x: {WIDE[w] for w in re.findall(r'\b[a-ds][a-z]{1,2}\b|\be[a-ds][a-z]\b', SYMBOLS.sub('', x)) if w in WIDE}
    args = re.split(r',\s*(?![^{]*\})', rest) if rest else []
    if op == 'call':
        return regs(rest) | {'ecx'}, {'eax', 'ecx', 'edx'}
    if op == 'ret':
        return {'eax'}, set()
    if op == 'pop':
        return set(), regs(rest)
    if op == 'cdq':
        return {'eax'}, {'edx'}
    if op in ('idiv', 'div'):
        return regs(rest) | {'eax', 'edx'}, {'eax', 'edx'}
    if op.startswith('rep') or op[:4] in ('movs', 'stos') and not op.startswith('movsx'):
        return {'ecx', 'esi', 'edi', 'eax'}, {'ecx'}
    if args and args[0] in WIDE:
        whole = args[0][0] == 'e'
        if op in ('mov', 'lea', 'movsx', 'movzx'):
            return regs(','.join(args[1:])), regs(args[0]) if whole else set()
        if op in ('xor', 'sub', 'sbb') and args[0] == args[1]:
            return set(), regs(args[0])
        if op == 'or' and args[1] in ('0xffffffff', '-1'):
            return set(), regs(args[0])
    return regs(rest), set()


SYMBOLS = re.compile(r'\{[^}]*\}')
Question = collections.namedtuple('Question', 'kind form limit')    # eq: form == limit; le, ule: form <= limit


def question(kind, a, b):
    """(Question, True or False: whether the condition holds when the question is answered yes)"""
    d = plus(a, b, -1)
    form, k = d
    minus = bool(form) and form[0][1] < 0
    if kind in ('eq', 'ne'):
        if minus:
            form, k = times(d, -1)
        return Question('eq', form, const(-k)[1]), kind == 'eq'
    u = 'u' if kind[0] == 'u' else ''
    rel = kind[-2:]
    if u:   # not a difference: unsigned numbers do not take it
        return (Question('ult', (('<'.join((show(a), show(b))), 1),), 0), rel == 'lt') if rel in ('lt', 'ge') else \
               (Question('ult', (('<'.join((show(b), show(a))), 1),), 0), rel == 'gt')
    # form + k REL 0, whole numbers
    if rel in ('ge', 'gt'):     # the opposite of lt, le
        q, yes = question('lt' if rel == 'ge' else 'le', a, b)
        return q, not yes
    top = -k - (rel == 'lt')    # form <= top
    if minus:                   # -form >= -top, that is not (-form <= -top - 1)
        return Question('le', times((form, 0), -1)[0], -top - 1), False
    return Question('le', form, top), True


JCC = {'je': 'eq', 'jne': 'ne', 'jl': 'lt', 'jge': 'ge', 'jle': 'le', 'jg': 'gt', 'jb': 'ult', 'jae': 'uge',
       'jbe': 'ule', 'ja': 'ugt', 'js': 's', 'jns': 'ns'}
NOT = {'lt': 'ge', 'ge': 'lt', 'le': 'gt', 'gt': 'le', 'eq': 'ne', 'ne': 'eq'}
# test ah, mask behind fnstsw: bits C0 (1) below, C2 (4) no number, C3 (0x40) equal
FLOAT = {1: 'lt', 0x41: 'le', 0x40: 'eq', 5: 'lt', 0x45: 'le', 0x44: 'eq'}


def ask(flags, cond):
    """The question of a jump or set behind `flags`, or None."""
    if not flags:
        return None
    what, a, b = flags
    if what == 'cmp':
        if cond in ('s', 'ns'):
            return question('lt' if cond == 's' else 'ge', plus(a, b, -1), const(0))
        return question(cond, a, b)
    if what.startswith('float'):
        rel = FLOAT.get(int(what[5:] or '0'))
        if rel and cond in ('eq', 'ne'):    # je: the bit is not set
            x, y = show(a), show(b)
            if cond == 'eq':
                rel = NOT[rel]
            yes = True
            if rel in ('ne', 'ge', 'gt'):
                rel, yes = NOT[rel], False
            if rel == 'eq':
                x, y = sorted((x, y))
            elif y < x:     # a < b is not (b <= a)
                x, y, rel, yes = y, x, 'le' if rel == 'lt' else 'lt', not yes
            return Question('f' + rel, ((f'{x}|{y}', 1),), 0), yes
    return None


class State:
    __slots__ = 'regs', 'slots', 'fpu', 'flags', 'ah', 'made'

    def __init__(self, regs=None, slots_=None, fpu=(), flags=None):
        self.regs = regs or {r: atom('?') for r in REGS}
        self.slots, self.fpu, self.flags, self.ah = slots_ or {}, list(fpu), flags, None
        self.made = {}      # {register: the line that loaded it}

    def copy(self):
        s = State(dict(self.regs), dict(self.slots), self.fpu, self.flags)
        s.ah, s.made = self.ah, dict(self.made)
        return s

    def key(self):
        return self.regs, self.slots, self.fpu, self.flags

    def meet(self, other):
        """What both know; True if this changed."""
        before = (dict(self.regs), dict(self.slots), list(self.fpu), self.flags)
        for r in REGS:
            if self.regs[r] != other.regs[r]:
                self.regs[r] = ANY
        self.slots = {k: v if other.slots.get(k) == v else ANY for k, v in self.slots.items() if k in other.slots}
        if len(self.fpu) != len(other.fpu):
            self.fpu = []
        self.fpu = [x if x == y else ANY for x, y in zip(self.fpu, other.fpu)]
        if self.flags != other.flags:
            self.flags = None
        return before != (self.regs, self.slots, self.fpu, self.flags)


class Jump(collections.namedtuple('Jump', 'at text question yes ways')):
    """ways: what follows if the question is answered yes, and if no."""


Switch = collections.namedtuple('Switch', 'at form to')


class Reader:
    def __init__(self, o, lines, static=False):
        seen, self.lost = slots.heights(o, lines, 1_000_000)  # about 2 seconds; the longest that is solved below it takes 846,000, the next 1,355,000
        self.lines = slots.named(lines, {} if self.lost else seen)
        self.index = {x[0]: i for i, x in enumerate(self.lines)}
        self.static = static
        self.only = {k: collections.Counter() for k in ('constant', 'field', 'call', 'returns')}
        self.numbers, self._counted, self._at = collections.defaultdict(list), set(), 0    # {(use, constant): places}
        self.state = () if not any(t.startswith('mov dword ptr fs:') for _, _, t in lines[:12]) else \
            ('loc-4', 'ebp - 4') if any(t == 'mov ebp, esp' for _, _, t in lines[:2]) else ('loc-4',)
        self._blocks()
        self._follow()
        self.jumps = self._jumps()
        self.switches = self._switches()

    def _blocks(self):
        starts = {0}
        for i, (_, _, t) in enumerate(self.lines):
            if t[0] == 'j' or t.startswith('ret'):
                starts.add(i + 1)
                to = self._to(t)
                if to is not None:
                    starts.add(to)
            if t.startswith('dd {@'):
                m = re.search(r'@(0x[0-9a-f]+|\d+)', t)
                if int(m[1], 0) in self.index:
                    starts.add(self.index[int(m[1], 0)])
        starts = sorted(s for s in starts if s < len(self.lines))
        self.blocks = {s: e for s, e in zip(starts, starts[1:] + [len(self.lines)])}
        self.cases = sorted({self.index[int(m[1], 0)] for _, _, t in self.lines if t.startswith('dd {@')
                             for m in [re.search(r'@(0x[0-9a-f]+|\d+)', t)] if int(m[1], 0) in self.index})

    def _to(self, t):
        m = re.search(r'@(0x[0-9a-f]+|\d+)$', t) if t[0] == 'j' else None
        return self.index.get(int(m[1], 0)) if m else None

    def _next(self, s):
        """[(block, how)] how: jump, fall, case"""
        t, e = self.lines[self.blocks[s] - 1][2], self.blocks[s]
        out = []
        if t[0] == 'j':
            to = self._to(t)
            if to is not None:
                out.append((to, 'jump'))
            elif '[' in t:
                return [(c, 'case') for c in self.cases]
            if t.startswith('jmp'):
                return out
        elif t.startswith('ret'):
            return out
        if e in self.blocks:
            out.append((e, 'fall'))
        return out

    def _follow(self):
        first = State({**{r: atom('saved ' + r) for r in REGS}, 'ecx': atom('this'), 'edx': ANY, 'eax': ANY})
        self.entry, self.exit, self.effects = {0: first}, {}, {}
        work, turns = [0], collections.Counter()
        while work:
            s = work.pop(0)
            turns[s] += 1
            if turns[s] > 30:
                continue
            st = self.entry[s].copy()
            self.effects[s] = self._run(s, st)
            self.exit[s] = st
            for n, _ in self._next(s):
                if n not in self.entry:
                    self.entry[n] = st.copy()
                elif not self.entry[n].meet(st):
                    continue
                if n not in work:
                    work.append(n)
        for s in self.blocks:
            self.effects.setdefault(s, [])
        for s in self.entry:    # once more, for what stands in the block, now that all is settled
            self._run(s, self.entry[s].copy(), self.only)
        self._chosen()

    # --- constants
    def _use(self, kind, v):
        """A value is used: a constant counts, and of a choice without a jump both."""
        if not v[0]:
            self.numbers[kind, v[1]].append(self._at)
        elif (two := choice(v)) and v not in self._counted:
            self._counted.add(v)
            for n in two:
                self.numbers['chosen', n].append(self._at)

    def _asked(self, q):
        # two things that are equal are mostly two addresses: what stands between them is a place in an object
        if q and q[0].kind in ('eq', 'le') and q[0].form and (q[0].kind == 'le' or len(q[0].form) == 1) \
                and not any(choice(((t,), 0)) or t[0] == 'this' or t[0][0] == '&' for t in q[0].form):
            self.numbers['compared', q[0].limit].append(self._at)

    def _chosen(self):
        """Constants that a register brings to a place where another way brings something else, if it is used there."""
        live, before = {s: set() for s in self.blocks}, None
        rw = {s: [reads_writes(t) for _, _, t in self.lines[s:e]] for s, e in self.blocks.items()}
        while before != live:
            before = {s: set(v) for s, v in live.items()}
            for s in reversed(list(self.blocks)):
                now = set().union(*(live[n] for n, _ in self._next(s)))
                for read, written in reversed(rw[s]):
                    now = now - written | read
                live[s] = now
        seen = set()
        for s, st in self.exit.items():
            for n, _ in self._next(s):
                for r in live[n]:
                    v = st.regs[r]
                    if self.entry[n].regs[r] == ANY and v != ANY and (r, v, st.made.get(r)) not in seen:
                        seen.add((r, v, st.made.get(r)))
                        self._at = self.lines[st.made.get(r, 0)][0]
                        self._use('chosen', v)

    # --- values
    def _address(self, st, text):
        v = const(0)
        parts = re.findall(r'([+-]?)\s*(\{[^}]*\}|[^\s+*-]+)(?:\*(\d+))?', re.sub(r'\bloc-', 'loc_', text))
        for sign, x, k in parts:
            x = x.replace('loc_', 'loc-')
            if x in WIDE:
                p = st.regs[WIDE[x]]
            elif re.fullmatch(r'0x[0-9a-f]+|\d+', x):
                p = const(int(x, 0))
            elif x.startswith('loc-'):
                p = ((('&L', 1),), 0) if len(parts) > 1 else atom('&' + x)
            elif x.startswith('arg'):
                p = atom('&' + x)
            elif x == 'esp':
                p = atom('&L')
            else:
                p = atom(x)
            v = plus(v, times(p, int(k or 1) * (-1 if sign == '-' else 1)))
        return v

    def _slot(self, v):
        if len(v[0]) == 1 and v[0][0][1] == 1 and v[0][0][0].startswith('&'):
            t = v[0][0][0]
            m = re.match(r'&(arg\+|loc-)([0-9a-f]+)$', t)
            if m:
                n = (int(m[2], 16) if m[1] == 'arg+' else -int(m[2], 16)) + v[1]
                return f'arg+{n:x}' if n >= 0 else f'loc-{-n:x}'
        return None

    def _inside(self, x):
        return re.sub(r'\barg(\d)', r'arg+\1', re.search(r'\[(.*)\]', x)[1].replace('arg+', 'arg'))

    def _place(self, st, x):
        inner = re.search(r'\[(.*)\]', x)[1]
        m = re.match(r'(arg\+|loc-)([0-9a-f]+)', inner)
        if m:
            rest = inner[m.end():]
            v = atom('&' + m[0])
            return plus(v, self._address(st, rest)) if rest.strip() else v
        return self._address(st, inner)

    def _load(self, st, v, size=''):
        slot = self._slot(v)
        if slot:
            return st.slots.get(slot, atom(slot) if slot.startswith('arg') and slot != 'arg+0' else atom('L'))
        if any(t.startswith('&') for t, _ in v[0]):
            return atom('L')
        return atom(f'{size}[{show(v)}]')

    def _value(self, st, x, count=None):
        x = x.strip()
        if x in WIDE:
            v = st.regs[WIDE[x]]
            return v if x[0] == 'e' or not v[0] or len(v[0]) == 1 and v[0][0][1] == 1 and not v[1] else atom(f'low({show(v)})')
        if re.fullmatch(r'-?\s?(0x[0-9a-f]+|\d+)', x):
            n = const(int(x.replace(' ', ''), 0))
            if count is not None:
                count['constant'][n[1]] += 1
            return n
        if '[' in x:
            v = self._place(st, x)
            self._field(v, count)
            return self._load(st, v, 'q' if 'qword' in x else '')
        if x.startswith('{'):
            return atom(x)
        return ANY

    def _field(self, v, count):
        if count is not None and v[0] and not any(t.startswith('&') for t, _ in v[0]):
            count['field'][show(v) if not vague(show(v)) else f'?{v[1]:+#x}' if v[1] else '?'] += 1

    def _pop(self, st):
        return st.fpu.pop(0) if st.fpu else atom('ret')

    # --- one block
    def _run(self, s, st, count=None):
        out = []
        for i in range(s, self.blocks[s]):
            self._at, _, text = self.lines[i]
            op, _, rest = text.partition(' ')
            args = re.split(r',\s*(?![^{]*\})', rest) if rest else []
            if op.startswith('f') and op != 'fs':
                self._float(st, op, args, out, count)
                continue
            if op == 'mov' or op in ('movsx', 'movzx'):
                v = self._value(st, args[1], count)
                if args[0] in WIDE:
                    r = WIDE[args[0]]
                    st.regs[r], st.made[r] = v, i
                    if args[0] == 'al' or args[0] == 'ah':
                        st.ah = None
                elif '[' in args[0] and 'fs:' not in args[0]:
                    a = self._place(st, args[0])
                    slot = self._slot(a)
                    if count is not None and slot not in self.state and not any(f'[{x}]' in args[0] for x in self.state) \
                            and not (self.lost and '[esp' in args[0]):
                        self._use('stored', small(v, args[0]))
                    if slot:
                        st.slots[slot] = v
                    elif not any(t.startswith('&') for t, _ in a[0]):
                        self._field(a, count)
                        out.append(f'[{show(a)}] = {show(v)}')
            elif op == 'lea':
                st.regs[WIDE[args[0]]] = self._place(st, args[1])
            elif op in ('xor', 'sub', 'sbb') and args[0] == args[1]:
                old = st.flags
                st.made[WIDE[args[0]]] = i
                st.regs[WIDE[args[0]]] = const(0) if op != 'sbb' else atom(f'mask({self._said(ask(old, "ult"))})')
                st.flags = ('cmp', const(0), const(0)) if op != 'sbb' else None
            elif op in ('add', 'sub', 'inc', 'dec', 'neg', 'imul', 'shl', 'and', 'or', 'xor', 'sar', 'shr', 'not', 'sbb', 'adc'):
                if args[0] == 'esp':
                    continue
                a = self._value(st, args[0], count)
                b = self._value(st, args[-1], count) if len(args) > 1 else const(1)
                known = lambda v: not v[0]
                if count is not None:
                    if op in ('add', 'sub', 'inc', 'dec') and known(b) and counts(a):
                        self.numbers['added', const(b[1] if op in ('add', 'inc') else -b[1])[1]].append(self._at)
                    elif op == 'or' and b == const(-1):
                        if '[' in args[0]:
                            self._use('stored', b)
                    elif op in ('and', 'or', 'xor') and known(b) and not known(a) and choice(a) != (0, -1):
                        self.numbers['bits', const(b[1] | narrow(args[0]))[1] if op == 'and' else b[1]].append(self._at)
                    elif op == 'imul' and known(b) and abs(b[1]) > 0xffff:
                        self.numbers['factor', b[1]].append(self._at)
                if op in ('add', 'inc'):
                    r = plus(a, b)
                elif op in ('sub', 'dec'):
                    r = plus(a, b, -1)
                elif op == 'neg':
                    r = times(a, -1)
                elif op == 'shl' and known(b):
                    r = times(a, 1 << (b[1] & 31))
                elif op == 'imul' and known(b):
                    r = times(self._value(st, args[1]) if len(args) == 3 else a, b[1])
                elif op == 'or' and b == const(-1):
                    r = b
                    if args[0] in WIDE:
                        st.made[WIDE[args[0]]] = i
                elif op == 'and' and known(b) and choice(a) == (0, -1):
                    # all bits or none; of a register only the lowest byte or two are changed
                    r = times(a, -const(b[1] | narrow(args[0]))[1])
                elif op == 'and' and b == const(0):
                    r = b
                else:
                    r = atom(f'({show(a)} {op} {show(b)})' if len(args) > 1 else f'({op} {show(a)})')
                flags = ('cmp', a, b) if op in ('sub', 'dec') else ('cmp', r, const(0)) if op not in ('not', 'imul', 'sbb', 'adc') else None
                if args[0] in WIDE:
                    st.regs[WIDE[args[0]]] = r
                    if op != 'not':
                        st.flags = flags
                else:
                    v = self._place(st, args[0])
                    slot = self._slot(v)
                    if slot:
                        st.slots[slot] = r
                    elif not any(t.startswith('&') for t, _ in v[0]):
                        out.append(f'[{show(v)}] = {show(r)}')
                    st.flags = flags
            elif op == 'cmp':
                st.flags = ('cmp', self._value(st, args[0], count), self._value(st, args[1], count))
            elif op == 'test':
                if args[0] == 'ah' and st.ah:
                    st.flags = (f'float{int(args[1], 0)}', *st.ah)
                elif args[0] == args[1]:
                    st.flags = ('cmp', self._value(st, args[0]), const(0))
                else:
                    a, b = self._value(st, args[0], count), self._value(st, args[1], count)
                    st.flags = ('cmp', atom(f'({show(a)} and {show(b)})'), const(0))
            elif op.startswith('set'):
                q = ask(st.flags, JCC.get('j' + op[3:]))
                if count is not None:
                    self._asked(q)
                v = atom(f'is({self._said(q)})')
                if args[0] in WIDE:
                    st.regs[WIDE[args[0]]] = v
            elif op == 'call':
                name = re.search(r'\{([^}]*)\}', rest)
                if name and '[' not in rest:
                    n = name[1]
                else:
                    n = show(self._value(st, rest)) if '[' in rest or rest in WIDE else rest
                    n = re.sub(r'^\[\[.*\]([+-]0x[0-9a-f]+)?\]$', lambda m: 'virtual ' + (m[1] or '+0x0'), n)
                out.append(n)
                if count is not None:
                    count['call'][n] += 1
                st.regs.update(eax=atom(n.split('@@')[0] + '()'), ecx=ANY, edx=ANY)
                st.fpu, st.flags = [], None
                st.made['eax'] = i
                for k in self.taken:
                    st.slots.pop(k, None)
            elif op == 'push' or op == 'pop':
                if op == 'push' and count is not None and re.fullmatch(r'-?\s?(0x[0-9a-f]+|\d+)', rest):
                    count['constant'][const(int(rest.replace(' ', ''), 0))[1]] += 1
                if op == 'push' and count is not None and i > 2 and '[' not in rest:
                    self._use('pushed', self._value(st, rest))
                if op == 'pop' and rest in WIDE:
                    st.regs[WIDE[rest]] = atom('saved ' + rest) if rest in slots.SAVED else ANY
            elif op == 'cdq':
                st.regs['edx'] = atom(f'sign({show(st.regs["eax"])})')
            elif op in ('idiv', 'div'):
                a, b = st.regs['eax'], self._value(st, rest, count)
                st.regs['eax'], st.regs['edx'] = atom(f'({show(a)} / {show(b)})'), atom(f'({show(a)} % {show(b)})')
            elif op == 'ret':
                v = show(st.regs['eax'])
                out.append('ret')
                if count is not None:
                    self._use('chosen', st.regs['eax'])
                if re.fullmatch(r'-?(0x)?[0-9a-f]+', v):
                    out.append('returns ' + v)
                    if count is not None:
                        count['returns'][v] += 1
            elif op.startswith('rep') or op in ('movsd', 'movsb', 'movsw', 'stosd', 'stosb', 'stosw'):
                out.append(op)
                if count is not None and op.startswith('rep'):
                    self._use('pushed', st.regs['ecx'])
                st.regs.update(ecx=ANY, esi=ANY, edi=ANY)
            elif op == 'xchg':
                a, b = (WIDE.get(x) for x in args)
                if a and b:
                    st.regs[a], st.regs[b] = st.regs[b], st.regs[a]
        return out

    @functools.cached_property
    def taken(self):
        """Places on the stack whose address something may have."""
        return {m[1] for _, _, t in self.lines if t.startswith('lea') for m in [re.search(r'\[((?:arg\+|loc-)[0-9a-f]+)\]', t)] if m}

    def _said(self, q):
        return '?' if q is None else ('' if q[1] else 'not ') + said(q[0])

    def _float(self, st, op, args, out, count):
        f = st.fpu
        reg = lambda x: int(re.search(r'st\((\d)\)', x)[1]) if 'st(' in x else 0
        get = lambda n: f[n] if n < len(f) else atom('ret') if n == len(f) else ANY
        def put(n, v):
            while len(f) <= n:
                f.append(ANY)
            f[n] = v
        def memory(x):
            v = self._value(st, x, count)
            return v
        if op in ('fld', 'fild'):
            f.insert(0, get(reg(args[0])) if 'st(' in args[0] else memory(args[0]))
        elif op in ('fld1', 'fldz', 'fldpi'):
            f.insert(0, atom({'fld1': '1.0', 'fldz': '0.0', 'fldpi': 'pi'}[op]))
        elif op in ('fst', 'fstp', 'fist', 'fistp'):
            v = get(0)
            if 'st(' in args[0]:
                put(reg(args[0]), v)
            else:
                a = self._place(st, args[0])
                slot = self._slot(a)
                if slot:
                    st.slots[slot] = v
                elif not any(t.startswith('&') for t, _ in a[0]):
                    self._field(a, count)
                    out.append(f'[{show(a)}] = {show(v)}')
            if op.endswith('p') and f:
                f.pop(0)
        elif op.startswith(('fcom', 'fucom', 'ficom', 'ftst')):
            b = atom('0.0') if op == 'ftst' else get(1) if op.endswith('pp') or not args else get(reg(args[0])) if 'st(' in args[0] else memory(args[0])
            st.ah = get(0), b
            for _ in range(len(op) - len(op.rstrip('p'))):
                if f:
                    f.pop(0)
        elif op == 'fnstsw':
            pass
        elif op == 'fxch':
            n = reg(args[0]) if args else 1
            a, b = get(0), get(n)
            put(0, b), put(n, a)
        elif op in ('fchs', 'fabs', 'fsqrt', 'fsin', 'fcos', 'frndint', 'fptan'):
            put(0, atom(f'{op[1:]}({show(get(0))})'))
        elif op == 'fpatan':
            v = atom(f'atan({show(get(1))}, {show(get(0))})')
            if f:
                f.pop(0)
            put(0, v)
        elif m := re.match(r'fi?(add|mul|sub|div)(r?)(p?)$', op):
            pop, back = m[3], m[2]
            to = reg(args[0]) if pop or len(args) == 2 or args and 'st(' in args[0] and pop else 0
            if pop:
                to = reg(args[0]) if args else 1
                a, b = get(to), get(0)
            elif len(args) == 2:
                to = reg(args[0])
                a, b = get(to), get(reg(args[1]))
            elif 'st(' in args[0]:
                a, b = get(0), get(reg(args[0]))
            else:
                a, b = get(0), memory(args[0])
            if back:
                a, b = b, a
            x, y = show(a), show(b)
            if m[1] in ('add', 'mul'):
                x, y = sorted((x, y))
            put(to, atom(f'({x} {m[1]} {y})'))
            if pop and f:
                f.pop(0)
        else:
            f.clear()

    # --- jumps
    def _way(self, s, depth=0):
        """What follows from a block to the next question."""
        out, seen = [], set()
        while s is not None and s not in seen and len(out) < 14:
            seen.add(s)
            out += self.effects[s]
            last = self.lines[self.blocks[s] - 1][2]
            n = self._next(s)
            if last[0] == 'j' and not last.startswith('jmp'):
                q = ask(self.exit[s].flags, JCC.get(last.split()[0])) if s in self.exit else None
                out.append('asks ' + (said(q[0]) if q else '?'))
                break
            if len(n) != 1:
                if n:
                    out.append('switch')
                break
            s = n[0][0]
        return tuple(out)

    def _bytes(self):
        out = {}
        for at, _, t in self.lines:
            if t.startswith('db '):
                out.update({at + i: int(b, 16) for i, b in enumerate(t[3:].split())})
        return out

    def _switches(self):
        """Each jump through a table: what is asked, and where each value leads; None: every other value."""
        out, data = [], self._bytes()
        places = {at: self.index.get(int(m[1], 0)) for at, _, t in self.lines for m in [re.match(r'dd \{@(0x[0-9a-f]+|\d+)', t)] if m}
        ends = {e: s for s, e in self.blocks.items()}
        for s, e in self.blocks.items():
            at, _, t = self.lines[e - 1]
            m = re.search(r'\{@(0x[0-9a-f]+|\d+)\}', t)
            if not (t.startswith('jmp') and '[' in t and m):
                continue
            addresses = int(m[1], 0)
            small = next((int(k[1], 0) for _, _, x in reversed(self.lines[s:e - 1])
                          for k in [re.match(r'mov .l, byte ptr \[.*\{@(0x[0-9a-f]+|\d+)\}', x)] if k), None)
            # the question in front: value - first > how many
            guard = ends.get(s)
            flags = self.exit[guard].flags if guard in self.exit else None
            if guard is None or not self.lines[s - 1][2].startswith('ja ') or not flags or flags[0] != 'cmp' or flags[2][0]:
                out.append(Switch(at, '?', {None: None}))
                continue
            form, low = show((flags[1][0], 0)), flags[1][1]
            to = {}
            for i in range(flags[2][1] + 1):
                n = i if small is None else data.get(small + i)
                to[i - low] = places.get(addresses + 4 * n) if n is not None else None
            to[None] = self._to(self.lines[s - 1][2])
            out.append(Switch(at, form, to))
        return sorted(out)

    def register_constants(self, s):
        """Numbers but 0 and -1 that are loaded into registers from a block to the next question."""
        out, seen = set(), set()
        while s is not None and s not in seen:
            seen.add(s)
            for _, _, t in self.lines[s:self.blocks[s]]:
                m = re.match(r'mov (e?[abcd]x|[abcd]l|e[sd]i|ebp), (0x[0-9a-f]+|\d+)$', t)
                if m and int(m[2], 0) not in (0, 0xff, 0xffff, 0xffffffff):
                    out.add(int(m[2], 0))
            n = self._next(s)
            s = n[0][0] if len(n) == 1 else None
        return out

    def same_place(self, a, b):
        """Whether from two places on the same is done, to the end and whichever way."""
        return a == b or a is not None and b is not None and self._kinds[a] == self._kinds[b]

    @functools.cached_property
    def _kinds(self):
        """{block: number}, the same number for blocks with the same text that go on to blocks with the same number"""
        text, on = {}, {}
        for s, e in self.blocks.items():
            last = self.lines[e - 1][2]
            text[s] = tuple(re.sub(r'@(0x[0-9a-f]+|\d+)$', '@', t) for _, _, t in self.lines[s:e] if not re.match(r'jmp @', t))
            on[s] = [n for n, _ in self._next(s)]
        def joined(s):
            out, seen = [], set()
            while s not in seen:
                seen.add(s)
                out += text[s]
                if len(on[s]) != 1:
                    return tuple(out), on[s]
                s = on[s][0]
            return tuple(out), ()
        whole = {s: joined(s) for s in self.blocks}
        number = {s: 0 for s in self.blocks}
        while True:
            keys = {s: (w[0], tuple(number[n] for n in w[1])) for s, w in whole.items()}
            order = {k: i for i, k in enumerate(dict.fromkeys(keys.values()))}
            new = {s: order[k] for s, k in keys.items()}
            if len(order) == len(set(number.values())):
                return new
            number = new

    def _jumps(self):
        out = []
        for s in sorted(self.exit):
            at, _, t = self.lines[self.blocks[s] - 1]
            if t[0] != 'j' or t.startswith('jmp'):
                continue
            q = ask(self.exit[s].flags, JCC.get(t.split()[0]))
            self._at = at
            self._asked(q)
            n = dict((how, b) for b, how in self._next(s))
            taken, not_ = (self._way(n[h]) if h in n else () for h in ('jump', 'fall'))
            if q is None:
                out.append(Jump(at, t, Question('?', (('?', 1),), 0), True, (taken, not_)))
            else:
                out.append(Jump(at, t, q[0], q[1], (taken, not_) if q[1] else (not_, taken)))
        return out


def first_different(x, y):
    """The steps of two ways from the one before the first that differs on."""
    n = next((i for i, (p, q) in enumerate(zip(x, y)) if near(p, q) < .6), min(len(x), len(y)))
    n = max(0, n - 1)
    return x[n:n + 4], y[n:n + 4]


def numbers(values):
    """3, 5 to 9, others"""
    out, v = [], sorted(x for x in values if x is not None)
    while v:
        n = next((i for i in range(1, len(v)) if v[i] != v[0] + i), len(v))
        out += [f'{v[0]} to {v[n - 1]}'] if n > 2 else map(str, v[:n])
        v = v[n:]
    return ', '.join(out + ['others'] * (None in values))


def switch_notes(l, r):
    """[lines to look at] for the tables of two Readers"""
    notes, a, b = [], l.switches, r.switches
    size = lambda s: set(s.to)
    alike = lambda x, y: near(x.form, y.form) + len(size(x) & size(y)) / max(1, len(size(x) | size(y)))
    # in the order of the code, the best fit as a whole
    best = [[(0.0, ())] * (len(b) + 1) for _ in range(len(a) + 1)]
    for i in range(len(a) - 1, -1, -1):
        for j in range(len(b) - 1, -1, -1):
            s, rest = best[i + 1][j + 1]
            best[i][j] = max(best[i + 1][j], best[i][j + 1], (s + alike(a[i], b[j]) - .5, ((i, j), *rest)), key=lambda x: x[0])
    couples = best[0][0][1]
    for who, z, k in ('ours', a, 0), ('original', b, 1):
        for i, s in enumerate(z):
            if i not in {c[k] for c in couples}:
                notes.append(f'SWITCH    {who:8} {s.at:x} {s.form}: {numbers(size(s) - {None})}, no such table on the other side')
    for who, z in ('ours', a), ('original', b):
        for s in z:
            unread = [v for v, at in s.to.items() if at is None]
            if unread:
                notes.append(f'SWITCH    {who:8} {s.at:x} {s.form}: not known where it leads: {numbers(unread)}')
    for i, j in couples:
        x, y = a[i], b[j]
        if near(x.form, y.form) < .8:
            notes += [f'SWITCH    ours     {x.at:x} {x.form}', f'SWITCH    original {y.at:x} {y.form}']
        values = sorted(size(x) | size(y), key=lambda v: (v is None, v or 0))
        leads = {v: (x.to.get(v, x.to[None]), y.to.get(v, y.to[None])) for v in values}
        # each place has one partner, the one most values speak for
        count, mine, theirs = collections.Counter(leads.values()), {}, {}
        for (p, q), _ in sorted(count.items(), key=lambda c: (-c[1], -ways_alike(l._way(c[0][0]), r._way(c[0][1])))):
            if p not in mine and q not in theirs:
                mine[p], theirs[q] = q, p
        for p, q in dict.fromkeys(leads.values()):
            # a place more on one side is no difference if it does what the partner does
            other = mine.get(p) != q and not (p in mine and r.same_place(mine[p], q)) and not (q in theirs and l.same_place(theirs[q], p))
            w = l._way(p), r._way(q)
            c = l.register_constants(p), r.register_constants(q)
            if c[0] != c[1]:    # `error = 6` for `error = 1`: seen in no store, call or question
                w = tuple(('in registers: ' + (', '.join(map(hex, sorted(n))) or 'nothing'), *x) for n, x in zip(c, w))
            if other or c[0] != c[1] or ways_alike(*w) < .7:
                w = first_different(*w)
                who = numbers([v for v in values if leads[v] == (p, q)])
                word = f'case {who}' + (' (elsewhere together with other values)' if other else '')
                notes += [f'SWITCH    ours     {x.at:x} {word}: {"; ".join(w[0])}'[:230], f'SWITCH    original {y.at:x} {word}: {"; ".join(w[1])}'[:230]]
    return notes


def said(q):
    form = show((q.form, 0))
    if q.kind == 'ult' or q.kind[0] == 'f':
        sign = {'ult': '<', 'flt': ' < ', 'fle': ' <= ', 'feq': ' == '}[q.kind]
        return form.replace('|', sign) + (' unsigned' if q.kind == 'ult' else '')
    return f'{form} {"==" if q.kind == "eq" else "<="} {q.limit:#x}' if q.kind != '?' else '?'


def blind(text):
    """A text in which all that may be anything is the same."""
    return re.sub(r'\?|\bL\b|saved e..|low\(([^()]*)\)', lambda m: m[1] or '?', text)


def fits(parts, text):
    """Whether the text has the parts in this order, the first at its start and the last at its end."""
    if not text.startswith(parts[0]) or len(text) < len(parts[0]) + len(parts[-1]) or not text.endswith(parts[-1]):
        return False
    at, end = len(parts[0]), len(text) - len(parts[-1])
    for p in parts[1:-1]:
        at = text.find(p, at, end)
        if at < 0:
            return False
        at += len(p)
    return True


@functools.lru_cache(None)
def near(a, b):
    """0 to 1: how alike two texts are, if each `?` may be anything."""
    if a == b:
        return 1.0
    a, b = blind(a), blind(b)
    if a == b:
        return .95
    for x, y in (a, b), (b, a):
        if '?' in x and fits(x.split('?'), y):
            return .8
    if 2 * min(len(a), len(b)) < .5 * (len(a) + len(b)):
        return 0.0
    m = difflib.SequenceMatcher(None, a, b, autojunk=False)
    if m.quick_ratio() < .5:
        return 0.0
    r = m.ratio()
    return r * (.7 if vague(a) or vague(b) else .5)


@functools.lru_cache(None)
def ways_alike(a, b):
    if a == b:
        return 1.0
    if not a or not b:
        return 0.0
    left, sum_ = list(b), 0
    for i, x in enumerate(a):
        best = max(((near(x, y), j) for j, y in enumerate(left)), default=(0, 0))
        if best[0] > .6:
            sum_ += best[0]
            left.pop(best[1])
    return sum_ / max(len(a), len(b))


def same_question(p, q):
    """1 the same, 0.5 may be the same, 0 another"""
    if p == q:
        return 1.0
    a, b = show((p.form, 0)), show((q.form, 0))
    if p.kind != q.kind:
        return 0.0
    n = near(a, b)
    if n >= .8 and p.limit == q.limit:
        return .9
    return .5 if (vague(a) or vague(b)) and n >= .5 and p.limit == q.limit else 0.0


def score(x, y):
    """How well two jumps fit, whichever way round."""
    s = same_question(x.question, y.question)
    form = near(show((x.question.form, 0)), show((y.question.form, 0)))
    straight = ways_alike(x.ways[0], y.ways[0]) + ways_alike(x.ways[1], y.ways[1])
    across = ways_alike(x.ways[0], y.ways[1]) + ways_alike(x.ways[1], y.ways[0])
    return 2 * s + form + max(straight, across)


def pair(a, b):
    """[(jump or None, jump or None)]: first in the order of the code, what is left by the best fit."""
    n, m = len(a), len(b)
    S = [[score(x, y) - 1.6 for y in b] for x in a]
    best = [[0.0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            best[i][j] = max(best[i + 1][j], best[i][j + 1], best[i + 1][j + 1] + S[i][j])
    out, i, j, x, y = [], 0, 0, [], []
    while i < n and j < m:
        if S[i][j] > 0 and best[i][j] == best[i + 1][j + 1] + S[i][j]:
            out.append((a[i], b[j]))
            i, j = i + 1, j + 1
        elif best[i][j] == best[i + 1][j]:
            x.append(i)
            i += 1
        else:
            y.append(j)
            j += 1
    x += range(i, n)
    y += range(j, m)
    for s, i, j in sorted(((S[i][j], i, j) for i in x for j in y if S[i][j] > .4), reverse=True):
        if i in x and j in y:
            out.append((a[i], b[j]))
            x.remove(i), y.remove(j)
    return sorted(out, key=lambda p: p[1].at) + [(a[i], None) for i in x] + [(None, b[j]) for j in y]


def judge(x, y):
    """'' if both ask the same, else the word and a reason."""
    if x is None or y is None:
        return 'ONE SIDE'
    s = same_question(x.question, y.question)
    straight = ways_alike(x.ways[0], y.ways[0]) + ways_alike(x.ways[1], y.ways[1])
    across = ways_alike(x.ways[0], y.ways[1]) + ways_alike(x.ways[1], y.ways[0])
    if x.question.kind == '?' or y.question.kind == '?':
        return 'UNSURE'
    if not s:
        return 'OTHER'
    if across > straight + .2:
        return 'TURNED'
    if s >= .9 and abs(straight - across) < .01 and x.yes == y.yes and x.text.split()[0] == y.text.split()[0]:
        return ''       # nothing tells the ways apart, but the jump itself is the same
    if s < .9 or straight <= across or straight < .6:
        return 'UNSURE'
    return ''


def arguments(lines):
    """[(what is called, its pushed arguments, place)], the first argument first: constants as they are, `.` for the
    rest. Only what was pushed since the last call, so some are missing; those are not compared."""
    out, args = [], []
    for a, _, t in lines:
        what, _, x = t.partition(' ')
        if what == 'push':
            args.append(x if re.fullmatch(r'-?(0x[0-9a-f]+|\d+)', x) else '.')
        elif what == 'call':
            known, field = re.search(r'\{(.*)\}', x), re.search(r'\+ (0x[0-9a-f]+|\d+)\]', x)
            out.append((known[1] if known else 'virtual +' + (field[1] if field else '0') if '[' in x else '?', args[::-1], a))
            args = []
        elif what in ('jmp', 'ret'):
            args = []
    return out


def other_arguments(ours, theirs):
    """Calls of the same function in the same order where one constant stands for another."""
    a, b = arguments(ours), arguments(theirs)
    for i, j, n in difflib.SequenceMatcher(None, [x[0] for x in a], [x[0] for x in b], False).get_matching_blocks():
        for x, y in zip(a[i:i + n], b[j:j + n]):
            if len(x[1]) == len(y[1]) and any(p != q and '.' not in (p, q) for p, q in zip(x[1], y[1])):
                yield x, y


SAME_WAY = {'pushed': 0, 'stored': 0, 'chosen': 0}


def number_notes(l, r):
    """[lines to look at]: constants that one side uses more often"""
    values = collections.defaultdict(lambda: ({}, {}))
    for side, z in enumerate((l, r)):
        for (kind, n), c in list(z.numbers.items()):
            values[SAME_WAY.get(kind, kind), n][side][kind] = c
    notes = []
    for (_, n), (a, b) in sorted(values.items(), key=lambda x: (str(x[0][0]), x[0][1])):
        count = [sum(map(len, z.values())) for z in (a, b)]
        if count[0] != count[1]:
            text = [', '.join(f'{k} {len(c)}' for k, c in sorted(z.items())) or 'not there' for z in (a, b)]
            if max(count) < 7:      # few enough to look at each
                text = [s + (f' (at {" ".join(f"{x:x}" for c in z.values() for x in sorted(c))})' if z else '') for s, z in zip(text, (a, b))]
            notes.append(f'NUMBER    {n:#x}: ours {text[0]}; original {text[1]}')
    return notes


BARE = re.compile(r'@0x[0-9a-f]+|@\d+|\$L\d+|0x00[0-9A-F]{6}')
TO = re.compile(r'j\w+ @(0x[0-9a-f]+|\d+)$')
STEP = re.compile(r'(?:add|sub) (?:e(?!sp)[a-z]{2}|dword ptr \[esp[^\]]*\]), (-?(?:0x[0-9a-f]+|\d+))$|lea (e[a-z]{2}), \[\2 [+-] (0x[0-9a-f]+|\d+)\]$')
# what is called or in place as the inliner has it: no sign of another way
INNER = re.compile(r'\?\?[01234]|XDLink|_destruct|_construct|_deallocate|_allocate|SafeDelete|Allocate@|\?\?_|PBD@Z$|__ftol')


def reached(lines, place, start):
    """The calls with their constants from `start` up to the next question or the end; None if it runs in a circle."""
    out, pushed, i = [], [], place.get(start)
    for _ in range(200):
        if i is None or i >= len(lines):
            return None
        text = lines[i][2]
        to = TO.match(text)
        if text.startswith('jmp') and to:
            i = place.get(int(to[1], 0))
            continue
        if text.startswith('ret') or to or text.startswith('jmp'):
            return out
        number = re.match(r'push (-?(?:0x[0-9a-f]+|\d+))$', text)
        if number and int(number[1], 0):  # 0 comes and goes with `push ebx`
            pushed.append(int(number[1], 0))
        if text.startswith('call'):
            what = re.search(r'\{([^}]+)\}|\+ (0x[0-9a-f]+)\]$', text)
            name = what and (what[1] or what[2]) or '?'
            if not INNER.search(name):
                out.append((name, tuple(pushed)))
            pushed = []
        i += 1
    return None


def steps(lines):
    """{number: (place, text)}: what registers and locals move by between a jump backwards and its target."""
    loops = [(int(m[1], 0), x[0]) for x in lines for m in [TO.match(x[2])] if m and int(m[1], 0) <= x[0]]
    out = {}
    for at, _, text in lines:
        m = STEP.match(text)
        if m and any(a <= at <= b for a, b in loops):
            n = abs(int(m[1] or m[3], 0))
            out.setdefault(min(n, 2 ** 32 - n), (at, text))
    return out


def step_notes(ours, theirs):
    a, b = steps(ours), steps(theirs)
    return [f'STEP      {who:8} {at:x} by {n:#x}: {text}' for who, p, q in (('ours', a, b), ('original', b, a))
            for n, (at, text) in sorted(p.items()) if n not in q]


def way_notes(ours, theirs):
    """Jumps that stand for each other line by line, but lead to other calls."""
    a, b = [BARE.sub('@', x[2]) for x in ours], [BARE.sub('@', x[2]) for x in theirs]
    partner = {}
    for m in difflib.SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks():
        partner.update((m.a + k, m.b + k) for k in range(m.size))
    here, there = [{x[0]: i for i, x in enumerate(z)} for z in (ours, theirs)]
    notes = []
    for i, j in partner.items():
        p, q = TO.match(ours[i][2]), TO.match(theirs[j][2])
        if not p or not q or partner.get(here.get(int(p[1], 0))) == there.get(int(q[1], 0)):
            continue
        x, y = reached(ours, here, int(p[1], 0)), reached(theirs, there, int(q[1], 0))
        if x is None or y is None or x == y:
            continue
        for who, line, z in ('ours', ours[i], x), ('original', theirs[j], y):
            calls = '; '.join(f'{n}({", ".join(map(str, c))})' for n, c in z[:3]) or 'nothing'
            notes.append(f'WAY       {who:8} {line[0]:x} {line[2].split()[0]:4} {calls}'[:230])
    return notes


def compare(o, ours, theirs, caught=((), ())):
    """(verdict, [lines to look at], questions paired, questions, what was not compared)"""
    l, r = Reader(o, ours), Reader(o, theirs)
    notes, good, limits = [], 0, []
    couples = pair(l.jumps, r.jumps)
    for x, y in couples:
        word = judge(x, y)
        if not word:
            good += 1
            continue
        for who, z in ('ours', x), ('original', y):
            if z:
                notes.append(f'{word:9} {who:8} {z.at:x} {z.text.split()[0]:4} {said(z.question)}')
                if word != 'ONE SIDE':
                    for answer, w in zip(('yes', 'no'), z.ways):
                        notes.append(f'{"":20} {answer}: {"; ".join(w[:4])}'[:230])
    for kind in l.only:
        a, b = l.only[kind], r.only[kind]
        name = lambda k: f'{k:#x}' if isinstance(k, int) else k
        for who, p, q in ('ours', a, b), ('original', b, a):
            # 0 comes and goes with `xor` and `push ebx`
            extra = [k for k in p if k not in q and k != 0 and not (isinstance(k, str) and kind == 'field' and vague(k))]
            if extra:
                notes.append(f'ONLY      {who:8} {kind}: ' + ', '.join(sorted(map(name, extra)))[:400])
    for x, y in other_arguments(ours, theirs):
        for who, z in (('ours', x), ('original', y)):
            notes.append(f'ARGUMENT  {who:8} {z[2]:x} {z[0]} ({", ".join(z[1])})')
    notes += number_notes(l, r)
    notes += switch_notes(l, r)
    notes += way_notes(ours, theirs)
    notes += step_notes(ours, theirs)
    notes += catches.notes(*caught)
    if l.lost or r.lost:
        limits.append('places on the stack not told apart')
    most = max(len(l.jumps), len(r.jumps))
    verdict = 'same' if not notes else 'not compared' if most and not any(x and y for x, y in couples) else 'look'
    return verdict, notes, good, most, ', '.join(filter(None, limits))


def shared(what, key, make):
    """What make() gives, kept under the hash of all that it sees (tools/store.py)."""
    was = store.get(what, key)
    if was is not None:
        return json.loads(was)
    out = make()
    store.put(what, key, json.dumps(out).encode())
    return out


def own_labels(lines):
    """The compiler numbers its labels through the whole file, headers included; here each function has its own
    numbers, so that a listing stays the same when something is declared elsewhere."""
    seen = {}
    return [(*l[:2], re.sub(r'\$L\d+', lambda m: seen.setdefault(m[0], f'$L{len(seen) + 1}'), l[2]), *l[3:]) for l in lines]


def one_file(job, word='jumps', compare=compare):
    """{name: result} for a file and the names wanted; None for a name that is not there.
    Found again by the source with its headers, flags and compiler, or, if only other things in them have changed,
    by the two listings of each function. touches.py comes here with its own word and comparison."""
    path, names = job
    r = build(ROOT / path)
    if not r.ok:
        return path, None
    number = object_number(relative(ROOT / path))

    def make():
        o = original()
        c, out = Comparison(o, r.object, number), {}
        for v in c.verdicts:
            if v.theirs is not None and (v.name in names or any(n.endswith('*') and n[:-1] in v.name for n in names)):
                lines = own_labels(funcdiff.ours(c, v.ours)), funcdiff.theirs(o, v.theirs)
                caught = catches.ours(c, v.ours), catches.theirs(o, v.theirs)
                out[v.name] = shared(word, (lines, caught), lambda: compare(o, *lines, caught))
        return out
    return path, {n: tuple(x) for n, x in shared(word + '_file', (r.key, number, sorted(names)), make).items()}


def mark(notes, word='jumps'):
    """What stands in config/parked.csv when the findings have been read: it changes with the findings, not with places in the code."""
    notes = [re.sub(r' \(at [0-9a-f |-]+\)', '', n) for n in notes]
    text = '\n'.join(re.sub(r'^(\S+(?: SIDE)? +(?:ours|original)) +[0-9a-f]+ ', r'\1 ', n) for n in notes)
    return word + ' read ' + hashlib.sha1(text.encode()).hexdigest()[:6]


def table():
    with open(PARKED, newline='', encoding='utf-8') as h:
        return list(csv.DictReader(h))


def share(rows, part, of):
    """The rows of one part of several that together are all of them, each row in exactly one. A file stays whole, and the
    time is spread: it grows with the length of the functions, somewhat faster. Only the time hangs on that guess."""
    named, of_file = original().named, collections.defaultdict(list)
    for r in rows:
        of_file[r['file']].append(r['function'])
    costs = {p: sum(max((f.record.aux.length for f in named.get(n, ()) if f.record), default=0) ** 1.5 for n in names)
             for p, names in of_file.items()}
    loads, place = [0] * of, {}
    for p in sorted(costs, key=lambda p: (-costs[p], p)):
        place[p] = min(range(of), key=lambda i: (loads[i], i))
        loads[place[p]] += costs[p]
    return [r for r in rows if place[r['file']] == part - 1]


def part_of(text):
    m = re.fullmatch(r'([1-9]\d*)/([1-9]\d*)', text)
    if not m or int(m[1]) > int(m[2]):
        raise argparse.ArgumentTypeError('1/3 is the first of three parts')
    return int(m[1]), int(m[2])


def all_parked(states, jobs=None, rows=None, one=one_file):
    """{(file, name): result or None}, side by side"""
    of_file = collections.defaultdict(list)
    for r in table() if rows is None else rows:
        if r['state'] in states:
            of_file['src/' + r['file']].append(r['function'])
    # a file with many functions in several parts, so that no process waits for one
    parts = [(p, n[i:i + 8]) for p, n in of_file.items() for i in range(0, len(n), 8)]
    parts.sort(key=lambda j: -len(j[1]))
    with ProcessPoolExecutor(jobs or free_places()) as pool:
        results = list(pool.map(one, parts))
    return {(p[4:], n): (out or {}).get(n) for (p, names), (_, out) in zip(parts, results) for n in names}


def wrong_rows(rows, results, word='jumps'):
    """[what is wrong]: a `works` row that is not `same` needs the mark of these very findings;
    with another `catch` it is wrong in any case."""
    out = []
    for r in rows:
        if r['state'] != 'works':
            continue
        result, where = results.get((r['file'], r['function'])), f'{r["file"]} {r["function"]}'
        if result is None:
            out.append(f'{where}: not compiled, or not in the source')
        elif any(n.startswith('CATCH') for n in result[1]):
            out.append(f'{where}: catches something else than the original')
        elif result[0] != 'same' and mark(result[1], word) not in r['tried']:
            why = 'its findings have changed since they were read' if word + ' read' in r['tried'] else 'its findings were not read'
            out.append(f'{where}: {result[0]}, and {why}')
    return out


def read(path, name, word='jumps', one=one_file):
    """Writes the mark into the row, whatever else stands there stays."""
    rows = table()
    found = [r for r in rows if r['file'] == path[4:] and name in r['function']]
    if len(found) != 1:
        raise SystemExit(f'{len(found)} rows of config/parked.csv fit')
    r = found[0]
    result = one((path, [r['function']]))[1][r['function']]
    with open(PARKED, newline='', encoding='utf-8') as h:
        lines = h.read().splitlines(keepends=True)
    at = [i for i, l in enumerate(lines) if l.startswith(f'{r["file"]},{r["function"]},')]
    text = re.sub(rf'[ .]*{word} read [0-9a-f]{{6}}', '', r['tried']).rstrip(' .')
    if result[0] != 'same':
        text += ('. ' if text else '') + mark(result[1], word)
    end = lines[at[0]][len(lines[at[0]].rstrip('\r\n')):]
    lines[at[0]] = f'{r["file"]},{r["function"]},{r["state"]},"' + text.replace('"', '""') + '"' + end
    with open(PARKED, 'w', newline='', encoding='utf-8') as h:
        h.write(''.join(lines))


def free_places():
    """How many processes may run now: one for each idle processor but one, 300 MB each with 2 GB left over."""
    p = Processors()
    time.sleep(0.5)
    idle, memory = p.idle(), free_memory()
    return max(1, min(8, int(idle) - 1 if idle is not None else 4, (memory - 2048) // 300 if memory is not None else 4))


def check(part, jobs, word='jumps', one=one_file):
    rows = share([r for r in table() if r['state'] == 'works'], *part)
    results = all_parked(('works',), jobs or 4, rows, one)
    wrong = wrong_rows(rows, results, word)
    print('\n'.join(wrong + [f'{len(results)} rows `works`, {sum(r is not None and r[0] == "same" for r in results.values())} the same, {len(wrong)} wrong']))
    if wrong:
        print(f'Look: python tools/{word}.py FILE NAME, and read both listings; then the same with --read, or make the row `open`.')
    return int(bool(wrong))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('file', nargs='?')
    ap.add_argument('name', nargs='?', default='')
    ap.add_argument('--parked', nargs='?', const='works', choices=('works', 'open'))
    ap.add_argument('--full', action='store_true')
    ap.add_argument('--read', action='store_true', help='mark the row in config/parked.csv: each finding is explained, in both listings where the output does not say enough')
    ap.add_argument('--check', nargs='?', const=(1, 1), type=part_of, metavar='1/3', help='fail if a `works` row is not `same` and its findings are not marked as read; with 1/3 only the first of three parts')
    ap.add_argument('--jobs', type=int, help='side by side; else what is free now, 8 at most')
    a = ap.parse_args()
    if a.check:
        return check(a.check, a.jobs)
    if a.parked:
        results, full = all_parked((a.parked,), a.jobs), a.full
    else:
        if not a.file:
            ap.error('a file, or --parked, or --check')
        path, out = one_file((relative_to_root(a.file), [a.name + '*']))
        if out is None:
            print(f'{path}: not compiled')
            return 2
        results, full = {(path[4:], n): r for n, r in out.items()}, True
        if a.read:
            read(path, a.name)
    code, count = 0, collections.Counter()
    for (path, name), result in sorted(results.items(), key=lambda r: r[0]):
        if result is None:
            print(f'{path} {name}: not compiled, or not in the source')
            code = 2
            continue
        verdict, notes, good, most, limits = result
        count[verdict] += 1
        words = collections.Counter(n.split()[0] + (' SIDE' if n.startswith('ONE') else '') for n in notes if not n.startswith(' '))
        print(f'{verdict:12} {good}/{most} {path} {name}' + (f'   {dict(words)}' if words else '') + (f'   ({limits})' if limits else ''))
        if full:
            for n in notes:
                print('    ' + n)
        if verdict != 'same':
            code = max(code, 1)
    print('; '.join(f'{n} {k}' for k, n in sorted(count.items())))
    return code


def relative_to_root(path):
    p = os.path.abspath(path)
    return os.path.relpath(p, ROOT).replace('\\', '/')


if __name__ == '__main__':
    sys.exit(main())
