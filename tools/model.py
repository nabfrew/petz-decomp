"""What the exe's symbol table says, put together: objects, functions, funclets, data, references.

    m = Model(Image(game_dir() / EXE))

Objects are numbered from 1 in link order, which is ascending address order. The symbol table lists
the objects of the command line the other way round (docs/symbols.md).
"""
import bisect
import collections
import re
import struct

from objbytes import find_fields, restore
from pecoff import FUNCTION, WEAK, FunctionRecord, SymbolIndex, groups

FUNCINFO_MAGIC = 0x19930520


class Function:
    """One piece of .text. kind: 'record' (has a section record), 'made' (compiler-made: no source
    lines, so no record), 'init' (static initialiser `_$E..`), 'thunk' (6-byte import jump), 'crt'."""
    __slots__ = 'rva end size kind obj names record static fields addends how tried table'.split()

    @property
    def name(self):
        return self.names[0] if self.names else ''


class Object:
    __slots__ = 'number group symbols functions funclets lo hi'.split()


class Funclet:
    """The `.text$x` part of one function: its unwind steps and its handler stub."""
    __slots__ = 'parent rva end info states tries'.split()


class Model:
    def __init__(self, image):
        self.image = image
        self.symbols = image.symbols()
        if not self.symbols:
            raise ValueError(f'{image.path}: no symbol table')
        self.groups, self.globals = groups(self.symbols)
        self.text = image.section('.text')
        self.text_end = self.text.rva + self.text.vsize
        self.names = SymbolIndex(self.symbols)
        self.relocs = image.relocs()
        self.iat = {rva: (dll, name) for dll, name, rva in image.imports()}
        self._objects()
        self._functions()
        self._funclets()
        self._data()
        self._references()

    def in_text(self, rva):
        return self.text.rva <= rva < self.text_end

    # -- objects: the groups that hold code from the command line, i.e. all before the first
    #    group that has import objects or no symbols of its own
    def _objects(self):
        code = []
        for g, syms in enumerate(self.groups):
            texts = [s for s in syms if s.section == 1]
            if texts:
                code.append((g, syms, texts))
        self.objects = []
        lib = next(g for g, syms in enumerate(self.groups) if len(syms) == 1)  # first library group
        own = [c for c in code if c[0] < lib]
        assert [c[0] for c in own] == list(range(own[0][0], lib)), 'objects are not one run of groups'
        for number, (g, syms, texts) in enumerate(reversed(own), 1):
            o = Object()
            o.number, o.group, o.symbols, o.functions, o.funclets = number, g, syms, [], []
            o.lo = min(s.value for s in texts)
            self.objects.append(o)
        los = [o.lo for o in self.objects]
        assert los == sorted(los), 'objects do not ascend in address'
        self.first_lib_group = lib
        # the runtime's code starts at the first global past the last object with no record
        # that is not compiler-made: its first 16-byte boundary after the last static initialiser
        last = max(s.value for s in self.objects[-1].symbols if s.section == 1)
        self.crt = min(a for a in self.names.addr if a > last and self.in_text(a))
        for o, nxt in zip(self.objects, los[1:] + [self.crt]):
            o.hi = nxt

    def object_at(self, rva):
        """The command-line object whose code holds rva (None: the libraries)."""
        if not self.objects[0].lo <= rva < self.crt:
            return None
        return self.objects[bisect.bisect_right([o.lo for o in self.objects], rva) - 1]

    def _functions(self):
        im = self.image
        records = {s.value: s for s in self.symbols if s.name == '.text' and s.aux}
        named = collections.defaultdict(list)
        static = {}
        for s in self.symbols:
            if s.section == 1 and s.name != '.text':
                named[s.value].append(s)
                if isinstance(s.aux, FunctionRecord):
                    static[s.value] = s
        starts = sorted(set(records) | set(named))
        # where the funclets start: past the last thunk
        a = starts[-1]
        self.funclet_start = a + 6 if im.read(a, 2) == b'\xff\x25' else None
        self.functions, self.by_rva = [], {}
        for a, nxt in zip(starts, starts[1:] + [self.funclet_start or self.text_end]):
            f = Function()
            f.rva, f.record, f.static = a, records.get(a), static.get(a)
            # a virtual `??_E` is only an alias (weak) of `??_G`; put it last
            f.names = [s.name for s in sorted(named[a], key=lambda s: s.cls == WEAK)]
            f.end = a + f.record.aux.length if f.record else nxt
            raw = im.read(a, f.end - a)
            thunk = raw[:2] == b'\xff\x25' and int.from_bytes(raw[2:6], 'little') - im.base in self.iat
            f.kind = ('record' if f.record else 'thunk' if thunk and a >= self.crt else 'crt' if a >= self.crt else
                      'init' if f.name.startswith('_$E') else 'made')
            f.size = 6 if f.kind == 'thunk' else len(raw.rstrip(b'\x90\xcc'))
            f.fields, f.table = find_fields(raw, a, self.relocs, im.base)
            f.addends = f.how = f.tried = None
            if f.record:
                if len(f.fields) != f.record.aux.relocs:
                    f.how = 'count'
                else:
                    f.addends, f.how, f.tried = restore(raw, f.fields, f.record.aux.checksum, self.names, self.in_text)
            o = self.object_at(a)
            f.obj = o.number if o else 0
            if o:
                o.functions.append(f)
            self.functions.append(f)
            self.by_rva[a] = f

    def _funclets(self):
        """Every function with a handler pushes the address of its stub
        `mov eax, FuncInfo / jmp __CxxFrameHandler`, the last thing in its .text$x."""
        im = self.image
        self.funclets = []
        for f in self.functions:
            for x in f.fields:
                if x.kind != 'abs' or not (self.funclet_start or self.text_end) <= x.target < self.text_end:
                    continue
                stub = im.read(x.target, 10)
                if stub[0] != 0xb8 or stub[5] != 0xe9:
                    raise ValueError(f'{f.name}: no handler stub at {x.target:#x}')
                u = Funclet()
                u.parent, u.end, u.info = f, x.target + 10, int.from_bytes(stub[1:5], 'little') - im.base
                magic, u.states, unwind, u.tries, _ = struct.unpack('<5I', im.read(u.info, 20))
                if magic != FUNCINFO_MAGIC:
                    raise ValueError(f'{f.name}: no FuncInfo at {u.info:#x}')
                steps = [im.u32(unwind - im.base + 8 * i + 4) for i in range(u.states)] if unwind else []
                steps = [s - im.base for s in steps if s]
                u.rva = min([s for s in steps if s >= self.funclet_start] + [x.target])
                self.funclets.append(u)
                if f.obj:
                    self.objects[f.obj - 1].funclets.append(u)
        self.funclets.sort(key=lambda u: u.rva)

    def _data(self):
        """Each run of data in which the objects' static symbols ascend in link order is one kind of
        section. A global symbol between two of them belongs to an object in between."""
        by = {'rdata': [], 'xdata': []}
        data = []
        for o in self.objects:
            for s in o.symbols:
                if s.section == 2:
                    by['xdata' if s.name.startswith('$T') else 'rdata'].append((s.value, o.number))
                elif s.section == 3:
                    data.append((s.value, o.number))
        data.sort()
        cuts = [i + 1 for i, (a, b) in enumerate(zip(data, data[1:])) if a[1] > b[1]]
        if len(cuts) != 2:
            raise ValueError(f'.data: expected 3 ascending runs of static symbols, found {len(cuts) + 1}')
        by['crt$xcu'], by['data'], by['bss'] = data[:cuts[0]], data[cuts[0]:cuts[1]], data[cuts[1]:]
        for k, v in by.items():
            v.sort()
            if any(a[1] > b[1] for a, b in zip(v, v[1:])):
                raise ValueError(f'{k}: static symbols are not in link order')
        self.runs = by

    def data_span(self, rva):
        """(first, last, kind): the objects a data address can come from; None outside the runs."""
        for kind, run in self.runs.items():
            keys = [a[0] for a in run]
            i = bisect.bisect_right(keys, rva)
            if keys[0] <= rva <= keys[-1]:
                return run[i - 1][1], run[min(i, len(run) - 1)][1], kind
        return None

    def _references(self):
        """users[rva]: numbers of the objects whose code, funclets included, refers to that symbol.
        tables[rva of a function]: the data symbols (mostly vtables) that hold its address."""
        self.users = collections.defaultdict(set)
        for f in self.functions:
            if f.obj:
                for i, x in enumerate(f.fields):
                    if x.kind != 'seh':
                        self.users[x.target - (f.addends[i] if f.addends else 0)].add(f.obj)
        self.tables = collections.defaultdict(set)
        im = self.image
        for u in self.funclets:  # destructors are often called from here only
            if u.parent.obj:
                for x in find_fields(im.read(u.rva, u.end - u.rva), u.rva, self.relocs, im.base)[0]:
                    if x.kind == 'rel':
                        self.users[x.target].add(u.parent.obj)
        for site in self.relocs[bisect.bisect_left(self.relocs, self.text_end):]:
            t = im.u32(site) - im.base
            if t in self.by_rva:
                self.tables[t].add(self.names.below(site))


