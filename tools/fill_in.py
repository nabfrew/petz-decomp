"""The original has two serial numbers of the game in its code. They are left out of this repository; a 1 and a 2
with zeros stand in their place. This puts them in from your own copy of the game, so that everything can match.

    python tools/fill_in.py            put them in
    python tools/fill_in.py --undo     take them out again, before you commit
    python tools/fill_in.py --check    exit 1 if they are in; needs no game
"""
import re
import sys

from pecoff import EXE, ROOT, Image, game_dir

FILES = ['src/Petz/Wintrfce.cpp', 'docs/map/data.csv']
PLACES = {'000000000001': 0x222D04, '000000000002': 0x222CF4}
# where the twelve digits stand in each file
PATTERNS = {'src/Petz/Wintrfce.cpp': r'(strcpy\(s_TrialSerialNum, ")(\d{12})("\);)',
            'docs/map/data.csv': r'(\?\?_C@_0N@(?:BGID|NDCJ)@)(\d{12})(\?\$AA@)'}


def main():
    how = sys.argv[1] if len(sys.argv) > 1 else ''
    if how not in ('', '--undo', '--check'):
        raise SystemExit(__doc__)
    if how == '':
        image = Image(game_dir() / EXE)
        new = {k: image.read(rva, 12).decode('ascii') for k, rva in PLACES.items()}
        if not all(v.isdigit() for v in new.values()):
            raise SystemExit('this is not the right release of the game')
    code = 0
    for name in FILES:
        path = ROOT / name
        text = path.read_text('utf-8')
        found = [m[2] for m in re.finditer(PATTERNS[name], text)]
        if len(found) != 2:
            raise SystemExit(f'{name}: {len(found)} places found, not 2')
        left_out = set(found) == set(PLACES)
        if how == '--check':
            code |= not left_out
            print(f'{name}: {"left out" if left_out else "THE NUMBERS ARE IN: python tools/fill_in.py --undo"}')
            continue
        if left_out == (how == '--undo'):
            print(f'{name}: nothing to do')
            continue
        if how == '--undo':  # the source has the first one first, the table the second one
            order = list(PLACES) if name.endswith('.cpp') else list(PLACES)[::-1]
            values = iter(order)
            text = re.sub(PATTERNS[name], lambda m: m[1] + next(values) + m[3], text)
        else:
            text = re.sub(PATTERNS[name], lambda m: m[1] + new[m[2]] + m[3], text)
        path.write_text(text, 'utf-8', newline='\n')
        print(f'{name}: {"taken out" if how == "--undo" else "put in"}')
    return code


if __name__ == '__main__':
    sys.exit(main())
