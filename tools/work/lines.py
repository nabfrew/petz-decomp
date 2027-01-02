"""Source lines of the parked functions: what the exe records against what ours has.

    python tools/work/lines.py                 the table of docs/source_lines.md, written again
    python tools/work/lines.py FILE NAME       the lines of ours that count, with their text; NAME: part of the name
    python tools/work/lines.py --groups        per file: how the matched functions agree

The exe records for each function how many line records the compiler made. Which lines they are is lost, so only
the number can be compared. One rule takes the layout out: a statement without braces under an `if`, `else`, `for`
or `while` may have stood on the line of that one; each such record of ours may drop out. So
  least   = ours without all of these; an exe below it has statements that we wrote out, or a macro
  above   = an exe above ours: layout cannot explain it, something is missing or was joined here
  between = layout can explain it. `near` says how the matched functions of the file that have such lines agree with
            us: if nearly all do, the difference is real all the same.
"""
import csv, multiprocessing, re, struct, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import compile as compiling, pecoff
from compare import Comparison
from original import original
from progress import object_number

ROOT = pecoff.ROOT
OPENS = re.compile(r'^(\} )?(else if|if|for|while) \(.*\)$|^(\} )?else$')


def records(raw, section):
    o = 20 + struct.unpack_from('<H', raw, 16)[0] + 40 * (section - 1)
    at, n = struct.unpack_from('<I', raw, o + 28)[0], struct.unpack_from('<H', raw, o + 34)[0]
    return [struct.unpack_from('<IH', raw, at + 6 * i) for i in range(n)]


def first_line(raw, symbol):
    """the line of the opening brace: from the .bf record of the function"""
    table = struct.unpack_from('<I', raw, 8)[0]
    bf = struct.unpack_from('<I', raw, table + 18 * (symbol + 1))[0]
    if raw[table + 18 * bf:table + 18 * bf + 3] != b'.bf':
        return None
    return struct.unpack_from('<H', raw, table + 18 * (bf + 1) + 4)[0]


def texts(path):
    return [re.sub(r'\s*//.*$', '', l).strip() for l in path.read_text('utf-8').split('\n')]


HEADERS = {}


def find_source(path, name, start):
    """the file whose line `start` opens the function: the source itself, or a header"""
    plain = re.match(r'\?{0,2}[0-9]?_?\$?(\w+)@', name)
    word = plain.group(1) if plain else name.lstrip('_?').split('@')[0]
    if not HEADERS:
        HEADERS.update({h: texts(h) for h in (ROOT / 'include').rglob('*.h')})
    for lines in [texts(path)] + list(HEADERS.values()):
        if start <= len(lines) and any(word in l for l in lines[max(0, start - 6):start]) and '{' in ''.join(lines[start - 1:start]):
            return lines
    return None


def layout(raw, function, path):
    """(records, text per record, how many of them may drop out)"""
    recs, start = records(raw, function.section.number), first_line(raw, function.symbol.index)
    src = find_source(path, function.name, start) if start else None
    if not src or any(start - 1 + l >= len(src) for _, l in recs):
        return recs, None, 0    # a header that was not found, or the wrong one
    out, free, seen = [], 0, set()
    for at, l in recs:
        k = start - 1 + l
        text = src[k] if l and k < len(src) else '(start)'
        drop = False
        if l:
            j, above = k - 1, ''
            while j > 0 and not src[j]:
                j -= 1
            above, depth = src[j], 0
            while j > 0 and above.count(')') > above.count('('):
                j -= 1
                above = src[j] + ' ' + above
            drop = bool(OPENS.match(above)) and text != '{'
            seen.add(l)
        free += drop
        out.append((at, l, text, drop))
    return recs, out, free


def table(f):
    path = ROOT / f
    r = compiling.build(path)
    c = Comparison(original(), r.object, object_number(compiling.relative(path)))
    out = {}
    for v in c.verdicts:
        if not (v.ours and v.theirs and v.theirs.record and v.ours.section.lines):
            continue
        _, lines, free = layout(r.data, v.ours, path)
        out[v.name] = (v.state == 'matched', v.ours.section.lines, v.theirs.record.aux.lines, free, lines is not None)
    return f, object_number(compiling.relative(path)), out


