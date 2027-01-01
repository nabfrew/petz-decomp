"""Compile one source file and compare every function in it with the original.

    python tools/check.py src/Engine/Wave.cpp               one line per function that is not matched
    python tools/check.py src/Engine/Wave.cpp --all         also the matched ones, and the missing by name
    python tools/check.py src/Engine/Wave.cpp --diff Free   the two disassemblies of a function, side by side
    ... --try "/Ob1 /Oy-"                                   with these flags added, to try something out
    ... --fresh                                             compile even if nothing has changed
    ... --build 8168                                        with another build of the compiler, to compare
    ... --json                                              for scripts

States: matched (everything agrees), differs, not in the original (or not in this file), missing.

Exit code: 0 every function of this object is there and matched
           1 something differs or does not belong here
           3 all that is there is matched, but functions are missing
           2 not compiled, refused, or no such file
With --diff the exit code is for that function: 0 matched, 1 not.
"""
import argparse
import csv
import json
import os
import sys

import funcdiff
from compare import DIFFERS, FOREIGN, MATCHED, MISSING, Comparison
from compile import Refused, build, relative, set_object
from original import original
from pecoff import ROOT
from toolchain import toolchain


def object_number(rel):
    """The object of the original that a source file stands for: by config/files.csv, else by folder
    and file name in docs/map/objects.csv."""
    own = set_object(rel)
    if own:
        return own
    with open(ROOT / 'docs' / 'map' / 'objects.csv', newline='') as h:
        hits = [int(r['obj']) for r in csv.DictReader(h) if f'{r["run"]}/{r["file"]}'.lower() == rel.lower()]
    return hits[0] if len(hits) == 1 else None


def exit_code(c):
    states = {v.state for v in c.verdicts}
    if states & {DIFFERS, FOREIGN} or c.file_problems:
        return 1
    return 3 if c.missing or not c.obj else 0


def wide_name(v, width=100):
    return v.name if len(v.name) <= width else v.name[:width - 3] + '...'


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('file')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--diff', metavar='NAME')
    ap.add_argument('--try', dest='extra', default='', metavar='FLAGS')
    ap.add_argument('--fresh', action='store_true')
    ap.add_argument('--build', type=int)
    ap.add_argument('--json', action='store_true')
    a = ap.parse_args()
    if not os.path.isfile(a.file):
        print(f'no such file: {a.file}')
        return 2
    rel = relative(a.file)
    try:
        r = build(a.file, a.extra.split(), a.fresh, toolchain(a.build))
    except Refused as e:
        print(f'REFUSED: {e}\nMatching by assembler or raw bytes does not count.')
        return 2
    if not a.json:
        print(r.toolchain.banner())
        print(f'flags: {" ".join(r.flags)}' + ('   (tried out, not the ones of config/files.csv)' if a.extra else ''))
    if not r.ok:
        print(r.output)
        print('NOT COMPILED')
        return 2
    if (r.object.product, r.object.build) != (11, r.toolchain.build):
        print(f'the object says it was made by {r.object.stamp()}, not by this compiler for C++')
        return 2
    o = original()
    c = Comparison(o, r.object, object_number(rel))
    if a.json:
        print(json.dumps({'file': rel, 'obj': c.obj, 'compiler': r.object.build, 'right_compiler': r.toolchain.right,
                          'flags': r.flags, 'exit': exit_code(c), 'file_problems': [p._asdict() for p in c.file_problems],
                          'functions': [{'name': v.name, 'state': v.state, 'problems': [p._asdict() for p in v.problems],
                                         'notes': v.notes} for v in c.verdicts + c.missing]}, indent=1))
        return exit_code(c)
    if a.diff:
        hits = [v for v in c.verdicts if v.name == a.diff] or [v for v in c.verdicts if a.diff in v.name]
        if not hits:
            print(f'no function {a.diff} in the compiled file')
            return 2
        for v in hits:
            funcdiff.show(o, c, v)
        return int(any(v.state != MATCHED for v in hits))
    if r.output:
        print('compiler says:\n  ' + r.output.replace('\n', '\n  '))
    print(f'{rel}: ' + (f'object {c.obj} of the original' if c.obj else
                        'NOT KNOWN which object of the original this is (config/files.csv, column obj)') +
          f', compiled by {r.object.stamp()}' + (', from the cache' if r.cached else ''))
    for v in c.verdicts:
        if v.state != MATCHED or a.all:
            proof = '' if v.state != MATCHED else ' (checksum)' if v.theirs.record else ' (bytes and relocations; no checksum exists)'
            print(f'  {v.state:8} {wide_name(v)}{proof}')
            for p in v.problems[:6]:
                print(f'             {p.kind}: {p.text}')
            if len(v.problems) > 6:
                print(f'             and {len(v.problems) - 6} more')
            for n in v.notes:
                print(f'             note: {n}')
    if a.all:
        for v in c.missing:
            print(f'  {MISSING:8} {wide_name(v)}')
    for p in c.file_problems:
        print(f'  WHOLE FILE: {p.kind}: {p.text}')
    for n in c.order_notes:
        print(f'  note: {n}')
    if exit_code(c) == 0 or a.all and c.obj:
        why = c.incomplete(o.owed_data(c.obj))
        print('  the whole object is complete: functions, data, order, symbols' if not why else
              '  the object is not complete: ' + '; '.join(why[:12]) + (f'; and {len(why) - 12} more' if len(why) > 12 else ''))
    n = {s: sum(v.state == s for v in c.verdicts) for s in (MATCHED, DIFFERS, FOREIGN)}
    size = sum(v.theirs.end - v.theirs.rva for v in c.verdicts if v.state == MATCHED)
    print(f'{n[MATCHED]} matched ({size} bytes), {n[DIFFERS]} differ, {n[FOREIGN]} not in the original, {len(c.missing)} missing')
    return exit_code(c)


if __name__ == '__main__':
    sys.exit(main())
