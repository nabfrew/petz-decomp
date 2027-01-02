"""Stand-in objects: the original exe taken apart into the 220 objects it was linked from.

SCAFFOLDING. A stand-in is made from the bytes of the player's own copy of the game. It shows that
linking works and fills the places for which there is no source yet. It lies only in build/, its name
ends in `.standin.obj`, its `.file` symbol says STANDIN, and nothing in it ever counts as matched.

    parts = Split(original())       .of[n]: the pieces of object n
    write(split, n, path)           the whole object n
    write(split, n, path, pieces=remainder(split, n, Object))    only what a compiled object does not have

A piece is one section of the object: a function, its exception part, its exception tables, a string,
a vtable, or a run of ordinary data. What a relocated field holds and which symbol it means is known
from tools/objbytes.py (code) and .reloc (data). Three things are not known and chosen:
  - the filling after a piece of data is taken as part of it, so sizes may be up to 15 bytes too large;
  - data that several objects may have brought (model.data_owners) goes to the one whose initialiser builds
    or destroys it (`_built_by`), a static member to the one with its class's functions (`_with_its_class`),
    otherwise to the first possible one; config/data_owners.csv names the object where a source of ours has shown it;
  - a few names with two spellings (??_E / ??_G, _stricmp / stricmp): see `name_for`.
"""
import bisect
import collections
import csv
import re
import struct

from coff import DIR32, REL32
from demangle import Bad, parse
from kept import kept
from model import data_owners
from objbytes import find_fields
from pecoff import EXTERNAL, FUNCTION, ROOT, STATIC, WEAK

LABEL, FILE = 6, 103
NODUP, ANY, ASSOCIATIVE, LARGEST = 1, 2, 5, 6
COMP_ID = 11 << 16 | 8447  # as the compiler stamps a C++ object
TEXT, TEXT_X = 0x60500020, 0x60500020
FLAGS = {'rdata': ('.rdata', 0x40000040), 'rtti': ('.rdata$r', 0x40000040), 'xdata': ('.xdata$x', 0x40000040),
         'data': ('.data', 0xc0000040), 'bss': ('.bss', 0xc0000080), 'crt$xcu': ('.CRT$XCU', 0xc0000040),
         # the exe's section list has 8 letters of the name, its string table begins with all of it
         'PFM_univ': ('PFM_universal_Petz4', 0xc0000040)}
COMDAT = 0x1000
RUNTIME = {'___xc_z', '___xi_a', '___xi_z'}  # the runtime's marks around the initialisers
SHARED = ('??_C@', '__real@', '??_7', '??_8', '??_R', '__CT', '__TI')


# The source writes stricmp and strnicmp (aliases, from oldnames.lib: the exe has them) and, somewhere,
# _stricmp and _strnicmp. The import jumps show the first object that does: in the exe's order of
# jumps _stricmp comes after the last new function of object 66 and before the first of 71.
NEW_SPELLING = {(71, '__imp__stricmp'), (73, '__imp__strnicmp')}


class Piece:
    """fields: [(offset, DIR32 or REL32, target rva or None for __except_list, addend)]"""
    __slots__ = 'section flags align selection rva end data fields record lines parent names kind number symbol'.split()

    def __repr__(self):
        return f'<{self.section} {self.rva:#x}-{self.end:#x}>'


def low_bit(a, most):
    return min(a & -a, most)


