"""Follow pointers to objects through the machine code: which bytes of which class a function reads or
writes, what it constructs, copies, passes on and returns. A small interpreter over one function at a
time; where it does not know a value it says nothing.

    events = Flow(classmap, field_types).run(function)

Event tuples start with their kind:
  access  (kind, address, class, offset, size, how, source, step)   how: 'r'/'w' + '', 'f'loat, 'i'nteger by the
          coprocessor, 's'igned; source: this, arg, global, call, field; step: factor of an index, 0 if none
  block   (kind, address, class, offset, bytes, 'r'/'w', source)    rep movs, rep stos
  copy    (kind, address, class, bytes)               a whole object copied from its start to a start
  part    (kind, address, class, offset, part, why)   an object of class `part` lies there. why: ctor, dtor, unwind,
          vtable, method, argument
  array   (kind, address, class or None, offset, element class, element size, count)
  new     (kind, address, bytes, class, why)          ctor, vtable
  newarr  (kind, address, class or None, factor, extra)   new of n * factor + extra bytes
  local   (kind, class, offset in the frame)          object on the stack, destroyed when unwinding
  type    (kind, address, class, offset, type, why)   the field has this type. why: passed, method, stored, returned
  getter / setter  (kind, address, class, offset, function)
  frame   (kind, 'ok' or 'lost')                      whether the height of the stack was right at each return
"""
import functools
import re
import struct

import capstone

from demangle import parse

_md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
SUB = {}
for _r in 'abcd':
    SUB[f'e{_r}x'] = (f'e{_r}x', 4)
    SUB[f'{_r}x'] = (f'e{_r}x', 2)
    SUB[f'{_r}l'] = (f'e{_r}x', 1)
    SUB[f'{_r}h'] = (f'e{_r}x', 0)
for _r in ('si', 'di', 'bp', 'sp'):
    SUB['e' + _r] = ('e' + _r, 4)
    SUB[_r] = ('e' + _r, 2)
SIZES = {'byte': 1, 'word': 2, 'dword': 4, 'qword': 8, 'xword': 10, 'tbyte': 10, 'fword': 6}
MEM = re.compile(r'(?:(\w+) ptr )?(?:([a-z]s):)?\[([^\]]*)\]')


@functools.lru_cache(None)
def operands(text):
    out = []
    for t in text.split(', ') if text else ():
        if t in SUB:
            out.append(('r',) + SUB[t])
        elif t[-1:] == ']':
            m = MEM.fullmatch(t)
            base = index = None
            scale, disp, sign = 1, 0, 1
            for w in m[3].split():
                if w in '+-':
                    sign = 1 if w == '+' else -1
                elif w in SUB:
                    if base is None:
                        base = w
                    else:
                        index = w
                elif '*' in w:
                    index, k = w.split('*')
                    scale = int(k)
                else:
                    disp += sign * int(w, 0)
            out.append(('m', base, index, scale, disp, SIZES.get(m[1], 0), m[2]))
        else:
            try:
                out.append(('i', int(t, 0)))
            except ValueError:
                out.append(('?', t))
    return tuple(out)


def decode(code, end):
    """[(offset, size, mnemonic, operands)] up to the tables."""
    out, pos = [], 0
    while pos < end:
        for at, size, op, args in _md.disasm_lite(code[pos:end], pos):
            if op.startswith('rep'):
                op = op.replace('repne ', 'repne_').replace('repe ', 'repe_').replace('rep ', 'rep_')
            out.append((at, size, op, operands(args)))
            pos = at + size
        pos += 1
    return out


def is_class(t):
    return t is not None and len(t) == 2 and t[0] in ('class', 'struct', 'union')


def strip(t):
    return strip(t[2]) if t and t[0] == 'cv' else t


def pointee(t):
    """The type a pointer or reference leads to, None for others."""
    t = strip(t)
    return strip(t[2]) if t and t[0] in ('ptr', 'ref') else None


BASIC_SIZE = {'char': 1, 'signed char': 1, 'unsigned char': 1, 'bool': 1, 'short': 2, 'unsigned short': 2, 'wchar_t': 2,
              'double': 8, '__int64': 8, 'unsigned __int64': 8, 'long double': 8, 'float': 4, 'int': 4, 'unsigned int': 4,
              'long': 4, 'unsigned long': 4}


def pointer(t, off, src, step=0, org=None):
    return 'p', t, off, src, step, org


class State:
    __slots__ = 'r s esp pend'.split()

    def __init__(self, r, s, esp, pend):
        self.r, self.s, self.esp, self.pend = r, s, esp, pend

    def copy(self):
        return State(dict(self.r), dict(self.s), self.esp, self.pend)


def join(a, b):
    """One of two values, where control flow meets. A pointer and zero: the pointer."""
    if a == b:
        return a
    if a is None or b is None:
        return None
    if a == ('i', 0) and b[0] in ('p', 'n'):
        return b
    if b == ('i', 0) and a[0] in ('p', 'n'):
        return a
    if a[0] == b[0] == 'p' and a[1:3] == b[1:3]:
        return pointer(a[1], a[2], a[3] if a[3] == b[3] else 'mixed', a[4] or b[4])
    return None