def symbol_class(name):
    """`XBallz` for `?Paint@XBallz@@...` and `??0XBallz@@...`; the function's own name for a free one."""
    m = re.match(r'\?\?_?[A-Z0-9]([A-Za-z_]\w*)@@', name) or re.match(r'\?\w+@(?:\w+@)*?(\w+)@@', name)
    if m:
        return m.group(1)
    m = re.match(r'\?(\w+)@@', name)
    return m.group(1) + '()' if m else name.split('@')[0]


def data_owners(m):
    """[(rva, kind, first, last, best, how, name)] for all named data of the command-line objects.

    first..last: the objects it can come from, bounded by the static symbols around it (certain).
    best: a single object, with `how`:
      static       the symbol is in that object's own list
      bounds       first == last
      first user   a string, constant or vtable: every object that uses one has it, and the linker
                   takes the first, so the first object whose code refers to it
      vtable       RTTI locator `??_R4X`: goes with the vtable `??_7X`
      neighbours   the best guesses on both sides name the same object
    """
    own = {s.value: o.number for o in m.objects for s in o.symbols if s.section in (2, 3)}
    crt = m.runs['rdata'][-1][0]
    iat_end = max(m.iat) + 8  # the last import table's zero included
    rtti = next(a for a in m.names.addr if a > crt and any(s.name.startswith('??_R') for s in m.names.at[a]))
    xdata, xend = m.runs['xdata'][0][0], m.runs['xdata'][-1][0]
    data = m.runs['crt$xcu'][-1][0] + 4
    bss, last = m.runs['bss'][0][0], m.runs['bss'][-1][0]
    rows, best_vtable = [], {}
    for a in m.names.addr:
        if iat_end <= a <= crt:
            kind = 'rdata'
        elif rtti <= a < xdata:
            kind = 'rtti'
        elif xdata <= a <= xend:
            kind = 'xdata'
        elif data <= a <= m.runs['data'][-1][0]:
            kind = 'data'
        elif bss <= a <= last:
            kind = 'bss'
        else:
            continue
        name = m.names.at[a][0].name
        lo, hi = 1, len(m.objects)
        if kind != 'rtti':
            run = m.runs[kind]
            keys = [r[0] for r in run]
            i = bisect.bisect_right(keys, a)
            lo = run[i - 1][1] if i else 1
            hi = lo if a in own else run[i][1] if i < len(run) else hi
        best, how = '', ''
        users = sorted(u for u in m.users.get(a, ()) if lo <= u <= hi)
        if a in own:
            best, how = own[a], 'static'
        elif lo == hi:
            best, how = lo, 'bounds'
        elif name.startswith(('??_C@', '??_7', '__real@')) and users and users[0] == min(m.users[a]):
            best, how = users[0], 'first user'
        elif name.startswith('??_R4') and name[5:] in best_vtable:
            best, how = best_vtable[name[5:]], 'vtable'
        if name.startswith('??_7') and best:
            best_vtable[name[4:]] = best
        rows.append([a, kind, lo, hi, best, how, name])
    # between two that agree there is no choice
    for kind in ('rdata', 'rtti', 'xdata', 'data', 'bss'):
        part = [r for r in rows if r[1] == kind]
        below = None
        spans = []
        for r in part:
            below = r[4] or below
            spans.append(below)
        above = None
        for r, b in zip(reversed(part), reversed(spans)):
            above = r[4] or above
            if not r[4] and b and b == above and r[2] <= b <= r[3]:
                r[4], r[5] = b, 'neighbours'
    return rows


