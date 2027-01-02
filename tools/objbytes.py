"""Undo the linker for one function: find its relocated fields and put the addends back, so that
the section is again as the compiler wrote it; the recorded checksum then proves it.

Which fields of a linked function were relocated:
  abs   the .reloc table lists them (32-bit addresses)
  rel   call / jmp / jcc whose target lies outside the function
  seh   the zero in `fs:[0]`: relocated against the absolute symbol __except_list = 0
In the object file a field holds only its addend: 0 for rel and seh, and for abs the distance from
the named symbol to the address meant.
"""
import bisect
import collections
import itertools

import capstone

from pecoff import section_crc

Field = collections.namedtuple('Field', 'offset kind target')  # target: rva (0 for seh)

_md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def guess_relocs(code, rva, base, size):
    """For a file without .reloc (Publisher.exe): every instruction field, and every table entry,
    that reads as an address inside the image. The checksum decides whether that was right."""
    end, table, out = len(code), len(code), []
    lo, hi = base + 0x1000, base + size
    for at, n, _, _ in _md.disasm_lite(code, 0):
        if at >= table:
            break
        for o in range(at + 1, at + n - 3):
            v = int.from_bytes(code[o:o + 4], 'little')
            if lo <= v < hi and code[at] not in (0xe8, 0xe9):
                out.append(rva + o)
                if n >= 6 and at < v - base - rva < table:
                    table = v - base - rva
                break
    for o in range(table, end - 3, 4):
        if not rva <= int.from_bytes(code[o:o + 4], 'little') - base < rva + end:
            break
        out.append(rva + o)
    return out


def find_fields(code, rva, relocs, base):
    """[Field] sorted by offset, and the offset where tables begin (len(code) if none).
    `relocs`: sorted RVAs from .reloc."""
    end = len(code)
    sites = relocs[bisect.bisect_left(relocs, rva):bisect.bisect_left(relocs, rva + end)]
    fields = [Field(s - rva, 'abs', int.from_bytes(code[s - rva:s - rva + 4], 'little') - base) for s in sites]
    by_off = {f.offset: f for f in fields}
    pos = 0
    table = end
    while pos < table:
        for at, size, _, op in _md.disasm_lite(code[pos:table], pos):
            if at >= table:
                break
            pos = at + size
            if size < 5:  # no room for an address
                continue
            b = code[at:pos]
            # a reference to a later place in this function that is not a jump: a table
            for o in range(at + 1, pos - 3) if by_off and size >= 6 else ():
                f = by_off.get(o)
                if f and at < f.target - rva < table:
                    table = f.target - rva
            if (size == 5 and b[0] in (0xe8, 0xe9)) or (size == 6 and b[0] == 0x0f and b[1] & 0xf0 == 0x80):
                t = pos + int.from_bytes(b[-4:], 'little', signed=True)
                if not 0 < t < end:  # a call to the function's own start is relocated too
                    fields.append(Field(pos - 4, 'rel', t + rva))
            elif b[0] == 0x64 and size >= 6 and b[-4:] == b'\0\0\0\0':
                fields.append(Field(pos - 4, 'seh', 0))
        else:
            if pos < table:  # not decodable: step over
                pos += 1
                continue
        break
    return sorted(fields), table


def rebuild(code, fields, addends):
    """The section with each field replaced by its addend."""
    b = bytearray(code)
    for f, a in zip(fields, addends):
        b[f.offset:f.offset + 4] = (a & 0xffffffff).to_bytes(4, 'little')
    return bytes(b)


def _weight(xor, after):
    """What changing a field by `xor` does to the checksum, `after` bytes following the field
    (the checksum is linear: start 0, no inversion)."""
    return section_crc((xor & 0xffffffff).to_bytes(4, 'little') + bytes(after))


def _solve(weight, after):
    """The xor for a field with `after` bytes behind it that changes the checksum by `weight`."""
    rows = []  # (weight, xor), one per leading bit
    for i in range(32):
        w, x = _weight(1 << i, after), 1 << i
        for rw, rx in rows:
            if w ^ rw < w:
                w, x = w ^ rw, x ^ rx
        rows.append((w, x))
        rows.sort(reverse=True)
    x = 0
    for rw, rx in rows:
        if weight ^ rw < weight:
            weight, x = weight ^ rw, x ^ rx
    return x


