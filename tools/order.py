"""An order of work for the 220 objects: what each needs, pieces of one sitting, waves of up to four.

Rules (docs/order.md says them in plain words):
  - A header is the outermost class, templates without arguments. Its home is the object with its
    constructor, else the one with most of its ordinary functions. It is settled when all parts of its home are done.
  - Headers needed by many objects ("hubs") are prepared before the first wave and do not count as open.
  - Two pieces of one wave never work in the same object, and never both need or own the same
    open header. A base class is settled, or in the same piece, before what is derived from it.
"""
import collections
import re

import mangled

SITTING = 400      # points of one piece; about 9,000 bytes of ordinary code
SIDE_BY_SIDE = 4
HUB = 5            # a header that this many objects need in full is prepared before
NO_CODE = [53, 77, 105, *range(196, 221)]
JPEG = range(8, 34)
SYSTEM = re.compile(r'^(tag\w+|_\w+|\w+__|I[A-Z]\w+|HKEY__|\w*stream\w*|ios|exception|type_info|filebuf|std|'
                    r'WAVEFORMATEX|tWAVEFORMATEX|\w+_t|stat|JOYINFO\w*)$')


def header(c):
    """The header a class would stand in: outermost class, no template arguments."""
    h = re.sub(r'<.*', '', c.split('::')[0]) if not c.startswith('(') else c
    return 'jpeglib' if re.match(r'(jpeg|jvirt|backing_store|J[A-Z]+_|bitread|d_derived|box$|my_)', h) else h


class Needs:
    """What each object takes from each header."""
    KINDS = 'own inline calls virtual members tables named'.split()

    def __init__(self, a, items):
        o, cl = a.o, a.classes
        self.use = collections.defaultdict(lambda: collections.defaultdict(lambda: collections.defaultdict(set)))
        own = collections.defaultdict(collections.Counter)
        for f in items:
            n = mangled.parse(f.name)
            use = self.use[f.obj]
            plain = f.record and f.record.aux.selection == 1
            if n and n.scope:
                use[header(n.scope)]['own' if plain else 'inline'].add(f.rva)
                if plain:
                    own[header(n.scope)][f.obj] += 1000 if n.base in ('ctor', 'dtor') and '::' not in n.scope else 1
            if n:
                found = mangled.classes_in(n.type)
                for t in n.args or ():
                    mangled.classes_in(t, found)
                for c in found:
                    use[header(c)]['named'].add(c)
            k = a.facts[f.rva]
            for (what, t), _ in k.calls.items():
                g = o.by_rva.get(t) if what in ('call', 'jump', 'address', 'unwind') else None
                m = mangled.parse(g.name) if g else None
                if m and m.scope:
                    inline = g.kind == 'made' or g.record and g.record.aux.selection == 2
                    use[header(m.scope)]['inline' if inline else 'calls'].add(t)
            for c, off, slot, _ in k.virtual:
                use[header(c)]['virtual'].add((c, off, slot))
            for c, off in k.members:
                use[header(c)]['members'].add((c, off))
            for c in k.tables_set:
                use[header(c)]['tables'].add(c)
        self.system = set()
        for uses in self.use.values():
            self.system |= {h for h in uses if SYSTEM.match(h) and h not in own}
        self.home = {h: min(c, key=lambda ob: (-c[ob], ob)) for h, c in own.items() if h not in self.system}
        self.objects = collections.defaultdict(set)  # header -> objects that need it in full
        for ob, uses in self.use.items():
            for h, u in uses.items():
                if self.full(u) and h not in self.system:
                    self.objects[h].add(ob)
        self.bases = collections.defaultdict(set)
        for c, bs in cl.bases.items():
            self.bases[header(c)] |= {header(b) for b in bs} - {header(c)} - self.system
        for h in list(self.objects):  # what needs a class in full needs its bases, too
            for b in self.bases.get(h, ()):
                self.objects[b] |= self.objects[h]
        self.hubs = {h for h, obs in self.objects.items() if len(obs) >= HUB}
        todo = list(self.hubs)
        while todo:
            for b in self.bases.get(todo.pop(), ()):
                if b not in self.hubs:
                    self.hubs.add(b)
                    todo.append(b)
        self.hubs.add('jpeglib')

    @staticmethod
    def full(u):
        """Is the layout needed, or only the name?"""
        return bool(u['own'] or u['inline'] or u['virtual'] or u['members'] or u['tables'] or u['calls'])

    def headers(self, ob):
        """Headers the object needs in full, without system headers and hubs."""
        return {h for h, obs in self.objects.items() if ob in obs and h not in self.hubs}


class Piece:
    __slots__ = 'number objects part parts functions points bytes own needs hubs wave open unlocks'.split()


def split(functions, cost, limit):
    """Cut a long object into runs of about equal cost, in the order of the functions. The rest is
    shared out anew after each cut, so one enormous function does not leave crumbs behind it."""
    out, run, have = [], [], 0
    left = sum(cost(f) for f in functions)
    share = left / max(1, round(left / limit + 0.2))
    for f in functions:
        c = cost(f)
        if run and have + c / 2 > share and left > limit * 0.4:
            out.append(run)
            run, have = [], 0
            share = left / max(1, round(left / limit + 0.2))
        run.append(f)
        have += c
        left -= c
    return out + [run] if run else out