class Code:
    """What the interpreter must know about all functions of a program."""
    def __init__(self, o, cm):
        self.o, self.cm, self.base = o, cm, o.image.base
        im = o.image
        self.pop, self.insns = {}, {}
        for f in o.functions:
            code = im.read(f.rva, f.end - f.rva)
            ins = decode(code, min(f.size, f.table if f.table is not None else f.size))
            self.insns[f.rva] = ins
            rets = {x[3][0][1] if x[3] else 0 for x in ins if x[2] == 'ret'}
            if len(rets) == 1:
                self.pop[f.rva] = rets.pop()
        self.name_at = {}
        for f in o.functions:
            n = next((x for x in f.names if x.startswith('?') and not x.startswith('??_E')), None)
            n = self.name_at[f.rva] = parse(n) if n else None
            if f.rva not in self.pop and n and n.kind == 'function':  # ends with a jump
                self.pop[f.rva] = by_name(n)
        self.imports = {}  # rva of the slot -> (Name or None, bytes popped or None, text)
        for a, (dll, name) in o.iat.items():
            syms = [s.name for s in o.names.at.get(a, ())]
            text = next((s[6:] for s in syms if s.startswith('__imp_')), name)
            n = parse(text) if text.startswith('?') else None
            m = re.search(r'@(\d+)$', text)
            if m and not n:
                pop = int(m[1])
            elif n and n.kind == 'function':
                pop = by_name(n)
            else:
                pop = 0
            self.imports[a] = n, pop, text
        self.thunks = {f.rva: im.u32(f.rva + 2) - self.base for f in o.functions if f.kind == 'thunk'}
        self.globals = {}
        addrs = o.names.addr
        for i, a in enumerate(addrs[:-1]):
            for n in cm.parsed.get(a, ()):
                if n.kind == 'data':
                    self.globals[a] = n, addrs[i + 1] - a
        self.vtable_at = {v.rva: (c, v) for c, v in cm.all_vtables}
        self.this_offset = {}
        for c, v in cm.all_vtables:
            if v.offset is None:
                continue
            for s in v.slots:
                if s.own and not s.thunk:
                    old = self.this_offset.get(s.rva)
                    self.this_offset[s.rva] = v.offset if old is None else min(old, v.offset)
        for c in cm.classes.values():  # the destructor stands where the deleting one does
            g = [a for a, n in c.methods if n.special == 'scalar dtor' and not n.thunk]
            d = [a for a, n in c.methods if n.special == 'dtor' and not n.thunk]
            if g and d and g[0] in self.this_offset:
                self.this_offset[d[0]] = self.this_offset[g[0]]
        self.new = next(f.rva for f in o.functions if '??2@YAPAXI@Z' in f.names)

    def vtable_of(self, cls, offset):
        """Slots reached through the pointer at that offset of an object of the class."""
        c = self.cm.classes.get(cls)
        while c:
            for v in c.vtables:
                if v.offset == offset:
                    return v.slots
            b = [s for s in c.subobjects[1:] if s.offset is not None and s.offset <= offset]
            nxt = next((s for s in b if any(v.offset == offset - s.offset for v in self.cm.classes[s.name].vtables)), None)
            if nxt is None:
                return None
            c, offset = self.cm.classes[nxt.name], offset - nxt.offset
        return None


def arg_size(t):
    t = strip(t)
    return 8 if t in (('double',), ('__int64',), ('unsigned __int64',), ('long double',)) else 4


def by_name(n):
    return 0 if n.conv == '__cdecl' else sum(arg_size(t) for t in n.args)