def restore(code, fields, checksum, names, in_text, max_changes=2):
    """Find the addends. Returns (addends, how, tried) or (None, 'open', tried).

    The rule, tried first and alone (how = 'rule'): 0 for rel, seh and everything that points into
    .text; else the distance to the nearest named address at or below the target.
    If that fails (how = 'searched-N', N at most 2): N fields, or N sets of fields with the same nearest name,
    are counted from another name close by: up to 8 further down, or the next 2 above (a pointer
    before the start). If all fields name the same data address, the table they index may be
    farther away (searched-table). `tried` is the number of combinations, so tried / 2**32 bounds the chance
    of a false fit.
    """
    n = len(code)
    addends = [0 if f.kind != 'abs' or in_text(f.target) else f.target - names.below(f.target) for f in fields]
    want = section_crc(rebuild(code, fields, addends)) ^ checksum
    if want == 0:
        return addends, 'rule', 1
    moves = {}  # weight -> {field number: new addend}
    sets = collections.defaultdict(list)
    for i, f in enumerate(fields):
        if f.kind == 'abs' and not in_text(f.target):
            sets[names.below(f.target)].append(i)
    for below, members in sets.items():
        k = bisect.bisect_left(names.addr, below)
        for other in names.addr[max(k - 8, 0):k] + names.addr[k + 1:k + 3]:
            for part in [members] + ([[i] for i in members] if len(members) > 1 else []):
                new = {i: fields[i].target - other for i in part}
                w = 0
                for i in part:
                    w ^= _weight(new[i] ^ addends[i], n - fields[i].offset - 4)
                moves.setdefault(w, new)
    tried = 1
    weights = list(moves)
    for count in range(1, max_changes + 1):
        for combo in itertools.combinations(weights, count - 1):
            rest = want
            for w in combo:
                rest ^= w
            tried += len(weights)
            if rest in moves and rest not in combo:
                out = list(addends)
                for w in combo + (rest,):
                    for i, v in moves[w].items():
                        out[i] = v
                if section_crc(rebuild(code, fields, out)) == checksum:
                    return out, f'searched-{count}', tried
    # Loops over several arrays laid end to end: `cmp reg, <end of array>` names the array before.
    ends = [i for i, f in enumerate(fields) if f.kind == 'abs' and not in_text(f.target) and
            (code[f.offset - 1] == 0x3d or code[f.offset - 2] == 0x81 and 0xf8 <= code[f.offset - 1])]
    choices = []
    for i in ends[:8]:
        k = bisect.bisect_left(names.addr, names.below(fields[i].target))
        choices.append([addends[i]] + [fields[i].target - a for a in names.addr[max(k - 3, 0):k][::-1]])
    for pick in itertools.product(*choices):
        tried += 1 + len(moves)
        w = 0
        for i, v in zip(ends, pick):
            w ^= _weight(v ^ addends[i], n - fields[i].offset - 4)
        if w == want or want ^ w in moves:  # the ends alone, or with one more change
            more = moves[want ^ w] if w != want else {}
            out = list(addends)
            for i, v in list(zip(ends, pick)) + list(more.items()):
                out[i] = v
            if section_crc(rebuild(code, fields, out)) == checksum:
                return out, 'searched-ends', tried
    # One field with any addend: the checksum gives it, and target - addend must have a name.
    for i, f in enumerate(fields):
        if f.kind == 'abs':
            v = (addends[i] ^ _solve(want, n - f.offset - 4)) & 0xffffffff
            v -= (v >> 31) << 32
            tried += len(names.addr)
            if abs(v) < 0x10000 and f.target - v in names.at:
                return addends[:i] + [v] + addends[i + 1:], 'solved', tried
    # Several uses of one indexed table, as in Sheepdog.dog. Try one common addend,
    # with the same limit as for a single field. Require a unique named address.
    if len(fields) > 1 and sets and all(f.kind == 'abs' and f.target == fields[0].target for f in fields):
        target = fields[0].target
        found = None
        for address in names.addr:
            if abs(target - address) >= 0x10000:
                continue
            out = [target - address] * len(fields)
            tried += 1
            if section_crc(rebuild(code, fields, out)) == checksum:
                if found is not None:
                    return None, 'open', tried
                found = out
        if found is not None:
            return found, 'searched-table', tried
    return None, 'open', tried
