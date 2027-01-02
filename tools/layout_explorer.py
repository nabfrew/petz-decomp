"""Compare coordinated class, field and constructor edits in copies, reporting layout and code.

    python tools/layout_explorer.py Stack src/Engine/XStack.cpp --with build/stack.txt --target RestoreState
    python tools/layout_explorer.py VeterinaryHistory src/Petz/VeterinaryInfo.cpp --field m_infos --field m_biorhythms

The edits use vary.py syntax. Use --paired to try whole hypotheses by column.
A second compilation measures the class. Its probe never enters the scored objects.
"""
import argparse
import itertools
import json
import re
import struct
import tempfile
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import compile as cc
from check import object_number
from compare import Comparison, MATCHED, out_of_place
from original import original
from pecoff import ROOT
from sweep import compile_one
from toolchain import toolchain
from vary import distance, places


def options(ap):
    ap.add_argument('sources', nargs='+', type=Path)
    ap.add_argument('--with', dest='ways', type=Path, help='vary.py edits in the selected sources or their headers')
    ap.add_argument('--paired', action='store_true')
    ap.add_argument('--target', help='one decorated name or unique substring across the selected files')
    ap.add_argument('--jobs', type=int, default=3)
    ap.add_argument('--limit', type=int, default=100, help='including control')
    ap.add_argument('--json', action='store_true')
    ap.add_argument('--wibo', type=Path, help='experimental Wibo executable for Unix')


def edits(inputs, sections, paired):
    """Keep replacements unique. A coordinated change can span headers and callers."""
    if any(path not in inputs or len(ways) < 2 or not ways[0] for path, ways in sections):
        raise ValueError('Each edit needs an included file, a nonempty original and at least one alternative')
    axes = [range(len(w)) for _, w in sections]
    if paired and len({len(a) for a in axes}) > 1:
        raise ValueError('Paired sections need equal numbers of alternatives')
    for indices in zip(*axes) if paired and axes else itertools.product(*axes):
        changed = {}
        for (path, ways), i in zip(sections, indices):
            text = changed.get(path, inputs[path].decode('utf8').replace('\r\n', '\n'))
            if text.count(ways[0]) != 1:
                raise ValueError(f'{path}: expected one occurrence of {ways[0][:60]!r} at {indices}')
            if i:
                changed[path] = text.replace(ways[0], ways[i])
        yield list(indices), {p: t.encode() for p, t in changed.items()}


def validate(inputs, changed):
    for p, data in changed.items():
        if cc.forbidden_in(data) or Counter(cc.included(data)) != Counter(cc.included(inputs[p])):
            raise ValueError(f'{p}: forbidden text or changed include set')


def probe(cls, fields):
    if not re.fullmatch(r'\w+(?:::\w+)*', cls) or any(not re.fullmatch(r'\w+', f) for f in fields):
        raise ValueError('Use a simple class name and public field names')
    values = [f'sizeof({cls})']
    for f in fields:
        member = f'(({cls} *)0)->{f}'
        values += [f'(int)&{member}', f'sizeof({member})']
    return ('\nextern "C" int layout_trial[] = { ' + ', '.join(values) + ' };\n').encode()


def read_probe(obj, fields):
    y = next(y for y in obj.symbols if y.name == '_layout_trial' and y.section > 0)
    data = obj.sections[y.section - 1].data
    values = struct.unpack_from(f'<{1 + len(fields) * 2}I', data, y.value)
    return dict(size=values[0], fields={f: list(values[1+2*i:3+2*i]) for i, f in enumerate(fields)})


def type_order(model, c):
    """Estimate linked RTTI order for descriptors with known owners and unique addresses."""
    expected = {row[6] for row in model.owed_data(c.obj)
                if row[4] and row[6].startswith(('??_R1', '??_R2', '??_R3', '??_R4'))
                and len(model.data_named.get(row[6], ())) == 1}
    actual = [y.name for y in c.c.symbols if y.section > 0 and y.name in expected]
    return len(expected.difference(actual)) + out_of_place([model.data_named[name][0] for name in actual])


def score(model, comparisons, target):
    names, complete, problems, order, hits = Counter(), [], {}, 0, []
    for c in comparisons:
        why = c.incomplete(model.owed_data(c.obj))
        if not why:
            complete.append(c.obj)
        problems[c.obj] = len(why)
        order += c.out_of_place
        for v in c.verdicts:
            if v.state == MATCHED:
                names[f'{c.obj} {v.name}'] += 1
            if target and target in v.name:
                hits.append((c, v))
    dist = None
    if target:
        hits = [(c, v) for c, v in hits if v.name == target] or hits
        if len(hits) != 1 or not hits[0][1].theirs:
            raise ValueError(f'Need one target with a reference, found {len(hits)} for {target}')
        dist = distance(model, *hits[0])
    return dict(names=names, complete=complete, problems=problems, order=order, distance=dist,
                rtti=sum(type_order(model, c) for c in comparisons))