class Split:
    def __init__(self, o):
        self.o = o
        self.im = o.image
        self.of = collections.defaultdict(list)
        self._code()
        self._data()
        self.all = sorted((p for ps in self.of.values() for p in ps), key=lambda p: p.rva)
        self.starts = [p.rva for p in self.all]
        self._owners()
        for ps in self.of.values():
            ps.sort(key=lambda p: p.rva)

    def _owners(self):
        self.owner = {id(p): n for n, ps in self.of.items() for p in ps}

    def __setstate__(self, state):  # read from a file: the pieces are at other places
        self.__dict__.update(state)
        self._owners()

    def _new(self, obj, section, flags, align, selection, rva, end, names=()):
        p = Piece()
        p.section, p.flags, p.align, p.selection, p.rva, p.end = section, flags, align, selection, rva, end
        p.names = list(names)
        p.fields, p.record, p.lines, p.parent, p.number, p.symbol = [], None, 0, None, 0, None
        p.data = self.im.read(rva, end - rva)
        self.of[obj].append(p)
        return p

    def symbols_at(self, rva):
        return [s for s in self.o.names.at.get(rva, ()) if s.section > 0]

    def _code(self):
        o = self.o
        self.function_piece = {}
        self.jumps = collections.defaultdict(list)
        for s in o.symbols:
            if s.section == 1 and s.value >= o.crt:
                self.jumps[s.name].append(s)
        self.frame_handler = self.jumps['___CxxFrameHandler'][0].value
        for ob in o.objects:
            for f in ob.functions:
                sel = f.record.aux.selection if f.record else NODUP if f.kind == 'init' else ANY
                p = self._new(ob.number, '.text', TEXT, 16, sel, f.rva, f.end, self.symbols_at(f.rva))
                p.kind, p.record = f.kind, f.record
                p.lines = f.record.aux.lines if f.record else 0
                self.function_piece[f.rva] = p
                for i, x in enumerate(f.fields):
                    p.fields.append(self._code_field(x, f.addends[i] if f.addends else None))
            for u in ob.funclets:
                p = self._new(ob.number, '.text$x', TEXT_X, 16, ASSOCIATIVE, u.rva, u.end)
                p.kind, p.parent = 'funclet', self.function_piece[u.parent.rva]
                p.fields = [self._code_field(x, None)
                            for x in find_fields(p.data, u.rva, o.relocs, self.im.base)[0]]

    def _code_field(self, x, addend):
        if x.kind == 'seh':
            return x.offset, DIR32, None, 0
        if x.kind == 'rel':
            return x.offset, REL32, x.target, 0
        if self.o.in_text(x.target):
            return x.offset, DIR32, x.target, 0
        if addend is None:
            addend = x.target - self.o.names.below(x.target)
        return x.offset, DIR32, x.target - addend, addend

    def _data(self):
        o, runs = self.o, self.o.runs
        rows = [(r[0], r[1], r[4], r[2], r[3], r[6]) for r in data_owners(o)]
        rows += [(a, 'crt$xcu', n, n, n, '') for a, n in runs['crt$xcu']]
        pfm = self.im.section('PFM_univ').rva
        rows.append((pfm, 'PFM_univ', '', 1, len(o.objects), o.symbol_names(pfm)[0]))
        rows.sort()
        # where each kind of section ends: what follows comes from the libraries
        ends = {'rdata': runs['rdata'][-1][0] + 8, 'crt$xcu': runs['crt$xcu'][-1][0] + 4,
                'bss': runs['bss'][-1][0] + 8, 'PFM_univ': pfm + 4,
                'xdata': min(o.data_named['__IMPORT_DESCRIPTOR_MSVCRT']),
                'rtti': min(o.data_named['??_R1A@?0A@A@type_info@@8']),
                'data': min(o.data_named['??_R0?AVtype_info@@@8'])}
        own = [r for r in rows if r[0] < ends[r[1]] and r[5] not in RUNTIME]
        # the texts behind the last variable: from its object or a later one
        own += [(a, 'data', '', runs['data'][-1][1], len(o.objects), o.symbol_names(a)[0]) for a in o.names.addr
                if runs['data'][-1][0] < a < ends['data']]
        last = max(r[0] for r in own if r[1] == 'rtti')
        own += [(a, 'rtti', '', len(o.objects), len(o.objects), o.symbol_names(a)[0]) for a in o.names.addr
                if last < a < ends['rtti']]
        own.sort()
        built = {**self._with_its_class(own), **self._built_by(own), **self.shown(own)}
        own = [(a, k, built.get(a, b), lo, hi, n) for a, k, b, lo, hi, n in own]
        site = set(o.relocs)
        own = self._first_users(own)
        starts, before = [], {}
        self.unsure = 0
        for a, kind, best, lo, hi, name in own:
            n = best or max(lo, before.get(kind, 1))
            self.unsure += not best
            n = max(n, before.get(kind, 1))
            before[kind] = n
            info = kind == 'xdata' and name.startswith('$T') and self.im.u32(a) == 0x19930520
            if name.startswith('??_7') and a - 4 in site:
                t = o.symbol_names(self.im.u32(a - 4) - self.im.base)
                if t and t[0].startswith('??_R4'):
                    a -= 4
            starts.append((a, kind, n, name, info))
        by_info = {u.info: u.parent.rva for u in o.funclets}
        i = 0
        while i < len(starts):
            a, kind, n, name, info = starts[i]
            j = i + 1
            shared = name.startswith(SHARED)
            while not shared and j < len(starts) and starts[j][1:3] == (kind, n) and \
                    not starts[j][3].startswith(SHARED) and not starts[j][4]:
                j += 1
            end = starts[j][0] if j < len(starts) and starts[j][1] == kind else ends[kind]
            section, flags = FLAGS[kind]
            sel = LARGEST if name.startswith('??_7') else ANY if shared else ASSOCIATIVE if info else 0
            align = low_bit(a, 4 if name.startswith(('??_C@', '??_7', '??_8')) or kind == 'crt$xcu' else
                            8 if sel or kind == 'bss' else 16)  # the exe's .bss starts at 8, so nothing in it asks for more
            p = self._new(n, section, flags, align, sel, a, end,
                          [s for b in o.names.addr[bisect.bisect_left(o.names.addr, a):bisect.bisect_left(o.names.addr, end)]
                           for s in self.symbols_at(b)])
            p.kind = kind
            if info:
                p.parent = self.function_piece[by_info[a]]
            for s in o.relocs[bisect.bisect_left(o.relocs, a):bisect.bisect_left(o.relocs, end)]:
                t = self.im.u32(s) - self.im.base
                base = t if o.in_text(t) else o.names.below(t)
                p.fields.append((s - a, DIR32, base, t - base))
            i = j

    def _built_by(self, rows):
        """{address: object} of variables without a certain object that an initialiser `_$E..` refers to. The
        compiler makes these functions in the file that defines the variable, to construct it before main()
        and to destroy it after. Only within the bounds of the row, and only if a single object does so: an
        initialiser may also read a variable of another file."""
        o, open_rows = self.o, {r[0]: r for r in rows if not r[2]}
        by = collections.defaultdict(set)
        for ob in o.objects:
            for f in ob.functions:
                if f.kind != 'init':
                    continue
                for x in f.fields:
                    if x.kind in ('seh', 'rel') or o.in_text(x.target):
                        continue
                    r = open_rows.get(o.names.below(x.target))
                    if r and r[1] in ('bss', 'data') and r[3] <= ob.number <= r[4]:
                        by[r[0]].add(ob.number)
        return {a: min(n) for a, n in by.items() if len(n) == 1}

    @staticmethod
    def shown(rows, table=ROOT / 'config' / 'data_owners.csv'):
        """{address: object} from config/data_owners.csv; only a choice that the exe leaves open."""
        with open(table, newline='', encoding='utf-8') as f:
            owner = {r['name']: int(r['obj']) for r in csv.DictReader(f)}
        out = {}
        for a, _, best, lo, hi, name in rows:
            if name in owner:
                if not lo <= owner[name] <= hi or best not in ('', owner[name]):
                    raise ValueError(f'config/data_owners.csv: {name} cannot be from object {owner[name]}')
                out[a] = owner[name]
        return out

    @staticmethod
    def static_member_of(name):
        """The class of a static member variable, or None for anything else."""
        try:
            n = parse(name)
        except (Bad, IndexError):
            return None
        return n.scope if n.kind == 'data' and n.member == 'static' and n.scope else None

    def homes(self):
        """{class: objects that have ordinary functions of it}; inline and compiler-made ones do not count."""
        out = collections.defaultdict(set)
        for ob in self.o.objects:
            for f in ob.functions:
                if f.record and f.record.aux.selection == NODUP:
                    try:
                        n = parse(f.name)
                    except (Bad, IndexError):
                        continue
                    if n.scope:
                        out[n.scope].add(ob.number)
        return out

    def _with_its_class(self, rows):
        """{address: object} of static members without a certain object, if a single object has all ordinary
        functions of the class and lies within the bounds. Right for all 38 members of such classes whose
        object is certain (tools/test_link.py)."""
        home, out = self.homes(), {}
        for a, kind, best, lo, hi, name in rows:
            if best or kind not in ('bss', 'data'):
                continue
            h = home.get(self.static_member_of(name), ())
            if len(h) == 1 and lo <= min(h) <= hi:
                out[a] = min(h)
        return out

    def _first_users(self, rows):
        """Data without a certain object, but named by other data whose object is known (a class
        description by the vtable's): it came with the first of those, as everything shared did."""
        o, at = self.o, [r[0] for r in rows]
        best = [r[2] for r in rows]
        users = collections.defaultdict(set)
        for s in o.relocs[bisect.bisect_left(o.relocs, self.im.section('.rdata').rva):]:
            i = bisect.bisect_right(at, s) - 1
            t = o.names.below(self.im.u32(s) - self.im.base)
            j = bisect.bisect_left(at, t)
            if i >= 0 and j < len(at) and at[j] == t and i != j:
                users[j].add(i)
        for _ in range(6):
            for j, (_, _, sure, lo, hi, _) in enumerate(rows):
                if not sure:
                    hit = [best[i] for i in users[j] if best[i] and lo <= best[i] <= hi]
                    if hit:
                        best[j] = min(hit)
        out = [[a, k, b, lo, hi, n] for (a, k, _, lo, hi, n), b in zip(rows, best)]
        for kind in {r[1] for r in rows}:  # the objects ascend: a guess may not pass a certain one
            most = len(o.objects)
            for r, was in reversed([(r, w) for r, w in zip(out, rows) if r[1] == kind]):
                if was[2]:
                    most = was[2]
                elif r[2] and r[2] > most:
                    r[2] = most
        return out

    def piece_at(self, rva):
        i = bisect.bisect_right(self.starts, rva) - 1
        p = self.all[i] if i >= 0 else None
        return p if p and p.rva <= rva < p.end else None

    def library_place(self, s):
        """Where the import jump or the code of a library symbol stands; 0 for the game's own.
        Imported data has no jump: last (there is one, filebuf::openprot, and it fits the exe)."""
        if s.name.startswith('__imp_'):
            strong = next(x for x in self.symbols_at(s.value) if x.cls == EXTERNAL)
            return next((x.value for x in self.jumps.get(strong.name[6:], ())), 1 << 32)
        if s.name.startswith('??_7type_info'):
            return self.o.crt
        return s.value if s.section == 1 and s.value >= self.o.crt else 0

    def name_for(self, rva, from_code):
        """The exe's symbol that a reference to rva means. A vtable names a deleting destructor ??_E,
        which is an alias of ??_G; the source wrote stricmp, which is an alias of _stricmp."""
        s = self.symbols_at(rva)
        weak = [x for x in s if x.cls == WEAK]
        if weak and (not from_code or weak[0].section != 1):
            return weak[0]
        return next((x for x in s if x.cls != WEAK and x.name != '.text'), None)


