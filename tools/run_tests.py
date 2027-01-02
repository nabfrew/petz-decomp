"""The full check: all tests of the tools, all tables made again and compared, all sources compiled anew.
Nothing else is needed besides. Independent parts side by side, as many as the computer has room for now: it is
measured before each start, 3 GB of memory and 2 processors are left free, and at least 4 (1 if there is little
memory) are always at work.

    python tools/run_tests.py          exit 0 if every one passes
    python tools/run_tests.py -j 2     at most 2 at a time, for special cases; without it is quicker and as safe
    python tools/run_tests.py --list   the name of every test, runs nothing

Every part is a process of its own and computes what it needs from the game's files. Parts joined in
TOGETHER share one process, because they need the same large result; it is kept in memory only.
Full checks of several worktrees of this project run one after another: a second one says what it waits for.
A part that fails and says that Windows had run out of memory or other resources (room.LACK) is run once more, when
all others have ended and nothing runs beside it. Only what the second run says counts, and both are told.
A new test class is found by itself. Every test found in the source must also have been run.
"""
import ast
import collections
import contextlib
import gc
import importlib
import io
import json
import os
import subprocess
import sys
import time
import traceback
import unittest
from concurrent.futures import FIRST_COMPLETED, ThreadPoolExecutor, wait

import store
from pecoff import ROOT
from room import Processors, free_memory, lack_of_resources, turn

HERE = ROOT / 'tools'
JUMPS = tuple(f'jumps --check {i}/3 --jobs 2' for i in (1, 2, 3))  # each parked row in exactly one of them
TOUCHES = tuple(f'touches --check {i}/2 --jobs 2' for i in (1, 2))  # the same
ORIGINS = tuple(f'origins --check {i}/2 --jobs 2' for i in (1, 2))  # ready, but not in CHECKS until every row `works` has its mark (docs/checker.md)
CHECKS = (*JUMPS, *TOUCHES, 'link_exe --links', 'make_calls --check', 'make_classes --check', 'make_map --check', 'progress --fresh')
TOGETHER = [('make_classes --check', 'test_classes.WrongFacts')]
# The longest first, so that none is left over at the end. Only the time depends on this list.
FIRST = ('progress --fresh', *JUMPS, *TOUCHES, *ORIGINS, 'make_classes --check', 'make_calls --check', 'test_names.Mistake', 'test_names.Caught', 'test_link.Whole',
         'test_link.Parts', 'link_exe --links', 'test_names.Excused', 'test_check.CacheAndProgress', 'test_check.WrongSource',
         'test_parallel.SideBySide', 'make_map --check', 'test_header_measure.HeaderMeasure', 'test_link.Compare',
         'test_make_header.Generated')
PROGRESS = 'progress --fresh'
AFTER = {'link_exe --links': PROGRESS, **dict.fromkeys(JUMPS + TOUCHES + ORIGINS, PROGRESS)}  # they take the objects just compiled anew instead of compiling the same again beside it
SHOWN = (PROGRESS, 'link_exe --links')  # what they say is shown even when all is well
COMPILERS = (2, 8)  # at a time in that part, by the room there is; it counts as so many
WEIGHT = {**dict.fromkeys(JUMPS + TOUCHES + ORIGINS, 2), 'test_names.Mistake': 2, 'test_names.Caught': 2, 'test_names.Excused': 2, 'test_names.InlineFunctions': 2, 'test_parallel.SideBySide': 3, 'test_thunk_order.ThunkOrder': 2}  # processes at work in a part, where not 1
MOST = 12  # processes at work in all
MARK = '\0result '


def tests():
    """{test class: [its tests]}, read from the source."""
    out = {}
    for p in sorted(HERE.glob('test_*.py')):
        for c in ast.parse(p.read_text('utf-8')).body:
            if isinstance(c, ast.ClassDef):
                names = [m.name for m in c.body if isinstance(m, ast.FunctionDef) and m.name.startswith('test')]
                if names:
                    out[f'{p.stem}.{c.name}'] = names
    return out


def parts(classes):
    """[(name, ...)]: what runs in each process."""
    names = [*CHECKS, *classes]
    joined = [t for t in TOGETHER if set(t) <= set(names)]
    out = joined + [(n,) for n in names if not any(n in t for t in joined)]
    return sorted(out, key=lambda t: FIRST.index(t[0]) if t[0] in FIRST else len(FIRST))


# -- in the process of a part

def check(name):
    module, *how = name.split()
    m = importlib.import_module(module)
    if module == 'progress':
        m.WORKERS = int(os.environ.get('CHECK_COMPILERS', COMPILERS[0]))
    sys.argv = [module, *how]
    try:
        code = m.main()
    except SystemExit as e:
        code = e.code
    return not code, 0


def test(name):
    r = unittest.TextTestRunner(sys.stdout).run(unittest.defaultTestLoader.loadTestsFromName(name))
    return r.wasSuccessful() and not r.skipped, r.testsRun


def child(names):
    gc.set_threshold(100000, 20, 100)  # large tables that stay: looking through them often is wasted
    for name in names:
        t, out = time.time(), io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(out):
            try:
                ok, ran = (check if ' ' in name else test)(name)
            except BaseException:
                traceback.print_exc()
                ok, ran = False, 0
        print(MARK + json.dumps([name, ok, ran, out.getvalue(), time.time() - t]), flush=True)


# -- in the first process

