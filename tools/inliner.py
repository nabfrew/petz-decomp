"""What the compiler puts in place: the rule as a model, and the cost of a function measured.

    python tools/inliner.py cost XDLink.h "XTSmartPtr<AlpoSprite *> *p" "p->Detach()" Detach
        what that call costs: header, parameters of the test function, the call, a part of the decorated name
    python tools/inliner.py jpeg        cost of the functions of the JPEG part, whose source is known, beside
                                        what the exe does with them (about 30 s)
    python tools/inliner.py random 60   the model against the compiler on random trees of calls

The rule is described in docs/compiler_habits.md, "The inliner". Temporary files are in build/inliner.
"""
import csv
import os
import random
import re
import sys
import tempfile

from coff import Object
from pecoff import ROOT
from toolchain import toolchain

FLAGS = '/nologo /c /MD /W0 /GX /GR /O2 /Ob2'.split()
TINY = 40		# up to here always in place, and free
BUDGET = 1000
FIXED = 12		# every function costs this, its nodes, and 1 for each parameter
DEPTH = 8


def compile_text(text):
    base = ROOT / 'build' / 'inliner'
    base.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=base) as d:
        path = os.path.join(d, 't.cpp')
        with open(path, 'w', encoding='latin1') as f:
            f.write(text)
        code, out = toolchain().run('cl.exe', [*FLAGS, f'/I{ROOT / "include"}', f'/Fo{d}/t.obj', path], cwd=d)
        if code:
            raise ValueError(out)
        with open(os.path.join(d, 't.obj'), 'rb') as f:
            return Object(f.read())


def calls_in(function):
    return [r.symbol.name for r in function.relocs if r.type == 20]


class Function:
    """units: statements `w=1;`, 4 nodes each; kids: the calls in it, 4 nodes each."""

    def __init__(self, name, units, kids=()):
        self.name, self.units, self.kids = name, units, list(kids)
        self.cost = FIXED + 4 * units + 4 * len(self.kids)

    def text(self, word):
        return f'{word}void {self.name}(){{{"w=1;" * self.units}{"".join(k.name + "();" for k in self.kids)}}}\n'


def left_as_calls(top):
    """The names of the calls that stay calls in `top`, in the order of the code. All kids count as inline."""
    left = []

    def expand(function, budget, depth):
        n = len(function.kids)
        for k in function.kids:
            if depth < DEPTH and (k.cost <= TINY or k.cost <= budget):
                if k.cost > TINY:
                    budget -= k.cost
                share = budget // n
                budget -= share - expand(k, share, depth + 1)
            else:
                left.append(k.name)
            n -= 1
        return budget

    expand(top, max(BUDGET, 2 * top.cost), 0)
    return left


def random_trees(seed):
    """(number of functions, those where the model and the compiler differ)"""
    r, some = random.Random(seed), []
    for i in range(14):
        kids = [r.choice(some) for _ in range(r.choice([0, 1, 1, 2, 3]))] if some else []
        some.append(Function(f'A{i}', r.choice([0, 1, 3, 5, 10, 25, 30, 50, 70, 90, 120]), kids))
    tops = [Function(f'f{j}', r.choice([0, 5, 60, 200]), [r.choice(some) for _ in range(r.randint(1, 9))]) for j in range(12)]
    obj = compile_text('extern int w;\n' + ''.join(f.text('inline ') for f in some) + ''.join(f.text('') for f in tops))
    bad = []
    for t in tops:
        real = [re.match(r'\?(\w+)@@', n)[1] for n in calls_in(obj.by_name(f'?{t.name}@@YAXXZ'))]
        if real != left_as_calls(t):
            bad.append((t.name, real, left_as_calls(t)))
    return len(tops), bad


def fillers(sizes):
    """Inline functions with exactly so many nodes: 4 for `w=1;`, 5 for `w=a;`"""
    out = '\nextern int w;\n'
    for n in sizes:
        fives = n % 4
        out += f'inline void Fill{n}(int a){{{"w=1;" * ((n - 5 * fives) // 4)}{"w=a;" * fives}}}\n'
    return out


def measure(source, params, call, name):
    """Cost of an inline function: 1000 less the largest filler before the call that still lets it in.
    None if it is tiny, or refused even with nothing before it. Exact to one node, up to about 950."""
    low, high = 0, BUDGET + 1
    while high - low > 1:
        step = max(1, (high - low) // 8)
        sizes = [n for n in range(low + step, high, step) if n > TINY - FIXED]
        if not sizes:
            break
        obj = compile_text(source + fillers(sizes) + ''.join(
            f'void Test{n}(int a{", " + params if params else ""}){{Fill{n}(a);{call};}}\n' for n in sizes))
        fits = {}
        for f in obj.functions:
            m = re.match(r'\?Test(\d+)@@', f.name)
            if m:
                fits[int(m[1])] = not any(name in c or c.startswith('?Fill') for c in calls_in(f))
        if set(fits) != set(sizes):
            raise ValueError('test functions are missing')
        yes, no = [n for n in fits if fits[n]], [n for n in fits if not fits[n]]
        low = max(yes, default=low)
        if no:
            high = min(no)
        elif max(sizes) + step >= high:
            break
    cost = BUDGET - FIXED - low - 1  # 1: the parameter of the filler
    return None if not low or cost <= TINY else cost


def jpeg():
    """[file, function, kind, calls written, in place in the exe, cost or None]"""
    out = []
    with open(ROOT / 'docs' / 'jpeg_functions.csv', encoding='utf-8') as f:
        rows = [r for r in csv.DictReader(f) if r['calls_written'] not in ('', '0')]
    for r in rows:
        with open(ROOT / 'src' / 'Engine' / f'x_{r["file"]}.cpp', encoding='latin1') as f:
            s = f.read()
        m = re.search(r'(LOCAL|GLOBAL|METHODDEF)\(([^)]*)\)\s*\n' + r['function']
                      + r' ?\(([^)]*)\)\s*(?:/\*.*?\*/\s*)*\{', s, re.S)
        params = re.sub(r'/\*.*?\*/', '', m[3], flags=re.S)
        names = [re.search(r'(\w+)\s*(\[\])?$', p.strip())[1] for p in params.split(',')]
        word = 'inline' if m[1] == 'GLOBAL' else 'static __inline'
        s = s[:m.start()] + f'{word} {m[2]}\n' + s[s.index('\n', m.start()) + 1:]
        cost = measure(s, params, f'{r["function"]}({", ".join(names)})', r['function'])
        out.append([r['file'], r['function'], m[1], int(r['calls_written']), r['result'].startswith('all in place'), cost])
    return out


def main(args):
    if args[:1] == ['cost'] and len(args) == 5:
        cost = measure(f'#include "PetzCommon.h"\n#include "{args[1]}"\n', *args[2:])
        print(f'{cost}' if cost else f'not between {TINY} and {BUDGET - FIXED}: tiny, or never in place')
    elif args == ['jpeg']:
        for r in sorted(jpeg(), key=lambda r: r[5] or 0):
            print(f'{r[5] or "tiny or > 950":>13}  {"in place" if r[4] else "called  "}  {r[3]} written  {r[2]:9} {r[0]} {r[1]}')
    elif args[:1] == ['random']:
        n = bad = 0
        for seed in range(int(args[1]) if args[1:] else 10):
            k, b = random_trees(seed)
            n, bad = n + k, bad + len(b)
            for x in b:
                print(seed, *x)
        print(f'{n - bad} of {n} as the model says')
    else:
        print(__doc__)


if __name__ == '__main__':
    main(sys.argv[1:])