class Flow:
    def __init__(self, code, field_types, sizes=None):
        self.c, self.cm, self.ft, self.sizes = code, code.cm, field_types, sizes or {}
        self.o = code.o

    # -- one function
    def run(self, f):
        self.f, self.ins = f, self.c.insns[f.rva]
        self.name = self.c.name_at.get(f.rva)
        self.events, self.record = [], False
        self.fields = {x.offset: x for x in f.fields}
        self.slot_values, self.frame, self.rets = {}, None, []
        self.news = {}
        if not self.ins:
            return []
        index = {x[0]: i for i, x in enumerate(self.ins)}
        starts = {0}
        for i, (at, size, op, args) in enumerate(self.ins):
            if op[0] == 'j':
                if args and args[0][0] == 'i' and args[0][1] in index:
                    starts.add(index[args[0][1]])
                if i + 1 < len(self.ins):
                    starts.add(i + 1)
            elif op == 'ret' and i + 1 < len(self.ins):
                starts.add(i + 1)
        table = [index[x.target - f.rva] for x in f.fields if x.kind == 'abs' and x.target - f.rva in index]
        starts |= set(table)
        blocks = sorted(starts)
        end_of = dict(zip(blocks, blocks[1:] + [len(self.ins)]))
        states = {0: self.entry()}
        todo, rounds = [0], {}
        handlers = [t for t in table]
        while todo:
            b = min(todo)
            todo.remove(b)
            rounds[b] = rounds.get(b, 0) + 1
            if rounds[b] > 6:
                continue
            st = states[b].copy()
            for n in self.block(b, end_of[b], st, index, handlers):
                if n not in states:
                    states[n] = st.copy()
                    todo.append(n)
                elif self.merge(states[n], st) and n not in todo:
                    todo.append(n)
        self.record = True
        self.slot_values = {}
        for b in blocks:
            if b in states:
                self.block(b, end_of[b], states[b].copy(), index, handlers)
        self.finish()
        self.unwind()
        return self.events

    def merge(self, a, b):
        changed = False
        for x, y in ((a.r, b.r), (a.s, b.s)):
            for k in list(x):
                v = join(x[k], y.get(k))
                if v != x[k]:
                    changed = True
                    if v is None:
                        del x[k]
                    else:
                        x[k] = v
        if a.esp != b.esp and a.esp is not None:
            a.esp, changed = None, True
        a.pend = max(a.pend, b.pend)
        return changed

    def entry(self):
        r, s = {x: ('init', x) for x in ('ebx', 'esi', 'edi', 'ebp')}, {}
        r['esp'] = 's', 0
        n = self.name
        self.this = None
        self.params = {}
        if n and n.kind == 'function':
            at = 4
            if n.conv == '__thiscall':
                off = self.c.this_offset.get(self.f.rva, 0) if n.member == 'virtual' or n.special == 'dtor' else 0
                self.this = pointer((self.cm.classes[n.cls].tag or 'class', n.cls), off, 'this')
                r['ecx'] = self.this
            pop = self.c.pop.get(self.f.rva, 0)
            args = [a for a in n.args if a != ('...',)]
            if n.ret and is_class(strip(n.ret)) and (n.conv == '__cdecl' or pop == sum(map(arg_size, args)) + 4):
                s[at] = pointer(strip(n.ret), 0, 'result')  # hidden: where the result goes
                at += 4
                self.hidden = True
            for i, t in enumerate(args):
                p = pointee(t)
                if p is not None:
                    s[at] = pointer(p, 0, 'arg')
                else:
                    s[at] = 'v', ('arg', i), 1, 0
                self.params[i] = t
                at += arg_size(t)
        return State(r, s, 0, 0)

    def emit(self, *e):
        if self.record:
            if type(e[-1]) is tuple or len(e) > 6 and type(e[6]) is tuple:
                e = tuple('call' if type(x) is tuple and x[0] == 'n' else x for x in e)
            self.events.append(e)

    # -- values
    def value(self, st, x, at, size):
        k = x[0]
        if k == 'r':
            return st.r.get(x[1]) if x[2] == 4 else None
        if k == 'i':
            for o in range(at + size - 4, at, -1):
                q = self.fields.get(o)
                if q and q.kind == 'abs' and q.target + self.c.base == x[1] & 0xffffffff:
                    return self.address(q.target)
            return 'i', x[1] - (1 << 32) if x[1] >= 1 << 31 else x[1]
        return None

    def address(self, rva):
        a = self.o.names.below(rva)
        g = self.c.globals.get(a)
        if g and a not in self.c.vtable_at:
            t = strip(g[0].type)
            if is_class(t):
                return pointer(t, rva - a, 'global')
        return 'a', rva

    def place(self, st, m, at, size):
        """What an address in brackets points to."""
        _, base, index, scale, disp, _, seg = m
        if seg == 'fs':
            return None
        v = None
        if base is None and index is None:
            return self.address(self.abs_target(at, size, disp))
        if base:
            v = st.r.get(base)
        i = st.r.get(index) if index else None
        if index:
            if base is None:
                t = self.abs_target(at, size, disp, False)
                v = self.scaled(i, scale)
                return self.add(v, ('i', disp)) if t is None else self.indexed(self.address(t), scale, i)
            if v is not None and v[0] in 'psan':
                v = self.indexed(v, scale, i)
            elif i is not None and i[0] in 'psan' and scale == 1:
                v = self.indexed(i, 1, v)
            else:
                v = self.plus(v, self.scaled(i, scale))
        elif self.abs_target(at, size, disp, False) is not None and disp:
            t = self.abs_target(at, size, disp, False)
            return self.indexed(self.address(t), self.factor(v), v)
        return self.add(v, ('i', disp))

    def abs_target(self, at, size, disp, always=True):
        for o in range(at + 1, at + size - 3):
            q = self.fields.get(o)
            if q and q.kind == 'abs' and q.target + self.c.base == disp & 0xffffffff:
                return q.target
        return (disp & 0xffffffff) - self.c.base if always else None

    @staticmethod
    def factor(v):
        return abs(v[2]) if v is not None and v[0] == 'v' and v[2] else 1

    def indexed(self, v, scale, i):
        if i is not None and i[0] == 'i':
            return self.add(v, ('i', i[1] * scale))
        k = scale * self.factor(i)
        if v is not None and v[0] == 'p':
            add = i[3] * scale if i is not None and i[0] == 'v' else 0
            old = v[4]
            return 'p', v[1], v[2] + add, v[3], min(old, k) if old else k, None
        return None

    @staticmethod
    def scaled(v, k):
        if v is None:
            return None
        if v[0] == 'i':
            return 'i', v[1] * k
        if v[0] == 'v':
            return 'v', v[1], v[2] * k, v[3] * k
        return None

    def plus(self, a, b):
        if a is None or b is None:
            return None
        if a[0] == 'v' == b[0] and a[1] == b[1]:
            return 'v', a[1], a[2] + b[2], a[3] + b[3]
        if b[0] == 'i':
            return self.add(a, b)
        if a[0] == 'i':
            return self.add(b, a)
        if a[0] == 'p':
            return self.indexed(a, 1, b)
        if b[0] == 'p':
            return self.indexed(b, 1, a)
        return None

    def add(self, v, i):
        if v is None:
            return None
        n = i[1]
        if n == 0:
            return v
        k = v[0]
        if k == 'p':
            return 'p', v[1], v[2] + n, v[3], v[4], None
        if k in 'sia':
            return k, v[1] + n
        if k == 'n':
            return 'n', v[1], v[2], v[3] + n
        if k == 'v':
            return 'v', v[1], v[2], v[3] + n
        return None

    # -- memory
    def field_type(self, cls, off):
        return self.ft.get((cls, off))

    def load(self, st, p, size, at, how=''):
        if p is None:
            return None
        k = p[0]
        if k == 's':
            return st.s.get(p[1]) if size == 4 else None
        if k == 'a':
            g = self.c.globals.get(p[1])
            if g and size == 4:
                t = strip(g[0].type)
                to = pointee(t)
                if to is not None and g[1] <= 8:
                    return pointer(to, 0, 'global')
            return ('imp', p[1]) if p[1] in self.c.imports else None
        if k != 'p':
            return None
        t = p[1]
        if is_class(t):
            self.emit('access', at + self.f.rva, t[1], p[2], size, 'r' + how, p[3], p[4])
            if size == 4 and not how and not p[4]:
                slots = self.c.vtable_of(t[1], p[2])
                if slots:
                    return 'vt', t[1], p[2]
                org = t[1], p[2]
                ty = self.field_type(*org)
                to = pointee(ty)
                if to is not None:
                    return pointer(to, 0, 'field', 0, org)
                return 'v', ('f',) + org, 1, 0
            if size < 4 and not p[4] and how in ('', 's'):
                return 'v', ('f', t[1], p[2]), 1, 0
        elif size == 4 and strip(t)[0] == 'ptr':
            to = pointee(t)
            return pointer(to, 0, 'field')
        return None

    def store(self, st, p, v, size, at, how=''):
        if p is None:
            return
        k = p[0]
        if k == 's':
            if v is None or size != 4:
                st.s.pop(p[1], None)
            else:
                st.s[p[1]] = v
            if self.record and size == 4:
                self.slot_values.setdefault(p[1], set()).add(v)
            return
        vt = self.c.vtable_at.get(v[1]) if v is not None and v[0] == 'a' else None
        if k == 'n':
            if vt:
                self.emit_new(p, vt[0].name, vt[1].offset or 0, 'vtable', at + self.f.rva)
            return
        if k != 'p' or not is_class(p[1]):
            return
        if vt and type(p[3]) is tuple:  # the constructor of the base was called, now that of the class
            self.emit_new(('n',) + p[3][1] + (p[2],), vt[0].name, vt[1].offset or 0, 'vtable', at + self.f.rva)
            return
        t = p[1]
        if vt:
            c, table = vt
            if not p[4]:
                self.emit('part', at + self.f.rva, t[1], p[2] - (table.offset or 0), c.name, 'vtable')
            return
        self.emit('access', at + self.f.rva, t[1], p[2], size, 'w' + how, p[3], p[4])
        if v is not None and not p[4] and not how:
            if v[0] == 'p' and v[2] == 0 and v[3] != 'mixed' and size == 4 and not v[4]:
                self.emit('type', at + self.f.rva, t[1], p[2], ('ptr', '', v[1]), 'stored')
            elif v[0] == 'v' and v[1][0] == 'arg' and v[2:] == (1, 0):
                ty = self.params[v[1][1]]
                if is_class(strip(ty)) or arg_size(ty) == 8:
                    return
                self.emit('type', at + self.f.rva, t[1], p[2], ty, 'stored')
                if p[3] == 'this':
                    self.emit('setter', at + self.f.rva, t[1], p[2], self.f.rva)
            elif v[0] == 'v' and v[1][0] == 'c' and v[2:] == (1, 0) and v[1][2]:
                self.emit('type', at + self.f.rva, t[1], p[2], v[1][2], 'stored')

    def emit_new(self, p, cls, off, why, at):
        if self.record and p[3] == off:
            self.news.setdefault(p[2], []).append((at, p[1], cls, why))

    def finish(self):
        for site, all_ in self.news.items():
            at, n, cls, why = max(all_)
            self.emit('new', site, n, cls, why)
        if self.rets:
            good = all(e is not None and e == 0 for e in self.rets)
            self.emit('frame', 'ok' if good else 'lost')

    # -- running
    def block(self, i, end, st, index, table):
        """Interpret instructions i..end-1; the blocks that follow."""
        r = st.r
        while i < end:
            at, size, op, a = self.ins[i]
            i += 1
            c0 = op[0]
            if op == 'mov':
                self.mov(st, a[0], a[1], at, size)
            elif op == 'push':
                x = a[0]
                v = self.load(st, self.place(st, x, at, size), 4, at) if x[0] == 'm' else self.value(st, x, at, size)
                if st.esp is not None:
                    st.esp -= 4
                    r['esp'] = 's', st.esp
                    if v is None:
                        st.s.pop(st.esp, None)
                    else:
                        st.s[st.esp] = v
                    if self.record:
                        self.slot_values.setdefault(st.esp, set()).add(v)
                if v is None or v[0] != 'init':  # a saved register is no argument
                    st.pend += 4
            elif op == 'pop':
                v = None
                if st.esp is not None:
                    v = st.s.get(st.esp)
                    self.set_esp(st, st.esp + 4)
                st.pend = max(0, st.pend - 4)
                if a[0][0] == 'r' and a[0][1] != 'esp':
                    self.setreg(st, a[0][1], v)
            elif op == 'lea':
                self.setreg(st, a[0][1], self.place(st, a[1], at, size))
            elif op == 'call':
                if self.call(st, a[0], at, size, i) == 'never':
                    return []
            elif op == 'ret':
                self.returns(st)
                return []
            elif c0 == 'j':
                if op == 'jmp':
                    if a[0][0] == 'i':
                        if a[0][1] in index:
                            return [index[a[0][1]]]
                        self.call(st, a[0], at, size, i, True)  # leaves for good
                        return []
                    if a[0][0] == 'm' and table:
                        return sorted(set(table))
                    return []
                n = [i] if i < len(self.ins) else []
                if a[0][0] == 'i' and a[0][1] in index:
                    n.append(index[a[0][1]])
                return n
            elif op in ('add', 'sub', 'xor', 'or', 'and', 'inc', 'dec', 'imul', 'shl', 'sar', 'shr', 'neg', 'not', 'adc',
                        'sbb', 'xchg'):
                self.arith(st, op, a, at, size)
            elif op in ('cmp', 'test'):
                for x in a:
                    if x[0] == 'm':
                        self.load(st, self.place(st, x, at, size), x[5], at)
            elif op in ('movsx', 'movzx'):
                v = None
                if a[1][0] == 'm':
                    v = self.load(st, self.place(st, a[1], at, size), a[1][5], at, 's' if op == 'movsx' else 'u')
                self.setreg(st, a[0][1], v)
            elif c0 == 'f':
                for x in a:
                    if x[0] == 'm' and x[5] and op not in ('fldcw', 'fnstcw', 'fstcw'):
                        how = 'i' if op[1] == 'i' else 'f'
                        p = self.place(st, x, at, size)
                        if op.startswith(('fst', 'fist')):
                            self.store(st, p, None, x[5], at, how)
                            if p is not None and p[0] == 's' and x[5] == 8:
                                st.s.pop(p[1] + 4, None)
                        else:
                            self.load(st, p, x[5], at, how)
                    elif x[0] == 'r':
                        r.pop(x[1], None)
            elif 'movs' in op or 'stos' in op or 'scas' in op or 'cmps' in op or 'lods' in op:
                self.string(st, op, at)
            elif op == 'leave':
                v = r.get('ebp')
                if v is not None and v[0] == 's':
                    r['ebp'] = st.s.get(v[1])
                    self.set_esp(st, v[1] + 4)
            elif op == 'cdq':
                r.pop('edx', None)
            elif op in ('idiv', 'div', 'mul'):
                if a[0][0] == 'm':
                    self.load(st, self.place(st, a[0], at, size), a[0][5], at)
                r.pop('eax', None)
                r.pop('edx', None)
            elif op.startswith('set'):
                if a[0][0] == 'm':
                    self.store(st, self.place(st, a[0], at, size), None, 1, at)
                else:
                    r.pop(a[0][1], None)
            elif op == 'nop' or op in ('sahf', 'wait', 'cld', 'std', 'int3'):
                pass
            else:
                for x in a[:1]:
                    if x[0] == 'r':
                        r.pop(x[1], None)
                if op == 'cpuid':
                    for x in ('eax', 'ebx', 'ecx', 'edx'):
                        r.pop(x, None)
        return [i] if i < len(self.ins) else []

    def set_esp(self, st, v):
        st.esp = v
        if v is None:
            st.r.pop('esp', None)
        else:
            st.r['esp'] = 's', v
            for k in [k for k in st.s if k < v]:
                del st.s[k]

    def setreg(self, st, reg, v):
        if reg == 'esp':
            self.set_esp(st, v[1] if v is not None and v[0] == 's' else None)
            st.pend = 0
        elif v is None:
            st.r.pop(reg, None)
        else:
            st.r[reg] = v

    def mov(self, st, d, s, at, size):
        if s[0] == 'm':
            v = None
            if s[6] != 'fs':
                v = self.load(st, self.place(st, s, at, size), d[2] or 1 if d[0] == 'r' else s[5], at)
        else:
            v = self.value(st, s, at, size)
            if v is None and s[0] == 'r' and s[2] < 4:  # a byte of a parameter or field, moved on
                w = st.r.get(s[1])
                if w is not None and (w[0] == 'v' or w[0] == 'i') and s[2]:
                    v = w
        if d[0] == 'r':
            if d[2] < 4 and not (v is not None and v[0] == 'v'):
                v = None
            self.setreg(st, d[1], v)
        elif d[0] == 'm':
            if d[6] == 'fs':
                if s == ('r', 'esp', 4) and st.esp is not None and self.frame is None:
                    self.frame = st.esp + 12  # what ebp is in the exception part
                return
            self.store(st, self.place(st, d, at, size), v, d[5], at)

    def arith(self, st, op, a, at, size):
        d = a[0]
        if len(a) == 1 and op != 'imul':
            if d[0] == 'm':
                p = self.place(st, d, at, size)
                self.load(st, p, d[5], at)
                self.store(st, p, None, d[5], at)
            else:
                v = st.r.get(d[1]) if d[2] == 4 else None
                self.setreg(st, d[1], self.add(v, ('i', 1 if op == 'inc' else -1)) if op in ('inc', 'dec') else None)
            return
        if op == 'imul' and len(a) == 3:
            v = None
            if a[1][0] == 'm':
                v = self.load(st, self.place(st, a[1], at, size), 4, at)
            else:
                v = st.r.get(a[1][1])
            self.setreg(st, d[1], self.scaled(v, a[2][1]))
            return
        s = a[-1]
        if d[0] == 'm':
            p = self.place(st, d, at, size)
            self.load(st, p, d[5], at)
            v = ('i', -1) if op == 'or' and s in (('i', -1), ('i', 0xffffffff)) else ('i', 0) if op == 'and' and s == ('i', 0) else None
            self.store(st, p, v, d[5], at)
            return
        reg = d[1]
        if op == 'xor' and s == d:
            self.setreg(st, reg, ('i', 0) if d[2] == 4 else None)
            return
        w = self.load(st, self.place(st, s, at, size), s[5], at) if s[0] == 'm' else self.value(st, s, at, size)
        v = st.r.get(reg) if d[2] == 4 else None
        if op == 'add':
            v = self.plus(v, w)
        elif op == 'sub':
            if w is not None and w[0] == 'i':
                v = self.add(v, ('i', -w[1]))
            elif v is not None and v[0] == 'v' and w is not None and w[0] == 'v' and v[1] == w[1]:
                v = 'v', v[1], v[2] - w[2], v[3] - w[3]
            else:
                v = None
        elif op == 'shl' and s[0] == 'i':
            v = self.scaled(v, 1 << (s[1] & 31))
        elif op == 'or' and s[0] == 'i' and s[1] in (-1, 0xffffffff):
            v = 'i', -1
        elif op == 'and' and reg == 'esp':
            return  # aligned: places on the stack keep their distance to each other
        elif op == 'and' and v is not None and v[0] == 'v' and s == ('i', 0xff):
            pass
        elif op == 'xchg':
            v = None
            if s[0] == 'r':
                st.r.pop(s[1], None)
        else:
            v = None
        if reg == 'esp' and op == 'add' and w is not None and w[0] == 'i':
            st.pend = max(0, st.pend - w[1])
            self.set_esp(st, st.esp + w[1] if st.esp is not None else None)
            return
        if reg == 'esp' and op == 'sub' and w is not None and w[0] == 'i':
            self.set_esp(st, st.esp - w[1] if st.esp is not None else None)
            return
        self.setreg(st, reg, v)

    def string(self, st, op, at):
        n = 4 if op.endswith('d') else 2 if op.endswith('w') else 1
        r = st.r
        count = r.get('ecx') if op.startswith('rep') else ('i', 1)
        k = count[1] if count is not None and count[0] == 'i' else None
        to, frm = r.get('edi'), r.get('esi') if 'movs' in op else None
        if op.startswith('repne') or 'scas' in op or 'cmps' in op or 'lods' in op:
            for x in ('edi', 'esi', 'ecx') if 'cmps' in op else ('edi', 'ecx'):
                r.pop(x, None)
            return
        if k is not None and 0 < k * n < 1 << 24:
            one = not op.startswith('rep')
            for p, how in ((to, 'w'), (frm, 'r')):
                if p is not None and p[0] == 'p' and is_class(p[1]):
                    if one:
                        self.emit('access', at + self.f.rva, p[1][1], p[2], n, how, p[3], p[4])
                    else:
                        self.emit('block', at + self.f.rva, p[1][1], p[2], k * n, how, p[3])
            if not one and to is not None and frm is not None and to[0] == 'p' == frm[0] and to[1] == frm[1] and is_class(to[1]) \
                    and to[2] == frm[2] == 0:
                self.emit('copy', at + self.f.rva, to[1][1], k * n)
            if to is not None and to[0] == 's':
                for x in [x for x in st.s if to[1] <= x < to[1] + k * n]:
                    del st.s[x]
        for reg, v in (('edi', to), ('esi', frm)):
            if reg == 'edi' or 'movs' in op:
                self.setreg(st, reg, self.add(v, ('i', k * n)) if k is not None and v is not None else None)
        if op.startswith('rep'):
            r['ecx'] = 'i', 0

    def returns(self, st):
        if not self.record:
            return
        self.rets.append(st.esp)
        v, n = st.r.get('eax'), self.name
        if not n or n.kind != 'function' or not n.ret or n.special:
            return
        t = n.ret
        if v is not None and v[0] == 'v' and v[1][0] == 'f' and v[2:] == (1, 0) and t != ('void',):
            self.emit('type', self.f.rva, v[1][1], v[1][2], t, 'returned')
            if self.this and v[1][1] == self.this[1][1]:
                self.emit('getter', self.f.rva, v[1][1], v[1][2], self.f.rva)
        elif v is not None and v[0] == 'p' and is_class(v[1]):
            if v[5]:
                self.emit('type', self.f.rva, *v[5], t, 'returned')
                if self.this and v[5][0] == self.this[1][1]:
                    self.emit('getter', self.f.rva, *v[5], self.f.rva)
            elif v[3] == 'this' and v[2] and not v[4] and strip(t)[0] in ('ref', 'ptr'):
                to = pointee(t)
                if is_class(to):
                    self.emit('part', self.f.rva, v[1][1], v[2], to[1], 'returned')
                self.emit('getter', self.f.rva, v[1][1], v[2], self.f.rva)

    # -- calls
    def target(self, st, x, at, size):
        """(Name, bytes popped or None if not known, rva or None, text)"""
        c = self.c
        rva = None
        if x[0] == 'i':
            rva = x[1] + self.f.rva & 0xffffffff
        elif x[0] == 'r':
            v = st.r.get(x[1])
            if v is not None and v[0] == 'imp':
                return c.imports[v[1]][:2] + (None, c.imports[v[1]][2])
            return None, None, None, ''
        else:
            p = self.place(st, x, at, size)
            if p is not None and p[0] == 'a':
                if p[1] in c.imports:
                    n, pop, text = c.imports[p[1]]
                    return n, pop, None, text
                near = self.o.names.below(p[1])
                v = c.vtable_at.get(near)
                if v and (p[1] - near) // 4 < len(v[1].slots):
                    rva = v[1].slots[(p[1] - near) // 4].rva
            elif x[1] and x[2] is None:
                v = st.r.get(x[1])
                if v is not None and v[0] == 'vt':
                    slots = c.vtable_of(v[1], v[2])
                    if slots and x[4] % 4 == 0 and x[4] // 4 < len(slots):
                        s = slots[x[4] // 4]
                        if s.pure:
                            if not s.true:
                                return None, None, None, ''
                            f = self.o.named[s.true][0]
                            return parse(s.true), c.pop.get(f.rva), None, s.true
                        rva = s.rva
            if rva is None:
                self.load(st, p, 4, at)
        if rva is None:
            return None, None, None, ''
        if rva in c.thunks and c.thunks[rva] in c.imports:
            n, pop, text = c.imports[c.thunks[rva]]
            return n, pop, None, text
        f = self.o.by_rva.get(rva)
        return c.name_at.get(rva), c.pop.get(rva), rva, f.name if f else ''

    def call(self, st, x, at, size, nxt, leaving=False):
        n, pop, rva, text = self.target(st, x, at, size)
        r = st.r
        if text in ('__chkstk', '__alloca_probe'):
            v = r.get('eax')
            self.set_esp(st, st.esp - v[1] if v is not None and v[0] == 'i' and st.esp is not None else None)
            return
        if text.startswith(('__CxxThrowException', '_exit', '?terminate')):
            return 'never'
        skip = 4 if leaving else 0
        stack = lambda i: st.s.get(st.esp + skip + i) if st.esp is not None else None
        this, result = r.get('ecx'), None
        if rva == self.c.new:
            result = self.new(at, stack(0))
        elif n and n.kind == 'function':
            result = self.known_call(n, rva, pop, this, stack, at, leaving)
        elif text.startswith('??_') or n and 'iterator' in str(n.special):
            pass
        if n and n.special in ('vector ctor iterator', 'eh vector ctor iterator', 'eh vector dtor iterator'):
            self.vector(n, stack, at)
        if pop is None:  # not known: a virtual function takes its arguments away itself, unless the next line does
            pop = st.pend
            if nxt < len(self.ins) and self.ins[nxt][2:] == ('pop', (('r', 'ecx', 4),)) and pop == 4:
                pop = 0
            elif nxt < len(self.ins) and self.ins[nxt][2] == 'add' and self.ins[nxt][3][0] == ('r', 'esp', 4) \
                    and self.ins[nxt][3][1][0] == 'i' and self.ins[nxt][3][1][1] >= pop:
                pop = 0
        st.pend = max(0, st.pend - pop)
        self.set_esp(st, st.esp + pop if st.esp is not None else None)
        for x in ('ecx', 'edx'):
            r.pop(x, None)
        self.setreg(st, 'eax', result)

    def new(self, at, v):
        if v is None:
            return None
        if v[0] == 'i':
            return 'n', v[1], at + self.f.rva, 0
        if v[0] == 'v' and v[2] > 0 and v[1][0] != 'c':
            self.emit('newarr', at + self.f.rva, self.name.cls if self.name else None, v[2], v[3])
        return None

    def vector(self, n, stack, at):
        """`vector constructor iterator'(first, size of one, how many, constructor[, destructor])"""
        p, size, count = stack(0), stack(4), stack(8)
        ctor = next((c for c in (stack(12), stack(16)) if c is not None and c[0] == 'a'), None)
        if ctor is None or size is None or size[0] != 'i':
            return
        c = self.c.name_at.get(ctor[1])
        if not c:
            return
        k = count[1] if count is not None and count[0] == 'i' else None
        if p is not None and p[0] == 'p' and is_class(p[1]):
            self.emit('array', at + self.f.rva, p[1][1], p[2], c.cls, size[1], k)
        else:
            self.emit('array', at + self.f.rva, None, None, c.cls, size[1], k)

    def known_call(self, n, rva, pop, this, stack, at, leaving):
        result = None
        where = at + self.f.rva
        args = [a for a in n.args if a != ('...',)]
        if n.conv == '__thiscall' and this is not None and n.scope and n.name[0] != '`':
            off = self.c.this_offset.get(rva, 0) if n.member == 'virtual' or n.special == 'dtor' else 0
            if n.member == 'virtual' and rva is None:
                off = 0
            why = n.special if n.special in ('ctor', 'dtor') else 'method'
            if this[0] == 'p' and is_class(this[1]) and not this[4]:
                if this[5] and this[2] == 0:
                    self.emit('type', where, *this[5], ('ptr', '', (self.cm.classes[n.cls].tag or 'class', n.cls)), 'method')
                elif this[1][1] != n.cls or this[2] != off:
                    self.emit('part', where, this[1][1], this[2] - off, n.cls, why)
            elif this[0] == 'v' and this[1][0] == 'f' and this[2:] == (1, 0):
                self.emit('type', where, *this[1][1:], ('ptr', '', (self.cm.classes[n.cls].tag or 'class', n.cls)), 'method')
            elif this[0] == 'n' and why == 'ctor':
                self.emit_new(this, n.cls, 0, 'ctor', where)
            if why == 'ctor':
                result = pointer((self.cm.classes[n.cls].tag or 'class', n.cls), 0, ('n', this[1:3])) if this[0] == 'n' else this
        at_ = 0
        if n.ret and is_class(strip(n.ret)):
            if n.conv == '__cdecl' or pop is not None and pop >= sum(map(arg_size, args)) + 4:
                at_, result = 4, stack(0)
        for t in args:
            v = stack(at_)
            at_ += arg_size(t)
            if v is None:
                continue
            to = pointee(t)
            if to is not None:
                if v[0] == 'v' and v[1][0] == 'f' and v[2:] == (1, 0):
                    self.emit('type', where, *v[1][1:], ('ptr', '', to) if t[0] != 'ref' else t, 'passed')
                elif v[0] == 'p' and is_class(v[1]) and not v[4]:
                    if v[5]:
                        self.emit('type', where, *v[5], ('ptr', '', to), 'passed')
                    elif is_class(to) and (v[2] or to != v[1]):
                        self.emit('part', where, v[1][1], v[2], to[1], 'argument')
            elif v[0] == 'v' and v[1][0] == 'f' and v[2:] == (1, 0) and not is_class(strip(t)) and arg_size(t) == 4:
                self.emit('type', where, *v[1][1:], t, 'passed')
        if result is None and n.ret and n.ret != ('void',):
            to = pointee(n.ret)
            if to is not None:
                result = pointer(to, 0, 'call')
            elif not is_class(strip(n.ret)):
                result = 'v', ('c', where, n.ret), 1, 0
        return result

    # -- exception part
    def unwind(self):
        u = self.o.funclets_of.get(self.f.rva)
        if not u or self.frame is None:
            return
        im = self.o.image
        code = im.read(u.rva, u.end - u.rva)
        ecx = ('?',)
        for at, size, op, a in decode(code, len(code)):
            if op == 'mov' and a[0] == ('r', 'ecx', 4) and a[1][0] == 'm' and a[1][1] == 'ebp':
                vals = [v for v in self.slot_values.get(self.frame + a[1][4], ()) if v is None or v[0] in 'pn']
                ecx = vals[0] if len(vals) == 1 else None
            elif op == 'lea' and a[0] == ('r', 'ecx', 4) and a[1][0] == 'm' and a[1][1] == 'ebp':
                ecx = 's', self.frame + a[1][4]
            elif op in ('add', 'sub') and a[0] == ('r', 'ecx', 4) and a[1][0] == 'i':
                ecx = self.add(ecx, ('i', a[1][1] if op == 'add' else -a[1][1])) if ecx else None
            elif op in ('jmp', 'call') and a[0][0] == 'i' and size == 5:
                rva = u.rva + a[0][1] & 0xffffffff
                n = self.c.name_at.get(rva)
                if rva in self.c.thunks:
                    n = self.c.imports.get(self.c.thunks[rva], (None,))[0]
                if n and n.special == 'dtor' and ecx and ecx != ('?',):
                    off = self.c.this_offset.get(rva, 0)
                    if ecx[0] == 'p' and is_class(ecx[1]) and not ecx[4]:
                        self.emit('part', u.rva + at, ecx[1][1], ecx[2] - off, n.cls, 'unwind')
                    elif ecx[0] == 's':
                        self.emit('local', n.cls, ecx[1] - off)
                ecx = ('?',)
