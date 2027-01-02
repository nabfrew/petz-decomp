"""How much of the original is matched. Everything is compiled or taken from the checked cache and
compared anew; nothing is taken from a list kept by hand.

    python tools/progress.py                    the numbers
    python tools/progress.py --list             and the matched functions by name
    python tools/progress.py --later            and the names of later copies that differ (see below)
    python tools/progress.py --save FILE        write the names of the matched functions and the complete objects
    python tools/progress.py --against FILE     exit 1 if a function named there is no longer matched or an
                                                object complete then is not any more
    python tools/progress.py --fresh            compile everything
    python tools/progress.py --build 8168       with the first release: only to compare, says so, never counts

A function counts if a source file holds it matched and no other file holds a copy that differs.
One exception: of an inline function that several objects have, the linker kept the first object's copy and
threw the later ones away. If the first object's copy is there and matched, a later one that differs blocks
nothing; it is a warning, counted in every output, and may point to a mistake in a header.
Four functions hang on the number of names, a fifth on the number of inline functions in the headers
(tools/names.py). One of them that does not match is not counted, nor its object as complete, but it is named apart
from what is lost if it is shown that it matches with some number of further ones of its own kind. If not, that is a
failure and a loss like any other.
An object in which only the thunks of several classes stand in another order has a line of its own, if it is shown
that the same source gives the original's order too (tools/thunk_order.py). It is never counted as complete. One that
was complete and stands there now, or the other way round, has moved; one that stands in neither line any more is a loss.
--against also names each object in which more functions than before stand in another place than in the original. That
is a notice and no failure: a header can turn it, but it may also speak against the change.
Data is compared too, also where a function over it matches or is parked (tools/data_check.py): wrong content fails
unless config/data_wrong.csv has a row for it.
Exit code: 0 fine; 1 a file does not compile, is refused, something was lost, data is wrong, or config/parked.csv or
config/data_wrong.csv has a row for something that is right now; 2 not the right compiler.
"""
import argparse
import collections
import csv
import json
import os
import sys
import time
from concurrent.futures import ThreadPoolExecutor

import compile as compiling
import data_check
import names
import thunk_order
from check import object_number
from compare import DIFFERS, FOREIGN, MATCHED, Comparison
from compile import Refused, build, relative, sources
from original import original
from pecoff import ROOT
from toolchain import toolchain

BYTES, FUNCTIONS, OBJECTS = 1494992, 6040, 220
WORKERS = 4


def compile_all(paths, fresh, tc):
    def one(p):
        try:
            return build(p, fresh=fresh, tc=tc)
        except Refused as e:
            return str(e)
    with compiling.read_once(), ThreadPoolExecutor(min(WORKERS, os.cpu_count() or 1)) as pool:
        return list(pool.map(one, paths))


def parked(table=ROOT / 'config' / 'parked.csv'):
    with open(table, newline='', encoding='utf-8') as h:
        rows = list(csv.DictReader(h))
    twice = [n for n, k in collections.Counter(r['function'] for r in rows).items() if k > 1]
    if twice:
        raise SystemExit(f'config/parked.csv: more than one line for {", ".join(twice)}')
    for r in rows:
        if r['state'] not in ('works', 'open'):
            raise SystemExit(f'config/parked.csv: state must be works or open: {r}')
    return rows


def stale(rows, matched, turning=()):
    """The parked functions that are matched now, so that their rows must go. Merging brings back rows that were taken out.
    turning: those of config/names.csv, which match at one time and not at another; they may keep a row."""
    return [r['function'] for r in rows if r['function'] in matched and r['function'] not in turning]


