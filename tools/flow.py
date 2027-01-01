"""Who calls whom and who uses which data, read from the original's code with the types that the
decorated names give away.

    from flow import analyse
    a = analyse(original())      # a.facts[rva] for every function, a.classes, a.fields

Calls through virtual tables: the class of an object is followed through registers and the stack.
It is known at the start from the names (this, parameters), later from globals, results of functions
and constructors. Members of classes get a type from their use elsewhere (a value read from a member
and then used as `this` of a known class): those are marked 'inferred', the rest 'declared'. Where two
paths meet with different knowledge it is dropped, so a named target does not depend on luck.
"""
import bisect
import collections
import functools
import math
import re

import capstone

import mangled
from objbytes import find_fields

_md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
R32 = ('eax', 'ecx', 'edx', 'ebx', 'esp', 'ebp', 'esi', 'edi')
FULL = {r: r for r in R32}
FULL.update({x: 'e' + x[0] + 'x' for x in ('al', 'ah', 'bl', 'bh', 'cl', 'ch', 'dl', 'dh')})
FULL.update({r[1:]: r for r in R32})
ZERO = ('c', 0)
QUIET = {'cmp', 'test', 'push', 'nop', 'fld', 'fild', 'fcom', 'fcomp', 'fadd', 'fmul', 'fsub', 'fdiv', 'fsubr',
         'fdivr', 'fstp', 'fst', 'fistp', 'fist', 'fldcw', 'fnstcw', 'fidiv', 'fimul', 'fiadd', 'fisub', 'ficom'}
MEM = re.compile(r'(?:(\w\w):)?\[([^\]]*)\]')

# r: register; i: number; m: memory (base, index register, displacement, segment)
Ins = collections.namedtuple('Ins', 'at size op ops')


@functools.lru_cache(None)
def operand(t):
    if t in FULL:
        return 'r', t
    m = MEM.search(t)
    if m:
        base = index = None
        disp, sign = 0, 1
        for w in m[2].replace('- ', '+ -').split(' + '):
            sign = -1 if w.startswith('-') else 1
            w = w.lstrip('-')
            if '*' in w:
                index = w.split('*')[0]
            elif w in FULL:
                if base is None:
                    base = w
                else:
                    index = w
            else:
                disp += sign * int(w, 0)
        return 'm', base, index, disp, m[1]
    try:
        return 'i', int(t, 0)
    except ValueError:
        return 'o', t


@functools.lru_cache(None)
def operands(args):
    return tuple(operand(t) for t in args.split(', ')) if args else ()


def decode(code, end):
    out, pos = [], 0
    while pos < end:
        for at, size, op, args in _md.disasm_lite(code[pos:end], pos):
            pos = at + size
            out.append(Ins(at, size, op, operands(args)))
        if pos < end:
            out.append(Ins(pos, 1, 'db', ()))
            pos += 1
    return out


def shape(ins):
    """The function without registers, numbers and names: operations and kinds of operands."""
    out = []
    for x in ins:
        k = ''.join(('r' if o[1] in R32 else 'b') if o[0] == 'r' else 'mx' if o[0] == 'm' and o[2] else o[0] for o in x.ops)
        out.append(x.op + ' ' + k)
    while out and out[-1].startswith('nop'):
        out.pop()
    return out