def run(names, compilers=COMPILERS[0]):
    """[(name, passed, tests run, output, seconds)]; what gave no result has failed."""
    t = time.time()
    p = subprocess.run([sys.executable, str(HERE / 'run_tests.py'), '--part', *names], cwd=HERE, stdin=subprocess.DEVNULL,
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT, env={**os.environ, 'PYTHONDONTWRITEBYTECODE': '1',
                                                           'CHECK_COMPILERS': str(compilers)})
    lines = p.stdout.decode('utf-8', 'replace').splitlines()
    done = {r[0]: r for r in (json.loads(l[len(MARK):]) for l in lines if l.startswith(MARK))}
    rest = '\n'.join(l for l in lines if not l.startswith(MARK))
    out = [done.get(n) or [n, False, 0, f'no result, exit code {p.returncode}\n{rest}', time.time() - t] for n in names]
    if p.returncode and all(r[1] for r in out):
        out[-1][1:4] = False, out[-1][2], f'exit code {p.returncode}\n{rest}'
    return out


class Room:
    """May another part start?"""
    KEEP, PART = 3000, 350  # MB: what stays free; what a part takes at most (measured: 330)
    SPARE = 2  # processors that stay free
    LEAST = 4  # at work however busy the computer is: a share for each of four checks at once
    YOUNG = 1.5  # seconds until a part shows in what is measured

    def __init__(self, most=MOST, processors=None, memory=free_memory, clock=time.time):
        self.most, self.memory, self.clock = most, memory, clock
        self.processors = processors or Processors()
        self.idle, self.measured, self.started = None, 0, []

    def free(self, working):
        """How many processes may start now, `working` being at work; below 1 none."""
        now = self.clock()
        if now - self.measured >= 1 or self.idle is None:
            self.idle, self.measured = self.processors.idle(), now
        self.started = [(t, w) for t, w in self.started if now - t < self.YOUNG]
        young, parts = sum(w for _, w in self.started), len(self.started)
        out = self.most - working
        memory = self.memory()
        if memory is not None and memory - self.PART * parts < self.KEEP + self.PART:
            return min(out, 1 - working)
        if self.idle is not None:
            out = min(out, max(int(self.idle) - self.SPARE - young, self.LEAST - working))
        return out

    def start(self, weight):
        self.started.append((self.clock(), weight))


def side_by_side(parts, room, work=run):
    """Runs all parts, each when there is room, and gives what `work` gives for each as it is done."""
    todo, working, passed = list(parts), {}, set()
    names = {n for p in parts for n in p}
    with ThreadPoolExecutor(max(len(todo), 1)) as pool:
        while todo or working:
            for p in list(todo):
                if any(AFTER.get(n) in names - passed for n in p):
                    continue
                free = room.free(sum(working.values()))
                if free < 1:
                    break
                least = COMPILERS[0] if PROGRESS in p else max(WEIGHT.get(n, 1) for n in p)
                if least > free and working:
                    break  # the small ones wait too, or a large one would be left for the end
                weight = max(least, min(free, COMPILERS[1])) if PROGRESS in p else least
                todo.remove(p)
                room.start(weight)
                working[pool.submit(work, p, weight)] = weight
            if working:
                for job in wait(working, 0.3, FIRST_COMPLETED)[0]:
                    del working[job]
                    out = job.result()
                    passed |= {r[0] for r in out}  # also if it failed: what waits for it runs all the same
                    yield out
            else:
                time.sleep(0.3)


def once_more(results, work=run):
    """Gives the results on, and keeps back a part that failed for lack of resources until all others are done: then it runs
    once more, alone. Whatever comes of that is its result; a fault of the source or the tools fails again."""
    again = []
    for done in results:
        why = next((w for r in done if not r[1] for w in [lack_of_resources(r[3])] if w), None)
        if why:
            again.append(([r[0] for r in done], why))
            print(f'AGAIN          {", ".join(again[-1][0])}: the computer ran out of resources ({why[:150]})', flush=True)
        else:
            yield done
    for names, why in again:
        out = work(names)
        for r in out:
            if not r[1]:
                r[3] += f'\nThis was the second run, alone; the first had ended with: {why}'
        yield out


def main():
    if '--part' in sys.argv:
        return child(sys.argv[sys.argv.index('--part') + 1:])
    classes = tests()
    if '--list' in sys.argv:
        print('\n'.join([*CHECKS] + [f'{c}.{n}' for c, ns in classes.items() for n in ns]))
        return 0
    with turn(store.main_checkout() / 'build' / 'full_check.lock', f'the full check of {ROOT}, process {os.getpid()}, since {time.strftime("%H:%M:%S")}'):
        return full(classes)


def full(classes):
    t, count = time.time(), collections.Counter()
    most = int(sys.argv[sys.argv.index('-j') + 1]) if '-j' in sys.argv else MOST
    for done in once_more(side_by_side(parts(classes), Room(most))):
        for name, ok, ran, text, took in done:
            want = len(classes.get(name, ()))
            if ran != want:
                ok, text = False, f'{text}\n{ran} tests were run, the source has {want}'
            count['tests'] += ran
            count['bad'] += not ok
            count['parts'] += 1
            print(f'{"ok    " if ok else "FAILED"} {took:5.1f} s  {name}', flush=True)
            if not ok or name in SHOWN:
                print(text.rstrip())
    if count['parts'] != len(CHECKS) + len(classes):
        count['bad'] += 1
        print(f'FAILED: {count["parts"]} parts were run, there are {len(CHECKS) + len(classes)}')
    store.clean()
    verdict = f'{count["bad"]} FAILED' if count['bad'] else 'ALL PASSED'
    print(f'{verdict}: {len({c.split()[0] for c in CHECKS})} checks of tables and sources, {count["tests"]} tests, {time.time() - t:.0f} s')
    return int(bool(count['bad']))


if __name__ == '__main__':
    sys.exit(main())