class Progress:
    def __init__(self, o, results):
        """results: what compile_all gives."""
        self.excused, self.hanging, self.held_up = names.table(), {}, []  # {function: number of further ones of its kind}, objects incomplete by them alone
        good, bad, owners, later = {}, {}, set(), {}
        self.failed, self.complete, self.unfinished, self.states = [], [], {}, collections.Counter()
        self.but_thunks = {}  # {object, complete but for the order of thunks: a length of the folder that gives the right one}
        self.out_of_place = {}  # {object: functions that stand in another place than in the original}
        self.data = []  # what tools/data_check.py finds
        objects = collections.Counter()
        for r in results:
            if isinstance(r, str):
                self.failed.append(f'REFUSED: {r}')
                continue
            if not r.ok:
                self.failed.append(f'NOT COMPILED: {r.rel}\n{r.output}')
                continue
            if r.other:
                self.failed.append(f'{r.rel}: compiled anew it is another object than the one kept in build/shared under the same key')
                continue
            if r.further:
                self.failed.append(f'{r.rel}: compiled with {r.further} further names, that is never counted')
                continue
            if r.front:
                self.failed.append(f'{r.rel}: compiled with {r.front} further inline functions, that is never counted')
                continue
            if r.work != compiling.WORK:
                self.failed.append(f'{r.rel}: compiled in a folder with a path of {r.work} letters, that is never counted')
                continue
            if (r.object.product, r.object.build) != (11, r.toolchain.build):
                self.failed.append(f'{r.rel}: made by {r.object.stamp()}')
                continue
            c = Comparison(o, r.object, object_number(r.rel))
            for v in c.verdicts:
                self.states[v.state] += 1
                if not v.theirs:
                    continue
                t = v.theirs
                if v.state == MATCHED:
                    good.setdefault(t.rva, (t, r.rel))
                    if c.obj == t.obj:
                        owners.add(t.rva)
                elif v.state == DIFFERS and c.obj and c.obj > t.obj:  # the linker threw this copy away
                    later.setdefault(t.rva, []).append((t, r.rel))
                else:
                    bad.setdefault(t.rva, (t, r.rel))
            if c.obj:
                objects[c.obj] += 1
                self.out_of_place[c.obj] = c.out_of_place
                why = c.incomplete(o.owed_data(c.obj))
                self.data += data_check.survey(o, c)
                if not why:
                    self.complete.append(c.obj)
                elif (length := thunk_order.shown(o, r, c, WORKERS)):
                    self.but_thunks[c.obj] = length
                hang = self.hang(o, r, c)
                if hang and why == [f'{hang} functions: {DIFFERS}']:
                    self.held_up.append(c.obj)
                self.unfinished[r.rel] = why
            else:
                self.unfinished[r.rel] = ['not known which object this is']
        for n, k in objects.items():
            if k > 1:
                self.failed.append(f'{k} source files claim to be object {n}')
                self.complete = [x for x in self.complete if x != n]
                self.held_up = [x for x in self.held_up if x != n]
                self.but_thunks.pop(n, None)
        # A later copy that differs blocks nothing if the owner's copy is there and matched, else it blocks as any other.
        self.warnings = [(t.name, good[a][1], rel) for a in sorted(later) if a in owners and a not in bad for t, rel in later[a]]
        for a, copies in later.items():
            if a not in owners:
                bad.setdefault(a, copies[0])
        self.conflicts = [(good[a][0].name, good[a][1], bad[a][1]) for a in good if a in bad]
        self.matched = [f for a, (f, _) in sorted(good.items()) if a not in bad]
        self.recorded = [f for f in self.matched if f.record]
        self.bytes = sum(f.record.aux.length for f in self.recorded)
        self.unrecorded = [f for f in self.matched if not f.record]
        self.keys = sorted(f'0x{o.image.base + f.rva:08X} {f.name}' for f in self.matched)

    def hang(self, o, r, c):
        """How many functions of this object do not match only for the number of names or inline functions."""
        n = 0
        for v in c.verdicts:
            if v.state != DIFFERS or self.excused.get(v.name, (None,))[0] != c.obj or v.theirs.obj != c.obj:
                continue
            held = names.shown(o, r, c.obj, v.name, compiling.SRC / r.rel, WORKERS)
            if held is not None:
                self.hanging[v.name] = held
                n += 1
            else:
                tried = names.numbers(v.name)
                self.failed.append(f'MATCHES WITH NO NUMBER OF {names.kind(v.name).upper()}: {v.name} ({r.rel}): tried {tried[0]} to '
                                   f'{tried[-1]} further ones, so something else is wrong')
        return n


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--later', action='store_true')
    ap.add_argument('--save')
    ap.add_argument('--against')
    ap.add_argument('--fresh', action='store_true')
    ap.add_argument('--build', type=int)
    a = ap.parse_args()
    t0 = time.time()
    tc = toolchain(a.build)
    print(tc.banner())
    if not tc.right and not a.build:
        print('These would not count. Nothing was done.')
        return 2
    o = original()
    recorded = [f for f in o.functions if f.record]
    assert (len(recorded), sum(f.record.aux.length for f in recorded), len(o.objects)) == (FUNCTIONS, BYTES, OBJECTS)
    rest = sum(f.kind in ('made', 'init') for f in o.functions)
    paths = sources()
    results = compile_all(paths, a.fresh, tc)
    p = Progress(o, results)
    for f in p.failed:
        print(f)
    for name, x, y in p.conflicts:
        print(f'NOT COUNTED: {name} is matched in {x} but not in {y}')
    if a.list:
        print('\n'.join('  ' + k for k in p.keys))
    cached = sum(not isinstance(r, str) and r.cached for r in results)
    print(f'{len(paths)} source files, {cached} from the cache, {time.time() - t0:.1f} s')
    if not tc.right:
        print('COMPARISON ONLY, another compiler than the game\'s; these numbers do not count:')
    print(f'bytes      {p.bytes:9,} of {BYTES:,}  ({100 * p.bytes / BYTES:.2f} %)')
    print(f'functions  {len(p.recorded):9,} of {FUNCTIONS:,}  proven by the recorded checksum')
    print(f'           {len(p.unrecorded):9,} of {rest:,}  compiler-made and initialisers, by bytes and relocations')
    print(f'objects    {len(p.complete):9,} of {OBJECTS} complete' + (f' ({", ".join(map(str, sorted(p.complete)))})' if p.complete else ''))
    print(f'           {len(p.but_thunks):9,} more complete but for the order of thunks, not counted'
          + (f' ({", ".join(map(str, sorted(p.but_thunks)))})' if p.but_thunks else ''))
    print(f'not yet    {p.states[DIFFERS]:9,} functions differ, {p.states[FOREIGN]} not in the original')
    print(f'warning    {len(p.warnings):9,} later copies of inline functions differ; the owner\'s copy is matched and counts'
          + ('' if a.later or not p.warnings else ' (names: --later)'))
    if a.later:
        for name, owner, rel in p.warnings:
            print(f'  LATER COPY DIFFERS: {name}: matched in {owner}, not in {rel}')
    for what in names.KINDS:
        of = [name for name in p.excused if names.kind(name) == what]
        now = sorted(name for name in of if name in p.hanging)
        up = sorted(n for n in p.held_up if n in [p.excused[name][0] for name in now])
        print(f'{"names" if what == names.NAMES else "inlines":<10} hang on the number of {what}: {len(now)} of {len(of)} do not match now'
              + ('; not counted, nor these objects as complete: ' + ', '.join(map(str, up)) if up else ''))
        for name in now:
            print(f'  matches with {p.hanging[name]} further {what}, not as it stands: {name}')
    new, old = data_check.judge(p.data, data_check.excused())
    wrong = [f for f in p.data if f.kind in data_check.WRONG]
    print(f'data       {len(wrong):9,} pieces with wrong content, {len(new)} of them without a row in config/data_wrong.csv'
          + (f' (objects {", ".join(map(str, sorted({f.obj for f in wrong})))})' if wrong else ''))
    for f in new:
        print(f'  WRONG DATA: object {f.obj}: {f.kind}: {f.name}: {f.text}')
    for k in old:
        print('  STALE ROW in config/data_wrong.csv, this is right now:', *k)
    park = parked()
    print(f'parked     {sum(r["state"] == "open" for r in park):9,}, and {sum(r["state"] == "works" for r in park)} that work the same but do not match')
    gone = stale(park, {f.name for f in p.matched}, p.excused)
    for name in gone:
        print(f'  STALE ROW: matched now, take it off config/parked.csv: {name}')
    code = int(bool(p.failed or (gone or new or old) and tc.right))
    if a.save:
        if not tc.right:
            print('not saved: another compiler')
        else:
            with open(a.save, 'w') as h:
                json.dump({'functions': p.keys, 'objects': sorted(p.complete), 'but_thunks': sorted(p.but_thunks),
                           'out_of_place': {str(n): k for n, k in sorted(p.out_of_place.items())}}, h, indent=0)
    if a.against:
        with open(a.against) as h:
            before = json.load(h)
        old = isinstance(before, list)  # saved before objects were written too
        if old:
            before = {'functions': before, 'objects': []}
        aside = set(before.get('but_thunks', []))
        lost = sorted(set(before['functions']) - set(p.keys))
        fallen = sorted((set(before['objects']) | aside) - set(p.complete) - set(p.but_thunks))
        moved = sorted(set(before['objects']) & set(p.but_thunks)), sorted(aside & set(p.complete))
        apart = [k for k in lost if k.split(' ', 1)[1] in p.hanging]
        held_up = [n for n in fallen if n in p.held_up]
        lost, fallen = [k for k in lost if k not in apart], [n for n in fallen if n not in held_up]
        print(f'against {a.against}: {len(lost)} lost, '
              + ('objects not known, saved by an older version' if old else f'{len(fallen)} objects no longer complete'))
        for k in lost:
            print('  LOST', k)
        for n in fallen:
            why = [w for rel, w in p.unfinished.items() if object_number(rel) == n]
            print(f'  NO LONGER COMPLETE: object {n}: ' + ('; '.join(why[0]) if why and why[0] else 'no source file of its own that compiles'))
        for what, some in zip(('from complete to complete but for the order of thunks', 'from there to complete'), moved):
            for n in some:
                print(f'  moved, not lost: object {n}: {what}')
        if 'out_of_place' not in before:
            print('  order of the functions not known, saved by an older version')
        for n, was in before.get('out_of_place', {}).items():
            now = p.out_of_place.get(int(n), was)
            if now > was:
                print(f'  notice, functions in a worse order: object {n}: {now} out of place, before {was}')
        for k in apart:
            print(f'  not lost, but not matched now, hangs on the number of {names.kind(k.split(" ", 1)[1])}:', k)
        for n in held_up:
            print(f'  not complete now, only because of such a function: object {n}')
        code |= bool(lost or fallen)
    return code


if __name__ == '__main__':
    sys.exit(main())
