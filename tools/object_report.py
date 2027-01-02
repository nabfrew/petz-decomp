"""Explain incomplete objects, including files with no outstanding recorded functions.

    python tools/object_report.py                         summary
    python tools/object_report.py --structural --details  only the structural backlog
    python tools/object_report.py 56 141 --json           machine-readable details

Uses the same compiler, cache and rules as progress.py. Counts belong to the original
owner. Later discarded copies are listed separately even when the owner matches.
"""
import argparse
import json
from collections import Counter

import compile as cc
from check import object_number
from compare import Comparison, MATCHED
from original import original
from progress import Progress, compile_all
from toolchain import toolchain


def build():
    tc = toolchain()
    if not tc.right:
        raise ValueError(tc.banner())
    game = original()
    results = compile_all(cc.sources(), False, tc)
    progress = Progress(game, results)
    if progress.failed:
        raise ValueError('\n'.join(progress.failed))
    own = {object_number(r.rel): r for r in results}
    if set(own) != {x.number for x in game.objects}:
        raise ValueError('Expected one source for every original object')
    return game, progress, own


def inversions(comparison):
    """Adjacent reversals are witnesses, not a count of moves."""
    functions = [t for _, t in comparison.pairs if t and t.obj == comparison.obj]
    return [[a.name, b.name] for a, b in zip(functions, functions[1:]) if a.rva > b.rva]


def report(game, progress, own):
    recorded = Counter(f.obj for f in game.functions if f.record)
    recorded.subtract(f.obj for f in progress.recorded)
    discarded = {(file, name) for name, owner, file in progress.warnings}
    for n, r in sorted(own.items()):
        c = Comparison(game, r.object, n)
        differences = [v for v in c.verdicts if v.state != MATCHED]
        later = [v.name for v in differences if (r.rel, v.name) in discarded]
        yield dict(obj=n, file=r.rel, complete=n in progress.complete, unmatched=recorded[n],
                   thunks_only=n in progress.but_thunks, out_of_place=c.out_of_place,
                   reversals=inversions(c), later=later,
                   other_differences=[v.name for v in differences if v.name not in later],
                   missing=[v.name for v in c.missing], reasons=progress.unfinished[r.rel],
                   data=[f._asdict() for f in progress.data if f.obj == n])


def structural(row):
    return not row['complete'] and row['unmatched'] == 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('objects', nargs='*', type=int)
    ap.add_argument('--structural', action='store_true')
    ap.add_argument('--details', action='store_true')
    ap.add_argument('--json', action='store_true')
    args = ap.parse_args()
    try:
        game, progress, own = build()
    except ValueError as e:
        ap.error(str(e))
    if unknown := set(args.objects) - own.keys():
        ap.error(f'Unknown objects {sorted(unknown)}')
    rows = [r for r in report(game, progress, own)
            if (not args.objects or r['obj'] in args.objects) and (not args.structural or structural(r))]
    if args.json:
        print(json.dumps(rows, indent=2))
        return
    print('obj  left order  data later  file')
    for r in rows:
        if r['complete'] and not args.objects:
            continue
        print(f"{r['obj']:3} {r['unmatched']:5} {r['out_of_place']:5} {len(r['data']):5} {len(r['later']):5}  "
              f"{r['file']}" + (' (complete)' if r['complete'] else ''))
        if args.details:
            for reason in r['reasons']:
                print('   ', reason)
            for a, b in r['reversals']:
                print(f'    {a} comes before {b}, original order reversed')
            for key in ('missing', 'other_differences', 'later'):
                for name in r[key]:
                    print('   ', key, name)
    print(f"{sum(map(structural, rows))} incomplete with all recorded functions matched in this selection")


if __name__ == '__main__':
    main()
