"""Disassembly of the original with symbols, one function or a whole object.

    python tools/disasm.py NAME|0xADDRESS|part-of-a-name [--obj N] [--list]
"""
import argparse
import re
import sys

import capstone

from objbytes import find_fields

_md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
NUM = re.compile(r'- 0x[0-9a-f]+|0x[0-9a-f]+|\b\d+\b')


def lines(code, fields, table=None):
    """[(offset, size, text)]. `fields`: {offset: text to show for that relocated field}.
    From `table` on the bytes are shown as 4-byte entries."""
    out, pos, end = [], 0, len(code) if table is None else min(table, len(code))
    while pos < end:
        for at, size, op, args in _md.disasm_lite(code[pos:end], pos):
            pos = at + size
            hits = [o for o in range(at + 1, pos - 3) if o in fields]
            for hit in hits:
                raw = int.from_bytes(code[hit:hit + 4], 'little')
                shown = raw if code[at] not in (0xe8, 0xe9) and not (code[at] == 0x0f and code[at + 1] & 0xf0 == 0x80) \
                    else (raw + pos) & 0xffffffff
                forms = {hex(shown), str(shown), '- ' + hex((-shown) & 0xffffffff)}
                m = [k for k in NUM.finditer(args) if k.group() in forms and '{' not in args[:k.start()].rpartition('}')[2]]
                if m:  # of two fields (`mov [a], b`) the first is the address, the second the value
                    k = m[0] if len(hits) > 1 and hit == hits[0] else m[-1]
                    args = args[:k.start()] + '{' + fields[hit] + '}' + args[k.end():]
                else:
                    args += '   ; {' + fields[hit] + '}'
            if hits:
                pass
            elif op.startswith('j') and args.startswith('0x') or op.startswith('j') and args.isdigit():
                args = '@' + args
            out.append((at, size, f'{op} {args}'.strip()))
        if pos < end:
            if not out or out[-1][0] + out[-1][1] <= pos:
                out.append((pos, 1, f'db {code[pos]:#04x}'))
            pos += 1
    for p in range(end, len(code), 4):
        if p not in fields:  # byte tables and filling
            out.append((p, len(code[p:p + 4]), 'db ' + ' '.join(f'{b:02x}' for b in code[p:p + 4])))
        else:
            out.append((p, 4, 'dd {' + fields[p] + '}'))
    return out


def original_fields(o, f):
    """{offset: symbol+addend} of an original function; labels inside it as @offset."""
    out = {}
    for i, x in enumerate(f.fields):
        add = f.addends[i] if f.addends else None
        out[x.offset] = field_name(o, f.rva, f.end, x, add)
    return out


def field_name(o, lo, hi, x, add=None):
    if x.kind == 'seh':
        return '__except_list'
    if x.kind == 'abs' and lo <= x.target < hi:
        return f'@{x.target - lo:#x}'
    if add is None:
        return o.label(x.target)
    name = o.symbol_names(x.target - add)
    return (name[0] if name else f'0x{o.image.base + x.target - add:08X}') + (f'{add:+#x}' if add else '')


def show(o, f, out=print):
    b = o.image.base
    r = f.record.aux if f.record else None
    out(f'{f.name}\n  0x{b + f.rva:08X}-0x{b + f.end:08X}  object {f.obj}, {f.kind}, {f.size} bytes'
        + (f', {r.lines} source lines, checksum {r.checksum:08x} ({f.how})' if r else ', no checksum')
        + (', static' if f.static else '') + (', shared ("any")' if r and r.selection == 2 else ''))
    for at, _, text in lines(o.image.read(f.rva, f.size), original_fields(o, f), f.table):
        out(f'  {at:5x}  {text}')
    u = o.funclets_of.get(f.rva)
    if u:
        code = o.image.read(u.rva, u.end - u.rva)
        fields = find_fields(code, u.rva, o.relocs, b)[0]
        out('  exception part:')
        for at, _, text in lines(code, {x.offset: field_name(o, u.rva, u.end, x) for x in fields}):
            out(f'  {at:5x}  {text}')


def main():
    from original import original
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('what', nargs='?', default='')
    ap.add_argument('--obj', type=int)
    ap.add_argument('--list', action='store_true', help='only names, sizes and line counts')
    a = ap.parse_args()
    o = original()
    hits = o.find(a.what, a.obj)
    if not hits:
        sys.exit('no such function')
    for f in hits:
        if a.list or len(hits) > 20 and a.what:
            print(f'0x{o.image.base + f.rva:08X} {f.obj:4} {f.kind:7}{f.size:6} '
                  f'{f.record.aux.lines if f.record else "-":>4} {f.name}')
        else:
            show(o, f)


if __name__ == '__main__':
    main()
