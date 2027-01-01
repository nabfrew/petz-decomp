"""Compare a linked exe with the original, part by part.

    python tools/link_compare.py "build/link/Petz 4.exe"

Exit code: 0 the files are the same, 3 all sections are (but for time stamps and the debug
directory), 1 anything else. `Comparison(a, b)` for scripts.
"""
import bisect
import collections
import struct
import sys
from pathlib import Path

from pecoff import EXE, Image, game_dir


def differing(x, y):
    """Offsets at which two pieces of bytes differ; what only one has counts as different."""
    n = min(len(x), len(y))
    out = []
    if x[:n] != y[:n]:
        for a in range(0, n, 4096):
            if x[a:a + 4096] != y[a:a + 4096]:
                out += [i for i in range(a, min(a + 4096, n)) if x[i] != y[i]]
    return out + list(range(n, max(len(x), len(y))))


def header_fields(im):
    """The fields of the PE header by name, without the section list and the data directories."""
    d, pe = im.data, struct.unpack_from('<I', im.data, 0x3c)[0]
    names = 'machine sections timestamp symbols-at symbols optional-size flags magic linker code-size data-size ' \
            'bss-size entry code-base data-base base section-alignment file-alignment os-version image-version ' \
            'subsystem-version reserved image-size headers-size checksum subsystem dll-flags stack stack-commit ' \
            'heap heap-commit loader-flags directories'.split()
    return dict(zip(names, struct.unpack_from('<HHIIIHHHHIIIIIIIIIIIIIIIIHHIIIIII', d, pe + 4))), pe


def debug_entries(im):
    """[(type, time stamp, size, contents)]; 1 COFF, 4 MISC (the exe's name), 2 CodeView (the .pdb)"""
    rva, size = im.dirs[6]
    out = []
    for a in range(rva, rva + size, 28):
        _, stamp, _, typ, n, _, raw = struct.unpack('<IIIIIII', im.read(a, 28))
        out.append((typ, stamp, n, raw, im.data[raw:raw + n]))
    return out


def codeview(im):
    """(signature, age, path of the .pdb)"""
    e = next((e for e in debug_entries(im) if e[0] == 2), None)
    if not e or e[4][:4] != b'NB10':
        return None
    _, sig, age = struct.unpack_from('<III', e[4], 4)
    return sig, age, e[4][16:].split(b'\0')[0].decode('latin1')


def strings(im):
    a = im.symptr + 18 * im.nsyms
    return im.data[a + 4:a + struct.unpack_from('<I', im.data, a)[0]].split(b'\0')[:-1]


class Comparison:
    def __init__(self, a, b):
        self.a, self.b = a, b
        self.same_file = a.data == b.data
        self.bytes = len(differing(a.data, b.data))
        ha, pa = header_fields(a)
        hb, pb = header_fields(b)
        self.header = [(k, ha[k], hb[k]) for k in ha if ha[k] != hb[k]]
        if pa != pb:
            self.header.append(('PE header at', pa, pb))
        self.directories = [i for i in range(16) if a.dirs[i] != b.dirs[i]]
        self.rich = a.rich() == b.rich()
        self.layout = [s.name for s, t in zip(a.sections, b.sections) if s != t]
        if len(a.sections) != len(b.sections):
            self.layout.append('number of sections')
        self.sections = {}   # name -> [rva that differs]
        for s in a.sections:
            t = next((t for t in b.sections if t.name == s.name), None)
            x = a.data[s.raw:s.raw + s.rawsize]
            y = b.data[t.raw:t.raw + t.rawsize] if t else b''
            self.sections[s.name] = [s.rva + i for i in differing(x, y)]
        # places that hold a moment or a place in the file, not a content
        self.excused = set()
        rva, size = a.dirs[6]
        self.excused |= set(range(rva, rva + size + (-size & 7)))  # with the filling: chance bytes of the linker's memory
        self.excused |= set(range(a.dirs[0][0] + 4, a.dirs[0][0] + 8))
        self.imports = sorted(a.imports(), key=lambda x: x[2]) == sorted(b.imports(), key=lambda x: x[2])
        self.exports = a.exports() == b.exports()
        self.relocs = a.relocs() == b.relocs()
        sa, sb = a.symbols(), b.symbols()
        self.symbols = len(sa), len(sb), sum(x == y for x, y in zip(sa, sb))
        key = lambda l: collections.Counter((s.name, s.value, s.section, s.cls, s.type) for s in l)
        ka, kb = key(sa), key(sb)
        self.symbols_lost, self.symbols_new = list((ka - kb).elements()), list((kb - ka).elements())
        ta, tb = strings(a), strings(b)
        self.strings = len(ta), len(tb), sum(x == y for x, y in zip(ta, tb)), collections.Counter(ta) == collections.Counter(tb)
        self.places = sorted((s.value, s.name) for s in sa if s.section == 1 and s.name != '.text')

    def real(self, name=None):
        """The rvas that differ, without time stamps and the debug directory."""
        return [r for n, l in self.sections.items() if name in (None, n) for r in l if r not in self.excused]

    def functions(self):
        """The functions of the original in which code differs."""
        out = []
        for r in self.real('.text'):
            f = self.places[bisect.bisect_right(self.places, (r, '\x7f')) - 1][1]
            if f not in out:
                out.append(f)
        return out

    @property
    def sections_equal(self):
        return not (self.layout or self.real())

    def code(self):
        return 0 if self.same_file else 3 if self.sections_equal else 1

    def report(self):
        yes = lambda ok: 'equal' if ok else 'DIFFERENT'
        a, b = self.a, self.b
        out = [f'file            {yes(self.same_file)}: {len(a.data):,} and {len(b.data):,} bytes, {self.bytes:,} differ']
        out.append(f'header          {yes(not self.header)}' + ''.join(f'\n    {k}: {x:#x} and {y:#x}' for k, x, y in self.header))
        out.append(f'Rich header     {yes(self.rich)}')
        out.append(f'section list    {yes(not self.layout)} {" ".join(self.layout)}')
        for n, l in self.sections.items():
            real = self.real(n)
            out.append(f'  {n:13} {yes(not l)}' + (f': {len(l):,} bytes, of them {len(real):,} neither time stamp nor debug directory; '
                                                 f'first {(real or l)[0]:#x}' if l else ''))
        out.append(f'imports         {yes(self.imports)}\nexports         {yes(self.exports)}\nrelocations     {yes(self.relocs)}')
        n, m, same = self.symbols
        out.append(f'symbols         {n:,} and {m:,}, {same:,} of them equal and in the same place; '
                   f'{len(self.symbols_lost):,} missing or with another value, {len(self.symbols_new):,} new')
        n, m, same, all_there = self.strings
        out.append(f'long names      {n:,} and {m:,}, {"the same ones" if all_there else "NOT the same ones"}, {same:,} in the same place')
        out.append(f'program database  {codeview(a)}\n                  {codeview(b)}')
        f = self.functions()
        if f:
            out.append(f'code differs in {len(f):,} functions: ' + ', '.join(f[:5]) + (' ...' if len(f) > 5 else ''))
        return '\n'.join(out)


def compare(path):
    return Comparison(Image(game_dir() / EXE), Image(path))


if __name__ == '__main__':
    result = compare(Path(sys.argv[1]))
    print(result.report())
    sys.exit(result.code())
