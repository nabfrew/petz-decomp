"""What the `catch` blocks of a function catch, read from its exception tables: ours in the object file, theirs in the exe.

    catches.ours(c, f)      [[what, ...], ...]: one list for each `try`, in it one text for each `catch`
    catches.theirs(o, t)
    catches.notes(a, b)     lines for tools/jumps.py, none if both are the same

`catch (...)` in the place of `catch (ErrorType)` changes what the program does and not one byte of its code: in
`ScriptSprite::LoadDownloadedScripts` it stood in a row marked `works`.
"""
import re
import struct

MAGIC = 0x19930520
TYPE = re.compile(r'\?\?_R0(.+)@8$')


class Table:
    """The FuncInfo of Visual C++ 6.0: magic, states, unwind map, number of `try`, their table."""

    def __init__(self, number, address, name):
        self.number, self.address, self.name = number, address, name  # functions of a place

    def read(self, at):
        if self.number(at) != MAGIC:
            raise ValueError('no exception table where one should be')
        out = []
        for i in range(self.number(at, 12)):
            entry = self.address(at, 16), 20 * i  # from state, to state, highest, number of `catch`, their table
            handlers = self.address(entry[0], entry[1] + 16)
            out.append([self._one(handlers, 16 * k) for k in range(self.number(entry[0], entry[1] + 12))])
        return out

    def _one(self, at, k):  # kind, type, place of the object, code
        kind, what = self.number(at, k), self.name(at, k + 4)
        words = [w for bit, w in ((1, 'const'), (2, 'volatile'), (8, '&')) if kind & bit]
        return ' '.join([what or '...', *words])


def handler(code):
    """Where in an exception part the number of the table stands: `mov eax, TABLE / jmp __CxxFrameHandler` at its end."""
    end = len(code.rstrip(b'\x90\xcc'))
    for end in range(end, min(end + 4, len(code)) + 1):  # the last bytes of the jump can be 0x90 or 0xcc themselves
        if end >= 10 and code[end - 10] == 0xb8 and code[end - 5] == 0xe9:
            return end - 9
    return None


def ours(c, f):
    c = c.c  # the object file of the Comparison
    x = c.funclets.get(f.section.number)
    at = x and handler(x.data)
    r = at and next((r for r in x.relocs if r.offset == at), None)
    if not r:
        return []

    def pointer(place, k):
        s, start = place
        return next((r for r in s.relocs if r.offset == start + k), None)

    def number(place, k=0):
        s, start = place
        return struct.unpack_from('<I', s.data, start + k)[0]

    def address(place, k):
        r = pointer(place, k)
        return c.sections[r.symbol.section - 1], r.symbol.value + number(place, k)

    def name(place, k):
        r = pointer(place, k)
        return r and TYPE.sub(r'\1', r.symbol.name)
    return Table(number, address, name).read((c.sections[r.symbol.section - 1], r.symbol.value))


def theirs(o, t):
    u, image = o.funclets_of.get(t.rva), o.image
    code = u and image.read(u.rva, u.end - u.rva)
    at = code and handler(code)
    if not at:
        return []

    def number(rva, k=0):
        return struct.unpack('<I', image.read(rva + k, 4))[0]

    def name(rva, k):
        what = number(rva, k)
        return what and image.read(what - image.base + 8, 200).split(b'\0')[0].decode('latin-1').lstrip('.')
    return Table(number, lambda rva, k: number(rva, k) - image.base, name).read(struct.unpack_from('<I', code, at)[0] - image.base)


def notes(a, b):
    if a == b:
        return []
    say = lambda x: '; '.join(f'try {i + 1}: ' + ', '.join(f'catch ({w})' for w in what) for i, what in enumerate(x)) or 'no try'
    return [f'CATCH     ours     {say(a)}', f'CATCH     original {say(b)}']
