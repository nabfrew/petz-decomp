"""In which of our objects do long names come in another order than in the original?

    python tools/link_exe.py --all --out build/link_all
    python tools/name_order.py                      the objects, and how many places differ in each
    python tools/name_order.py 71 87                and what differs there (- original, + ours)

The linker writes a name of more than 8 letters into the exe's string table when it first meets it: object by
object, each in the order of its own table of symbols. So the original's string table shows which object names a
thing first (also one that no instruction uses), how it is spelled there (stricmp or _stricmp) and in which order.
Only the first object that has a name is seen. Needs the exe made with --all.
"""
import argparse
import collections
import difflib

from coff import Object
from link_compare import strings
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
