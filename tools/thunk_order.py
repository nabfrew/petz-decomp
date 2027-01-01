"""The order of the thunks of several classes: shown, by trial, to be one that the source can give.

In a file with classes of several bases the compiler puts the thunks (`??_E...@@W...`) in an order that turns with the
lengths of the paths and with any further declaration (docs/compiler_habits.md, "The order of the thunks"). An
object in which nothing else is wrong stands in a line of its own in tools/progress.py, "complete but for the
order of thunks", if the very same source gives a wholly complete object at some other length of the folder that
it is compiled in. It is never counted as complete.

    python tools/thunk_order.py FILE      with which lengths the object is complete

The trial is slow, so its result is kept in build/kept/ under the hash of all that goes in: the source with its
headers, flags and compiler, all of tools/, the exe.
"""
import sys
from concurrent.futures import ThreadPoolExecutor

import compile as compiling
import kept
from compare import Comparison

LENGTHS = [n for n in range(compiling.WORK - 15, compiling.WORK + 41) if n != compiling.WORK]
ONLY = ['functions in another order']


def complete(o, path, obj, length, tc=None):
    """Is the object of this source wholly complete if compiled in a folder with a path of this length?"""
    r = compiling.build(path, tc=tc, work=length)
    return r.ok and not Comparison(o, r.object, obj).incomplete(o.owed_data(obj))


def shown(o, r, c, workers=2):
    """A length at which the object of this result is complete, None if something else is wrong or none is found.
    r, c: the result of compile.build and its comparison, as the source stands."""
    if c.incomplete(o.owed_data(c.obj)) != ONLY or not c.in_order_but_thunks:
        return None
    note = kept.Note('thunks', (r.key, c.obj))
    was = note.read()
    if was and was[0] in (None, *LENGTHS):
        return was[0]
    path, found = compiling.SRC / r.rel, None
    with ThreadPoolExecutor(workers) as pool:
        for i in range(0, len(LENGTHS), workers):
            some = LENGTHS[i:i + workers]
            found = next((n for n, ok in zip(some, pool.map(lambda n: complete(o, path, c.obj, n, r.toolchain), some)) if ok), None)
            if found:
                break
    note.write([found])
    return found


def main():
    from check import object_number
    from original import original
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    path = compiling.Path(sys.argv[1])
    o, obj = original(), object_number(compiling.relative(path))
    with ThreadPoolExecutor(4) as pool:
        good = [n for n, ok in zip(LENGTHS, pool.map(lambda n: complete(o, path, obj, n), LENGTHS)) if ok]
    print(f'{path}: complete with {len(good)} of {len(LENGTHS)} other lengths: {" ".join(map(str, good)) or "none"}')
    return int(not good)


if __name__ == '__main__':
    sys.exit(main())
