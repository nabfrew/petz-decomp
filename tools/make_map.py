"""Make everything in docs/map/ again from the player's game files, and build/map/relocs.csv
(large, not committed). About 10 seconds, one process.

    python tools/make_map.py            write
    python tools/make_map.py --check    only compare with what is there; exit 1 on a difference
    python tools/make_map.py --no-dlls  leave out modules.csv
"""
import argparse
import collections
import csv
import hashlib
import io
import re
import sys

from model import Model, data_owners, holders, symbol_class
from objbytes import find_fields, guess_relocs, restore
from pecoff import EXE, EXE_SHA1, ROOT, SELECTION, Image, SymbolIndex, game_dir, section_records

SOURCE = re.compile(r'[A-Z]:\\.*\\([^\\]+\.(?:cpp|c|h))$', re.I)


def ranges(numbers):
    """[1, 2, 3, 7] -> '1-3 7'"""
    out = []
    for n in numbers:
        if out and out[-1][1] == n - 1:
            out[-1][1] = n
        else:
            out.append([n, n])
    return ' '.join(str(a) if a == b else f'{a}-{b}' for a, b in out)


def x(v):
    return f'0x{v:08X}'


def source_files(m):
    """{object number: (run, file, certainty, reason)}: path strings used by functions that are not
    inline are proof; the rest is judged by hand in tools/source_names.csv."""
    im = m.image
    paths = {}
    for a, syms in m.names.at.items():
        if syms[0].name.startswith('??_C@') and im.section_of(a).name == '.data':
            hit = SOURCE.match(im.cstr(a))
            if hit:
                paths[a] = hit
    out = {}
    for f in m.functions:
        if f.record and f.record.aux.selection == 1:
            for i, field in enumerate(f.fields):
                p = paths.get(field.target)
                if p and not p[1].lower().endswith('.h'):
                    if out.setdefault(f.obj, p[0]) != p[0]:
                        raise ValueError(f'object {f.obj} names two source files')
    out = {o: (p.split('\\')[-2], p.split('\\')[-1], 'proven', f'its code holds the path {p}') for o, p in out.items()}
    with open(ROOT / 'tools' / 'source_names.csv', newline='') as h:
        for r in csv.DictReader(h):
            if int(r['obj']) in out:
                raise ValueError(f'source_names.csv: object {r["obj"]} is proven already')
            out[int(r['obj'])] = r['run'], r['file'], r['certainty'], r['reason']
    if sorted(out) != [o.number for o in m.objects]:
        raise ValueError('source_names.csv does not cover all objects')
    return out


def objects_table(m, data):
    src = source_files(m)
    b = m.image.base
    at = collections.defaultdict(lambda: collections.defaultdict(list))
    for a, kind, lo, hi, best, how, name in data:
        if best:
            at[best][kind].append(a)
    rows = []
    for o in m.objects:
        rec = [f for f in o.functions if f.record]
        nodup = [f for f in rec if f.record.aux.selection == 1]
        classes = collections.Counter(symbol_class(f.name) for f in nodup)
        span = [f'{x(b + min(v))}-{x(b + max(v))}' if (v := at[o.number][k]) else ''
                for k in ('rdata', 'rtti', 'xdata', 'data', 'bss')]
        rows.append([o.number, o.group, x(b + o.lo), x(b + o.hi), len(nodup), len(rec) - len(nodup),
                     sum(f.kind == 'made' for f in o.functions), sum(f.kind == 'init' for f in o.functions),
                     len(o.funclets), sum(f.record.aux.length for f in rec), sum(f.record.aux.lines for f in rec),
                     sum(f.record.aux.relocs for f in rec), *span,
                     ' '.join(f'{c}:{n}' for c, n in classes.most_common(4)), *src[o.number]])
    return ('obj group text_from text_to nodup any made init funclets bytes lines relocs rdata rtti xdata data bss '
            'main_names run file certainty reason').split(), rows


def functions_table(m):
    b = m.image.base
    rows = []
    for f in m.functions:
        r = f.record.aux if f.record else None
        rows.append([x(b + f.rva), x(b + f.end), f.size, f.obj or '', f.kind,
                     *([SELECTION[r.selection], r.lines, r.relocs, f'{r.checksum:08x}', f.how] if r else [''] * 5),
                     'static' if f.static or f.kind == 'init' else '', f.name])
    return 'addr end size obj kind selection lines relocs checksum proof scope name'.split(), rows


