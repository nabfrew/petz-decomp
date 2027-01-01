"""Reader for the compiler's object files."""
import collections
import struct

from pecoff import EXTERNAL, FUNCTION, STATIC, section_crc

CODE, BSS, COMDAT = 0x20, 0x80, 0x1000
DIR32, DIR32NB, REL32 = 6, 7, 20
ASSOCIATIVE = 5
PRODUCTS = {10: 'C', 11: 'C++', 21: 'C, Standard edition', 22: 'C++, Standard edition'}

Reloc = collections.namedtuple('Reloc', 'offset type symbol')
Aux = collections.namedtuple('Aux', 'length relocs lines checksum number selection')


class Symbol:
    __slots__ = 'index name value section type cls aux'.split()

    @property
    def is_function(self):
        return self.type == FUNCTION

    @property
    def static(self):
        return self.cls == STATIC


class Section:
    __slots__ = 'number name data size flags relocs lines aux symbols reloc_at'.split()

    @property
    def code(self):
        return bool(self.flags & CODE)

    @property
    def selection(self):
        return self.aux.selection if self.flags & COMDAT else 0


class Function:
    """A piece of code with a name: a whole COMDAT section, or a part of a common one."""
    __slots__ = 'name symbol section start end'.split()

    @property
    def data(self):
        return self.section.data[self.start:self.end]

    @property
    def relocs(self):
        return [r for r in self.section.relocs if self.start <= r.offset < self.end]

    @property
    def lines(self):
        return self.section.lines


class Object:
    def __init__(self, data):
        machine, ns, self.timestamp, symptr, nsyms, opt, _ = struct.unpack_from('<HHIIIHH', data)
        if machine != 0x14c or opt:
            raise ValueError('not an x86 object file')
        self.symbols, self.by_index = [], {}
        strings = symptr + 18 * nsyms
        self.sections = []
        for i in range(ns):
            q = 20 + 40 * i
            name = data[q:q + 8].rstrip(b'\0').decode('latin1')
            if name.startswith('/'):
                a = strings + int(name[1:])
                name = data[a:data.index(b'\0', a)].decode('latin1')
            _, _, size, raw, rel, _, nr, nl, flags = struct.unpack_from('<IIIIIIHHI', data, q + 8)
            s = Section()
            s.number, s.name, s.size, s.flags, s.lines, s.aux, s.symbols = i + 1, name, size, flags, nl, None, []
            s.data = bytes(size) if flags & BSS or not raw else data[raw:raw + size]
            s.relocs = [struct.unpack_from('<IIH', data, rel + 10 * k) for k in range(nr)]
            self.sections.append(s)
        i = 0
        while i < nsyms:
            e = data[symptr + 18 * i:symptr + 18 * i + 18]
            zero, off = struct.unpack_from('<II', e)
            y = Symbol()
            y.index = i
            y.name = (e[:8].rstrip(b'\0') if zero else
                      data[strings + off:data.index(b'\0', strings + off)]).decode('latin1')
            y.value, y.section, y.type, y.cls, naux = struct.unpack('<IhHBB', e[8:])
            y.aux = None
            if y.cls == STATIC and naux and y.section > 0 and y.type != FUNCTION:
                y.aux = Aux(*struct.unpack_from('<IHHIHB', data, symptr + 18 * (i + 1)))
                self.sections[y.section - 1].aux = y.aux
            elif y.section > 0 and y.cls in (EXTERNAL, STATIC):
                self.sections[y.section - 1].symbols.append(y)
            self.symbols.append(y)
            self.by_index[i] = y
            i += 1 + naux
        for s in self.sections:
            s.relocs = [Reloc(o, t, self.by_index[y]) for o, y, t in s.relocs]
            s.reloc_at = {r.offset: r for r in s.relocs}
        stamp = next((y.value for y in self.symbols if y.name == '@comp.id'), 0)
        self.product, self.build = stamp >> 16, stamp & 0xffff
        self.functions, self.loose = [], []
        for s in self.sections:
            if not s.code or s.name != '.text':
                continue
            if any(not y.is_function for y in s.symbols):
                self.loose.append(s)  # named data among the code
            starts = sorted({y.value: y for y in reversed(s.symbols) if y.is_function}.items())
            if s.size and (not starts or starts[0][0] != 0):
                self.loose.append(s)  # code without a function: something put there by hand
            for k, (a, y) in enumerate(starts):
                f = Function()
                f.name, f.symbol, f.section, f.start = y.name, y, s, a
                f.end = starts[k + 1][0] if k + 1 < len(starts) else s.size
                self.functions.append(f)
        self.loose += [s for s in self.sections if s.code != (s.name in ('.text', '.text$x'))]
        self.funclets = {}  # section number of the function -> its .text$x
        for s in self.sections:
            if s.name == '.text$x':
                self.funclets[s.aux.number] = s

    def by_name(self, name):
        return next((f for f in self.functions if f.name == name), None)

    def stamp(self):
        return f'{PRODUCTS.get(self.product, "product " + str(self.product))}, build {self.build}'

    def bad_checksums(self):
        """Functions whose section checksum, as the compiler wrote it, does not follow our formula
        (must be none; other kinds of section often carry a stale number)."""
        return [f.name for f in self.functions if section_crc(f.section.data) != f.section.aux.checksum]