def pieces(needs, by_obj, first_cost, run_of):
    """Objects cut or put together to one sitting each."""
    out = []

    def make(objects, functions, part=1, parts=1):
        p = Piece()
        p.objects, p.functions, p.part, p.parts = objects, functions, part, parts
        p.points, p.bytes = sum(first_cost(f) for f in functions), sum(f.size for f in functions)
        p.own = {h for h, ob in needs.home.items() if ob in objects and h not in needs.hubs}
        p.needs = set().union(*(needs.headers(ob) for ob in objects)) if objects else set()
        p.hubs = {h for h in needs.hubs if h in needs.home and needs.objects[h] & set(objects)}
        p.wave = p.open = p.unlocks = None
        out.append(p)
    rest = [ob for ob in sorted(by_obj) if ob not in NO_CODE]
    make(list(NO_CODE), [])
    small = []
    for ob in rest:
        cost = sum(first_cost(f) for f in by_obj[ob])
        if cost > SITTING * 0.75:
            runs = split(by_obj[ob], first_cost, SITTING)
            for i, r in enumerate(runs, 1):
                make([ob], r, i, len(runs))
        else:
            small.append((ob, cost))
    while small:  # put small ones together: the same folder, then most open headers in common, then nearest
        ob, cost = small.pop(0)
        group = [ob]
        while True:
            have = set().union(*(needs.headers(g) for g in group))
            fit = [(-len(have & needs.headers(b)), abs(b - ob), b, c) for b, c in small
                   if cost + c <= SITTING * 1.1 and run_of[b] == run_of[ob] and (b in JPEG) == (ob in JPEG)]
            if not fit:
                break
            _, _, b, c = min(fit)
            group.append(b)
            cost += c
            small = [s for s in small if s[0] != b]
        make(sorted(group), [f for g in sorted(group) for f in by_obj[g]])
    return out


def schedule(needs, plan):
    """Give every piece a wave. Small and independent first, but long objects begin in time."""
    left = list(plan)
    done_parts = collections.Counter()
    settled = set()
    wave = 0
    while left:
        wave += 1
        ready = [p for p in left if done_parts[tuple(p.objects)] == p.part - 1]
        remaining = len(left) / SIDE_BY_SIDE

        def opened(p):
            return {h for h in p.needs if h not in settled}

        def foreign(p):
            return {h for h in opened(p) if h not in p.own and h in needs.home}

        def key(p):
            late = p.parts - p.part + 1 >= remaining - 1  # its other parts would not fit in any more
            bases = {b for h in p.own for b in needs.bases.get(h, ()) if b not in needs.hubs} - settled - p.own
            waiting = {h for h in p.hubs if h not in settled and needs.home[h] not in p.objects}
            return (not late, len(bases), len(foreign(p)), p.part == 1, len(waiting), p.points, p.objects)
        chosen = []
        for p in sorted(ready, key=key):
            mine = opened(p) | (p.own - settled)
            if p.objects[0] in JPEG and any(q.objects[0] in JPEG for q in chosen):
                continue  # one at a time: a track of its own beside the game's code
            if len(chosen) < SIDE_BY_SIDE and all(not mine & (opened(q) | (q.own - settled)) for q in chosen):
                p.wave, p.open = wave, sorted(foreign(p))
                chosen.append(p)
        for p in chosen:
            left.remove(p)
            done_parts[tuple(p.objects)] += 1
            if p.part == p.parts:
                p.unlocks = sorted((p.own | {h for h in needs.hubs if needs.home.get(h) in p.objects}) - settled)
                settled |= p.own | {h for h in p.needs if h not in needs.home} | set(p.unlocks)
    plan.sort(key=lambda p: (p.wave, p.objects, p.part))
    for i, p in enumerate(plan, 1):
        p.number = i
    return plan


def conflicts(needs, plan):
    """Broken rules, in words; nothing if the plan is sound."""
    out, settled, done = [], set(), collections.Counter()
    waves = collections.defaultdict(list)
    for p in plan:
        waves[p.wave].append(p)
    for w in sorted(waves):
        ps = waves[w]
        if len(ps) > SIDE_BY_SIDE:
            out.append(f'wave {w}: {len(ps)} pieces')
        for i, p in enumerate(ps):
            if done[tuple(p.objects)] != p.part - 1:
                out.append(f'wave {w}: part {p.part} of {p.objects} out of turn')
            for q in ps[:i]:
                if set(p.objects) & set(q.objects):
                    out.append(f'wave {w}: object in two pieces {p.objects} {q.objects}')
                both = ((p.needs | p.own) & (q.needs | q.own)) - settled - needs.hubs
                if both:
                    out.append(f'wave {w}: {p.objects} and {q.objects} both touch {sorted(both)}')
        for p in ps:
            done[tuple(p.objects)] += 1
            if p.part == p.parts:
                settled |= p.own | {h for h in p.needs if h not in needs.home}
    return out
