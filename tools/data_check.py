"""The data of all objects against the original's: constants, tables, texts, values at the start, virtual tables.
A function can match, and count as working, over a table that holds other numbers.

    python tools/data_check.py             what is wrong, one line for each; exit 1 if something has no row in config/data_wrong.csv
    python tools/data_check.py --all       also what is missing, too much, at another place or without a certain owner
    python tools/data_check.py 71 152      only these objects, with everything

What is looked at, beside what tools/compare.py does with the data that has a name:
  - size: behind the end of ours the original has something before its next name ("too short"; also for data that is
    zero at the start, where a gap of more than 8 bytes is meant), or ours extends beyond the next name by more
    than the possible alignment padding ("too long")
  - what a function that differs refers to: each constant, text and nameless table of ours has to be among those that
    the original's function, or one that it calls, refers to. Those of a matched function are compared with the function.
A number in a name that the compiler counted ($T12, $SG12) can be the original's by chance; such a piece is judged
by what refers to it and not by its name.
config/data_wrong.csv: the exceptions, each with a reason. A row for something that is right now fails too.
"""
import argparse
import bisect
import collections
import csv
import struct
import sys

from coff import BSS, DIR32
from compare import ABSENT, CONTENT, DIFFERS, EXTRA, PLACE, UNDECIDED, Comparison
from original import COUNTED
from pecoff import ROOT

SIZE, LONG, USED = 'too short', 'too long', 'used by a function that differs'
WRONG = (CONTENT, SIZE, LONG, USED)  # what has to be right or have a row
TABLE = ROOT / 'config' / 'data_wrong.csv'

Finding = collections.namedtuple('Finding', 'obj kind name text')


def sizes(o, c):
    """Named data that ends too early or runs into the next symbol."""
    starts = o.data_starts = getattr(o, 'data_starts', None) or sorted({a for v in o.data_named.values() for a in v})
    for s, y, rva in c.placed:
        if COUNTED.match(y.name):
            continue
        end = rva + min([z.value for z in s.symbols if z.value > y.value] + [s.size]) - y.value
        i = bisect.bisect_right(starts, rva)
        sec = o.image.section_of(rva)
        after = min(starts[i] if i < len(starts) else sec.rva + sec.vsize, sec.rva + sec.vsize)
        if after - end >= 4 and after - sec.rva <= sec.rawsize:
            last = struct.unpack('<I', o.image.read(after - 4, 4))[0] - o.image.base
            if any(n.startswith('??_R4') for n in o.symbol_names(last)):
                after -= 4  # it stands before the name of each virtual table
        # Ours may include the filling before its next name, which is less than the alignment of the section (4 or 8 in
        # all of ours; with 22,456 names on 2027-01-02 never more than 4 bytes).
        # A longer zero-filled variable can pass the content check even across several neighbours.
        if end - after >= 1 << max((s.flags >> 20 & 15) - 1, 0):
            yield Finding(c.obj, LONG, y.name, f'{end - rva} bytes including padding, only {after - rva} up to the next name')
        if after <= end:
            continue
        rest = b'' if end - sec.rva >= sec.rawsize else o.image.read(end, min(after, sec.rva + sec.rawsize) - end)
        if rest.strip(b'\0') or after - end > 8:
            yield Finding(c.obj, SIZE, y.name, f'{end - rva} bytes, then {after - end} more up to the next name'
                          + (', not all zero' if rest.strip(b'\0') else ', all zero'))


def targets(o, f, steps=3):
    """What an original function refers to outside the code, and what those it calls refer to: ours may have them in place."""
    out, now, seen = set(), [f], {f.rva}
    for _ in range(steps + 1):
        calls = []
        for g in now:
            for x in g.fields:
                if x.kind == 'abs' and not o.in_text(x.target):
                    out.add(x.target)
                elif x.kind == 'rel' and x.target not in seen:
                    seen.add(x.target)
                    if x.target in o.by_rva:
                        calls.append(o.by_rva[x.target])
        now = calls
    return out


def used(o, c):
    """Constants of a function that differs which the original has neither there nor in what it calls."""
    for v in c.verdicts:
        if v.state != DIFFERS or not v.theirs:
            continue
        theirs = targets(o, v.theirs)
        names = {n for a in theirs for n in o.symbol_names(a)}
        for r in v.ours.relocs:
            y = r.symbol
            if r.type != DIR32 or y.section <= 0 or y.is_function:
                continue
            s = c.c.sections[y.section - 1]
            if s.code or s.name.startswith('.text'):
                continue
            if COUNTED.match(y.name):
                if s.flags & BSS or any(c.table(s, y, a, set()) is None for a in theirs):
                    continue
                yield Finding(c.obj, USED, v.name, f'{y.name}: nothing the original refers to there has its content')
            elif y.name.startswith(('??_C@', '__real@')) and y.name not in names:
                yield Finding(c.obj, USED, v.name, f'{y.name}: the original does not refer to it there')


def survey(o, c):
    """[Finding] for one Comparison."""
    out = [Finding(c.obj, p.kind, p.name, p.text.removeprefix(f'data {p.name}: '))
           for p in c.data_problems(o.owed_data(c.obj)) if not p.counted]
    return out + list(dict.fromkeys(sizes(o, c))) + list(dict.fromkeys(used(o, c)))


def excused(table=TABLE):
    """{(object, kind, name): reason}"""
    with open(table, newline='', encoding='utf-8') as h:
        rows = list(csv.DictReader(h))
    out = {(int(r['obj']), r['kind'], r['name']): r['reason'] for r in rows}
    if len(out) != len(rows) or not all(w.strip() for w in out.values()) or any(k[1] not in WRONG for k in out):
        raise SystemExit(f'{table}: a row twice, without a reason or of an unknown kind')
    return out


def judge(found, allowed):
    """(new ones, rows that are no longer needed)"""
    wrong = [f for f in found if f.kind in WRONG]
    return [f for f in wrong if f[:3] not in allowed], sorted(set(allowed) - {f[:3] for f in wrong})


def main():
    import progress
    from check import object_number
    from compile import relative, sources
    from original import original
    from toolchain import toolchain
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('objects', nargs='*', type=int)
    ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    o = original()
    paths = [p for p in sources() if not a.objects or object_number(relative(p)) in a.objects]
    if len(paths) < len(set(a.objects)):
        ap.error('no source file for one of these objects')
    found = []
    for r in progress.compile_all(paths, False, toolchain()):
        if isinstance(r, str) or not r.ok:
            print('not compiled:', r if isinstance(r, str) else r.rel)
            return 1
        found += survey(o, Comparison(o, r.object, object_number(r.rel)))
    allowed = {k: w for k, w in excused().items() if not a.objects or k[0] in a.objects}
    new, old = judge(found, allowed)
    for f in found:
        if a.all or a.objects or f in new:
            print(f'{f.obj:4} {f.kind}: {f.name}: {f.text}' + (f'  [excused: {allowed[f[:3]]}]' if f[:3] in allowed else ''))
    for k in old:
        print('NOT NEEDED any more in config/data_wrong.csv:', *k)
    n = collections.Counter(f.kind for f in found)
    print(', '.join(f'{n[k]} {k}' for k in (*WRONG, ABSENT, EXTRA, PLACE, UNDECIDED)) + f'; {len(new)} without a row')
    return int(bool(new or old))


if __name__ == '__main__':
    sys.exit(main())
