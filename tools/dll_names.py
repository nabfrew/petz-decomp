"""Names of the exe's classes that only the game's own modules (.env, .toy, .clo, .cat, .dog, .dll) hold:
functions that stayed inline in the exe, and pure virtual functions that a breed or a toy defines.

    names, slots = from_modules(classmap)
        names: decorated name -> [module]        slots: (class, slot) -> (decorated name, [module])
"""
import collections
import functools
import hashlib
import struct

from demangle import parse
from kept import kept
from pecoff import Image, game_dir


def nameless(cm):
    """Pure slots that no class of the exe defines: (class that declares it, index)."""
    return sorted({(s.first, s.index) for c, v in cm.all_vtables if v.offset == 0 for s in v.slots if s.pure and not s.true})


def bases_of(im, vtable):
    """Classes that stand at the start of the object, by the RTTI in front of the vtable."""
    loc = im.u32(vtable - 4) - im.base
    _, offset, _, _, tree = struct.unpack('<5I', im.read(loc, 20))
    if offset:
        return []
    _, _, n, arr = struct.unpack('<4I', im.read(tree - im.base, 16))
    out = []
    for i in range(n):
        td, _, m, p, _, _ = struct.unpack('<IIiiiI', im.read(im.u32(arr - im.base + 4 * i) - im.base, 24))
        if not m and p < 0:
            out.append(im.cstr(td - im.base + 8))
    return out


@functools.lru_cache(None)
def from_modules(cm):
    have = set(cm.o.named) | set(cm.o.data_named)
    pure = nameless(cm)
    hangs_on = pure, sorted(cm.classes), hashlib.sha1('\0'.join(sorted(have)).encode('latin1')).hexdigest()
    return kept('module_names', lambda: _from_modules(have, cm.classes, pure), also=hangs_on)


def _from_modules(have, classes, pure):
    wanted = collections.defaultdict(list)
    for cls, i in pure:
        wanted[f'.?AV{cls}@@'].append((cls, i))
    names, slots = collections.defaultdict(set), collections.defaultdict(lambda: collections.defaultdict(set))
    seen, count = set(), 0
    for p in sorted(game_dir().rglob('*'), key=lambda p: p.as_posix().lower()):
        if p.suffix.lower() not in ('.env', '.toy', '.clo', '.cat', '.dog', '.dll'):
            continue
        data = p.read_bytes()
        sha = hashlib.sha1(data).hexdigest()
        if data[:2] != b'MZ' or sha in seen:
            continue
        seen.add(sha)
        try:
            im = Image(p)
        except ValueError:
            continue
        at = {}
        tables = []
        for s in im.symbols():
            if s.section <= 0 or not s.name.startswith('?') or s.name.startswith('??_C'):
                continue
            at.setdefault(s.value, s.name)
            if s.name.startswith('??_7'):
                tables.append(s.value)
            elif s.name not in have and (n := parse(s.name)).cls in classes and n.kind in ('function', 'data'):
                names[s.name].add(p.name)
        if not at:
            continue
        count += 1
        for t in tables:
            try:
                chain = bases_of(im, t)
            except (ValueError, IndexError, struct.error):
                continue
            for b in chain:
                for cls, i in wanted.get(b, ()):
                    name = at.get(im.u32(t + 4 * i) - im.base)
                    if name:
                        slots[cls, i][name.split('@', 1)[0], name].add(p.name)
    return count, {n: sorted(w) for n, w in names.items()}, {k: {n: sorted(w) for (_, n), w in v.items()} for k, v in slots.items()}


if __name__ == '__main__':
    from classmap import ClassMap
    from original import original
    m = ClassMap(original())
    count, names, slots = from_modules(m)
    print(count, 'modules', len(names), 'names')
    for k in nameless(m):
        print(k, {n: (len(w), w[0]) for n, w in slots.get(k, {}).items()})
