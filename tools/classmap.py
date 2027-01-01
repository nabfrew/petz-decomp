"""The classes of the exe as its class descriptions (RTTI), virtual tables and names give them.
Nothing here is guessed: what cannot be read is left out. Used by make_classes.py and classes.py.

    m = ClassMap(original())
    m.classes['AlpoSprite'].bases / .subobjects / .vtables / .methods / .statics / .tag

Addresses are RVAs. Class names are written as in C++: `XTSmartPtr<class Host *>`, `Filmstrip::Data`.
"""
import collections
import struct

from demangle import parse, split_scope, types_in

# flags of a base in the RTTI
NOT_VISIBLE, AMBIGUOUS, PRIVATE, NOT_POLYMORPHIC = 1, 2, 4, 0x20

Base = collections.namedtuple('Base', 'name offset virtual vbptr vbindex flags')
# offset: in the complete object. path: of names, from the class's direct base down.
Sub = collections.namedtuple('Sub', 'name offset virtual flags parent')


class Vtable:
    """offset: of the part of the object that points here. serves: the bases at that offset, nearest
    first. slots: [Slot]."""
    __slots__ = 'rva name offset target slots'.split()


class Slot:
    """name: the parsed name of the function, None for a pure one. real: the class whose function runs,
    own: it is the class's own. first: the class that declared the slot. true: decorated name of the
    function, for a pure slot that of a class that defines it."""
    __slots__ = 'index rva text name pure own first true thunk'.split()


class Class:
    def __init__(self, name):
        self.name, self.tag = name, None
        self.rtti, self.tree, self.bases, self.subobjects = False, [], [], []
        self.vtables, self.vbtables, self.methods, self.statics, self.nested = [], [], [], [], []
        self.attributes, self.places = 0, set()

    @property
    def virtual_bases(self):
        return [s for s in self.subobjects if s.virtual]


def decorated_type(text):
    """`.?AVHost@@` -> ('class', 'Host')"""
    if not text.startswith('.?A'):
        return None
    return parse(f'??_R0{text[1:]}@8').type


