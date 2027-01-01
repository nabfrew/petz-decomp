"""Functions that are alike, on four levels, each looser than the one before:

    equal    same checksum, length and number of relocations: the same object code (names may differ)
    masked   same bytes when every relocated field is blanked
    shape    same operations with the same kinds of operands; registers, offsets and numbers may differ
    kin      same function name in another class (or same template), and at least 60 % of the
             three-instruction pieces in common

An id is the address of the family's first member, so it stays the same as long as the family does.
"""
import collections
import re

import mangled

LEVELS = 'equal', 'masked', 'shape', 'kin'
KIN = 0.6
KIN_SHORTEST = 8  # instructions


def pieces(shape):
    return collections.Counter(zip(shape, shape[1:], shape[2:]))


def likeness(a, b):
    """Common pieces against all pieces, 0 to 1."""
    both = sum((a & b).values())
    return both / (sum(a.values()) + sum(b.values()) - both or 1)


def topic(name):
    """What a function is called without its class; templates without their arguments."""
    n = mangled.parse(name)
    if n is None:
        return name
    return re.sub(r'<.*>', '<>', n.base) + ('' if '<' not in n.scope else ' of ' + re.sub(r'<.*>', '<>', n.scope))


def group(items, key):
    """{id of the family: [items]} for families of two or more, in order of address."""
    by = collections.defaultdict(list)
    for i in items:
        k = key(i)
        if k is not None:
            by[k].append(i)
    return {v[0].rva: v for v in by.values() if len(v) > 1}


def kin(items, shapes):
    """Greedy: each function joins the first family of its name whose first member it resembles."""
    by = collections.defaultdict(list)
    for f in items:
        if len(shapes[f.rva]) >= KIN_SHORTEST:
            by[topic(f.name)].append(f)
    out = {}
    for fs in by.values():
        heads = []
        for f in fs:
            p, n = pieces(shapes[f.rva]), len(shapes[f.rva])
            for q, m, members in heads:
                if min(n, m) >= KIN * max(n, m) and likeness(p, q) >= KIN:
                    members.append(f)
                    break
            else:
                heads.append((p, n, [f]))
        out.update({m[0].rva: m for _, _, m in heads if len(m) > 1})
    return out


def find(items, facts):
    """{level: {id: [functions]}}; `items` in order of address."""
    def checksum(f):
        return (f.record.aux.checksum, f.record.aux.length, f.record.aux.relocs) if f.record else None
    shapes = {f.rva: facts[f.rva].shape for f in items}
    return {'equal': group(items, checksum), 'masked': group(items, lambda f: facts[f.rva].masked),
            'shape': group(items, lambda f: tuple(shapes[f.rva]) or None), 'kin': kin(items, shapes)}


def joined(items, families):
    """Families of all levels put together where they touch: {id: [functions]}, two or more."""
    up = {f.rva: f.rva for f in items}

    def root(a):
        while up[a] != a:
            up[a] = up[up[a]]
            a = up[a]
        return a
    for level in families.values():
        for members in level.values():
            a = root(members[0].rva)
            for f in members[1:]:
                b = root(f.rva)
                a, b = min(a, b), max(a, b)
                up[b] = a
    out = collections.defaultdict(list)
    for f in items:
        out[root(f.rva)].append(f)
    return {k: v for k, v in sorted(out.items()) if len(v) > 1}


def kind(members, facts):
    """What sort of family this is, by the majority of its names."""
    c = collections.Counter()
    for f in members:
        n = mangled.parse(f.name)
        scope = n.scope if n else ''
        if n and ('<' in scope or '<' in n.base):
            k = 'template'
        elif n and n.base in ('ctor', 'dtor', 'scalar deleting dtor', 'vector deleting dtor'):
            k = {'ctor': 'constructor', 'dtor': 'destructor'}.get(n.base, 'deleting destructor')
        elif len(facts[f.rva].shape) <= 6 and not facts[f.rva].feats['branches']:
            k = 'very short'
        elif scope.startswith('Sprite_'):
            k = 'toy or prop'
        elif re.match(r'(Goal|Plan|State)[A-Z]', scope):
            k = 'goal, plan or state'
        elif re.search(r'jpeg_|jvirt', f.name):
            k = 'jpeg library'
        else:
            k = 'other'
        c[k] += 1
    return min(c, key=lambda k: (-c[k], k))