def funclets_table(m):
    b = m.image.base
    return ('addr end obj parent funcinfo unwind_states try_blocks parent_name'.split(),
            [[x(b + u.rva), x(b + u.end), u.parent.obj, x(b + u.parent.rva), x(b + u.info), u.states, u.tries,
              u.parent.name] for u in m.funclets])


def statics_table(m):
    """What the symbol table kept from the OBJECT files about static functions."""
    return ('addr obj size line_numbers_at bf_symbol next_bf_symbol name'.split(),
            [[x(m.image.base + f.rva), f.obj, f.static.aux.size, f.static.aux.lines_offset, f.static.aux.bf_index,
              f.static.aux.next_index, f.name] for f in m.functions if f.static])


def any_table(m):
    exported = set(m.image.exports().values())
    rows = []
    have = holders(m)
    for f in m.functions:
        if f.rva in have:
            # The linker takes the first copy. The compiler can make a helper and then not use it
            # (two cases), so only a holder BEFORE the owner is impossible for those.
            if min(have[f.rva], default=f.obj) < f.obj or f.record and f.obj not in have[f.rva]:
                raise ValueError(f'{f.name}: in object {f.obj}, but held by {sorted(have[f.rva])}')
            others = sorted(have[f.rva] - {f.obj})
            use = 'code' if f.obj in m.users.get(f.rva, ()) else 'table' if f.obj in have[f.rva] else 'none'
            rows.append([x(m.image.base + f.rva), f.obj, f.kind, use, 'yes' if f.rva in exported else 'no',
                         len(others), ranges(others), f.name])
    return 'addr obj kind used_by exported n_others others name'.split(), rows


def data_table(m, data):
    return ('addr kind first last obj how name'.split(),
            [[x(m.image.base + a), kind, lo if kind != 'rtti' else '', hi if kind != 'rtti' else '', best, how, name]
             for a, kind, lo, hi, best, how, name in data])


def text_table(m):
    """Every byte of .text in one category; the sum is checked."""
    c = collections.OrderedDict()

    def add(what, recorded, n, pieces=1):
        t = c.setdefault((what, recorded), [0, 0])
        t[0] += pieces
        t[1] += n
    label = {'record': 'functions', 'made': 'compiler-made functions (no source line)',
             'init': 'static initialisers _$E', 'crt': 'runtime library code', 'thunk': 'import jumps'}
    pos = m.text.rva
    for f in m.functions:
        if f.rva != pos:
            raise ValueError(f'hole in .text at {pos:#x}')
        in_record = 'yes' if f.record else 'no'
        add(label[f.kind], in_record, f.size)
        add(label[f.kind] + ': padding', in_record, f.end - f.rva - f.size, 0)
        pos = f.end
    for u in m.funclets:
        gap = u.rva - pos
        if not 0 <= gap < 16 or m.image.read(pos, gap).strip(b'\xcc'):
            raise ValueError(f'hole between funclets at {pos:#x}')
        add('exception funclets: padding', 'no', gap, 0)
        add('exception funclets: unwind steps', 'no', u.end - u.rva - 10, u.states)
        add('exception funclets: handler stubs', 'no', 10)
        pos = u.end
    if pos != m.text_end:
        raise ValueError(f'.text ends at {m.text_end:#x}, accounted for up to {pos:#x}')
    rows = [[k, r, n, b] for (k, r), (n, b) in c.items()]
    for r in ('yes', 'no'):
        rows.append(['TOTAL', r, '', sum(row[3] for row in rows if row[1] == r and row[0] != 'TOTAL')])
    rows.append(['TOTAL .text', '', '', m.text.vsize])
    if rows[-3][3] + rows[-2][3] != m.text.vsize:
        raise ValueError('.text does not add up')
    return 'category in_record pieces bytes'.split(), rows


def relocs_table(m):
    """Every relocated field of every function: what it named in the object file, and the addend."""
    b = m.image.base
    rows = []
    for f in m.functions:
        for i, field in enumerate(f.fields):
            if field.kind == 'seh':
                sym, add = '__except_list', 0
            else:
                add = f.addends[i] if f.addends else 0 if field.kind == 'rel' or m.in_text(field.target) else \
                    field.target - m.names.below(field.target)
                a = field.target - add
                sym = m.names.at[a][0].name if a in m.names.at else x(b + a)
            rows.append([x(b + f.rva), field.offset, field.kind, sym, add, f.how or 'unproven'])
    return 'function offset kind symbol addend proof'.split(), rows


