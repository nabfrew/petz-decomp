"""Sizes, members and fields of the classes, from what the machine code does with them (objflow.py).

    x = evidence()      .size[class] = Size      .fields[class] = {offset: Field}

Every statement carries its reasons. Certain are: the number given to `operator new` for a class that is
constructed there, the element size given to the compiler's array helpers, what pfvector<T> asks for per
element, the place of a virtual base. A by-value argument bounds the size to a four-byte range. Likely: a gap
that leaves room for one answer only. Otherwise a lower limit (last byte touched) and an upper one.
"""
import collections
import functools

from classmap import AMBIGUOUS, ClassMap
from demangle import show, split_scope, types_in
from objflow import BASIC_SIZE, Code, Flow, arg_size, is_class, pointee, strip
from kept import kept
from original import original

VECTORS = ('pfvector_base', 'pfvector', 'pfvector_unsafe', 'pfvector_safe')
RANK = {'unwind': 0, 'ctor': 0, 'dtor': 0, 'vtable': 0, 'array': 0, 'returned': 1, 'method': 2, 'argument': 3}
Part = collections.namedtuple('Part', 'offset name why where count')


class Size:
    """value (None if not known), certainty ('proven', 'likely', ''), low and high limits, reasons."""
    __slots__ = 'value certainty low high reasons conflict slot'.split()

    def __init__(self):
        self.slot = None
        self.value, self.certainty, self.low, self.high, self.reasons, self.conflict = None, '', 0, None, [], ''


def argument_bounds(size, slot, function):
    """VC6 x86 rounds a class argument up to a multiple of four, even for a packed struct."""
    if slot <= 0 or slot % 4:
        return
    size.slot = slot
    size.low = max(size.low, slot - 3)
    size.high = min(size.high, slot) if size.high is not None else slot
    size.reasons.append((slot, f'argument slot of {function} (including padding)'))
    if size.low > size.high or size.value is not None and not slot - 3 <= size.value <= slot:
        size.conflict = size.conflict or f'argument slot of {slot} bytes disagrees with class size'


class Field:
    __slots__ = 'offset size sizes type type_how type_votes kind reads writes functions step getters setters count'.split()

    def __init__(self, offset):
        self.offset, self.size, self.type, self.type_how, self.kind = offset, 0, None, '', ''
        self.sizes, self.type_votes = collections.Counter(), collections.Counter()
        self.reads = self.writes = self.step = self.count = 0
        self.functions, self.getters, self.setters = set(), set(), set()


def template(name):
    """('pfvector', [arguments]) or (name, [])"""
    if not name.endswith('>') or len(split_scope(name)) > 1:
        return name, []
    head, rest = name.split('<', 1)
    out, depth, start = [], 0, 0
    rest = rest[:-1]
    for i, c in enumerate(rest):
        depth += (c == '<') - (c == '>')
        if c == ',' and not depth:
            out.append(rest[start:i].strip())
            start = i + 1
    return head, out + [rest[start:].strip()]


def read_type(text):
    """The type tuple of a template argument as demangle.show() writes it."""
    text = text.strip()
    if text.endswith('*'):
        return 'ptr', '', read_type(text[:-1])
    if text.endswith(' const'):
        return 'cv', 'const', read_type(text[:-6])
    for tag in ('class', 'struct', 'union', 'enum'):
        if text.startswith(tag + ' '):
            return tag, text[len(tag) + 1:]
    return text,


def _counters():  # with a name, so that the evidence can be kept in a file
    return collections.defaultdict(collections.Counter)