def holders(m):
    """{rva: set of objects that had a copy} for every "any" or compiler-made function and every
    vtable. An object has a copy if its own code uses the thing, or if it had a copy of another such
    thing that uses it (the linker threw that copy away, but it was compiled)."""
    shared = {f.rva: f for f in m.functions if f.obj and
              (f.kind == 'made' or f.record and f.record.aux.selection == 2)}
    uses = collections.defaultdict(set)  # shared thing -> addresses it uses
    direct = collections.defaultdict(set)
    parent = {}
    for u in m.funclets:
        parent[u.parent.rva] = u
    for f in m.functions:
        if not f.obj:
            continue
        targets = {x.target - (f.addends[i] if f.addends else 0)
                   for i, x in enumerate(f.fields) if x.kind != 'seh'}
        if f.rva in parent:
            u = parent[f.rva]
            code = m.image.read(u.rva, u.end - u.rva)
            targets |= {x.target for x in find_fields(code, u.rva, m.relocs, m.image.base)[0] if x.kind == 'rel'}
        if f.rva in shared:
            uses[f.rva] |= targets
        for t in targets:
            direct[t].add(f.obj)
    for rva, tables in m.tables.items():
        for t in tables:
            if m.names.at[t][0].name.startswith('??_7'):
                uses[t].add(rva)
    have = {a: set(direct[a]) for a in set(shared) | {t for t in uses}}
    todo = list(have)
    while todo:
        a = todo.pop()
        for t in uses[a]:
            if t in have and not have[a] <= have[t]:
                have[t] |= have[a]
                todo.append(t)
    return {a: have[a] for a in shared}
