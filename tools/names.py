"""The functions that hang on what their headers hold (CONTRIBUTING.md, config/names.csv).

Some of them match or not by how many names their file has seen, the others by how many inline functions with a body
stand in its headers. The exe shows neither. It is allowed that one of them does not match for a time, if it is shown that nothing else is wrong: with some number of further ones of its own kind it
has to match in full (bytes, relocations, checksum).
    names              0 to 63 empty declarations behind the last #include
    inline functions   0 to 31 inline functions with an empty body before the first #include; they stand there
                       because behind the headers they change nothing. The picture comes back after about 20.
Each function is tried with its own kind only. The further ones stand only in the copy that the compiler gets,
never in src/ or include/.

    python tools/names.py      for each of them: with which numbers it matches

tools/progress.py asks here for each of them that does not match. It is not counted as matched, nor its
object as complete; it is only not called lost. The result of the trial is kept in build/kept/ under the hash of all
that goes in: the source with its headers, flags and compiler, all of tools/, the exe.
"""
import csv
import json
import os
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

import kept
from compare import MATCHED, Comparison
from compile import build, sources
from pecoff import ROOT

NAMES, INLINE = 'names', 'inline functions'
KINDS = {NAMES: ('further', range(64)), INLINE: ('front', range(32))}  # {kind: (argument of compile.build, numbers tried)}
ALLOWED = {  # by the maintainer or the maintainer (CONTRIBUTING.md), these and no other, each with its own kind and no other
    '?PlayCachedSound@CDxSound@@QAE?BVDxSHandle@@PBDABVCDxSoundFX@@PBX@Z': (2, NAMES),
    '?start_pass_main@@YAXPAUjpeg_decompress_struct@@W4J_BUF_MODE@@@Z': (17, NAMES),
    '?start_pass_1_quant@@YAXPAUjpeg_decompress_struct@@E@Z': (31, NAMES),
    '?StreamOut@XFurInfo@@QBEXAAVostream@@@Z': (46, NAMES),
    '?LoadDownloadedScripts@ScriptSprite@@QAE_NPBD_NPBVXLibraryList@@@Z': (56, NAMES),
    '??0BehaviorChromosome@@QAE@XZ': (130, INLINE),
    '??0LooksChromosome@@QAE@XZ': (130, INLINE),
    '?Filter@GoalRunAwayFromSprite@@UAEHAAVCharacterSprite@@W4GoalSearchContext@@W4EventName@@AAHAAV?$XTSmartPtr@PAVAlpoSprite@@@@4333@Z':
        (99, INLINE),
    '?Filter@GoalGiveGiftSolo@@UAEHAAVCharacterSprite@@W4GoalSearchContext@@W4EventName@@AAHAAV?$XTSmartPtr@PAVAlpoSprite@@@@4333@Z': (99, INLINE),
    '?Execute@StateUserTugToyTugging@@UAEXAAVCharacterSprite@@_N1@Z': (113, INLINE),
    '?Filter@GoalHairball@@UAEHAAVCharacterSprite@@W4GoalSearchContext@@W4EventName@@AAHAAV?$XTSmartPtr@PAVAlpoSprite@@@@4333@Z': (99, INLINE),
    '?Filter@GoalBeOnLedge@@UAEHAAVCharacterSprite@@W4GoalSearchContext@@W4EventName@@AAHAAV?$XTSmartPtr@PAVAlpoSprite@@@@4333@Z': (99, INLINE),
    '?Filter@GoalRunAround@@UAEHAAVCharacterSprite@@W4GoalSearchContext@@W4EventName@@AAHAAV?$XTSmartPtr@PAVAlpoSprite@@@@4333@Z': (99, INLINE),
}
LAST = ROOT / 'build' / 'names.json'  # the number that held last: only where the search begins


def kind(name):
    return ALLOWED[name][1]


def numbers(name):
    return KINDS[kind(name)][1]


def table(path=ROOT / 'config' / 'names.csv'):
    """{function: (object, kind)}; stops at any row that is not allowed."""
    with open(path, newline='', encoding='utf-8') as h:
        rows = list(csv.DictReader(h))
    out = {}
    for r in rows:
        name = r['function']
        if ALLOWED.get(name) != (int(r['obj']), r['hangs_on']) or name in out or not (r['reason'] or '').strip():
            raise SystemExit(f'config/names.csv: not one of the functions that are allowed: {r}')
        out[name] = ALLOWED[name]
    return out


def last():
    try:
        return {k: n for k, n in json.loads(LAST.read_text()).items() if k in ALLOWED and n in numbers(k)}
    except (OSError, ValueError, AttributeError):
        return {}


def remember(name, number):
    was = last()
    if was.get(name) != number:
        LAST.parent.mkdir(exist_ok=True)
        f, temp = tempfile.mkstemp(dir=LAST.parent)
        with open(f, 'w') as h:
            json.dump({**was, name: number}, h)
        try:
            os.replace(temp, LAST)
        except PermissionError:  # another process has it open; it is only a hint
            os.unlink(temp)


def matches(o, path, obj, name, number, tc=None):
    """The comparison if the function matches with so many further ones of its own kind, else None."""
    r = build(path, tc=tc, **{KINDS[kind(name)][0]: number})
    if not r.ok:
        return None
    c = Comparison(o, r.object, obj)
    hits = [v for v in c.verdicts if v.name == name]
    return c if len(hits) == 1 and hits[0].state == MATCHED and hits[0].theirs.obj == obj else None


def holds(o, path, obj, name, tc=None, workers=2):
    """(number, comparison) with which the function matches, None if with none of them."""
    first = last().get(name)
    if first is not None:
        c = matches(o, path, obj, name, first, tc)
        if c:
            return first, c
    rest = [n for n in numbers(name) if n != first]
    with ThreadPoolExecutor(workers) as pool:
        for i in range(0, len(rest), workers):  # side by side, but not all of them once one has held
            some = rest[i:i + workers]
            for n, c in zip(some, pool.map(lambda n: matches(o, path, obj, name, n, tc), some)):
                if c:
                    remember(name, n)
                    return n, c
    return None


def shown(o, r, obj, name, path, workers=2):
    """The number of holds() for a source that compile.build has given the result r, kept until something changes."""
    note = kept.Note('names', (r.key, obj, name))
    was = note.read()
    if was and was[0] in (None, *numbers(name)):
        return was[0]
    held = holds(o, path, obj, name, r.toolchain, workers)
    note.write([held and held[0]])
    return held and held[0]


def main():
    from check import object_number
    from original import original
    o, files = original(), {object_number(p.relative_to(ROOT / 'src').as_posix()): p for p in sources()}
    bad = 0
    for name, (obj, what) in table().items():
        if obj not in files:
            print(f'{name}: no source file of object {obj}')
            continue
        with ThreadPoolExecutor(3) as pool:
            good = [n for n, c in zip(numbers(name), pool.map(lambda n: matches(o, files[obj], obj, name, n), numbers(name))) if c]
        print(f'{name}: matches with {" ".join(map(str, good)) or "none"} further {what}')
        bad |= not good
    return int(bad)


if __name__ == '__main__':
    sys.exit(main())
