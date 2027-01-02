"""Compare controlled substitutions into the original link, using fresh progress results.

    python tools/link_trials.py 98 100 140 --each
    python tools/link_trials.py 141 --original-base

By default start with every complete object from source. Remaining objects come from
the player's copy. The control and each trial are compared with the original exe.
Temporary files stay under build/. No substitution changes what counts as matched.
"""
import argparse
import json
import tempfile
from pathlib import Path

from link_compare import compare
from link_exe import Failed, Linking
from link_split import remainder
from object_report import build
from pecoff import ROOT


def groups(base, candidates, each):
    if not candidates or len(set(candidates)) != len(candidates):
        raise ValueError('Give one or more distinct candidate object numbers')
    if repeats := base.intersection(candidates):
        raise ValueError(f'Already in the control {sorted(repeats)}, try --original-base')
    yield []
    if each and len(candidates) > 1:
        for n in candidates:
            yield [n]
    yield candidates


def measure(c):
    return dict(differences=len(c.real()), sections={s: len(c.real(s)) for s in c.sections},
                layout=c.layout, imports=c.imports, exports=c.exports, relocations=c.relocs,
                equal=c.sections_equal and c.imports and c.exports and c.relocs)


def trials(linker, own, base, cases):
    supplements = {}
    for added in cases:
        selected = sorted(base.union(added))
        for n in selected:
            if n not in supplements:
                supplements[n] = len(remainder(linker.split, n, own[n].object))
        path = linker.link({n: own[n] for n in selected})
        yield dict(added=added, sources=len(selected),
                   supplemented={n: supplements[n] for n in selected if supplements[n]}, **measure(compare(path)))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('objects', nargs='+', type=int)
    ap.add_argument('--original-base', action='store_true', help='use only stand-ins for the control')
    ap.add_argument('--each', action='store_true', help='also substitute one candidate at a time')
    ap.add_argument('--json', action='store_true')
    ap.add_argument('--check', action='store_true', help='exit 1 for any unequal result or partial substitution')
    args = ap.parse_args()
    try:
        game, progress, own = build()
        if missing := set(args.objects) - own.keys():
            raise ValueError(f'Unknown objects {sorted(missing)}')
        base = set() if args.original_base else set(progress.complete)
        cases = list(groups(base, args.objects, args.each))
        with tempfile.TemporaryDirectory(dir=ROOT / 'build') as tmp:
            rows = list(trials(Linking(Path(tmp)), own, base, cases))
    except (ValueError, Failed) as e:
        ap.error(str(e))
    control = rows[0]['differences']
    for row in rows:
        row['delta'] = row['differences'] - control
    if args.json:
        print(json.dumps(rows, indent=2))
    else:
        print('Original objects supply the rest. Supplement counts are pieces per source object.')
        for row in rows:
            print(f"{row['added'] or 'control'}: {row['sources']} sources, supplements {row['supplemented']}, "
                  f"{row['differences']} differing section bytes ({row['delta']:+} vs control)")
            print('   ', row['sections'], 'layout changes', row['layout'])
            print('    equal:', ' '.join(f'{k}={row[k]}' for k in ('imports', 'exports', 'relocations')))
    return int(args.check and any(not r['equal'] or r['supplemented'] for r in rows))


if __name__ == '__main__':
    raise SystemExit(main())