class ClassMap:
    def __init__(self, o):
        self.o, self.im = o, o.image
        self.classes = {}
        self.parsed = {}  # rva -> [Name], everything decorated but strings
        for a, syms in o.names.at.items():
            for s in syms:
                if s.name.startswith('?') and not s.name.startswith('??_C'):
                    self.parsed.setdefault(a, []).append(parse(s.name))
        self._names()
        self._rtti()
        self._vtables()
        self._slots()

    def get(self, name):
        if name not in self.classes:
            self.classes[name] = Class(name)
        return self.classes[name]

    def _names(self):
        """Every class that a name mentions: as scope, or as (part of) a type."""
        tags = {}

        def note(t):
            if t[0] != 'enum' and tags.setdefault(t[1], t[0]) != t[0]:
                raise ValueError(f'{t[1]} is both {tags[t[1]]} and {t[0]}')
        self.enums = set()
        for a in sorted(self.parsed):
            for n in self.parsed[a]:
                for t in types_in((n.type, n.ret, n.args)):
                    note(t)
                    if t[0] == 'enum':
                        self.enums.add(t[1])
                if n.scope and n.kind != 'rtti':
                    c = self.get(n.cls)
                    if n.kind == 'function':
                        c.methods.append((a, n))
                    elif n.kind == 'data':
                        c.statics.append((a, n))
                if n.kind == 'rtti' and n.special == 'type' and n.type[0] in ('class', 'struct'):
                    c = self.get(n.type[1])
                    c.rtti = True
        for t in tags:
            self.get(t)
        for t in list(self.classes):  # classes that only a template's name mentions
            for part in template_types(t):
                if part[0] == 'enum':
                    self.enums.add(part[1])
                else:
                    note(part)
                    self.get(part[1])
        for c in self.classes.values():
            c.tag = tags.get(c.name)
        for c in list(self.classes.values()):
            outer = split_scope(c.name)[:-1]
            if outer:
                self.get('::'.join(outer)).nested.append(c.name)

    def ptr(self, rva):
        return self.im.u32(rva) - self.im.base

    def _rtti(self):
        im = self.im
        for a in sorted(self.parsed):
            for n in self.parsed[a]:
                if n.kind == 'rtti' and n.special == 'hierarchy':
                    c = self.get(n.cls)
                    _, c.attributes, count, arr = struct.unpack('<4I', im.read(a, 16))
                    for i in range(count):
                        d = self.ptr(arr - im.base + 4 * i)
                        _, inside, m, p, v, flags = struct.unpack('<IIiiiI', im.read(d, 24))
                        t = decorated_type(im.cstr(self.ptr(d) + 8))
                        c.tree.append((t[1], inside, m, p, v, flags))
        for a in sorted(self.parsed):
            for n in self.parsed[a]:
                if n.kind == 'vbtable':
                    c = self.get(n.cls)
                    k = [im.u32(a)]
                    while a + 4 * len(k) not in self.o.names.at and 0 < im.u32(a + 4 * len(k)) < 0x100000:
                        k.append(im.u32(a + 4 * len(k)))
                    c.vbtables.append((a, n, [v - (1 << 32) if v >> 31 else v for v in k]))
        for a, names in self.parsed.items():  # places of the vtables, from their locators
            for n in names:
                if n.kind == 'rtti' and n.special == 'locator':
                    self.get(n.cls).places.add(im.u32(a + 4))
        for c in list(self.classes.values()):  # classes that are described only as a base of others
            for i, (name, inside, m, p, _, _) in enumerate(c.tree):
                part = c.tree[i:i + 1 + inside]
                x = self.get(name)
                if not x.tree and p < 0 and all(e[3] < 0 for e in part):
                    x.tree = [(e[0], e[1], e[2] - m) + e[3:] for e in part]
        for c in self.classes.values():
            if c.tree:
                self._bases(c)

    def _bases(self, c):
        """The tree is written depth first; `inside` counts what a base contains."""
        def place(entry):
            _, _, m, p, v, _ = entry
            if p < 0:
                return m, False
            for _, n, vb in c.vbtables:  # the table of the vbptr at p: the one whose way back fits
                if self._vbptr(c, n, vb) == p:
                    return p + vb[v // 4] + m, True
            # never made by itself, so without such a table: its vtable that lies in no ordinary base
            left = {x for x in c.places if x not in plain}
            return (min(left) + m if len(left) == 1 else None), True
        plain = {m for _, _, m, p, _, _ in c.tree if p < 0}

        def walk(i, parent, virtual):
            name, inside, m, p, v, flags = c.tree[i]
            off, virt = place(c.tree[i])
            c.subobjects.append(Sub(name, off, virt or virtual, flags, parent))
            end, j = i + 1 + inside, i + 1
            me = len(c.subobjects) - 1
            while j < end:
                if i == 0:
                    x = c.tree[j]
                    c.bases.append(Base(x[0], place(x)[0], x[3] >= 0, x[3], x[4] // 4, x[5]))
                j = walk(j, me, virt or virtual)
            return end
        walk(0, None, False)

    def _vbptr(self, c, n, table):
        """Offset of the vbptr whose table is called n: `??_8AlpoSprite@@7BHost@@@` lies in Host. The
        table's first entry leads from the vbptr back to the start of that part."""
        part = 0
        if n.target:
            part = next(m for name, _, m, p, _, _ in c.tree if name == n.target[0] and p < 0)
        return part - table[0]

    def _vtables(self):
        o, im = self.o, self.im
        relocs = set(o.relocs)
        self.all_vtables = []
        for a in sorted(self.parsed):
            for n in self.parsed[a]:
                if n.kind != 'vtable':
                    continue
                c = self.get(n.cls)
                v = Vtable()
                v.rva, v.name, v.target = a, n, n.target
                loc = self.ptr(a - 4)
                names = o.names.at.get(loc, ())
                if any(s.name.startswith('??_R4') for s in names):
                    _, v.offset, _, td, _ = struct.unpack('<5I', im.read(loc, 20))
                    if decorated_type(im.cstr(td - im.base + 8))[1] != c.name:
                        raise ValueError(f'{n.text}: its locator describes another class')
                else:
                    v.offset = None  # compiled without class descriptions: from a library
                v.slots = []
                p = a
                while (p == a or p not in o.names.at) and p in relocs and o.in_text(self.ptr(p)):
                    s = Slot()
                    s.index, s.rva = (p - a) // 4, self.ptr(p)
                    names = [x.name for x in o.names.at.get(s.rva, ())]
                    s.text = next((x for x in names if x.startswith('??_G')), names[0] if names else '')
                    s.pure = s.text == '__purecall'
                    s.name = None if s.pure or not s.text.startswith('?') else parse(s.text)
                    s.thunk = s.name.thunk if s.name else None
                    s.own = bool(s.name) and s.name.cls == c.name
                    s.first = s.true = None
                    v.slots.append(s)
                    p += 4
                c.vtables.append(v)
                self.all_vtables.append((c, v))
        for c in self.classes.values():
            c.vtables.sort(key=lambda v: (v.offset or 0, v.rva))

    def primary(self, name):
        """Vtable of the class at offset 0 of itself."""
        c = self.classes.get(name)
        return next((v for v in c.vtables if v.offset == 0), None) if c else None

    def chain(self, c, offset):
        """Classes whose part of c starts at that offset, nearest first (the class itself at 0). Each has
        its first vtable there."""
        return [s.name for s in c.subobjects if s.offset == offset and not s.flags & NOT_POLYMORPHIC]

    def _slots(self):
        """Who declared each slot: the innermost base at the same place whose own vtable is that long."""
        self.count = {}  # class -> number of slots of its first vtable, where it is known
        for c, v in self.all_vtables:
            if v.offset == 0:
                self.count[c.name] = len(v.slots)
        # a base without a vtable of its own (never made by itself): at most as long as those that derive
        self.least = {}
        for c, v in self.all_vtables:
            if v.offset is None:
                continue
            for b in self.chain(c, v.offset):
                if b not in self.count:
                    self.least[b] = min(self.least.get(b, 1 << 30), len(v.slots))
        by_place = collections.defaultdict(list)  # (first class, slot) -> decorated names
        for c, v in self.all_vtables:
            if v.offset is None:
                continue
            ch = self.chain(c, v.offset)
            for s in v.slots:
                s.first = c.name if v.offset == 0 else ch[0]
                for b in ch:
                    if self.count.get(b, self.least.get(b, 0)) > s.index:
                        s.first = b
                if s.name:
                    by_place[s.first, s.index].append((c.name, s.text))
        for c, v in self.all_vtables:
            for s in v.slots:
                if s.name:
                    s.true = s.text
                elif s.pure and v.offset is not None:
                    s.true = next((t for _, t in by_place.get((s.first, s.index), ())), None)


def template_types(name):
    """[(tag, name)] of the classes and enums among a template's arguments, all depths."""
    out, i = [], 0
    for tag in ('class', 'struct', 'union', 'enum'):
        start = 0
        while (i := name.find(tag + ' ', start)) >= 0:
            start = i + 1
            if i and name[i - 1] not in '<,':
                continue
            j = i + len(tag) + 1
            depth, k = 0, j
            while k < len(name) and (depth or name[k] not in ',> '):
                depth += (name[k] == '<') - (name[k] == '>')
                k += 1
            out.append((tag, name[j:k]))
    return out