class Classes:
    """Virtual tables and bases, read from the class descriptions (RTTI)."""
    def __init__(self, o):
        im, base = o.image, o.image.base
        self.tables = collections.defaultdict(dict)  # class -> {offset in the object: [function rva]}
        self.table_at = {}  # rva -> (class, offset)
        self.bases = {}     # class -> {base: offset} (virtual bases left out)
        self.parents = {}   # class -> direct bases
        rel = set(o.relocs)
        type_name = self.type_name = {}  # rva of a type description -> class
        of_base = collections.defaultdict(dict)  # class -> {base the table is named after: offset}
        shared = {}  # class -> {(where its virtual base is found): [(base, offset in it)]}
        for a, syms in o.names.at.items():
            if syms[0].name.startswith('??_R0?A') and syms[0].name.endswith('@8'):
                c = mangled.described(syms[0].name)
                if c:
                    type_name[a] = c
        for a, syms in o.names.at.items():
            n = mangled.parse(syms[0].name) if syms[0].name.startswith('??_7') else None
            if not n:
                continue
            slots, p = [], a
            while p in rel and o.in_text(im.u32(p) - base) and (p == a or p not in o.names.at):
                slots.append(im.u32(p) - base)
                p += 4
            col = im.u32(a - 4) - base if a - 4 in rel else None
            if col is None or im.section_of(col) is None or im.u32(col):
                raise ValueError(f'{syms[0].name}: no class description in front of the table')
            off, _, td, chd = (im.u32(col + 4 + 4 * i) for i in range(4))
            if type_name.get(td - base) != n.scope:
                raise ValueError(f'{syms[0].name}: described as {type_name.get(td - base)}')
            self.tables[n.scope][off] = slots
            self.table_at[a] = n.scope, off
            of_base[n.scope][n.access] = off
            if n.scope not in self.bases:
                count, arr = im.u32(chd - base + 8), im.u32(chd - base + 12) - base
                bs, direct, skip = {}, [], 0
                for i in range(count):
                    d = im.u32(arr + 4 * i) - base
                    name, inner, mdisp = type_name.get(im.u32(d) - base), im.u32(d + 4), im.u32(d + 8)
                    if i and name and im.u32(d + 12) == 0xffffffff:
                        bs.setdefault(name, mdisp)
                    elif i and name:
                        shared.setdefault(n.scope, {}).setdefault((im.u32(d + 12), im.u32(d + 16)), []).append((name, mdisp))
                    if i and not skip:
                        direct.append(name)
                        skip = inner
                    elif i:
                        skip -= 1
                self.bases[n.scope], self.parents[n.scope] = bs, direct
        self.virtual_bases = {c: sorted({b for g in v.values() for b, _ in g}) for c, v in shared.items()}
        for c, found in shared.items():  # their place shows only where a table is named after them
            for group in found.values():
                at = {of_base[c][b] - d for b, d in group if b in of_base[c]}
                if len(at) == 1:
                    for b, d in group:
                        self.bases[c].setdefault(b, min(at) + d)
        # `this` of a virtual function that came in through a later base points to that base
        self.this_offset = {}
        for c in self.tables:
            for off in sorted(self.tables[c]):
                for t in self.tables[c][off]:
                    self.this_offset.setdefault((c, t), off)
        self.derived = collections.defaultdict(set)
        for c, bs in self.bases.items():
            for b in bs:
                self.derived[b].add(c)

    def has_table(self, c, off):
        if off in self.tables.get(c, ()):
            return True
        return any(self.bases[d][c] + off in self.tables[d] for d in self.derived.get(c, ()))

    def targets(self, c, off, slot):
        """(the class's own function or None, all possible ones)"""
        own, every = None, set()
        for d in [c, *self.derived.get(c, ())]:
            t = self.tables.get(d, {}).get((0 if d == c else self.bases[d][c]) + off)
            if t and slot < len(t):
                every.add(t[slot])
                if d == c:
                    own = t[slot]
        return own, every

    def related(self, a, b):
        return a == b or a in self.bases.get(b, ()) or b in self.bases.get(a, ())


class Facts:
    __slots__ = 'calls data virtual tables_set members feats masked shape chkstk'.split()

    def __init__(self):
        self.clear()
        self.feats = {}

    def clear(self):
        """What comes from following the code; not feats, masked and shape."""
        self.calls = collections.Counter()    # (kind, target) -> times; kinds in analyse()
        self.data = collections.Counter()     # (rva of the symbol, 'read' 'write' 'address' 'call') -> times
        self.virtual = collections.Counter()  # (class, offset, slot, how) -> times
        self.tables_set = set()               # classes whose virtual table is stored: (inlined) ctor or dtor
        self.members = collections.Counter()  # (class, offset): members read or written through a known pointer
        self.chkstk = 0                       # bytes on the stack that are asked for by a call


def meet(a, b):
    if a == b:
        return a
    if a == ZERO and b and b[0] == 'p':
        return b
    if b == ZERO and a and a[0] == 'p':
        return a
    if a and b and a[0] == b[0] in ('p', 'v') and a[1:3] == b[1:3]:
        return a[:3] + ('inferred',)
    return None