def delta(base, row):
    names = row.pop('names')
    row['lost'] = sorted((base['names'] - names).elements())
    row['gained'] = sorted((names - base['names']).elements())
    row['broken'] = sorted(set(base['complete']) - set(row['complete']))
    return row


def rank(row):
    if 'error' in row:
        return (1,)
    return (0, len(row['broken']), len(row['lost']), row['distance'] or 0,
            -len(row['complete']), -len(row['gained']), row['order'], sum(row['problems'].values()), row['rtti'])


def search(args, cases, parent):
    paths = [p.resolve() for p in args.sources]
    if len(set(paths)) != len(paths):
        raise ValueError('Duplicate source')
    tc = toolchain()
    if not tc.right:
        raise ValueError(tc.banner())
    model = original()
    bundles, inputs = [], {}
    for path in paths:
        rel = cc.relative(path)
        flags = cc.flags(rel)
        opts = ' '.join(flags)
        if cc.forbidden(opts) or re.search(r'(?:^|\s)[/-](?:FI|T[cCpP]|Yu|link)|@', opts):
            raise ValueError(f'{rel}: unsupported flags')
        files = cc.closure(path)
        if not object_number(rel) or any(cc.forbidden_in(b) for _, b in files):
            raise ValueError(f'{rel}: unknown object or forbidden input')
        bundles.append((path, files, flags, object_number(rel)))
        inputs.update(files)
    wibo = args.wibo.resolve() if args.wibo else None
    if wibo:
        folder = cc.as_long_as(parent, 'v', cc.TOOLS - 2)
        folder.mkdir()
        for name in ('bin', 'include', 'mfc'):
            (folder / name).symlink_to((tc.folder / name).resolve(), target_is_directory=True)
    else:
        folder = cc.tools_in_place(tc)

    def trial(case):
        label, changes = case
        validate(inputs, changes)
        objects, layout = [], None
        for path, files, flags, number in bundles:
            copies = [(p, changes.get(p, b)) for p, b in files]
            data = changes.get(path, inputs[path])

            def compile_copy(source):
                try:
                    blob, err = compile_one(folder, parent, path, copies, source, tc, flags, wibo)
                except RuntimeError as e:
                    # Wibo can also report a signal after a VC6 diagnostic.
                    if wibo and 'error C' in str(e):
                        raise ValueError(str(e)) from e
                    raise
                if err:
                    raise ValueError(err)
                obj = cc.Object(blob)
                if (obj.product, obj.build) != (11, tc.build):
                    raise RuntimeError('Unexpected compiler')
                return obj
            try:
                objects.append(Comparison(model, compile_copy(data), number))
                if args.cls and layout is None:
                    layout = read_probe(compile_copy(data + probe(args.cls, args.field)), args.field)
            except ValueError as e:
                return dict(choice=label, error=str(e))
        try:
            return dict(choice=label, layout=layout, **score(model, objects, args.target))
        except ValueError as e:
            return dict(choice=label, error=str(e))

    stream = iter(itertools.islice(cases(inputs), args.limit))
    control = trial(next(stream))
    if 'error' in control:
        raise ValueError('Control failed: ' + control['error'])
    rows = [delta(control, control.copy())]
    with ThreadPoolExecutor(args.jobs) as pool:
        while batch := list(itertools.islice(stream, args.jobs)):
            for row in pool.map(trial, batch):
                rows.append(row if 'error' in row else delta(control, row))
    return rows


def run(ap, args, cases):
    if args.jobs < 1 or args.limit < 1:
        ap.error('jobs and limit must be positive')
    (ROOT / 'build').mkdir(exist_ok=True)
    try:
        with tempfile.TemporaryDirectory(dir=ROOT / 'build') as d:
            rows = search(args, cases, Path(d).resolve())
    except (ValueError, OSError, RuntimeError) as e:
        ap.error(str(e))
    if args.json:
        print(json.dumps(rows, indent=2))
    else:
        print('Exploratory. Check promising changes with check.py --fresh and progress.py --against.')
        print(len(rows), 'trials including control,', sum('error' in r for r in rows), 'failed')
        for r in rows[:1] + sorted(rows[1:], key=rank)[:10]:
            if 'error' in r:
                print(r['choice'], r['error'])
                continue
            print(r['choice'], 'distance', r['distance'], 'complete', r['complete'],
                  'lost', len(r['lost']), 'gained', len(r['gained']), 'order', r['order'],
                  'problems', r['problems'], 'RTTI', r['rtti'], r['layout'] or '')
    return int(len(rows) > 1 and all('error' in r for r in rows[1:]))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('cls')
    options(ap)
    ap.add_argument('--field', action='append', default=[], help='public field, repeatable')
    args = ap.parse_args()

    def cases(inputs):
        sections = []
        if args.ways:
            sections = [((ROOT / p).resolve(), w) for p, w in places(args.ways.read_text('utf8'))]
            if not sections:
                raise ValueError('No @@ edits')
        return edits(inputs, sections, args.paired)

    raise SystemExit(run(ap, args, cases))


if __name__ == '__main__':
    main()
