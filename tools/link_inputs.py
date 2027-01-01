"""What the linker needs beside the objects: resources, the list of exports, and import libraries
for the three DLLs that came with the game. All made from the player's copy, in build/ only.

The import libraries have the old long form (as linkers before 6.00 wrote them), because the exe has
31 objects without a stamp: 22 imports and 3 x 3 for head, end mark and end of table. In the old form
every import is an object file of its own. All of a library must bear the DLL's name: by it the linker
puts the tables of one DLL together. lib.exe names them after their files, so they are packed here.
"""
import struct

from coff import DIR32, Object
from link_split import FILE, Writer, coff_file
from pecoff import EXTERNAL, STATIC, Image

NB = 7  # relocation: address without the base
SECTION = 104
IDATA = 0xc0000040
OLD_LIBS = {'verbassert.dll': (2 << 16 | 7303, 'verbassert'), 'UVocab.dll': (0, 'UVocab'), 'SMAPI.dll': (0, 'SMAPI')}


def resources(im):
    """The .res file: every resource, in the order of the data in the exe."""
    top = im.dirs[2][0]
    found = []

    def key(v):
        if v & 0x80000000:
            a = top + (v & 0x7fffffff)
            n = struct.unpack('<H', im.read(a, 2))[0]
            return im.read(a + 2, 2 * n) + b'\0\0'
        return struct.pack('<HH', 0xffff, v)

    def walk(at, path):
        named, ids = struct.unpack('<HH', im.read(at + 12, 4))
        for i in range(named + ids):
            name, to = struct.unpack('<II', im.read(at + 16 + 8 * i, 8))
            if to & 0x80000000:
                walk(top + (to & 0x7fffffff), path + [name])
            else:
                rva, size = struct.unpack('<II', im.read(top + to, 8))
                found.append((rva, size, path[0], path[1], name))

    walk(top, [])
    out = bytearray(struct.pack('<II', 0, 32) + key(0) + key(0) + bytes(16))
    for rva, size, typ, name, lang in sorted(found):
        names = key(typ) + key(name)
        names += bytes(-len(names) % 4)
        out += struct.pack('<II', size, 8 + len(names) + 16) + names
        out += struct.pack('<IHHII', 0, 0x1030, lang, 0, 0) + im.read(rva, size)
        out += bytes(-len(out) % 4)
    return bytes(out), len(found)


def exports(im):
    """The .def file. The numbers are part of the original's list: 5,719 names, numbers up to 7,066."""
    a = im.dirs[0][0]
    base, _, n, _, names, ords = struct.unpack('<6I', im.read(a + 16, 24))
    lines = ['EXPORTS']
    for i in range(n):
        number = struct.unpack('<H', im.read(ords + 2 * i, 2))[0] + base
        lines.append(f'\t{im.cstr(im.u32(names + 4 * i))} @{number}')
    return '\n'.join(lines) + '\n', n


def _obj(sections, build, stamp):
    w = Writer()
    if stamp:
        w.add('@comp.id', stamp, -1, 0, STATIC)
    index = build(w)
    return coff_file([(n, f, d, [(o, index[s], t) for o, s, t in r], []) for n, f, d, r in sections], w, 0)


def _archive(name, objects):
    """A library file. Its two directories say which object has which name."""
    where = [(y.name.encode('latin1'), i) for i, b in enumerate(objects) for y in Object(b).symbols
             if y.cls == EXTERNAL and y.section > 0]
    names = b''.join(n + b'\0' for n, _ in where)
    ordered = sorted(where)
    sizes = [4 + 4 * len(where) + len(names),
             8 + 4 * len(objects) + 2 * len(where) + len(names)]
    at, offsets = 8 + sum(60 + n + n % 2 for n in sizes), []
    for b in objects:
        offsets.append(at)
        at += 60 + len(b) + len(b) % 2
    first = struct.pack(f'>I{len(where)}I', len(where), *(offsets[i] for _, i in where)) + names
    second = struct.pack(f'<I{len(objects)}I', len(objects), *offsets) + \
        struct.pack(f'<I{len(where)}H', len(where), *(i + 1 for _, i in ordered)) + b''.join(n + b'\0' for n, _ in ordered)
    out = b'!<arch>\n'
    for n, b in [('/', first), ('/', second)] + [(name + '/', b) for b in objects]:
        out += f'{n:16}{0:<12}{"":12}{0:<8}{len(b):<10}`\n'.encode() + b + b'\n' * (len(b) % 2)
    return out


