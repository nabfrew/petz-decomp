"""In which of our objects do long names come in another order than in the original?

    python tools/link_exe.py --all --out build/link_all
    python tools/name_order.py                      the objects, and how many places differ in each
    python tools/name_order.py 71 87                and what differs there (- original, + ours)

The linker writes a name of more than 8 letters into the exe's string table when it first meets it: object by
object, each in the order of its own table of symbols. So the original's string table shows which object names a
thing first (also one that no instruction uses), how it is spelled there (stricmp or _stricmp) and in which order.
Only the first object that has a name is seen. Needs the exe made with --all.

The full check asks it for the exe of `link_exe.py --links`: a complete object may have no name in another place
unless config/name_order.csv (object, reason) explains it.
"""
import argparse
import collections
import csv
import difflib

from coff import Object
from link_compare import strings
from compare import Comparison
from original import original
from pecoff import ROOT, Image


def differences(folder):
    """{object: [(names of the original, ours, the name before)]}; a place counts for each object that names it first."""
    a, b = ([x.decode('latin1') for x in strings(im)] for im in (original().image, Image(folder / 'Petz 4.exe')))
    first = {}
    for p in sorted((folder / 'own').glob('*/*.obj')):
        for s in Object(p.read_bytes()).symbols:
            first.setdefault(s.name, int(p.parent.name))
    out = collections.defaultdict(list)
    for kind, i, j, k, m in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if kind != 'equal':
            for n in {first.get(x, 0) for x in a[i:j] + b[k:m]}:
                out[n].append((a[i:j], b[k:m], a[i - 1] if i else ''))
    return out


def table(path=ROOT / 'config' / 'name_order.csv'):
    with open(path, newline='', encoding='utf-8') as f:
        return {int(r['object']): r['reason'] for r in csv.DictReader(f)}


def turns(places):
    """Only class descriptions (??_R1 to ??_R4), and the same ones on both sides: their order changes with any declaration in
    PetzCommon.h, as that of the thunks (docs/compiler_habits.md), so it says nothing about the source."""
    old, new = (sorted(x for p in places for x in p[i]) for i in (0, 1))
    return old == new and all(x[:5] in ('??_R1', '??_R2', '??_R3', '??_R4') for x in old)


def judge(found, complete, rows):
    """(what to say, what is wrong), each a list of lines. complete: the numbers of the complete objects."""
    odd = {n: len(found[n]) for n in sorted(complete) if found.get(n)}
    chance = [n for n in odd if turns(found[n])]
    odd = {n: k for n, k in odd.items() if n not in chance}
    said = [f'names: {len(complete)} complete objects, {len(odd)} of them with a long name in another place than in the original']
    if chance:
        said.append('names: only class descriptions in another order, which turns with any declaration: ' + ', '.join(map(str, chance)))
    wrong = [f'object {n} is complete, but names stand elsewhere in {k} places: python tools/name_order.py {n} --folder build/link_check, or explain it in '
             'config/name_order.csv' for n, k in odd.items() if n not in rows]
    wrong += [f'config/name_order.csv: object {n} has no name in another place, or is not complete' for n in rows if n not in odd]
    return said, wrong


def check(folder, own):
    """own: {object: compile.Result}, the exe in `folder` made of them."""
    o = original()
    complete = {n for n, r in own.items() if not Comparison(o, r.object, n).incomplete(o.owed_data(n))}
    return judge(differences(folder), complete, table())


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('objects', nargs='*', type=int)
    p.add_argument('--folder', default='build/link_all')
    w = p.parse_args()
    found = differences(ROOT / w.folder)
    print(f'{len([n for n in found if n])} objects: ' + ', '.join(f'{n} ({len(l)})' for n, l in sorted(found.items()) if n))
    if found.get(0):
        print(f'{len(found[0])} places with names that none of our objects has')
    for n in w.objects:
        print(f'object {n}')
        for old, new, before in found.get(n, []):
            print(f'  after {before}')
            for sign, names in ('-', old), ('+', new):
                for x in names:
                    print(f'    {sign} {x}')


if __name__ == '__main__':
    main()
