"""Rank include orders and alternative inline definitions by complete object comparisons.

    python tools/header_optimizer.py src/Toyz/Sprite_HotC.cpp
    python tools/header_optimizer.py src/Petz/PetEmotions.cpp --in include/PetzCommon.h
    python tools/header_optimizer.py src/Engine/XStack.cpp --with build/inline.txt

Default trials move one include within one uninterrupted include block at a time.
Use --with for explicit header and caller combinations in vary.py format.
"""
import argparse
from pathlib import Path
import re

from layout_explorer import edits, options, run
from pecoff import ROOT
from vary import places


def moves(data, swap=False):
    """One-based line numbers. Stay inside runs of plain literal includes."""
    lines = data.splitlines(keepends=True)
    start = 0
    for end, line in enumerate(lines + [b'']):
        if re.fullmatch(rb'[ \t]*#[ \t]*include[ \t]+(?:"[^"]+"|<[^>]+>)[ \t]*\r?\n', line):
            continue
        for shift in range(1, end - start):
            for i in range(start, end - shift):
                j = i + shift
                for a, b in [(i, j)] if shift == 1 or swap else [(i, j), (j, i)]:
                    new = lines.copy()
                    if swap:
                        new[a], new[b] = new[b], new[a]
                    else:
                        new.insert(b, new.pop(a))
                    if new != lines:
                        yield [a + 1, b + 1], b''.join(new)
        start = end + 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    options(ap)
    ap.add_argument('--in', dest='where', type=Path, help='file to reorder, default first source')
    ap.add_argument('--swap', action='store_true', help='exchange two includes instead of moving a line')
    args = ap.parse_args()
    args.cls = None
    if args.ways and (args.where or args.swap) or args.paired and not args.ways:
        ap.error('--in and --swap are for automatic moves, --paired requires --with')

    def cases(inputs):
        if args.ways:
            sections = [((ROOT / p).resolve(), w) for p, w in places(args.ways.read_text('utf8'))]
            if not sections:
                raise ValueError('No @@ edits')
            yield from edits(inputs, sections, args.paired)
        else:
            path = (args.where or args.sources[0]).resolve()
            if path not in inputs:
                raise ValueError(f'{path} is outside the selected files and headers')
            yield [], {}
            for label, data in moves(inputs[path], args.swap):
                yield label, {path: data}

    raise SystemExit(run(ap, args, cases))


if __name__ == '__main__':
    main()