class Evidence:
    def __init__(self, o, cm=None):
        self.o, self.cm = o, cm or ClassMap(o)
        self.code = Code(o, self.cm)
        self.types = {}  # (class, offset in it) -> type
        self._template_types()
        self.size, self.ends, self.parts = {n: Size() for n in self.cm.classes}, {}, {}
        self._layout()
        self.done = {}  # rva -> ({what Flow asked for: answer}, events)
        for _ in range(3):  # what one round finds out about fields lets the next see further
            self._run()
            self._sizes()
            self._layout()
            self._types()
        self.done = None
        self._fields()  # finds the last sizes, from what stands around
        self._parts()
        self._fields()
        # Apply after field inference. Its small-gap heuristic would promote the padded
        # upper bound straight back to a likely size.
        for c in self.cm.classes.values():
            for _, n in c.methods:
                self._by_value(n)

    # -- templates: the same source for every instance
    def _template_types(self):
        for c in self.cm.classes:
            head, args = template(c)
            if head in VECTORS and args:
                self.types[c, 0] = 'ptr', '', read_type(args[0])
                self.types[c, 4] = self.types[c, 8] = 'int',
            elif head == 'XTSmartPtr' and args:
                self.types[c, 12] = read_type(args[0])

    def type_at(self, cls, off):
        t = self.types.get((cls, off))
        if t is None:
            own, rel, _ = self.owner(cls, off)
            t = self.types.get((own, rel))
        return t

    def _run(self):
        """Follow every function. The types of fields are all that changes from round to round, so a function
        that would get the same answers as last time has the same events."""
        flow = Flow(self.code, self)
        self.answers = {}  # (class, offset) -> type, in this round
        self.events = collections.defaultdict(list)
        self.frames = collections.Counter()
        for f in self.o.functions:
            if f.obj and f.kind != 'init':
                was = self.done.get(f.rva)
                if was is None or any(self.answer(k) != t for k, t in was[0].items()):
                    self.asked = {}
                    events = flow.run(f)
                    was = self.done[f.rva] = self.asked, events
                for e in was[1]:
                    if e[0] == 'frame':
                        self.frames[e[1]] += 1
                    else:
                        self.events[e[0]].append((f.rva,) + e[1:])

    def answer(self, key):
        if key not in self.answers:
            self.answers[key] = self.type_at(*key)
        return self.answers[key]

    def get(self, key):  # what Flow asks: the type of a field
        t = self.asked[key] = self.answer(key)
        return t

    # -- sizes
    def _sizes(self):
        ev, cm = self.events, self.cm
        exact = collections.defaultdict(lambda: collections.defaultdict(set))  # class -> size -> reasons
        weak = collections.defaultdict(lambda: collections.defaultdict(set))
        start = collections.defaultdict(set)  # class constructed at the start of something larger, or itself
        where = lambda f: self.o.by_rva[f].name
        for f, at, n, cls, why in ev['new']:
            (exact[cls] if why == 'vtable' else start[cls].add(n) or exact[cls])[n].add(f'new in {where(f)}')
        for cls, sizes in start.items():
            if len(sizes) > 1:  # only the constructor of its first part or base was seen: the least is its own
                for n in sizes - {min(sizes)}:
                    del exact[cls][n]
        for f, at, holder, off, cls, size, count in ev['array']:
            exact[cls][size].add(f'array in {where(f)}')
        for f, at, cls, k, extra in ev['newarr']:
            head, args = template(cls or '')
            if head in VECTORS and args:
                t = read_type(args[0])
                n = where(f)
                if is_class(t) and any(w in n for w in ('llocate@', 'SetSize@', '??0', '??4', 'Copy@', 'Append')):
                    exact[t[1]][k].add(f'new[] in {n}')
        for f, at, cls, n in ev['copy']:
            weak[cls][n].add(f'copied whole in {where(f)}')
        for a, (n, gap) in self.code.globals.items():
            t = strip(n.type)
            if is_class(t):
                weak[t[1]][-gap].add(f'{n.text} has {gap} bytes')
        self.size = {}
        for name in cm.classes:
            s = self.size[name] = Size()
            for n, why in sorted(exact[name].items()):
                s.reasons += [(n, w) for w in sorted(why)]
            for n, why in sorted(weak[name].items()):
                if n < 0:
                    s.high = min(s.high or 1 << 30, -n)
                else:
                    s.reasons += [(n, w) for w in sorted(why)]
            head, args = template(name)
            if head in VECTORS or head == 'XTSmartPtr':  # the same for all; larger things only begin with one
                exact[name].clear()
                s.reasons = []
            if head in VECTORS:
                exact[name][12].add('data, size, allocated: seen as array element of 12 bytes for four instances')
                s.reasons.append((12, 'template'))
            elif head == 'XTSmartPtr':
                exact[name][16].add('template')
                s.reasons.append((16, 'template'))
            values = [n for n in exact[name] if exact[name][n]]
            if len(values) == 1:
                s.value, s.certainty = values[0], 'proven'
            elif values:
                s.conflict = ', '.join(map(str, sorted(values)))
        self._virtual_bases()
        self._base_limits()
        self._guess_ends()

    def _guess_ends(self):
        """A base whose size nothing tells: it ends behind the last byte that its own functions touch, and
        the first byte behind it that a derived class touches should be the next one."""
        last = collections.Counter()
        touched = collections.defaultdict(set)
        for f, at, cls, off, size, how, src, step in self.events['access']:
            if src == 'this' and off >= 0:
                touched[cls].add(off)
                if not step:
                    last[cls] = max(last[cls], off + size)
        for f, at, cls, off, n, how, src in self.events['block']:
            if src == 'this' and off >= 0:
                touched[cls].add(off)
                last[cls] = max(last[cls], off + n)
        for f, at, cls, off, part, why in self.events['part']:
            if RANK[why] == 0 and off >= 0 and cls != part:
                touched[cls].add(off)
                last[cls] = max(last[cls], off + (self.size[part].value or 0))
        self.ends = {}
        inside = collections.defaultdict(set)
        for f, at, cls, off, part, why in self.events['part']:
            if cls in self.cm.classes and part != cls:
                for s in self.cm.classes[cls].subobjects:
                    for b in self.cm.classes[s.name].bases:
                        if None not in (s.offset, b.offset) and off > s.offset + b.offset and not b.virtual:
                            inside[s.name, b.offset].add((off - s.offset - b.offset, part))
        derived = collections.defaultdict(list)
        for c in self.cm.classes.values():
            for b in c.bases:
                if not b.virtual and b.offset is not None and self.size[b.name].value is None:
                    derived[b.name].append((c.name, b))
        for name, users in derived.items():
            s = self.size[name]
            plain = users[0][1].flags & 0x20 or not (self.cm.primary(name) or name in self.cm.least)
            low = (max(last[name], 0 if plain else 4) + 3) // 4 * 4
            for r, part in {(r, part) for c, b in users for r, part in inside[c, b.offset]}:
                n = r + (self.size[part].value or 0)  # the same member in two derived classes: it is the base's
                if sum((r, part) in inside[c, b.offset] for c, b in users) > 1 and (s.high is None or n <= s.high):
                    low = max(low, n)
            after = {c: {t - b.offset for t in touched[c] if t - b.offset >= low} for c, b in users}
            after = {c: t for c, t in after.items() if t}
            room = min((self.size[c].high - b.offset for c, b in users if self.size[c].high is not None), default=1 << 30)
            for c, t in after.items():
                if min(t) <= room and (s.high is None or low <= s.high) and min(t) < self.ends.get(name, (1 << 30,))[0]:
                    self.ends[name] = min(t), min(t) == low, c
        for name, (n, good, by) in self.ends.items():
            if good or n == self.size[name].high:
                s = self.size[name]
                s.value, s.certainty = n, 'likely'
                s.reasons.append((n, f'its own functions touch nothing behind that, the first field of {by} is there'))

    def _virtual_bases(self):
        """They stand at the end, their places are in the vbtable. Where the size of the whole is known,
        too, the difference is the size of the last one: the same number each time. No filling follows, even
        where a double asks for places divisible by 8."""
        left = collections.defaultdict(lambda: collections.defaultdict(list))
        last = {}
        for c in self.cm.classes.values():
            vb = [x for x in c.virtual_bases if x.offset is not None]
            if vb:
                x = last[c.name] = max(vb, key=lambda x: (x.offset, -c.subobjects.index(x)))
                if self.size[c.name].value:
                    left[x.name][self.size[c.name].value - x.offset].append(c.name)
        for b, by in left.items():
            s = self.size[b]
            for n, names in by.items():
                s.reasons.append((n, f'what is left at the end of {len(names)} classes: {", ".join(sorted(names)[:3])}'))
            if len(by) > 1:
                s.conflict = ', '.join(map(str, sorted(by)))
            elif s.value is None and len(names) > 2:
                s.value, s.certainty = n, 'proven'
        for name, x in last.items():
            s, b = self.size[name], self.size[x.name]
            if b.value:
                s.reasons.append((x.offset + b.value, 'place of the virtual base + its size'))
                if s.value is None:
                    s.value, s.certainty = x.offset + b.value, b.certainty

    def _by_value(self, n):
        """A function that takes away its arguments itself tells how much stack space they occupy."""
        if n.kind != 'function' or n.conv not in ('__thiscall', '__stdcall') or n.special in ('ctor',):
            return
        udt = [strip(a)[1] for a in n.args if is_class(strip(a))]
        if len(set(udt)) != 1 or ('...',) in n.args:
            return
        f = self.o.named.get(n.text)
        if not f:
            return
        ins = self.code.insns[f[0].rva]
        pops = {x[3][0][1] if x[3] else 0 for x in ins if x[2] == 'ret'}
        if len(pops) != 1:
            return
        rest = sum(arg_size(a) for a in n.args if not is_class(strip(a)))
        if n.ret and is_class(strip(n.ret)):
            rest += 4  # hidden address of the result
        k, r = divmod(pops.pop() - rest, len(udt))
        if not r and udt[0] in self.size:
            argument_bounds(self.size[udt[0]], k, n.text)

    def part_size(self, name):
        """Without virtual bases: what a derived class puts its own fields behind."""
        c = self.cm.classes[name]
        vb = [x.offset for x in c.virtual_bases if x.offset is not None]
        if vb:
            return min(vb)
        s = self.size[name]
        if s.value is not None:
            return s.value
        return min((n for n in (self.ends.get(name, (None,))[0], s.high) if n is not None), default=None)

    def _base_limits(self):
        """A base ends where the next base begins, or before the end of a class derived from it. The pointer
        to the table of virtual bases stands right behind the ordinary bases, too."""
        gaps = collections.defaultdict(dict)
        for c in self.cm.classes.values():
            own = [b for b in c.bases if b.virtual]
            plain = [b for b in c.bases if not b.virtual]
            if own and plain and not any(self.cm.classes[b.name].virtual_bases for b in plain):
                b = max(plain, key=lambda b: b.offset)
                gaps[b.name].setdefault(own[0].vbptr - b.offset, c.name)
        for c in self.cm.classes.values():
            places = sorted({x.offset for x in c.subobjects if x.offset is not None})
            next_ = {b.offset for b in c.bases if not b.virtual}
            end = self.size[c.name].value
            for b in c.bases:
                if b.offset is None or b.virtual:
                    continue
                s = self.size[b.name]
                after = next((p for p in places if p > b.offset and not
                              any(x.offset == p and self._inside(c, x, b) for x in c.subobjects)), end)
                if after is not None and not self.cm.classes[b.name].virtual_bases:
                    n = after - b.offset
                    if after in next_:  # another base follows at once, on a place divisible by 4 or 8
                        gaps[b.name].setdefault(n, c.name)
                    if s.high is None or n < s.high:
                        s.high = n
                    if s.value and s.value > n:
                        s.conflict = f'{s.value}, but {c.name} leaves {n}'

        for name, by in gaps.items():
            s, n = self.size[name], min(by)
            for k, c in sorted(by.items()):
                s.reasons.append((k, f'in {c} the next base or pointer follows'))
            if s.value is None:
                s.value, s.certainty = n, 'proven' if n % 8 or len(by) > 1 else 'likely'
            elif not n - 8 < s.value <= n:
                s.conflict = f'{s.value}, but in {by[n]} the next base stands {n} behind it'

    @staticmethod
    def _inside(c, x, b):
        while x.parent is not None:
            if c.subobjects[x.parent].name == b.name and c.subobjects[x.parent].offset == b.offset:
                return True
            x = c.subobjects[x.parent]
        return False

    # -- which class a byte belongs to
    def _layout(self):
        """parts[class] = [(offset, base)] nearest bases with their places; own[class] = where its own
        fields begin (None: not known)."""
        self.owners = {}
        self.own = {}
        self.like = {}  # classes without descriptions: base by the names of the template
        for name, c in self.cm.classes.items():
            head, args = template(name)
            if head == 'pfvector' and f'pfvector_base<{args[0]}{" " if args[0].endswith(">") else ""}>' in self.cm.classes:
                self.like[name] = f'pfvector_base<{args[0]}{" " if args[0].endswith(">") else ""}>'
            elif head in ('pfvector_unsafe', 'pfvector_safe') and f'pfvector<{args[0]},char const *>' in self.cm.classes:
                self.like[name] = f'pfvector<{args[0]},char const *>'

        def own(name):
            if name in self.own:
                return self.own[name]
            c = self.cm.classes[name]
            end = 0
            if any(v.offset == 0 for v in c.vtables) or name in self.cm.least:
                end = 4
            if name in self.like:
                end = 12
            for b in c.bases:
                if b.virtual:
                    if b.offset is not None and b.vbptr >= end:
                        end = b.vbptr + 4 if not any(x.vbptr != b.vbptr for x in c.bases if x.virtual) else end
                    continue

                n = self.part_size(b.name)
                if n is None:
                    n = own(b.name) or 0
                end = max(end, b.offset + n)
            self.own[name] = end
            return end
        for name in self.cm.classes:
            own(name)

    def empty(self, name):
        return self.size[name].value == 0

    def owner(self, cls, off, depth=0):
        """(class that declares the byte, offset in that class, kind): kind 'own', 'head' (vtable pointer
        and the like), 'virtual' (lies in a virtual base)."""
        c = self.cm.classes.get(cls)
        if c is None or depth > 12:
            return cls, off, 'own'
        if cls in self.like and off < 12:
            return self.owner(self.like[cls], off, depth + 1)
        for x in c.virtual_bases:
            if x.offset is not None and x.parent is not None and off >= x.offset and \
                    self.size.get(x.name) and off < x.offset + (self.size[x.name].value or 0):
                own, rel, _ = self.owner(x.name, off - x.offset, depth + 1)
                return own, rel, 'virtual'
        best = None
        for b in c.bases:
            if not b.virtual and b.offset <= off and off < self.own.get(cls, 0):
                if best is None or b.offset > best.offset or b.offset == best.offset:
                    best = b
        if best is not None:
            n = self.part_size(best.name)
            if n is None or off - best.offset < n:
                return self.owner(best.name, off - best.offset, depth + 1)
        if off < self.own.get(cls, 0):
            return cls, off, 'head'
        for r, p in self.parts.get(cls, {}).items():
            n = self.size[p.name].value
            if n and r <= off < r + n * (-p.count if p.count < 0 else 1) and p.name != cls:
                return self.owner(p.name, (off - r) % n, depth + 1)[:2] + ('part',)
        return cls, off, 'own'

    # -- types of fields
    def _types(self):
        votes = collections.defaultdict(_counters)
        for f, at, cls, off, t, why in self.events['type']:
            own, rel, kind = self.owner(cls, off)
            if kind != 'head':
                votes[own, rel][why][self.plain(t)] += 1
        self.votes = votes
        for key, by in votes.items():
            if key in self.types and template(key[0])[1]:
                continue
            t = self.decide(by)
            if t is not None:
                self.types[key] = t
        self._parts()

    @staticmethod
    def plain(t):
        """References as pointers, no const outside: what a field can be."""
        t = strip(t)
        if t[0] in ('ptr', 'ref'):
            return 'ptr', '', t[2]
        return t

    def derives(self, a, b):
        return any(s.name == b for s in self.cm.classes[a].subobjects) if a in self.cm.classes else False

    def decide(self, by):
        """One type for a field: used as (method, passed) must be a base of it, stored is one that fits."""
        everything = collections.Counter()
        for c in by.values():
            everything.update(c)
        enums = [t for t in everything if t[0] == 'enum']
        if len(enums) == 1 and not any(is_class(pointee(t)) for t in everything):
            return enums[0]
        used = [pointee(t) for w in ('method', 'passed', 'returned') for t in by.get(w, ()) if is_class(pointee(t))]
        used = [t for t in used if not t[1].startswith('XDLink')] or used
        stored = [pointee(t) for t in by.get('stored', ()) if is_class(pointee(t))]
        pick = None
        for group in (used, stored):
            for t in dict.fromkeys(group):
                if pick is None or self.derives(t[1], pick[1]):
                    pick = t
                elif pick != t and not self.derives(pick[1], t[1]) and group is used:
                    return None
            if pick is not None:
                return 'ptr', '', pick
        for why in ('returned', 'stored', 'passed'):
            if by.get(why):
                best = by[why].most_common(2)
                if len(best) == 1 or best[0][1] > best[1][1]:
                    return best[0][0]
        return None

    # -- objects inside objects
    def _parts(self):
        self.parts = {}
        found = collections.defaultdict(lambda: collections.defaultdict(lambda: [9, set(), 0]))
        for f, at, cls, off, part, why in self.events['part']:
            if off < 0 or cls not in self.cm.classes or part == cls:
                continue
            c = self.cm.classes[cls]
            if any(s.name == part and s.offset == off for s in c.subobjects) or self.derives(part, cls):
                continue
            own, rel, kind = self.owner(cls, off)
            if template(own)[0] in VECTORS or own == part and rel == 0 or kind == 'virtual' or self.derives(own, part) and rel == 0:
                continue
            if rel == 0 and self.like.get(own) == part:
                continue
            x = found[own, rel][part]
            x[0] = min(x[0], RANK[why])
            x[1].add((why, f))
            x[2] += 1
        for f, at, cls, off, part, size, count in self.events['array']:
            if cls and off is not None:
                own, rel, kind = self.owner(cls, off)
                x = found[own, rel][part]
                x[0] = 0
                x[1].add(('array', f))
                x[2] = -(count or 1)
        self.parts = collections.defaultdict(dict)
        for (own, rel), by in found.items():
            best = None
            for name in sorted(by, key=lambda n: (by[n][0], n)):
                if best is None:
                    best = name
                elif by[name][0] == 0 and (self.derives(name, best) or self._like(name, best)):
                    best = name
                elif by[name][0] > 0 and by[best][0] > 0 and self.derives(name, best):
                    best = name
            rank, why, count = by[best]
            self.parts[own][rel] = Part(rel, best, sorted({w for w, _ in why}, key=lambda w: (RANK[w], w)),
                                        sorted({w for _, w in why}), count)
        for own in list(self.parts):  # what lies inside a member belongs to that
            by = self.parts[own]
            for rel in sorted(by):
                p = by.get(rel)
                n = p and self.size[p.name].value
                if not n or p.name == own or p.count < 0:
                    continue
                for r in [r for r in by if rel < r < rel + n]:
                    inner = by.pop(r)
                    if inner.name != p.name:
                        self.parts[p.name].setdefault(r - rel, inner._replace(offset=r - rel))
        self.maybe_base = {}  # an object at the start of a class that has no description: base or first field
        for own, by in self.parts.items():
            if 0 in by and not self.cm.classes[own].rtti:
                self.maybe_base[own] = by[0]

    def _like(self, a, b):
        while a in self.like:
            a = self.like[a]
            if a == b:
                return True
        return False

    # -- fields
    def _fields(self):
        self.fields = collections.defaultdict(dict)
        self.low, self.beyond = collections.Counter(), collections.Counter()
        for f, at, cls, off, size, how, src, step in self.events['access']:
            if off < 0:
                continue
            own, rel, kind = self.owner(cls, off)
            if kind == 'head':
                continue
            if src in ('arg', 'global', 'call', 'field', 'mixed', 'result') and step:
                continue  # perhaps an array of such objects
            limit = self.part_size(own)
            if src != 'this' and limit is not None and rel >= limit:
                self.beyond[cls] += 1  # the pointer was of the base's type, the object is of a derived class
                continue
            if not step and src == 'this':
                self.low[own] = max(self.low[own], rel + size)
            d = self.fields[own].setdefault(rel, Field(rel))
            d.sizes[size] += 1
            d.count += 1
            d.functions.add(f)
            if how[0] == 'r':
                d.reads += 1
            else:
                d.writes += 1
            if step:
                d.step = min(d.step, step) if d.step else step
            if len(how) > 1 and how[1] not in d.kind:
                d.kind += how[1]
        for f, at, cls, off, n, how, src in self.events['block']:
            if off >= 0:
                own, rel, kind = self.owner(cls, off)
                if kind != 'head' and src == 'this' and rel + n <= (self.size[own].value or 1 << 30):
                    self.low[own] = max(self.low[own], rel + n)
        for which in ('getter', 'setter'):
            for f, at, cls, off, fn in self.events[which]:
                own, rel, kind = self.owner(cls, off)
                if rel in self.fields[own]:
                    (self.fields[own][rel].getters if which == 'getter' else self.fields[own][rel].setters).add(fn)
        for own, by in self.fields.items():
            for rel, d in by.items():
                d.size = max(d.sizes)
                t = self.types.get((own, rel))
                if t is not None:
                    d.type, d.type_how = t, '+'.join(sorted(self.votes[own, rel])) or 'template'
        for name, s in self.size.items():
            if template(name)[0] in VECTORS:
                s.low = 12
                continue
            s.low = max(self.low[name], self.own.get(name) or 0,
                        max((r + (self.size[p.name].value or 0) for r, p in self.parts.get(name, {}).items()
                             if RANK[p.why[0]] == 0), default=0))
            if s.value and s.low > (self.part_size(name) or 0) and not self.cm.classes[name].virtual_bases:
                s.conflict = s.conflict or f'{s.value}, but byte {s.low - 1:#x} is used'
        for name, by in self.parts.items():  # a member ends where the next one begins
            places = sorted(set(by) | set(self.fields.get(name, ())))
            for r, p in by.items():
                s = self.size[p.name]
                if s.value is None and p.count > 0:
                    after = [x for x in places if x >= r + max(s.low, 1)]
                    if after and (s.high is None or after[0] - r < s.high):
                        s.high = after[0] - r
        for name, s in self.size.items():
            if s.value is None and s.high is not None and 0 <= s.high - s.low < 4 and s.low:
                s.value, s.certainty = s.high, 'likely'
                s.reasons.append((s.high, 'no room for more between the last byte used and what follows'))


@functools.lru_cache(None)
def evidence():
    """That of the original exe, made once in a process and kept (tools/kept.py). Who changes something in it puts it back."""
    return kept('evidence', lambda: Evidence(original()))
