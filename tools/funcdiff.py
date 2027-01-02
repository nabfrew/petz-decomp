"""A readable difference between a compiled function and the original: both disassemblies side by
side with symbols, and a guess at the kind of difference. Used by `check.py FILE --diff NAME`."""
import difflib
import re

import disasm
from coff import DIR32
from compare import original_code
from original import COUNTED

REGS = re.compile(r'\b(e?[abcd]x|[abcd][lh]|e?[sd]i|ebp|bp)\b')
STACK = re.compile(r'\[(esp|ebp)( [+-] [0-9a-fx]+)?')
NUMBER = re.compile(r'(?<![\w@$?])(0x[0-9a-f]+|\d+)\b')
SYMBOL = re.compile(r'\{[^}]*\}')
TARGET = re.compile(r'@0x[0-9a-f]+|@\d+')


def our_fields(c, section, start, end):
    """{offset: text} like disasm.original_fields, for a compiled piece."""
    out = {}
    for r in section.relocs:
        if not start <= r.offset < end:
            continue
        mine = int.from_bytes(section.data[r.offset:r.offset + 4], 'little', signed=True)
        y = r.symbol
        if y.name == '__except_list':
            text = y.name
        elif y.section == section.number and y.cls not in (2, 3) or COUNTED.match(y.name) and y.section == section.number:
            text = f'@{y.value - start + mine:#x}'
        else:
            text = c.o.spelling(y.name) + (f'{mine:+#x}' if mine else '')
        out[r.offset - start] = text
    return out


def _table(section, start, end):
    """Where jump tables begin in our code: the lowest place that an indexed jump or load names."""
    code = section.data[start:end]
    at = [r.symbol.value - start for r in section.relocs if start <= r.offset < end and r.type == DIR32
          and r.symbol.section == section.number and r.symbol.name.startswith('$L')
          and r.symbol.value - start > r.offset - start and section.data[r.offset - 2:r.offset - 1] in (b'\x24', b'\x8a', b'\xff', b'\x04', b'\xb6')
          and r.offset - start + 4 < len(code)]
    return min(at, default=None)


def ours(c, f):
    code = f.data.rstrip(b'\x90')
    return disasm.lines(code, our_fields(c, f.section, f.start, f.end), _table(f.section, f.start, f.end))


def theirs(o, t):
    code = original_code(o, t)[:t.size]
    return disasm.lines(code, disasm.original_fields(o, t), t.table)


def _blind(text, *what):
    """The instruction with some of its details taken out."""
    if 'target' in what:
        text = TARGET.sub('@', text)
    if 'symbol' in what:
        text = SYMBOL.sub('{}', text)
    if 'stack' in what:
        text = STACK.sub('[S', text)
    if 'reg' in what:
        text = REGS.sub('R', text)
    if 'number' in what:
        text = SYMBOL.sub(lambda m: m[0].replace('0', 'o'), text)
        text = NUMBER.sub('N', text)
    return text


def kinds(a, b):
    """What kind of difference between two lists of instructions, most telling first."""
    A, B = [x[2] for x in a], [x[2] for x in b]
    if A == B:
        return []
    t = [_blind(x, 'target') for x in A], [_blind(x, 'target') for x in B]
    out = []
    if t[0] == t[1]:
        return ['only jump targets or the length of jumps']
    for name, what in (('only names or addends of symbols', ['symbol']), ('only numbers (constants or offsets)', ['number']),
                       ('only places on the stack: order or number of local variables', ['stack', 'number']),
                       ('only registers: another order of variables or expressions', ['reg']),
                       ('registers and numbers', ['reg', 'number', 'stack']),
                       ('registers, numbers and symbols', ['reg', 'number', 'stack', 'symbol'])):
        if [_blind(x, *what) for x in t[0]] == [_blind(x, *what) for x in t[1]]:
            return [name]
    if sorted(t[0]) == sorted(t[1]):
        return ['the same instructions in another order']
    every = ['target', 'reg', 'number', 'stack', 'symbol']
    x, y = [_blind(i, *every) for i in A], [_blind(i, *every) for i in B]
    if sorted(x) == sorted(y):
        out.append('the same kinds of instruction in another order')
    ops = lambda l: sorted(i.split()[0] for i in l)
    if ops(A) != ops(B):
        jumps = sum(i.startswith('j') for i in A), sum(i.startswith('j') for i in B)
        if jumps[0] != jumps[1]:
            out.append(f'another structure: {jumps[0]} jumps, original {jumps[1]}')
        calls = sum(i.startswith('call') for i in A), sum(i.startswith('call') for i in B)
        if calls[0] != calls[1]:
            out.append(f'{calls[0]} calls, original {calls[1]} (something inlined, or not)')
        out.append(f'other instructions ({len(A)}, original {len(B)})')
    frame = [next((i for i in l[:12] if i.startswith('sub esp')), 'none') for l in (A, B)]
    if frame[0] != frame[1]:
        out.append(f'size of the local variables: {frame[0]}, original {frame[1]}')
    return out or ['other operands']