def import_library(im, dll):
    """The library for one DLL: only the functions that the exe imports."""
    stamp, stem = OLD_LIBS[dll]
    head, null, last = f'__IMPORT_DESCRIPTOR_{stem}', '__NULL_IMPORT_DESCRIPTOR', f'\x7f{stem}_NULL_THUNK_DATA'
    text = dll.encode() + b'\0'
    text += bytes(len(text) % 2)
    out = {}

    def build(w):
        return {'d': w.add(head, 0, 1, 0, EXTERNAL), '2': w.add('.idata$2', IDATA, 1, 0, SECTION),
                '6': w.add('.idata$6', 0, 2, 0, STATIC), '4': w.add('.idata$4', IDATA, 0, 0, SECTION),
                '5': w.add('.idata$5', IDATA, 0, 0, SECTION), 'n': w.add(null, 0, 0, 0, EXTERNAL),
                't': w.add(last, 0, 0, 0, EXTERNAL)}
    out['head'] = _obj([('.idata$2', IDATA | 0x300000, bytes(20), [(12, '6', NB), (0, '4', NB), (16, '5', NB)]),
                        ('.idata$6', IDATA | 0x200000, text, [])], build, stamp)
    out['null'] = _obj([('.idata$3', IDATA | 0x300000, bytes(20), [])], lambda w: {'n': w.add(null, 0, 1, 0, EXTERNAL)}, stamp)
    out['last'] = _obj([('.idata$5', IDATA | 0x300000, bytes(4), []), ('.idata$4', IDATA | 0x300000, bytes(4), [])],
                       lambda w: {'t': w.add(last, 0, 1, 0, EXTERNAL)}, stamp)
    for lib, name, slot in im.imports():
        if lib != dll:
            continue
        symbol = next(s.name for s in im.symbols_at[slot] if s.name.startswith('__imp__'))
        # the form of the members of gtrtst32.lib in the toolchain, which has the same stamp
        value, relocs, data = bytes(4), [(0, 'h', NB)], b''
        if name[0] == '#':
            value, relocs = struct.pack('<I', 0x80000000 | int(name[1:])), []
        else:
            data = im.read(im.u32(slot), 2) + name.encode() + b'\0'
            data += bytes(len(data) % 2)

        def build(w):
            def own(section, number, size, relocs, of=0):
                return w.add(section, 0, number, 0, STATIC, struct.pack('<IHHIHB', size, relocs, 0, 0, of, 5 if of else 1))
            own('.text', 1, 6, 1)
            r = {'f': w.add(symbol[6:], 0, 1, 0x20, EXTERNAL)}
            own('.idata$5', 2, 4, len(relocs))
            r['i'] = w.add(symbol, 0, 2, 0, EXTERNAL)
            own('.idata$4', 3, 4, len(relocs), 2)
            if data:
                r['h'] = own('.idata$6', 4, len(data), 0, 2)
            w.add(head, 0, 0, 0, EXTERNAL)
            return r
        out[name.strip('#')] = _obj([('.text', 0x60201020, b'\xff\x25' + bytes(4), [(2, 'i', DIR32)]),
                                     ('.idata$5', IDATA | 0x301000, value, relocs),
                                     ('.idata$4', IDATA | 0x301000, value, relocs)] +
                                    ([('.idata$6', IDATA | 0x201000, data, [])] if data else []), build, stamp)
    return _archive(dll, list(out.values()))


def with_symbols(o):
    """The image, able to name an address."""
    o.image.symbols_at = o.names.at
    return o.image
