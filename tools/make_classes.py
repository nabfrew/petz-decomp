"""Makes everything in docs/classes/ again from the player's game files: the map of all classes. About
20 seconds, one process. What each column means: docs/classes.md.

    python tools/make_classes.py                write
    python tools/make_classes.py --check        only compare with what is there; exit 1 on a difference
    python tools/make_classes.py --no-compiler  without the proof by the compiler (the column stays as it is)

By hand, and only repeated here: tools/class_notes.csv (what petz-re says about fields, import_notes.py)
and tools/enum_values.csv.
"""
import argparse
import collections
import csv
import io
import re
import sys

from demangle import full, parse, show, split_scope, types_in
from dll_names import from_modules
from evidence import RANK, evidence, template
from make_map import ranges, source_files, x
from pecoff import ROOT
from prove_classes import NOT_OURS, STREAMS, Skeleton, declaration

OUT = 'docs/classes/'
SDK = [(r'(tag[A-Z]|H[A-Z]+__$|_iobuf|_stat|_EXCEPTION|_RTL|IDirectSound)', 'windows.h, dsound.h, stdio.h'),
       (r'(jpeg_|JQUANT|JHUFF|jvirt_|d_derived|bitread|backing_store|box$)', 'jpeglib.h, jpegint.h')]
SHARED = {'pfvector_base': 'PfVector.h', 'pfvector': 'PfVector.h', 'pfvector_unsafe': 'PfVector.h',
          'pfvector_safe': 'PfVector.h', 'pfarray': 'PfVector.h', 'XTSmartPtr': 'XDLink.h', 'XDLink': 'XDLink.h',
          'XTRefCountSmartPtr': 'XDLink.h', 'XSmartObject': 'XDLink.h', 'XRefCountSmartObject': 'XDLink.h',
          'XTPoint': 'XPoint.h', 'XTRect': 'XPoint.h', 'XTSize': 'XPoint.h', 'CXTRect': 'XPoint.h'}
WORDS = [(r'\b(bool|byte|u8|s8|char)\b(?!\s*\*)', {1}), (r'\b(s16|u16|short|word)\b(?!\s*\*)', {2}),
         (r'\b(double|f64)\b(?!\s*\*)', {8, 4}), (r'\b(int|s32|u32|float|f32|dword|long)\b(?!\s*\*)', {4}),
         (r'\b(ptr|pointer)\b', {4})]
# tables of names in the exe that an enum's values seem to count through: enum -> (table, step, first value)
NAME_TABLES = {'CueType': ('?theCueName@@3PAPADA', 4, 0), 'CallbackType': ('?theCallbackName@@3PAPADA', 4, 0),
               'FudgerType': ('?theFudgeName@@3PAPADA', 4, 0), 'EClothType': ('s_ClothType@ClothingInfo', 4, 0),
               'EBodyArea': ('c_BodyAreaInfo@XSpeciesInfo', 8, 0)}
IDLE = set('at into to of the a an and or is in on by for with from its his not no if else then only when as'.split())


def table(head, rows):
    s = io.StringIO()
    w = csv.writer(s, lineterminator='\n')
    w.writerow(head.split())
    w.writerows(rows)
    return s.getvalue()


def natural(name):
    return [int(p) if p.isdigit() else p.lower() for p in re.split(r'(\d+)', name)], name