def side_by_side(a, b, width=62):
    """Lines of text: `=` equal, `~` alike, `<` only ours, `>` only the original's."""
    def cut(s):
        return s if len(s) <= width else s[:width - 1] + '~'
    every = ['target', 'reg', 'number', 'stack', 'symbol']
    # pair by the full text first, then inside the gaps by the blinded text
    A, B = [_blind(x[2], 'target') for x in a], [_blind(x[2], 'target') for x in b]
    pairs = []
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, A, B, autojunk=False).get_opcodes():
        if tag == 'equal':
            pairs += [(i, j) for i, j in zip(range(i1, i2), range(j1, j2))]
            continue
        x, y = [_blind(A[i], *every) for i in range(i1, i2)], [_blind(B[j], *every) for j in range(j1, j2)]
        for tag2, k1, k2, l1, l2 in difflib.SequenceMatcher(None, x, y, autojunk=False).get_opcodes():
            if tag2 == 'equal':
                pairs += [(i1 + i, j1 + j) for i, j in zip(range(k1, k2), range(l1, l2))]
            else:
                n = max(k2 - k1, l2 - l1)
                pairs += [(i1 + k1 + q if q < k2 - k1 else None, j1 + l1 + q if q < l2 - l1 else None) for q in range(n)]
    out = []
    for i, j in pairs:
        l = f'{a[i][0]:4x} {a[i][2]}' if i is not None else ''
        r = f'{b[j][0]:4x} {b[j][2]}' if j is not None else ''
        mark = '<' if j is None else '>' if i is None else ' ' if a[i][2] == b[j][2] else \
            '.' if A[i] == B[j] else '~'
        out.append(f'{mark} {cut(l):{width}} | {cut(r)}'.rstrip())
    return out


def show(o, c, v, out=print):
    out(f'\n{v.name}: {v.state.upper()}')
    for p in v.problems:
        out(f'  {p.kind}: {p.text}')
    for n in v.notes:
        out(f'  note: {n}')
    if v.theirs is None:
        out('(no original to compare with; ours:)')
        for at, _, text in ours(c, v.ours):
            out(f'  {at:4x} {text}')
        return
    a, b = ours(c, v.ours), theirs(o, v.theirs)
    k = kinds(a, b)
    out('  kind of difference: ' + ('; '.join(k) if k else 'none in the code itself'))
    out('  marks: ~ changed, < only ours, > only the original, . only the jump target moved')
    out(f'  {"OURS":62} | ORIGINAL')
    for l in side_by_side(a, b):
        out(l)
    u, x = o.funclets_of.get(v.theirs.rva), c.c.funclets.get(v.ours.section.number)
    if any('exception part' in p.text or p.kind == 'exceptions' for p in v.problems) and (u or x):
        from objbytes import find_fields
        a = disasm.lines(x.data, our_fields(c, x, 0, x.size)) if x else []
        b = []
        if u:
            code = o.image.read(u.rva, u.end - u.rva)
            f = find_fields(code, u.rva, o.relocs, o.image.base)[0]
            b = disasm.lines(code, {q.offset: disasm.field_name(o, u.rva, u.end, q) for q in f})
        out('  exception part:')
        for l in side_by_side(a, b):
            out(l)