def modules_table(root):
    """The section records of every distinct module that has symbols."""
    seen, rows = {}, []
    for p in sorted(root.rglob('*'), key=lambda p: p.relative_to(root).as_posix().lower()):
        if not p.is_file():
            continue
        with open(p, 'rb') as h:
            if h.read(2) != b'MZ':
                continue
        sha = hashlib.sha1(p.read_bytes()).hexdigest()
        if sha in seen:
            continue
        seen[sha] = p
        try:
            im = Image(p)
        except ValueError:
            continue  # 16-bit setup files and a driver
        syms = im.symbols()
        if not syms:
            continue
        rec = section_records(syms)
        relocs, names = im.relocs(), SymbolIndex(syms)
        text = im.section('.text')
        how = collections.Counter()
        for r in rec:
            code = im.read(r.value, r.aux.length)
            sites = relocs if im.has_relocs else guess_relocs(code, r.value, im.base, im.size)
            fields, _ = find_fields(code, r.value, sites, im.base)
            if len(fields) != r.aux.relocs:
                how['open'] += 1
                continue
            h = restore(code, fields, r.aux.checksum, names, lambda a: text.rva <= a < text.rva + text.vsize)[1]
            how[h if h in ('rule', 'open') else 'searched'] += 1
        group = p.suffix.lower() if p.suffix.lower() != '.exe' else p.name
        rows.append([p.relative_to(root).as_posix(), group, text.vsize, len(rec), sum(r.aux.length for r in rec),
                     sum(r.aux.selection == 2 for r in rec), sum(r.aux.lines for r in rec),
                     sum(r.aux.relocs == 0 for r in rec), how['rule'], how['searched'], how['open']])
    return ('file group text records record_bytes any lines without_relocs proven_rule proven_searched open').split(), rows


def groups_table(rows):
    """modules.csv summed per kind of file."""
    t = collections.OrderedDict()
    for r in rows:
        s = t.setdefault(r[1], [0] * 10)
        s[0] += 1
        for i, v in enumerate(r[2:], 1):
            s[i] += v
    return ('group files text records record_bytes any lines without_relocs proven_rule proven_searched open'.split(),
            [[k, *v] for k, v in t.items()])


def as_csv(table):
    h = io.StringIO()
    w = csv.writer(h, lineterminator='\n')
    w.writerow(table[0])
    w.writerows(table[1])
    return h.getvalue()


def make(root, dlls=True):
    image = Image(root / EXE)
    if hashlib.sha1(image.data).hexdigest() != EXE_SHA1:
        raise SystemExit(f'{image.path}: not the known Petz 4.exe')
    m = Model(image)
    data = data_owners(m)
    out = {'docs/map/objects.csv': objects_table(m, data), 'docs/map/functions.csv': functions_table(m),
           'docs/map/funclets.csv': funclets_table(m), 'docs/map/statics.csv': statics_table(m),
           'docs/map/any.csv': any_table(m),
           'docs/map/data.csv': data_table(m, data), 'docs/map/text.csv': text_table(m),
           'build/map/relocs.csv': relocs_table(m)}
    if dlls:
        out['docs/map/modules.csv'] = modules_table(root)
        out['docs/map/module_groups.csv'] = groups_table(out['docs/map/modules.csv'][1])
    return m, {k: as_csv(v) for k, v in out.items()}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--check', action='store_true')
    ap.add_argument('--no-dlls', action='store_true')
    args = ap.parse_args()
    m, files = make(game_dir(), not args.no_dlls)
    bad = 0
    for name, text in files.items():
        p = ROOT / name
        if args.check:
            if name.startswith('build/'):
                continue
            same = p.is_file() and p.read_bytes().replace(b'\r\n', b'\n') == text.encode()
            bad += not same
            print('same     ' if same else 'DIFFERENT', name)
        else:
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_bytes(text.encode())
            print(f'{text.count(chr(10)) - 1:7} rows  {name}')
    how = collections.Counter(f.how for f in m.functions if f.record)
    print('section checksums:', ', '.join(f'{k} {v}' for k, v in how.most_common()))
    sys.exit(bool(bad))


if __name__ == '__main__':
    main()