class Map:
    def __init__(self, compiler=True):
        self.ev = evidence()
        self.o, self.cm = self.ev.o, self.ev.cm
        self.modules, self.dll_names, self.dll_slots = from_modules(self.cm)
        self.sk = Skeleton(self.ev, self.dll_slots)
        self.differs = self.sk.compare(self.sk.compile()) if compiler else None
        self.names = sorted(self.cm.classes, key=natural)
        self._uses()
        self._homes()
        self._notes()

    # -- who uses a class
    def _uses(self):
        """class -> objects: it holds one of its functions, calls one, names it in a signature, touches a
        field of it."""
        self.uses = collections.defaultdict(set)
        self.defines = collections.defaultdict(collections.Counter)
        known = self.cm.classes

        def types(n):
            out = {n.cls} if n.cls in known else set()
            for t in ([n.ret, n.type] + list(n.args or ())):
                if t is not None:
                    out |= {c for _, c in types_in(t) if c in known}
            return out
        by_rva = {a: set().union(*(types(n) for n in ns)) for a, ns in self.cm.parsed.items()}
        for f in self.o.functions:
            if not f.obj:
                continue
            for c in by_rva.get(f.rva, ()):
                self.uses[c].add(f.obj)
            if f.record and f.record.aux.selection == 1:
                for n in self.cm.parsed.get(f.rva, ())[:1]:
                    if n.cls in known:
                        self.defines[n.cls][f.obj] += 1
            for i, field in enumerate(f.fields):
                for c in by_rva.get(field.target - (f.addends[i] if f.addends else 0), ()):
                    self.uses[c].add(f.obj)
        for cls, by in self.ev.fields.items():
            for d in by.values():
                self.uses[cls] |= {self.o.by_rva[f].obj for f in d.functions}

    def _homes(self):
        files = source_files(self.o)
        self.home, self.header = {}, {}
        for n in self.names:
            c, outer = self.cm.classes[n], split_scope(n)[0]
            by = self.defines.get(n)
            obj = min(by, key=lambda o: (-by[o], o)) if by else None
            self.home[n] = obj, files[obj][1] if obj in files else ''
        for n in self.names:
            outer = split_scope(n)[0]
            head, args = template(outer)
            chain = {s.name for s in self.cm.classes[outer].subobjects} if outer in self.cm.classes else set()
            sdk = next((h for p, h in SDK if re.match(p, outer)), None)
            if sdk:
                self.header[n] = sdk, 'known'
            elif outer in STREAMS and outer not in ('chksum_ostream', 'chksum_streambuf', 'myistrstream') or outer in NOT_OURS:
                self.header[n] = 'iostream.h, strstrea.h, typeinfo.h', 'known'
            elif head in SHARED:
                self.header[n] = SHARED[head], 'guess'
            elif chain & {'Goal', 'Plan', 'State'}:
                self.header[n] = (chain & {'Goal', 'Plan', 'State'}).pop() + '.h', 'guess'
            else:
                stem = self.home.get(outer, (None, ''))[1].rsplit('.', 1)[0]
                if stem and (stem.lower() in outer.lower() or outer.lower() in stem.lower()):
                    self.header[n] = stem + '.h', 'likely'
                else:
                    self.header[n] = head + '.h', 'guess'

    # -- what petz-re says
    def _notes(self):
        rank = {'table': 0, 'text': 1, 'label': 2, 'near': 3}
        pet = self.ev.size['PetSprite'].value
        self.notes = collections.defaultdict(list)  # (class, offset) -> [(rank, text, file)]
        self.beyond = []
        with (ROOT / 'tools/class_notes.csv').open(encoding='utf-8', newline='') as h:
            for r in csv.DictReader(h):
                off, said, cls = int(r['offset'], 16), r['said'], r['class']
                k = rank[r['how'].split()[0]]
                if k == 3 and self.ev.size[cls].value is None:
                    continue
                words = re.findall(r'[A-Za-z]{2,}', said)
                if k > 1 and (len([w for w in words if w.lower() not in IDLE]) < 2):
                    continue
                size = self.ev.size[cls].value if cls in self.ev.size else None
                if size is not None and off >= size:
                    if off < 0x3000 or off >= pet or self.ev.derives(cls, 'XSprite'):
                        if k < 2:
                            self.beyond.append((cls, off, size, said, r['file']))
                        continue
                    cls, k = 'PetSprite', 3  # goals, plans and states speak of the pet they work on
                own, rel, _ = self.ev.owner(cls, off)
                self.notes[own, rel].append((k, said, r['file']))
        for v in self.notes.values():
            v.sort()

    # -- the tables
    def classes(self):
        rows = []
        for n in self.names:
            c, s = self.cm.classes[n], self.ev.size[n]
            p = self.cm.primary(n)
            if s.value is None:
                size, sure = '', 'unknown'
            else:
                size, sure = s.value, s.certainty
            proof = ''
            if self.differs is not None and n in self.differs:
                proof = 'differs' if self.differs[n] else 'same'
            why = collections.OrderedDict()
            for v, w in s.reasons:
                why.setdefault(re.sub(r' in \?.*', '', w) if v == s.value else f'{v}: {w}', []).append(w)
            texts = []
            for k, w in why.items():
                texts.append(w[0] if len(w) == 1 else f'{w[0]} and {len(w) - 1} more')
            rows.append((
                n, c.tag or 'class', 'described' if c.rtti else 'as a base' if c.tree else 'functions' if c.methods else 'in names',
                size, sure, s.low or '', s.high or '', len(c.vtables), len(p.slots) if p else '',
                len(self.sk.slots.new.get(n, ())), len(c.methods), len(self.ev.fields.get(n, ())),
                len(self.uses[n]), self.home[n][0] or '', self.home[n][1], self.header[n][0], self.header[n][1], proof,
                '; '.join(texts[:3]), s.conflict))
        return table('class tag known_by size size_is at_least at_most vtables slots new_slots functions fields objects '
                     'home_obj home_file header header_is compiler size_evidence contradiction', rows)

    def bases(self):
        rows = []
        for n in self.names:
            for i, b in enumerate(self.cm.classes[n].bases):
                access = 'private or protected' if b.flags & 4 else 'public'
                rows.append((n, i, b.name, '' if b.offset is None else f'0x{b.offset:x}', 'virtual' if b.virtual else '',
                             f'0x{b.vbptr:x}' if b.virtual else '', access,
                             'proven' if self.cm.classes[n].rtti else 'proven, by classes derived from it'))
            if (p := self.ev.maybe_base.get(n)) and not self.cm.classes[n].bases:
                rows.append((n, 0, p.name, '0x0', '', '', 'public', 'guess: base or first field'))
        return table('class order base offset virtual pointer_at access certainty', rows)

    def slots(self):
        """Only what a class declares or overrides; everything else is as in its base."""
        rows = []
        for c, v in sorted(self.cm.all_vtables, key=lambda t: (natural(t[0].name), t[1].offset or 0, t[1].rva)):
            rows.append((c.name, x(v.rva + self.o.image.base), '' if v.offset is None else f'0x{v.offset:x}',
                         v.target[0] if v.target else c.name, 'all', len(v.slots), '', '', ''))
            for s in v.slots:
                new = v.offset == 0 and s.first == c.name
                if not (new or s.own or s.pure and not self._same_as_base(c, v, s)):
                    continue
                key = s.first, s.index
                name, source = s.text, ''
                if s.pure:
                    name = s.true or min(self.dll_slots.get(key, {'': []}))
                    source = 'pure; named by ' + (parse(name).cls + (' in ' + self.dll_slots[key][name][0] if not s.true else '')
                                                  if name else 'nobody')
                rows.append((c.name, x(v.rva + self.o.image.base), '' if v.offset is None else f'0x{v.offset:x}',
                             s.first, s.index, 'new' if new else 'overrides', 'yes' if s.pure else '', name, source))
        return table('class vtable offset serves_or_declared_by slot what pure name name_from', rows)

    def _same_as_base(self, c, v, s):
        for b in self.cm.chain(c, v.offset):
            if b != c.name and (p := self.cm.primary(b)) and s.index < len(p.slots):
                return p.slots[s.index].pure
        return False

    def functions(self):
        rows = []
        virtual = collections.defaultdict(list)
        for c, v in self.cm.all_vtables:
            for s in v.slots:
                if s.own:
                    virtual[s.text].append(s.index)
        for n in self.names:
            c = self.cm.classes[n]
            for rva, m in sorted(c.methods, key=lambda t: (t[0], t[1].text)):
                f = self.o.by_rva.get(rva)
                kind = '' if f is None else 'made' if f.kind == 'made' else (
                    'inline' if f.record and f.record.aux.selection == 2 else 'plain')
                rows.append((n, x(rva + self.o.image.base), f.obj if f else '', kind, m.access or '', m.member or '',
                             ' '.join(map(str, sorted(set(virtual.get(m.text, ()))))), self._text(m), m.text, ''))
            for rva, m in sorted(c.statics, key=lambda t: (t[0], t[1].text)):
                rows.append((n, x(rva + self.o.image.base), '', 'data', m.access or '', 'static', '',
                             show(m.type, m.name), m.text, ''))
            for text in sorted(self.dll_names):
                m = parse(text)
                if m.cls == n:
                    rows.append((n, '', '', 'inline' if m.kind == 'function' else 'data', m.access or '', m.member or '', '',
                                 self._text(m), text, f'only in {self.dll_names[text][0]}'))
        return table('class address object kind access member slot declaration name source', rows)

    @staticmethod
    def _text(m):
        if m.kind == 'data':
            return show(m.type, m.name)
        if m.special and m.special not in ('ctor', 'dtor', 'operator', 'conversion'):
            return m.special
        return declaration(m, virtual=False)

    def fields(self):
        rows = []
        self.contradictions = []
        for cls, off, size, said, file in self.beyond:
            self.contradictions.append((cls, f'0x{off:x}', 'note beyond the end', f'the class has {size} bytes', said, file))
        self.known = collections.Counter()
        for n in self.names:
            if (size := self.ev.size[n].value) is not None:
                past = [d for off, d in self.ev.fields.get(n, {}).items() if off >= size]
                if past:  # it treats itself as a derived class
                    who = sorted({self.o.by_rva[f].name for d in past for f in d.functions})
                    self.contradictions.append((n, f'0x{min(d.offset for d in past):x}', 'reaches beyond itself',
                                                f'{size} bytes, but as a derived class: ' + ' '.join(who[:3]), '', ''))
            if template(n)[1] and template(n)[0] in SHARED:
                continue
            by, parts = self.ev.fields.get(n, {}), self.ev.parts.get(n, {})
            inside = {p.name: p for p in parts.values()}
            size = self.ev.size[n].value
            for off in sorted(set(by) | set(parts) | {o for c, o in self.notes if c == n}):
                d, p, notes = by.get(off), parts.get(off), self.notes.get((n, off), [])
                if size is not None and off >= size:
                    continue
                kind, sure, width = '', '', ''
                if p:
                    kind = p.name + (f'[{-p.count}]' if p.count < -1 else '')
                    sure = ('proven', 'likely', 'guess', 'guess')[RANK[p.why[0]]]
                    width = (self.ev.size[p.name].value or 0) * (-p.count if p.count < -1 else 1) or ''
                    how = ' '.join(p.why)
                elif d:
                    width, how = d.size, d.type_how
                    if d.type is not None:
                        kind = show(d.type)
                        votes = d.type_how.split('+')
                        sure = 'proven' if votes == ['template'] else 'likely' if 'returned' in votes or len(votes) > 1 or \
                            'method' in votes else 'guess'
                    elif 'f' in d.kind:
                        kind, sure, how = {8: 'double', 4: 'float'}.get(d.size, ''), 'proven', 'floating point'
                        if len(d.sizes) > 1:
                            sure = 'likely'
                else:
                    how = 'only petz-re'
                name = ''
                for prefix, fs in (('Get', d.getters if d else ()), ('Set', d.setters if d else ())):
                    for f in sorted(fs):
                        m = re.match(r'(?:Get|Set)([A-Z]\w*)$', self._called(f))
                        if m and not name:
                            name = m[1]
                steps = f'array, step {d.step}' if d and d.step else ''
                where = 'proven' if d or p and RANK[p.why[0]] == 0 else 'likely' if p else 'petz-re'
                rows.append((n, f'0x{off:04x}', width, where, kind, sure, how, name, d.reads if d else '',
                             d.writes if d else '', len(d.functions) if d else '', steps,
                             ' | '.join(t for _, t, _ in notes[:2]), notes[0][2] if notes else ''))
                self.known['fields'] += 1
                self.known['typed'] += bool(kind)
                self.known['named'] += bool(name)
                self.known['with a note'] += bool(notes)
                for k, said, file in notes[:1]:
                    if k > 1:
                        continue
                    want = next((w for pat, w in WORDS if re.search(pat, said[:24])), None)
                    if want and d and not p:
                        self.known['notes checked against the code'] += 1
                        if not want & set(d.sizes):
                            self.contradictions.append((n, f'0x{off:x}', 'size', 'the code uses ' +
                                                        ' and '.join(map(str, sorted(d.sizes))) + ' bytes', said, file))
        return table('class offset size offset_is type type_is type_from name_by_function reads writes functions array '
                     'petz_re petz_re_file', rows)

    def _called(self, f):
        text = self.o.by_rva[f].name if isinstance(f, int) else f
        return (parse(text).name or '') if text.startswith('?') else ''

    def contradictions_(self):
        rows = [(n, '', 'size', s.conflict, '', '') for n, s in sorted(self.ev.size.items()) if s.conflict]
        return table('class offset about machine_code petz_re file', rows + sorted(self.contradictions))

    def enums(self):
        values = collections.defaultdict(list)
        with (ROOT / 'tools/enum_values.csv').open(encoding='utf-8', newline='') as h:
            for r in csv.DictReader(h):
                values[r['enum']].append(r)
        used = collections.Counter()
        for ns in self.cm.parsed.values():
            for m in ns:
                for e in {t[1] for t in types_in((m.ret, m.type, tuple(m.args or ()))) if t[0] == 'enum'}:
                    used[e] += 1
        only = {t[1] for by in self.dll_slots.values() for text in by for t in types_in(tuple(parse(text).args)) if t[0] == 'enum'}
        for e, (label, step, first) in NAME_TABLES.items():
            a = next(a for a, ns in self.cm.parsed.items() if any(label in n.text for n in ns))
            relocs, im, i = set(self.o.relocs), self.o.image, 0
            while i == 0 or not any(a + step * i - k in self.o.names.at for k in range(step)):
                if a + step * i not in relocs:  # an empty place, or the end's filling
                    i += 1
                    continue
                word = im.cstr(im.u32(a + step * i) - im.base)
                values[e].append({'value': i + first, 'name': re.sub(r'\W+', '_', word).strip('_'),
                                  'source': f'the exe, table {parse(self.cm.parsed[a][0].text).name}; that the enum counts so is likely'})
                i += 1
        rows = []
        for e in sorted(set(self.cm.enums) | only, key=natural):
            v = values.pop(e, [])
            rows.append((e, used[e], '' if e in self.cm.enums else 'only in the modules', len(v),
                         ' '.join(f'{r["value"]}={r["name"]}' for r in v), v[0]['source'] if v else ''))
        if values:
            raise ValueError(f'enum_values.csv: no such enum {sorted(values)}')
        return table('enum names_using_it where values_known values source', rows)

    def templates(self):
        by = collections.defaultdict(list)
        for n in self.names:
            for part in split_scope(n):
                if template(part)[1] and part == n:
                    by[template(n)[0]].append(n)
        rows = []
        for head in sorted(by, key=natural):
            sizes = {self.ev.size[n].value for n in by[head]} - {None}
            bases = {template(b.name)[0] for n in by[head] for b in self.cm.classes[n].bases}
            if not bases:
                bases = {template(self.ev.like[n])[0] for n in by[head] if n in self.ev.like}
            names = {m.name for n in by[head] for _, m in self.cm.classes[n].methods if m.name} | {
                parse(t).name for t in self.dll_names if template(parse(t).cls)[0] == head and parse(t).name}
            rows.append((head, len(by[head]), ' '.join(map(str, sorted(sizes))) if len(sizes) < 4 else 'by argument',
                         ' '.join(sorted(bases)), ' '.join(sorted(names)), '; '.join(by[head])))
        return table('template instances size base functions all', rows)

    def usage(self):
        return table('class objects list', [(n, len(self.uses[n]), ranges(sorted(self.uses[n]))) for n in self.names])

    def order(self):
        """Headers in an order in which each finds what it needs whole above it; among those that are free,
        the one first that the most objects use."""
        members = collections.defaultdict(list)
        for n in self.names:
            if self.header[n][1] != 'known':
                members[self.header[n][0]].append(n)
        need, objects = collections.defaultdict(set), {}
        for h, ns in members.items():
            objects[h] = set().union(*(self.uses[n] for n in ns))
            for n in ns:
                whole = [b.name for b in self.cm.classes[n].bases]
                if template(n)[0] not in SHARED:  # a template takes any class
                    whole += [p.name for p in self.ev.parts.get(n, {}).values() if RANK[p.why[0]] == 0]
                if n in self.ev.like:
                    whole.append(self.ev.like[n])
                need[h] |= {self.header[w][0] for w in whole if self.header[w][1] != 'known'} - {h}
        waiting = {}  # how many objects wait for a header, itself or through others

        def wait(h, seen):
            for k in need[h]:
                if k not in seen:
                    seen.add(k)
                    wait(k, seen)
            return seen
        reach = {h: wait(h, set()) for h in members}
        waiting = {h: set(objects[h]).union(*[objects[k] for k in members if h in reach[k]]) for h in members}
        done, rows, left = set(), [], set(members)
        while left:
            free = [h for h in left if need[h] <= done]
            ring = not free
            if ring:  # headers that need each other: take the one with the fewest open needs
                free = [min(left, key=lambda h: (len(need[h] - done), h))]
            h = min(free, key=lambda h: (-len(waiting[h]), natural(h)))
            left.discard(h)
            sure = collections.Counter(self.ev.size[n].certainty or 'unknown' for n in members[h])
            rows.append((len(rows) + 1, h, self.header[members[h][0]][1], len(members[h]), len(objects[h]), len(waiting[h]),
                         ' '.join(sorted(need[h], key=natural)), 'open: ' + ' '.join(sorted(need[h] - done)) if ring else '',
                         ' '.join(f'{k} {v}' for k, v in sorted(sure.items())),
                         '; '.join(members[h][:6]) + (' ...' if len(members[h]) > 6 else '')))
            done.add(h)
        return table('order header name_is classes objects objects_waiting needs ring sizes holds', rows)

    def files(self):
        return {OUT + 'classes.csv': self.classes(), OUT + 'bases.csv': self.bases(), OUT + 'slots.csv': self.slots(),
                OUT + 'functions.csv': self.functions(), OUT + 'fields.csv': self.fields(),
                OUT + 'contradictions.csv': self.contradictions_(), OUT + 'enums.csv': self.enums(),
                OUT + 'templates.csv': self.templates(), OUT + 'uses.csv': self.usage(), OUT + 'headers.csv': self.order()}

    def faults(self):
        """What must hold whatever the tables say."""
        bad, sizes = [], self.ev.size
        for n, s in sizes.items():
            c = self.cm.classes[n]
            if s.conflict:
                bad.append(f'{n}: {s.conflict}')
            if s.value is not None and s.high is not None and s.value > s.high:
                bad.append(f'{n}: {s.value} bytes do not fit into {s.high}')
            for b in c.bases:
                if b.offset is not None and s.value is not None and sizes[b.name].value and not b.virtual and \
                        b.offset + (self.ev.part_size(b.name) or 0) > s.value:
                    bad.append(f'{n}: base {b.name} reaches beyond its end')
        for c, v in self.cm.all_vtables:
            for i, s in enumerate(v.slots):
                if s.index != i or not s.pure and not s.text:
                    bad.append(f'{c.name}: slot {i} is not known')
        for n, d in (self.differs or {}).items():
            bad += [f'{n}: {t}' for t in d[:2]]
        return bad


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--check', action='store_true')
    ap.add_argument('--no-compiler', action='store_true')
    a = ap.parse_args()
    m = Map(not a.no_compiler)
    bad = 0
    for name, text in m.files().items():
        p = ROOT / name
        if a.check:
            there = p.read_bytes().replace(b'\r\n', b'\n') if p.is_file() else b''
            if a.no_compiler and name.endswith('/classes.csv'):
                continue
            same = there == text.encode()
            bad += not same
            print('same     ' if same else 'DIFFERENT', name)
        else:
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_bytes(text.encode())
            print(f'{text.count(chr(10)) - 1:7} rows  {name}')
    for t in m.faults():
        bad += 1
        print('FAULT', t)
    c = collections.Counter(s.certainty or 'unknown' for s in m.ev.size.values())
    print(f'{len(m.names)} classes, {len(m.cm.all_vtables)} vtables, sizes: {dict(c)}, {dict(m.known)}')
    if m.differs is not None:
        print(f'compiler: {sum(not d for d in m.differs.values())} of {len(m.differs)} classes as in the exe; {dict(m.sk.checked)}')
    sys.exit(bool(bad))


if __name__ == '__main__':
    main()