def parked():
    with open(ROOT / 'config/parked.csv', encoding='utf-8', newline='') as h:
        return list(csv.DictReader(h))


def all_tables():
    original()
    with multiprocessing.Pool(4) as p:
        return {f: (n, t) for f, n, t in p.imap_unordered(table, sorted({'src/' + r['file'] for r in parked()}))}


def near(t):
    """matched functions of a file with lines that layout moves: (how many have the recorded number, how many)"""
    k = [(o, x) for m, o, x, free, ok in t.values() if m and ok and free]
    return sum(o == x for o, x in k), len(k)


def rows(tables):
    for r in parked():
        n, t = tables['src/' + r['file']]
        x = t.get(r['function'])
        if not x:
            yield None, r, n, None, None
            continue
        _, ours, exe, free, ok = x
        same, of = near(t)
        kind = ('same' if ours == exe else 'above' if exe > ours else '?' if not ok else 'below' if exe < ours - free
                else 'real' if of >= 5 and same >= 0.9 * of else 'layout')
        yield kind, r, n, x, (same, of)


def short(name):
    m = re.match(r'\?(\w+)@(\w+)?@', name)
    if m:
        return f'{m.group(2)}::{m.group(1)}' if m.group(2) else m.group(1)
    return name.split('@@')[0]


def write():
    tables = all_tables()
    R = list(rows(tables))
    got = [r for r in R if r[0] not in (None, 'same')]
    got.sort(key=lambda r: (-abs(r[3][1] - r[3][2]), r[1]['function']))
    count = {k: sum(r[0] == k for r in R) for k in ('same', 'below', 'above', 'real', 'layout', '?', None)}
    out = ['# Source lines of the parked functions', '',
           'Made by `python tools/work/lines.py` (the rule is explained there); not written by hand.', '',
           f'{len(R)} parked: {count["same"]} have the recorded number, {count["below"]} have more than layout can explain (`below`), '
           f'{count["above"]} have fewer (`above`), {count["real"]} could be layout but the file\'s matched functions agree with ours (`real`), '
           f'{count["layout"]} can be layout, {count["?"]} are made from templates or macros and were not read, {count[None]} have no record.', '',
           '`least`: ours with every statement without braces on the line of its `if`. `near`: matched functions of the file with such lines '
           'that have the recorded number, of how many.', '',
           '| function | object | exe | ours | diff | % | least | near | kind |', '|---|--:|--:|--:|--:|--:|--:|--:|---|']
    for kind, r, n, (_, ours, exe, free, ok), (same, of) in got:
        out.append(f'| `{short(r["function"])}` | {n} | {exe} | {ours} | {ours - exe:+} | {100 * (ours - exe) / exe:+.0f} | {ours - free} | {same}/{of} | {kind} |')
    (ROOT / 'docs/source_lines.md').write_text('\n'.join(out) + '\n', 'utf-8', newline='\n')
    print('\n'.join(out[4:5] + out[8:]))


if __name__ == '__main__':
    if sys.argv[1:] == ['--groups']:
        for f, (n, t) in sorted(all_tables().items(), key=lambda x: x[1][0]):
            s, of = near(t)
            d = [o - x for m, o, x, free, ok in t.values() if m and ok and free]
            print(f'{n:4} {f:36} {s:4} of {of:4} agree; more in ours {sum(x > 0 for x in d)}, fewer {sum(x < 0 for x in d)}')
    elif len(sys.argv) == 3:
        path = ROOT / sys.argv[1]
        r = compiling.build(path)
        c = Comparison(original(), r.object, object_number(compiling.relative(path)))
        for v in c.verdicts:
            if v.ours and v.theirs and v.theirs.record and sys.argv[2] in v.name:
                _, lines, free = layout(r.data, v.ours, path)
                print(v.name, '| ours', v.ours.section.lines, '| exe', v.theirs.record.aux.lines, '| least', v.ours.section.lines - free)
                for at, l, text, drop in lines or []:
                    print(f'{at:5x} {l:4} {"-" if drop else " "} {text[:110]}')
    else:
        write()