class State:
    __slots__ = 'regs stack sp'.split()

    def __init__(self, regs=None, stack=None, sp=None):
        self.regs, self.stack, self.sp = regs or {}, stack or {}, sp

    def copy(self):
        return State(dict(self.regs), dict(self.stack), self.sp)

    def merge(self, other):
        """Keep what both know. True if something was lost here."""
        changed = False
        for mine, its in ((self.regs, other.regs), (self.stack, other.stack)):
            for k in list(mine):
                v = meet(mine[k], its.get(k))
                if v != mine[k]:
                    changed = True
                    if v is None:
                        del mine[k]
                    else:
                        mine[k] = v
        if self.sp is not None and self.sp != other.sp:
            self.sp, changed = None, True
        return changed


class Analysis:
    def __init__(self, o, objects=None):
        """`objects`: follow only the functions of these, for tests; of others only what is needed is read."""
        self.o, self.base = o, o.image.base
        self.classes = Classes(o)
        self.facts = {}
        self.thunk = {}  # rva of an import jump -> rva of its slot
        self.functions = [f for f in o.functions if f.kind != 'thunk']
        for f in o.functions:
            if f.kind == 'thunk':
                self.thunk[f.rva] = o.image.u32(f.rva + 2) - self.base
        self.import_name = {}
        for a in o.iat:
            self.import_name[a] = o.names.at[a][0].name.replace('__imp_', '', 1) if a in o.names.at else ':'.join(o.iat[a])
        self.balance = collections.Counter()  # is the stack where it must be at each `ret`?
        self.unbalanced = []
        self.kept = {}
        self.pops = {}
        self.fields = {}
        chosen = [f for f in self.functions if objects is None or f.obj in objects]
        for f in chosen:
            self._prepare(f)
        self.done = {}  # rva -> (what was asked about members' types and answered, votes, returns)
        self._round(chosen)
        self._settle()
        self._round(chosen)  # with the members' types more of them can be seen
        self._settle()
        self._round(chosen)
        for f in chosen:
            self.facts[f.rva].feats['stack'] += self.facts[f.rva].chkstk
            for sp in self.done[f.rva][2]:
                self.balance['lost' if sp is None else 'right' if sp == 0 else 'wrong'] += 1
                if sp:
                    self.unbalanced.append(f.rva)
        self.kept = self.done = None
        self._unwinding()

    def _round(self, chosen):
        """Follow the functions. The types of members are all that changes from round to round, so a function
        that would get the same answers as last time is not followed again."""
        self.answers = {}
        for f in chosen:
            was = self.done.get(f.rva)
            if was is None or any(self._answer(k) != t for k, t in was[0].items()):
                self.asked, self.votes, self.returns = {}, collections.defaultdict(collections.Counter), []
                self.facts[f.rva].clear()
                self._run(f)
                self.done[f.rva] = self.asked, self.votes, self.returns

    # -- decoding, and what can be counted without following anything

    def _prepare(self, f):
        code = self.o.image.read(f.rva, f.end - f.rva)
        ins = decode(code, min(f.table, f.size))
        by = {}
        for x, add in zip(f.fields, f.addends or [None] * len(f.fields)):
            by[x.offset] = x, add
        k = self.facts[f.rva] = Facts()
        zero = bytearray(code[:f.size])
        for x in f.fields:
            zero[x.offset:x.offset + 4] = bytes(4)
        k.masked, k.shape = bytes(zero), shape(ins)
        labels = set()
        sub = cond = fp = strings = 0
        back = set()
        pops = None
        rows = []
        for x in ins:
            fields = [by[p] for p in range(x.at + 1, x.at + x.size - 3) if p in by]
            rows.append((x, fields))
            op = x.op
            if op[0] == 'j':
                if x.ops[0][0] == 'i' and not fields:
                    labels.add(x.ops[0][1])
                    if x.ops[0][1] <= x.at:
                        back.add(x.ops[0][1])
                cond += op != 'jmp'
            elif op == 'ret':
                pops = max(pops or 0, x.ops[0][1] if x.ops else 0)  # a catch returns with a bare `ret`
            elif op[0] == 'f':
                fp += 1
            elif op.startswith('rep'):
                strings += 1
            elif op == 'sub' and x.ops[0] == ('r', 'esp') and x.ops[1][0] == 'i':
                sub += x.ops[1][1]
        entries = [x.target - f.rva for x in f.fields if x.kind == 'abs' and f.rva <= x.target < f.end]
        in_table = [x for x in f.fields if x.offset >= f.table]
        self.pops[f.rva] = pops
        self.kept[f.rva] = rows, labels | set(entries), [x.target - f.rva for x in in_table]
        u = self.o.funclets_of.get(f.rva)
        k.feats = dict(instrs=len(ins), branches=cond, loops=len(back), jump_tables=len({
            x.target for x in f.fields if x.offset < f.table and x.kind == 'abs' and f.rva + f.table <= x.target < f.end}),
            table_entries=len(in_table), fp=fp, strings=strings, stack=sub,
            unwind=u.states if u else 0, tries=u.tries if u else 0)

    def _pops(self, rva):
        """Bytes a function takes from the stack when it returns; None if not known or not a function."""
        f = self.o.by_rva.get(rva)
        if rva not in self.pops and f and f.kind != 'thunk':
            self._prepare(f)
        return self.pops.get(rva)

    # -- types

    def field_type(self, c, off):
        d = self.asked[c, off] = self._answer((c, off))
        return d

    def _answer(self, key):
        if key not in self.answers:
            self.answers[key] = self._find_type(*key)
        return self.answers[key]

    def _find_type(self, c, off):
        d = self.fields.get((c, off))
        if d:
            return d
        for b, at in self.classes.bases.get(c, {}).items():
            d = self.fields.get((b, off - at))
            if d:
                return d
        return None

    def _settle(self):
        """One type for each member, or none if the uses disagree."""
        self.fields = {}
        every = collections.defaultdict(set)
        for _, votes, _ in self.done.values():
            for key, v in votes.items():
                every[key].update(v)
        for key, votes in every.items():
            for how in ('use', 'store'):
                cs = {c for c, h in votes if h == how}
                if not cs:
                    continue
                order = sorted(cs, key=lambda c: (-len(self.classes.bases.get(c, ())), c))
                top = order[0] if how == 'use' else order[-1]
                if all(self.classes.related(top, c) for c in cs):
                    self.fields[key] = top
                break

    def global_value(self, a):
        """What a global variable at `a` holds."""
        if a in self.o.iat:
            return 'imp', a
        syms = self.o.names.at.get(a)
        n = mangled.parse(syms[0].name) if syms else None
        if n and n.kind == 'data':
            c = mangled.pointee(n.type)
            if c and n.type.what == 'ptr':
                return 'p', c, 0, 'declared'
        return 'g', a

    def address_value(self, a):
        """The address `a` itself."""
        if self.o.in_text(a):
            return 'f', a
        syms = self.o.names.at.get(a)
        n = mangled.parse(syms[0].name) if syms else None
        if n and n.kind == 'data' and n.type.what == 'class':
            return 'p', n.type.text, 0, 'declared'
        return 'a', a

    def _start(self, f):
        s = State(sp=0)
        n = mangled.parse(f.name)
        if not n or n.args is None:
            return s
        if n.conv == 'thiscall':
            s.regs['ecx'] = 'p', n.scope, self.classes.this_offset.get((n.scope, f.rva), 0) if n.kind == 'virtual' else 0, 'declared'
        at = 4
        if n.type is not None and n.type.what == 'class':
            sizes = [mangled.arg_size(a) for a in n.args]
            if None in sizes or n.conv == 'cdecl' or self.pops[f.rva] is None:
                return s
            at += self.pops[f.rva] - sum(sizes)  # the hidden place for the result
        for a in n.args:
            c = mangled.pointee(a)
            if c:
                s.stack[at] = 'p', c, 0, 'declared'
            size = mangled.arg_size(a)
            if size is None:
                break
            at += size
        return s

    # -- following

    def _run(self, f):
        rows, labels, table = self.kept[f.rva]
        labels = labels | {x.at + x.size for x, _ in rows if x.op in ('ret', 'jmp')}  # a catch may begin there
        starts = sorted({0} | {x.at for x, _ in rows if x.at in labels})
        index = {x.at: i for i, (x, _) in enumerate(rows)}
        blocks = {}
        for a, b in zip(starts, starts[1:] + [None]):
            blocks[a] = index[a], index[b] if b is not None else len(rows)
        entry = {0: self._start(f)} if rows else {}
        # places only reached by address (after a catch): nothing is known there
        for x, fields in rows:
            for fld, _ in fields:
                t = fld.target - f.rva
                if fld.kind == 'abs' and t in blocks and x.op != 'jmp' and t < f.table:
                    entry[t] = State()
        todo = sorted(entry)
        done = False
        while not done:
            while todo:
                a = todo.pop(0)
                for t, s in self._block(f, rows, blocks[a], entry[a].copy(), table, None):
                    if t not in blocks:
                        continue
                    if t not in entry:
                        entry[t] = s.copy()
                    elif not entry[t].merge(s):
                        continue
                    if t not in todo:
                        bisect.insort(todo, t)
            done = True
            for a in starts:  # code no jump reaches (behind a catch)
                if a not in entry:
                    entry[a] = State()
                    todo, done = [a], False
                    break
        for a in starts:
            self._block(f, rows, blocks[a], entry[a].copy(), table, self.facts[f.rva])

    def _block(self, f, rows, span, s, table, out):
        """Follow one block. out: None = only the state; Facts = record, and collect members' types."""
        regs, stack = s.regs, s.stack
        ends = []

        def place(m):
            """What a memory operand is relative to: ('sp', offset), ('p', class, offset), ... or None"""
            _, b, i, d, seg = m
            if i or seg:
                return None
            if b is None:
                return None
            if b == 'esp':
                return ('sp', s.sp + d) if s.sp is not None else None
            v = regs.get(b)
            if v is None:
                return None
            if v[0] == 'sp':
                return 'sp', v[1] + d
            if v[0] in ('p', 'v'):
                return v[0], v[1], v[2] if v[0] == 'v' else v[2] + d, v[3], d
            if v[0] == 'm':
                return 'mm', v[1], v[2], d
            return None

        def load(m, fields):
            if fields:
                x = fields[0][0]
                return self.global_value(x.target) if m[1] is None and m[2] is None else None
            p = place(m)
            if p is None:
                return ('u',) if m[1] and not m[2] and m[3] == 0 else None
            if p[0] == 'sp':
                return stack.get(p[1])
            if p[0] == 'p':
                c, off = p[1], p[2]
                if self.classes.has_table(c, off):
                    return 'v', c, off, p[3]
                d = self.field_type(c, off)
                if d:
                    return 'p', d, 0, 'inferred'
                if off == 0 and c not in self.classes.bases and c.startswith('I') and c[1:2].isupper():
                    return 'v', c, 0, p[3]  # an interface of DirectX
                return 'm', c, off
            if p[0] == 'v':
                return 'slot', p[1], p[2], p[3], p[4]
            return ('u',) if p[3] == 0 else None

        def say(value, c, how):
            if out and value and value[0] == 'm' and c:
                self.votes[value[1], value[2]][c, how] += 1

        def result(t):
            c = mangled.pointee(t)
            for r in ('eax', 'ecx', 'edx'):
                regs.pop(r, None)
            if c:
                regs['eax'] = 'p', c, 0, 'declared'

        def called(name, pops, this=True, target=None):
            """After a call of a function with that name."""
            n = mangled.parse(name) if name else None
            if n and n.args is not None:
                if n.conv == 'thiscall' and this and not self.classes.this_offset.get((n.scope, target)):
                    say(regs.get('ecx'), n.scope, 'use')
                if s.sp is not None and not (n.type is not None and n.type.what == 'class'):
                    at = s.sp
                    for a in n.args:
                        say(stack.get(at), mangled.pointee(a), 'use')
                        size = mangled.arg_size(a)
                        if size is None:
                            break
                        at += size
            result(n.type if n and n.args is not None else None)
            if n and n.base == 'ctor' and n.scope:
                regs['eax'] = 'p', n.scope, 0, 'declared'
            if s.sp is not None:
                s.sp = None if pops is None else s.sp + pops

        def count(kind, target):
            if out:
                out.calls[kind, target] += 1

        def do_call(x, fields, tail=False):
            o = x.ops[0]
            v = None
            if o[0] == 'i':
                if not fields:
                    return result(None)
                t = fields[0][0].target
                if t in self.thunk:
                    v = 'imp', self.thunk[t]
                else:
                    count('jump' if tail else 'call', t)
                    g = self.o.by_rva.get(t)
                    return called(g.name if g else None, self._pops(t), True, t)
            elif o[0] == 'r':
                v = regs.get(o[1])
            else:
                v = load(o, fields)
                if fields and fields[0][0].target not in self.o.iat:
                    a = fields[0][0].target - (fields[0][1] or 0)
                    count('pointer', a)
                    return called(None, None)
                if v is None or v[0] in ('m', 'p', 'u', 'mm'):
                    b = regs.get(o[1]) if o[1] else None
                    count('member pointer' if v and v[0] in ('m', 'p') or b and b[0] in ('m', 'p') else
                          'unknown table' if b == ('u',) else 'unknown', o[3] if b == ('u',) else 0)
                    return called(None, None)
            if v and v[0] == 'imp':
                name = self.import_name[v[1]]
                count('import', v[1])
                m = re.fullmatch(r'_.*@(\d+)', name)
                n = mangled.parse(name)
                if n and n.args is not None and n.conv != 'cdecl':
                    sizes = [mangled.arg_size(a) for a in n.args]
                    pops = None if None in sizes or n.type is not None and n.type.what == 'class' else sum(sizes)
                    if n.base == 'ctor' and n.scope.endswith('stream'):
                        pops += 4  # with a virtual base (`ios`): one hidden argument more
                else:
                    pops = int(m[1]) if m else 0
                cast = stack.get(s.sp + 12) if name == '___RTDynamicCast' and s.sp is not None else None
                called(name, pops)
                if cast and self.classes.type_name.get(cast[1]):
                    regs['eax'] = 'p', self.classes.type_name[cast[1]], 0, 'declared'
                return None
            if v and v[0] == 'f':
                count('call', v[1])
                g = self.o.by_rva.get(v[1])
                return called(g.name if g else None, self._pops(v[1]), True, v[1])
            if v and v[0] == 'slot':
                _, c, off, how, d = v
                if out:
                    out.virtual[c, off, d // 4, how] += 1
                own, every = self.classes.targets(c, off, d // 4)
                t = own if own in self.o.by_rva and own not in self.thunk else next(
                    (e for e in sorted(every) if e not in self.thunk), None)
                g = self.o.by_rva.get(t)
                return called(g.name if g else None, self._pops(t), False)
            if v and v[0] == 'g':
                count('pointer', v[1])
            else:
                count('member pointer' if v and v[0] == 'm' else 'unknown', 0)
            return called(None, None)

        for x, fields in rows[span[0]:span[1]]:
            op, ops = x.op, x.ops
            if out and fields:
                self._uses(f, x, fields, out)
            if out and op not in ('lea', 'call', 'jmp'):
                for q in ops:
                    if q[0] == 'm' and q[1] and q[1] != 'esp' and not fields:
                        v = regs.get(q[1])  # an index beside it: an array that is a member
                        if v and v[0] == 'p' and (q[3] or not q[2]):
                            out.members[v[1], v[2] + q[3]] += 1
            if op == 'mov':
                d, src = ops
                if src[0] == 'r':
                    v = regs.get(src[1]) if src[1] in R32 else None
                    if src[1] == 'esp' and s.sp is not None:
                        v = 'sp', s.sp
                elif src[0] == 'i':
                    v = self.address_value(fields[-1][0].target) if fields and (d[0] == 'r' or len(fields) > 1 or d[1] or d[2] or d[4]) \
                        and fields[-1][0].kind == 'abs' and src[1] - self.base == fields[-1][0].target else ('c', src[1])
                elif src[0] == 'm':
                    v = load(src, fields)
                else:
                    v = None
                if d[0] == 'r':
                    if d[1] == 'esp':
                        s.sp = v[1] if v and v[0] == 'sp' else None
                    elif d[1] in R32:
                        if v is None:
                            regs.pop(d[1], None)
                        else:
                            regs[d[1]] = v
                    elif d[1] in FULL:
                        regs.pop(FULL[d[1]], None)
                elif d[0] == 'm' and not (fields and d[1] is None and d[2] is None and d[4] is None):
                    p = place(d)
                    table_of = self.classes.table_at.get(v[1]) if v and v[0] == 'a' else None
                    if table_of and out:
                        out.tables_set.add(table_of[0])
                    if p and p[0] == 'sp':
                        if v is None or v[0] == 'c' and v != ZERO:
                            stack.pop(p[1], None)
                        else:
                            stack[p[1]] = v
                    elif p and p[0] == 'p':
                        if out and v and v[0] == 'p' and v[2] == 0:
                            self.votes[p[1], p[2]][v[1], 'store'] += 1
                    elif table_of and p is None and d[1] in R32 and d[1] != 'esp' and not d[2]:
                        regs[d[1]] = 'p', table_of[0], table_of[1] - d[3], 'declared'
            elif op == 'lea':
                p = place(ops[1]) if not fields else None
                if p and p[0] == 'sp':
                    regs[ops[0][1]] = p
                elif p and p[0] == 'p':
                    regs[ops[0][1]] = p[:4]
                else:
                    regs.pop(FULL[ops[0][1]], None)
                if ops[0][1] == 'esp':
                    s.sp = p[1] if p and p[0] == 'sp' else None
            elif op == 'push':
                v = None
                if ops[0][0] == 'r':
                    v = regs.get(ops[0][1])
                elif ops[0][0] == 'i':
                    v = self.address_value(fields[0][0].target) if fields and fields[0][0].kind == 'abs' else ZERO if not ops[0][1] else None
                elif ops[0][0] == 'm':
                    v = load(ops[0], fields)
                if s.sp is not None:
                    s.sp -= 4
                    if v is None:
                        stack.pop(s.sp, None)
                    else:
                        stack[s.sp] = v
            elif op == 'pop':
                v = stack.pop(s.sp, None) if s.sp is not None else None
                if s.sp is not None:
                    s.sp += 4
                if ops[0][0] == 'r':
                    if v is None:
                        regs.pop(FULL[ops[0][1]], None)
                    else:
                        regs[ops[0][1]] = v
            elif op in ('add', 'sub') and ops[0][0] == 'r' and ops[1][0] == 'i' and not fields:
                n = ops[1][1] if op == 'add' else -ops[1][1]
                r = ops[0][1]
                if r == 'esp':
                    if s.sp is not None:
                        s.sp += n
                        for k in [k for k in stack if k < s.sp]:
                            del stack[k]
                else:
                    v = regs.get(FULL[r])
                    if v and v[0] == 'p' and r in R32:
                        regs[r] = 'p', v[1], v[2] + n, v[3]
                    elif v and v[0] == 'sp' and r in R32:
                        regs[r] = 'sp', v[1] + n
                    else:
                        regs.pop(FULL[r], None)
            elif op in ('xor', 'sub') and ops[0] == ops[1] and ops[0][0] == 'r' and ops[0][1] in R32:
                regs[ops[0][1]] = ZERO
            elif op == 'call':
                if fields and ops[0][0] == 'i' and self._is(fields[0][0].target, '__chkstk'):
                    v = regs.get('eax')
                    if out:
                        out.calls['call', fields[0][0].target] += 1
                        if v and v[0] == 'c':
                            out.chkstk += v[1]
                    s.sp = s.sp - v[1] if v and v[0] == 'c' and s.sp is not None else None
                    regs.pop('eax', None)
                else:
                    do_call(x, fields)
                if s.sp is not None:
                    for k in [k for k in stack if k < s.sp]:
                        del stack[k]
            elif op == 'jmp':
                if ops[0][0] == 'i' and not fields:
                    ends.append((ops[0][1], s.copy()))
                elif fields and fields[0][0].kind == 'abs' and f.rva <= fields[0][0].target < f.end:
                    for t in sorted(set(table)):
                        ends.append((t, s.copy()))
                else:
                    do_call(x, fields, True)
                return ends
            elif op == 'ret':
                if out:
                    self.returns.append(s.sp)
                n = mangled.parse(f.name)
                if n and n.args is not None:
                    say(regs.get('eax'), mangled.pointee(n.type), 'use')
                return ends
            elif op[0] == 'j' or op.startswith('loop'):
                if fields:
                    if out:
                        out.calls['jump', fields[0][0].target] += 1
                else:
                    ends.append((ops[0][1], s.copy()))
            elif op in ('cdq', 'mul', 'div', 'idiv') or op == 'imul' and len(ops) == 1:
                regs.pop('edx', None)
                regs.pop('eax', None)
            elif op.startswith('rep') or op in ('movsd', 'movsb', 'movsw', 'stosd', 'stosb', 'stosw', 'scasb', 'lodsb'):
                for r in ('ecx', 'esi', 'edi'):
                    regs.pop(r, None)
                if 'lods' in op or 'cmps' in op:
                    regs.pop('eax', None)
            elif op == 'leave':
                v = regs.get('ebp')
                s.sp = v[1] + 4 if v and v[0] == 'sp' else None
                regs.pop('ebp', None)
            elif op == 'cwde' or op == 'cbw' or op == 'fnstsw' or op == 'sahf':
                regs.pop('eax', None)
            elif op == 'xchg':
                for q in ops:
                    if q[0] == 'r':
                        regs.pop(FULL[q[1]], None)
            elif op not in QUIET and ops and ops[0][0] == 'r':
                regs.pop(FULL[ops[0][1]], None)
                if ops[0][1] == 'esp':
                    s.sp = None
        if span[1] < len(rows):
            ends.append((rows[span[1]][0].at, s))
        return ends

    def _is(self, rva, name):
        return any(s.name == name for s in self.o.names.at.get(rva, ()))

    def _uses(self, f, x, fields, out):
        """Addresses in one instruction: data read, written, or its address taken; functions by address."""
        for i, (fld, add) in enumerate(fields):
            if fld.kind != 'abs' or f.rva <= fld.target < f.end:
                continue
            t = fld.target
            if self.o.in_text(t):
                if t in self.o.by_rva and x.op not in ('call', 'jmp'):
                    out.calls['address', t] += 1
                continue
            if t in self.o.iat:
                continue  # counted at the call; `mov reg, [import]` alone is not a call
            sym = t - add if add is not None else self.o.names.below(t)
            v = (self.base + t) & 0xffffffff
            how = 'address'
            for k, o in enumerate(x.ops):
                if o[0] == 'm' and o[3] & 0xffffffff == v and not (i and len(fields) > 1 and x.ops[-1][0] == 'i'):
                    if x.op == 'lea':
                        how = 'address'
                    elif x.op in ('call', 'jmp'):
                        how = 'call'
                    elif k == 0 and x.op in ('mov', 'fstp', 'fst', 'fistp', 'fist', 'pop', 'fnstcw') or x.op.startswith('set'):
                        how = 'write'
                    elif k == 0 and x.op in ('add', 'sub', 'inc', 'dec', 'or', 'and', 'xor', 'neg', 'not', 'shl', 'shr', 'sar', 'adc', 'sbb') \
                            and (len(x.ops) == 1 or x.ops[1][0] != 'm'):
                        how = 'change'
                    else:
                        how = 'read'
            out.data[sym, how] += 1

    def _unwinding(self):
        """Destructors called when an exception passes: from the function's exception part."""
        im = self.o.image
        for rva, u in self.o.funclets_of.items():
            if rva not in self.facts:
                continue
            for x in find_fields(im.read(u.rva, u.end - u.rva), u.rva, self.o.relocs, self.base)[0]:
                if x.kind == 'abs' and x.target in self.o.iat:
                    self.facts[rva].calls['unwind import', x.target] += 1
                elif x.kind == 'rel':
                    if x.target in self.thunk:
                        n = self.import_name[self.thunk[x.target]]
                        if n != '___CxxFrameHandler':
                            self.facts[rva].calls['unwind import', self.thunk[x.target]] += 1
                    else:
                        self.facts[rva].calls['unwind', x.target] += 1


def missed(a, functions):
    """Relocated fields that the lists do not hold exactly once, in words. The fields come from
    tools/objbytes.py, where the checksums prove them, so this does not depend on anything above."""
    out = []
    for f in functions:
        k = a.facts[f.rva]
        rel = sum(x.kind == 'rel' for x in f.fields)
        slots = {x.target for x in f.fields if x.kind == 'abs' and x.target in a.o.iat}
        have = sum(n for (what, t), n in k.calls.items() if what in ('call', 'jump') or what == 'import' and t not in slots)
        # calls of a function by address in a register, and imports called both ways, may add to it
        if have < rel or have > rel and not any(what == 'address' for what, _ in k.calls) and not slots:
            out.append(f'{f.name}: {rel} calls in the code, {have} in the list')
        data = sum(x.kind == 'abs' and x.offset < f.table and not a.o.in_text(x.target) and x.target not in a.o.iat for x in f.fields)
        if data != sum(k.data.values()):
            out.append(f'{f.name}: {data} uses of data in the code, {sum(k.data.values())} in the list')
    return out


def analyse(o):
    return Analysis(o)