# -- writing an object file

class Writer:
    def __init__(self):
        self.records, self.strings, self.n = [], bytearray(), 0

    def _name(self, name):
        b = name.encode('latin1')
        if len(b) <= 8:
            return b.ljust(8, b'\0')
        at = len(self.strings) + 4
        self.strings += b + b'\0'
        return struct.pack('<II', 0, at)

    def section_name(self, name):
        if len(name) <= 8:
            return name.encode().ljust(8, b'\0')
        return (b'/%d' % struct.unpack('<II', self._name(name))[1]).ljust(8, b'\0')

    def add(self, name, value, section, typ, cls, aux=b''):
        at = self.n
        aux = aux.ljust(-(-len(aux) // 18) * 18, b'\0')
        self.records.append(self._name(name) + struct.pack('<IhHBB', value, section, typ, cls, len(aux) // 18) + aux)
        self.n += 1 + len(aux) // 18
        return at

    def table(self):
        return b''.join(self.records) + struct.pack('<I', len(self.strings) + 4) + bytes(self.strings)


def coff_file(sections, writer, timestamp):
    """sections: [(name, flags with alignment, data or size, [(offset, symbol index, type)], [line records])]"""
    head = bytearray()
    body = bytearray()
    at = 20 + 40 * len(sections)
    for name, flags, data, relocs, lines in sections:
        size = data if isinstance(data, int) else len(data)
        raw = at + len(body) if not isinstance(data, int) and size else 0
        if raw:
            body += data
        rel = at + len(body) if relocs else 0
        for r in relocs:
            body += struct.pack('<IIH', *r)
        lin = at + len(body) if lines else 0
        for l in lines:
            body += struct.pack('<IH', *l)
        head += writer.section_name(name) + struct.pack('<IIIIIIHHI', 0, 0, size, raw, rel, lin, len(relocs), len(lines), flags)
    return struct.pack('<HHIIIHH', 0x14c, len(sections), timestamp, at + len(body), writer.n, 0, 0) + \
        bytes(head) + bytes(body) + writer.table()


ALIGN = {1: 0x100000, 2: 0x200000, 4: 0x300000, 8: 0x400000, 16: 0x500000}


class _Emit:
    def __init__(self, split, n, pieces):
        self.sp, self.o, self.n, self.pieces = split, split.o, n, pieces
        self.w = Writer()
        self.at = {}       # rva of a named place -> symbol index, for what this object defines
        self.undefined = {}
        self.section_symbol = {}
        self.labels, self.seen = {}, set()
        self.inside = {id(p) for p in pieces}
        for i, p in enumerate(pieces, 1):
            p.number = i

    def name_for(self, target, from_code):
        s = self.sp.name_for(target, from_code)
        if s is not None and (self.n, s.name) in NEW_SPELLING:
            s = next(x for x in self.sp.symbols_at(target) if x.cls == EXTERNAL)
        return s

    def flags(self, p):
        return p.flags & ~0xf00000 | ALIGN[p.align] | (COMDAT if p.selection else 0)

    def section(self, p):
        """The section's own symbol; the linker wants it before all others of the section."""
        if id(p) in self.section_symbol:
            return
        r = p.record
        crc = r.aux.checksum if r else 0
        number = p.parent.number if p.selection == ASSOCIATIVE else 0
        self.section_symbol[id(p)] = self.w.add(p.section, 0, p.number, 0, STATIC, struct.pack(
            '<IHHIHB', p.end - p.rva, len(p.fields), p.lines, crc, number, p.selection))

    def define(self, p, s):
        aux = b''
        if s.aux and s.section == 1 and s.name != '.text':
            aux = struct.pack('<IIII', *s.aux)
        self.at[s.value, s.name] = self.w.add(s.name, s.value - p.rva, p.number, FUNCTION if s.section == 1 else 0, s.cls, aux)

    def symbols(self):
        """Own symbols in the order of the exe's list, each function followed by what it uses."""
        w = self.w
        w.add('.file', 0, -2, 0, FILE, b'STANDIN, from the original exe')
        w.add('@comp.id', COMP_ID, -1, 0, STATIC)
        text = [p for p in self.pieces if p.section == '.text']
        k = 0
        for s in self.o.objects[self.n - 1].symbols:
            p = self.sp.piece_at(s.value) if s.section > 0 else None
            if p is None or id(p) not in self.inside:
                continue
            if s.section == 1:
                while k < len(text) and text[k].rva <= s.value:
                    self.function(text[k])
                    k += 1
            else:
                self.section(p)
                self.define(p, s)
        for p in text[k:]:
            self.function(p)
        for p in self.pieces:
            self.section(p)
            for s in p.names:
                if s.cls == EXTERNAL and (s.value, s.name) not in self.at:
                    self.define(p, s)
        for p in self.pieces:
            self.uses(p)
        if text:
            self.outside('__fltused')

    def function(self, p):
        self.section(p)
        for s in p.names:
            if s.cls != WEAK and s.name != '.text':
                self.define(p, s)
        self.uses(p)

    def uses(self, p):
        """Declare what a piece refers to, and with every new piece of data what that refers to.

        The order decides in which order the linker finds library functions, and so the order of the
        runtime's parts and import jumps in the exe. The compiler lists the last reference first, but
        counts before it moves instructions about; so within one function the exe's own order is used."""
        found = []
        self.collect(p, found)
        frames = any(target is None for _, _, target, _ in p.fields)
        for s in sorted(found, key=self.sp.library_place):
            if frames and self.sp.library_place(s) > self.sp.frame_handler:
                self.outside('__except_list')  # its object stands right behind that jump in the exe
            self.symbol(s)
        if frames:
            self.outside('__except_list')

    def collect(self, p, found):
        if id(p) in self.seen:
            return
        self.seen.add(id(p))
        for _, _, target, _ in reversed(p.fields):
            if target is None:
                continue
            s, q = self.name_for(target, p.flags & 0x20), self.sp.piece_at(target)
            if id(q) in self.inside and q.section != '.text':
                self.collect(q, found)
            elif s is not None and id(q) not in self.inside:
                found.append(s)

    def outside(self, name, typ=0, weak_of=None):
        if name not in self.undefined:
            if weak_of:
                tag = self.reference(weak_of)
                self.undefined[name] = self.w.add(name, 0, 0, typ, WEAK, struct.pack('<II', tag, 2 if typ == 0 else 3))
            else:
                self.undefined[name] = self.w.add(name, 0, 0, typ, EXTERNAL)
        return self.undefined[name]

    def symbol(self, s):
        """Index of the exe's symbol s, declared as undefined if this object does not have it."""
        if (s.value, s.name) in self.at:
            return self.at[s.value, s.name]
        if s.cls == WEAK:
            strong = next(x for x in self.sp.symbols_at(s.value) if x.cls == EXTERNAL)
            if s.section != 1:  # oldnames.lib defines the alias
                return self.outside(s.name)
            return self.outside(s.name, FUNCTION, strong)
        if s.cls == STATIC:
            raise ValueError(f'object {self.n}: needs {s.name}, which belongs to another object')
        return self.outside(s.name, FUNCTION if s.section == 1 else 0)

    def reference(self, s):
        return self.symbol(s)

    def index(self, target, from_code):
        if target is None:
            return self.outside('__except_list')
        s = self.name_for(target, from_code)
        if s is not None:
            return self.symbol(s)
        if self.labels.get(target) is None:
            p = self.sp.piece_at(target)
            if p is None or id(p) not in self.inside:
                raise ValueError(f'object {self.n}: a nameless place of another object, {target:#x}')
            self.labels[target] = self.w.add(f'$L{len(self.labels) + 1}', target - p.rva, p.number, 0, LABEL)
        return self.labels[target]

    def file(self, timestamp):
        self.symbols()
        out = []
        for p in self.pieces:
            data = bytearray(p.data)
            relocs = []
            for off, typ, target, addend in p.fields:
                data[off:off + 4] = struct.pack('<i', addend)
                relocs.append((off, self.index(target, p.flags & 0x20), typ))
            lines = []
            if p.lines:  # their number is known, not what they said
                own = next(self.at[s.value, s.name] for s in p.names if s.name != '.text' and s.cls != WEAK)
                lines = [(own, 0)] + [(0, k) for k in range(1, p.lines)]
            out.append((p.section, self.flags(p), len(data) if p.flags & 0x80 else bytes(data), relocs, lines))
        return coff_file(out, self.w, timestamp)


def closure(split, n, wanted):
    """The pieces `wanted` of object n and all that must come along: exception parts and tables, and
    statics, which cannot be reached from another object."""
    mine = {id(p): p for p in split.of[n]}
    children = collections.defaultdict(list)
    for p in split.of[n]:
        if p.parent:
            children[id(p.parent)].append(p)
    have, todo = {}, list(wanted)
    while todo:
        p = todo.pop()
        if id(p) in have:
            continue
        have[id(p)] = p
        todo += children[id(p)]
        for _, _, target, _ in p.fields:
            q = split.piece_at(target) if target is not None else None
            if q is None or id(q) not in mine or id(q) in have:
                continue
            s = split.name_for(target, True)
            if s is None or s.cls == STATIC:
                todo.append(q)
    return [p for p in split.of[n] if id(p) in have]


NUMBERED = re.compile(r'_?\$[A-Z]+\d+$')  # _$E221, _$S219: the number depends on what the headers declare


def _variables(start, below):
    """The named variables that an initialiser reaches, by itself and through functions with numbered names.
    below(x): [(name, whether it is code, what to look into if the name is numbered)]"""
    out, seen, todo = set(), set(), [start]
    while todo:
        x = todo.pop()
        if x in seen:
            continue
        seen.add(x)
        for name, code, inside in below(x):
            if NUMBERED.match(name):
                if code:
                    todo.append(inside)
            elif not code and not name.startswith((*SHARED, '__imp_')):
                out.add(name)
    return frozenset(out)


def _builders(split, n, compiled):
    """The initialisers `_$E..` of object n that the compiled object has too. They are told by the variables
    they build or destroy, for their numbers say nothing: {id of the piece}."""
    pieces = {p.rva: p for p in split.of[n] if p.kind == 'init'}

    def original(rva):
        for _, _, target, _ in pieces[rva].fields if rva in pieces else ():
            for s in split.symbols_at(target) if target is not None else ():
                yield s.name, s.section == 1, target
    functions = {f.symbol.index: f for f in compiled.functions}

    def ours(index):
        for r in functions[index].relocs if index in functions else ():
            y = r.symbol
            yield y.name, y.is_function or (y.section > 0 and compiled.sections[y.section - 1].code), y.index
    have = collections.Counter(_variables(i, ours) for i, f in functions.items() if f.name.startswith('_$E'))
    found = set()
    for rva, p in sorted(pieces.items()):
        what = _variables(rva, original)
        if have[what]:
            have[what] -= 1
            found.add(id(p))
    return found


def remainder(split, n, compiled):
    """What object n of the original has and the compiled object has not."""
    ours = {y.name for y in compiled.symbols if y.section > 0}
    built = _builders(split, n, compiled)
    want = []
    for p in split.of[n]:
        if p.parent or id(p) in built:
            continue
        names = [s.name for s in p.names if s.name != '.text' and s.cls != WEAK and not NUMBERED.match(s.name)]
        if p.kind == 'init' or names and not any(x in ours for x in names):
            want.append(p)
        elif names and not all(x in ours for x in names):
            left = [s.name for s in p.names if s.name not in ours and s.cls == EXTERNAL]
            if left:
                raise ValueError(f'object {n}: the source has a part of the data only; missing: {", ".join(left)}')
    rest = closure(split, n, want)
    twice = [s.name for p in rest if p.selection in (0, NODUP) for s in p.names if s.cls == EXTERNAL and s.name in ours]
    if twice:
        raise ValueError(f'object {n}: what the source lacks needs data that the source defines too: {", ".join(twice)}')
    return rest


def content(split, n, pieces=None):
    return _Emit(split, n, pieces if pieces is not None else split.of[n]).file(split.im.timestamp)


def whole():
    """(Split, {object: its whole stand-in}), kept (tools/kept.py)."""
    from original import original

    def make():
        sp = Split(original())
        return sp, {n: content(sp, n) for n in sp.of}
    return kept('stand-ins', make)


def write(split, n, path, pieces=None):
    path.write_bytes(content(split, n, pieces))


def main():
    """Print how the exe is divided."""
    from original import original
    sp = Split(original())
    count = collections.Counter()
    size = collections.Counter()
    for ps in sp.of.values():
        for p in ps:
            count[p.section] += 1
            size[p.section] += p.end - p.rva
    for k in count:
        print(f'{k:10} {count[k]:6} pieces {size[k]:9} bytes')
    print(f'{sp.unsure} pieces of data whose object is a choice')


if __name__ == '__main__':
    main()
