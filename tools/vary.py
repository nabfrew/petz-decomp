"""Try many ways to write the same thing and show which comes nearest to the original.

    python tools/vary.py src/Engine/XRotation.cpp NAME [NAME..] --with build/v.txt [--top 12] [--jobs 3]

build/v.txt holds places and the alternatives for each; every combination is compiled (in copies under
build/vary/, in a separate folder for each run; src/ and include/ are not touched):

    @@ include/XRotation.h        a file; the text up to the first ==== is what stands there now
    old text
    ====
    another way
    ====
    a third way
    @@ src/Engine/XRotation.cpp
    ...

Numbers shown: for each NAME the lines of the disassembly that differ (0 with `=`: matched), then which
alternative of each place (0 is what stands there now). Every compilation counts as an attempt in
build/effort.log if a clock is running.
"""
import argparse
import difflib
import functools
import itertools
import multiprocessing
import os
import re
import shutil
import sys
import tempfile
from pathlib import Path

import compile as compiling
from check import object_number
from compare import MATCHED, Comparison
from funcdiff import TARGET, ours, theirs
from original import original
from pecoff import ROOT


def places(text):
    out = []
    for part in re.split(r'^@@[ \t]*', text.replace('\r\n', '\n'), flags=re.M)[1:]:
        path, body = part.split('\n', 1)
        out.append((path.strip(), [x.strip('\n') for x in re.split(r'^====[ \t]*\n', body.rstrip('\n') + '\n', flags=re.M)]))
    return out


@functools.cache
def reference():
    """Load the original once per worker, on the first successful compilation."""
    return original()


def blind(lines):
    return [TARGET.sub('@', text) for _, _, text in lines]


@functools.cache
def reference_lines(o, f):
    return blind(theirs(o, f))


def distance(o, c, v):
    if v.theirs is None:
        return 9999
    if v.state == MATCHED:  # labels such as $L123 are written another way on the two sides
        return 0
    a, b = blind(ours(c, v.ours)), reference_lines(o, v.theirs)
    same = sum(m.size for m in difflib.SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks())
    return max(len(a), len(b)) - same or 0.5


def work(job):
    folder, path, names, all_places, choice = job
    top = folder / str(os.getpid())
    if not top.is_dir():
        for d in ('src', 'include'):
            shutil.copytree(ROOT / d, top / d)
    touched = {}
    for (where, ways), pick in zip(all_places, choice):
        text = touched.get(where) or (ROOT / where).read_text('utf-8').replace('\r\n', '\n')
        if text.count(ways[0]) != 1:
            return choice, f'{where}: the text stands there {text.count(ways[0])} times: {ways[0][:60]!r}'
        touched[where] = text.replace(ways[0], ways[pick])
    for where, text in touched.items():
        (top / where).write_text(text, 'utf-8', newline='\n')
    rel = compiling.relative(ROOT / path)
    obj = object_number(rel)
    compiling.SRC, compiling.INCLUDE, compiling.BUILD = top / 'src', top / 'include', top / 'build'
    try:
        r = compiling.build(top / path, fresh=True)
    finally:
        compiling.SRC, compiling.INCLUDE, compiling.BUILD = ROOT / 'src', ROOT / 'include', ROOT / 'build'
    if not r.ok:
        return choice, 'not compiled: ' + next((l for l in r.output.split('\n') if 'error' in l), r.output)[-150:]
    o = reference()
    c = Comparison(o, r.object, obj)
    out = []
    for n in names:
        hits = [v for v in c.verdicts if n == v.name] or [v for v in c.verdicts if n in v.name]
        out.append(sum(distance(o, c, v) for v in hits) if hits else 9999)
    return choice, out


def try_all(path, names, places, choices, jobs):
    """Keep simultaneous runs apart, even when their workers have the same names."""
    folder = ROOT / 'build' / 'vary'
    folder.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=folder, prefix='') as run:
        top = Path(run)
        with multiprocessing.Pool(min(jobs, len(choices))) as pool:
            return pool.map(work, [(top, path, names, places, c) for c in choices], chunksize=1)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('file')
    ap.add_argument('names', nargs='+')
    ap.add_argument('--with', dest='ways', required=True)
    ap.add_argument('--top', type=int, default=12)
    ap.add_argument('--jobs', type=int, default=3)
    a = ap.parse_args()
    p = places(Path(a.ways).read_text('utf-8'))
    choices = list(itertools.product(*(range(len(w)) for _, w in p)))
    original()  # so that the copies find it ready
    got = try_all(a.file, a.names, p, choices, a.jobs)
    import effort
    for _ in choices:
        effort.add('try', f'vary {a.file}')
    good = sorted((sum(r), c, r) for c, r in got if isinstance(r, list))
    for s, c, r in good[:a.top]:
        print(' '.join('=' if x == 0 else str(x) for x in r), '   ', c)
    if len(good) > a.top:
        print(f'and {len(good) - a.top} more, up to {good[-1][0]}')
    bad = [(c, r) for c, r in got if not isinstance(r, list)]
    for c, r in bad[:4]:
        print(c, r)
    print(f'{len(choices)} compiled, {len(bad)} of them not')


if __name__ == '__main__':
    sys.exit(main())
