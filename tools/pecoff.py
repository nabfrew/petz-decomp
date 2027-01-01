"""Shared reader for the game's PE files: sections, relocations, imports, exports, Rich header
and the COFF symbol table, plus the compiler's section checksum.

Addresses are RVAs everywhere in here; `Image.base` (0x400000 for the exe) makes a VA of them.

Where the game is: the environment variable PETZ_GAME, else `orig/` in this checkout, else
`../petz-re/game` beside the main checkout (read only). The folder holds `catz4/` and `dogz4/`.
"""
import bisect
import collections
import os
import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EXE = 'catz4/Petz 4.exe'
EXE_SHA1 = 'f4b8450781ab320b4422d75b62c3769c4a9aa59f'

# IMAGE_SYMBOL storage classes and COMDAT selections that occur
EXTERNAL, STATIC, WEAK = 2, 3, 105
SELECTION = {1: 'nodup', 2: 'any'}
FUNCTION = 0x20


def game_dir():
    tried = []
    places = [os.environ['PETZ_GAME']] if os.environ.get('PETZ_GAME') else \
        [ROOT / 'orig'] + [p / 'petz-re' / 'game' for p in ROOT.parents]
    for p in map(Path, places):
        if (p / EXE).is_file():
            return p
        tried.append(str(p))
    raise SystemExit('game not found (set PETZ_GAME); looked in: ' + '; '.join(tried))


def section_crc(data, start=0):
    """The checksum in a section record: CRC-32 (reflected, 0xEDB88320), register starting at 0,
    not inverted at the end. zlib inverts at both ends, so undo both."""
    return zlib.crc32(data, start ^ 0xffffffff) ^ 0xffffffff


# aux is a SectionRecord, a FunctionRecord, or None
Symbol = collections.namedtuple('Symbol', 'index name value section type cls aux')
SectionRecord = collections.namedtuple('SectionRecord', 'length relocs lines checksum number selection')
# for static functions only: numbers from the OBJECT file (size without padding, its symbol
# indexes, its file offset of the line numbers)
FunctionRecord = collections.namedtuple('FunctionRecord', 'bf_index size lines_offset next_index')
Section = collections.namedtuple('Section', 'name vsize rva rawsize raw lines')


class Image:
    def __init__(self, path):
        self.path = Path(path)
        d = self.data = self.path.read_bytes()
        if d[:2] != b'MZ':
            raise ValueError(f'{path}: not an MZ file')
        o = struct.unpack_from('<I', d, 0x3c)[0]
        if d[o:o + 4] != b'PE\0\0':
            raise ValueError(f'{path}: not a PE file')
        self.pe = o
        (self.machine, ns, self.timestamp, self.symptr, self.nsyms, so,
         self.flags) = struct.unpack_from('<HHIIIHH', d, o + 4)
        self.linker = tuple(d[o + 26:o + 28])
        self.entry = struct.unpack_from('<I', d, o + 40)[0]
        self.base = struct.unpack_from('<I', d, o + 52)[0]
        self.size = struct.unpack_from('<I', d, o + 80)[0]
        nd = struct.unpack_from('<I', d, o + 24 + 92)[0]
        self.dirs = [struct.unpack_from('<II', d, o + 24 + 96 + 8 * i) for i in range(nd)]
        self.has_relocs = nd > 5 and self.dirs[5][1] > 0
        self.sections = []
        for i in range(ns):
            q = o + 24 + so + 40 * i
            vs, va, rs, rp = struct.unpack_from('<IIII', d, q + 8)
            nl = struct.unpack_from('<H', d, q + 34)[0]
            self.sections.append(Section(d[q:q + 8].rstrip(b'\0').decode('latin1'), vs, va, rs, rp, nl))

    def section(self, name):
        return next(s for s in self.sections if s.name == name)

    def section_of(self, rva):
        for s in self.sections:
            if s.rva <= rva < s.rva + max(s.vsize, s.rawsize):
                return s
        return None

    def read(self, rva, n):
        """n bytes at rva; zeros where the file has none (bss)."""
        s = self.section_of(rva)
        if s is None:
            raise ValueError(f'rva {rva:#x} is in no section')
        o = rva - s.rva
        b = self.data[s.raw + o:s.raw + min(o + n, s.rawsize)] if o < s.rawsize else b''
        return b.ljust(n, b'\0')

    def u32(self, rva):
        return struct.unpack('<I', self.read(rva, 4))[0]

    def cstr(self, rva):
        s = self.section_of(rva)
        a = s.raw + rva - s.rva
        return self.data[a:self.data.index(b'\0', a)].decode('latin1')

    def relocs(self):
        """Sorted RVAs of all absolute (HIGHLOW) fields, from .reloc."""
        out = []
        a, n = self.dirs[5]
        end = a + n
        while a and a < end:
            page, size = struct.unpack('<II', self.read(a, 8))
            if not size:
                break
            for w in struct.unpack(f'<{(size - 8) // 2}H', self.read(a + 8, size - 8)):
                if w >> 12 == 3:
                    out.append(page + (w & 0xfff))
            a += size
        return sorted(out)

    def imports(self):
        """[(dll, name or '#ordinal', rva of its IAT slot)]"""
        out = []
        a = self.dirs[1][0]
        while a:
            olt, _, _, name, iat = struct.unpack('<IIIII', self.read(a, 20))
            if not name:
                break
            i = 0
            while v := self.u32((olt or iat) + 4 * i):
                out.append((self.cstr(name), f'#{v & 0xffff}' if v >> 31 else self.cstr(v + 2), iat + 4 * i))
                i += 1
            a += 20
        return out

    def exports(self):
        """{name: rva}"""
        a = self.dirs[0][0]
        if not a:
            return {}
        n, names, ords = struct.unpack('<I', self.read(a + 24, 4)) + struct.unpack('<II', self.read(a + 32, 8))
        funcs = self.u32(a + 28)
        return {self.cstr(self.u32(names + 4 * i)):
                self.u32(funcs + 4 * struct.unpack('<H', self.read(ords + 2 * i, 2))[0]) for i in range(n)}

    def rich(self):
        """[(product id, build, count)] in file order"""
        k = self.data.find(b'Rich', 0, self.pe)
        if k < 0:
            return []
        key = struct.unpack_from('<I', self.data, k + 4)[0]
        out = []
        for j in range(k - 8, 0x40, -8):
            a, b = (x ^ key for x in struct.unpack_from('<II', self.data, j))
            if a == 0x536e6144:  # 'DanS'
                break
            if a or b:
                out.append((a >> 16, a & 0xffff, b))
        return out[::-1]

    def symbols(self):
        d, p, n = self.data, self.symptr, self.nsyms
        if not n:
            return []
        strings = p + 18 * n
        out, i = [], 0
        entry = struct.Struct('<8sIhHBB').unpack_from
        while i < n:
            name, value, sec, typ, cls, naux = entry(d, p + 18 * i)
            if name[:4] == b'\0\0\0\0':
                at = strings + int.from_bytes(name[4:], 'little')
                name = d[at:d.index(b'\0', at)]
            else:
                name = name.rstrip(b'\0')
            aux = None
            if naux:
                raw = d[p + 18 * (i + 1):p + 18 * (i + 2)]
                if cls == STATIC and name.startswith(b'.'):
                    aux = SectionRecord(*struct.unpack('<IHHIHB', raw[:15]))
                elif cls == STATIC and typ == FUNCTION:
                    aux = FunctionRecord(*struct.unpack('<IIII', raw[:16]))
                elif cls != WEAK:
                    raise ValueError(f'symbol {i}: unexpected aux record')
            out.append(Symbol(i, name.decode('latin1'), value, sec, typ, cls, aux))
            i += 1 + naux
        return out


def section_records(symbols):
    return [s for s in symbols if isinstance(s.aux, SectionRecord)]


def groups(symbols):
    """Split at each `@comp.id`; the global symbols after the last object's are cut off.
    Returns (groups, globals)."""
    g, i = [], 0
    for i, s in enumerate(symbols):
        if s.cls != STATIC:
            break
        if s.name == '@comp.id':
            g.append([])
        g[-1].append(s)
    return g, symbols[i:]


class SymbolIndex:
    """Nearest named address at or below a given one."""
    def __init__(self, symbols):
        self.at = collections.defaultdict(list)
        for s in symbols:
            if s.section > 0 and s.name != '.text':
                self.at[s.value].append(s)
        self.addr = sorted(self.at)

    def below(self, rva):
        i = bisect.bisect_right(self.addr, rva) - 1
        return self.addr[i] if i >= 0 else None
