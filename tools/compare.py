"""Compare an object file with the original, function by function and piece of data by piece.

What "matched" means for a function (all of it, or it is not matched):
  - the same bytes as the original's OBJECT file had, filling included, relocated fields with their addends
  - relocations at the same places, of the same kind, to a symbol of the same name, same addend
  - functions with a record: the recorded checksum, number of relocations, and "one only" / "any" (inline)
  - functions without a record: that the compiler made them here too (no source lines)
  - static where the original is static
  - its exception part (.text$x) in the same way, and the exception tables it points to
Names in which the compiler counted ($T123, $L123, _$S12) are not compared as names: what they stand
for is compared, a place in the code or the content of a table.
"""
import bisect
import collections
import re
import struct

from coff import ASSOCIATIVE, BSS, DIR32, REL32
from objbytes import find_fields, rebuild
from original import COUNTED
from pecoff import section_crc

MATCHED, DIFFERS, FOREIGN, MISSING = 'matched', 'differs', 'not in the original', 'missing'
KIND = {DIR32: 'abs', REL32: 'rel'}
THUNK = re.compile(r'\?\?_[EG]\w+@@W')  # of a virtual destructor, for a base that does not stand first

Problem = collections.namedtuple('Problem', 'kind text')  # kind: one word, for counting
# One piece of data. kind: what tools/data_check.py sorts by; counted: its name has a number of the compiler, and that the
# original has the same number may be chance.
DataProblem = collections.namedtuple('DataProblem', 'kind name text counted')
CONTENT, PLACE, EXTRA, ABSENT, UNDECIDED = 'wrong content', 'another place', 'not in the original', 'missing', 'owner not decided'


class Verdict:
    __slots__ = 'name state problems notes ours theirs code fields_theirs'.split()

    def __init__(self, name, state, ours=None, theirs=None):
        self.name, self.state, self.ours, self.theirs = name, state, ours, theirs
        self.problems, self.notes = [], []


def out_of_place(places):
    """How many have to be taken out so that the others stand in rising order."""
    ends = []  # ends[k]: the lowest end of a rising row of k + 1
    for x in places:
        i = bisect.bisect_left(ends, x)
        ends[i:i + 1] = [x]
    return len(places) - len(ends)


class Comparison:
    """The whole file. `obj`: the object's number in the original, or None if not known."""

    def __init__(self, original, candidate, obj):
        self.o, self.c, self.obj = original, candidate, obj
        self.debug = any(s.name == '.debug$S' for s in candidate.sections)
        self.at = {}  # (section number, start) -> original function, for places inside code
        self.pairs = []
        for f in candidate.functions:
            t = self._twin(f.name)
            self.pairs.append((f, t))
        self.funclet_parent = {x.number: n for n, x in candidate.funclets.items()}
        self.code_twin = {}
        for f, t in self.pairs:
            self.code_twin.setdefault(f.section.number, []).append((f, t))
        self.verdicts = [self._function(f, t) for f, t in self.pairs]
        have = {id(t) for f, t in self.pairs}
        self.missing = []
        if obj:
            for t in self.o.objects[obj - 1].functions:
                if id(t) not in have:
                    self.missing.append(Verdict(t.name, MISSING, None, t))
        self.file_problems = [Problem('data in code', f'section {s.number} ({s.name}, {s.size} bytes) puts data or '
                                      'unnamed code where code belongs') for s in candidate.loose]
        bad = candidate.bad_checksums()
        if bad:
            self.file_problems.append(Problem('checksum formula', 'the compiler\'s own checksum does not follow our '
                                              'formula for ' + ', '.join(bad)))
        self.order_notes = []
        self._order()

    # -- which original function is meant
    def _twin(self, name):
        hits = self.o.named.get(name, [])
        own = [t for t in hits if t.obj == self.obj]
        if own:
            return own[0]
        hits = [t for t in hits if not t.static and t.kind != 'init']
        return hits[0] if len(hits) == 1 else None

    def _function(self, f, t):
        v = Verdict(f.name, MATCHED, f, t)
        if t is None:
            v.state = FOREIGN
            v.problems.append(Problem('unknown', 'no function of this name' + (' in this object' if f.name in self.o.named else '')))
            return v
        r = t.record.aux if t.record else None
        shared = r is None and t.kind == 'made' or r is not None and r.selection == 2
        if self.obj and t.obj != self.obj and (not shared or self.obj < t.obj):
            v.state = FOREIGN
            v.problems.append(Problem('wrong object', f'belongs to object {t.obj}' if not shared else
                                      f'object {t.obj} is the first that has it, this is object {self.obj}'))
            return v
        p = v.problems
        end = t.end
        if r is None and self.o.image.read(t.rva, end - t.rva)[len(f.data):].strip(b'\xcc') == b'' and end - t.rva - len(f.data) < 16:
            end = min(end, t.rva + len(f.data))  # no record of the length: the rest was filled in by the linker (0xcc)
        self._piece(p, f.data, f.relocs, f.start, t.rva, end, t.fields, t.addends, f, 'code')
        if r:
            crc = section_crc(f.data)
            if crc != r.checksum:
                p.append(Problem('checksum', f'checksum {crc:08x}, recorded {r.checksum:08x}'))
            if len(f.relocs) != r.relocs:
                p.append(Problem('relocations', f'{len(f.relocs)} relocations, recorded {r.relocs}'))
            sel = f.section.selection
            if sel != r.selection:
                word = {0: 'not in a section of its own', 1: 'an ordinary function', 2: 'inline (or a template)'}
                p.append(Problem('kind of function', f'{word.get(sel, sel)}, in the original {word[r.selection]}'))
            if self.debug and f.section.lines == 0:
                p.append(Problem('kind of function', 'made by the compiler, in the original written in the source'))
            elif self.debug and f.section.lines != r.lines:
                v.notes.append(f'{f.section.lines} source lines, original {r.lines}')
        elif self.debug and f.section.lines:
            p.append(Problem('kind of function', 'written in the source, in the original made by the compiler'))
        if t.kind != 'init' and f.symbol.static != bool(t.static):
            p.append(Problem('static', 'static, original not' if f.symbol.static else 'not static, original static'))
        x, u = self.c.funclets.get(f.section.number), self.o.funclets_of.get(t.rva)
        if x and not u:
            p.append(Problem('exceptions', 'has exception code, the original has none'))
        elif u and not x:
            p.append(Problem('exceptions', 'the original has exception code'))
        elif u:
            code = self.o.image.read(u.rva, u.end - u.rva)
            fields = find_fields(code, u.rva, self.o.relocs, self.o.image.base)[0]
            self._piece(p, x.data, x.relocs, 0, u.rva, u.end, fields, None, None, 'exception part')
        if p:
            v.state = DIFFERS
        return v

    # -- one piece of code
    def _piece(self, p, data, relocs, start, lo, hi, fields, addends, f, what):
        raw = self.o.image.read(lo, hi - lo)
        ours = {r.offset - start: r for r in relocs}
        theirs = {x.offset: (x, addends[i] if addends else None) for i, x in enumerate(fields)}
        if len(data) != len(raw):
            p.append(Problem('length', f'{what}: {len(data.rstrip(bytes([0x90, 0xcc])))} bytes, '
                             f'original {len(raw.rstrip(bytes([0x90, 0xcc])))} (without filling)'))
        gone, new = sorted(set(theirs) - set(ours)), sorted(set(ours) - set(theirs))
        if gone or new:
            p.append(Problem('relocation places', f'{what}: relocations at other places (ours only: '
                             f'{" ".join(hex(a) for a in new[:6]) or "-"}; original only: {" ".join(hex(a) for a in gone[:6]) or "-"})'))
        covered = {a + k for a in set(ours) | set(theirs) for k in range(4)}
        diff = [i for i in range(min(len(data), len(raw))) if i not in covered and data[i] != raw[i]]
        if diff:
            p.append(Problem('bytes', f'{what}: {len(diff)} bytes differ, first at {diff[0]:#x}'))
        for a in sorted(set(ours) & set(theirs)):
            r, (x, add) = ours[a], theirs[a]
            mine = int.from_bytes(data[a:a + 4], 'little', signed=True)
            why = self.reference(r, mine, x.kind, x.target, add)
            if why:
                p.append(Problem(why[0], f'{what} at {a:#x}: {why[1]}'))

    # -- one relocation
    def reference(self, r, mine, kind, target, addend, seen=None):
        """None if relocation r with the addend `mine` means what the original has; else (kind, text)."""
        sym = r.symbol
        is_seh = sym.name == '__except_list'
        have = 'seh' if is_seh and r.type == DIR32 else KIND.get(r.type, f'type {r.type}')
        if have != kind:
            return 'relocation kind', f'{have} instead of {kind} ({sym.name})'
        if is_seh:
            return ('addend', f'fs:[{mine:#x}]') if mine else None
        if addend is not None and mine != addend:
            return 'addend', f'{sym.name}{mine:+#x}, original {self.o.label(target - addend)}{addend:+#x}'
        want = target - mine
        names = self.o.symbol_names(want)
        section = self.c.sections[sym.section - 1] if sym.section > 0 else None
        if section and section.name == '.text' and not sym.is_function:  # a label
            for f, t in self.code_twin.get(section.number, ()):
                if f.start <= sym.value < f.end and t:
                    if t.rva + sym.value - f.start == want:
                        return None
                    return 'label', f'place {sym.value - f.start:#x} in the code, original {want - t.rva:#x}'
            return 'label', 'a place in a function that the original does not have'
        if section and section.name == '.text$x':
            parent = next((t for f, t in self.code_twin.get(self.funclet_parent.get(section.number), ()) if t), None)
            u = parent and self.o.funclets_of.get(parent.rva)
            if u and u.rva + sym.value == want:
                return None
            return 'label', 'another place in the exception part'
        if COUNTED.match(sym.name) and not sym.name.startswith('_$E'):
            if section is None:
                return 'symbol', f'{sym.name} is defined nowhere'
            why = self.table(section, sym, want, seen if seen is not None else set())
            return why and ('exception table' if sym.name.startswith('$T') else 'data', why)
        if sym.name in names:
            return None
        near = self.o.label(target)
        if names:
            return 'symbol', f'{sym.name}{f"{mine:+#x}" if mine else ""}, original {names[0]}{f"{mine:+#x}" if mine else ""}'
        return 'symbol', f'{sym.name}{f"{mine:+#x}" if mine else ""}, original {near}'

    # -- data
    def table(self, section, sym, rva, seen):
        """Compare a nameless table with the original's bytes at rva. None if equal, else a text."""
        if (section.number, sym.value, rva) in seen:
            return None
        seen.add((section.number, sym.value, rva))
        end = min([y.value for y in section.symbols if y.value > sym.value] + [section.size])
        return self.block(section, sym.value, end, rva, seen, trailing=section.number)

    def block(self, section, start, end, rva, seen, trailing=None):
        o = self.o
        try:
            raw = o.image.read(rva, end - start)
        except ValueError:
            return f'the original has nothing at {rva:#x}'
        data = section.data[start:end]
        at = {r.offset - start: r for r in section.relocs if start <= r.offset < end}
        covered = {a + k for a in at for k in range(4)}
        for i in range(end - start):
            if i not in covered and data[i] != raw[i]:
                return f'byte {i:#x} is {data[i]:#04x}, original {raw[i]:#04x}'
        a, b = bisect.bisect_left(o.relocs, rva), bisect.bisect_left(o.relocs, rva + end - start)
        theirs = {s - rva for s in o.relocs[a:b]}
        if theirs != set(at):
            return f'pointers at {sorted(at)}, original at {sorted(theirs)}'
        for i, r in sorted(at.items()):
            target = struct.unpack_from('<I', raw, i)[0] - o.image.base
            why = self.reference(r, struct.unpack_from('<i', data, i)[0], 'abs', target, None, seen)
            if why:
                return f'pointer at {i:#x}: {why[1]}'
        return None

    # -- order of the functions
    def _order(self):
        """The linker keeps an object's order, so the original's addresses show it. Ordinary functions
        stand as in the source: their order is judged always. The others follow from what is used
        where, so they are only reported until the file is complete."""
        own = [(f, t) for f, t in self.pairs if t and t.obj == self.obj]
        # COMDAT and common sections alike are laid out in the order of the section table
        plain = [(f, t) for f, t in own if t.record and t.record.aux.selection == 1]
        for a, b in zip(plain, plain[1:]):
            if a[1].rva > b[1].rva:
                self.file_problems.append(Problem('order', f'{b[0].name} stands after {a[0].name}, in the original before it'))
        self.in_order = all(a[1].rva < b[1].rva for a, b in zip(own, own[1:]))
        self.out_of_place = out_of_place([t.rva for f, t in own])
        rest = [t.rva for f, t in own if not THUNK.match(f.name)]  # for tools/thunk_order.py
        self.in_order_but_thunks = rest == sorted(rest)
        if not self.in_order and not any(p.kind == 'order' for p in self.file_problems):
            self.order_notes.append('compiler-made or inline functions stand in another order than in the original')

    # -- the rest of the object: only for "complete"
    def incomplete(self, owned_data):
        """What is missing before this is the original's object: a list of texts, empty if complete.
        owned_data: what Original.owed_data() gives for this object."""
        out = []
        n = collections.Counter(v.state for v in self.verdicts)
        for s in (DIFFERS, FOREIGN):
            if n[s]:
                out.append(f'{n[s]} functions: {s}')
        if self.missing:
            out.append(f'{len(self.missing)} functions missing')
        out += [p.text for p in self.file_problems]
        if not self.in_order and not self.missing and not any(p.kind == 'order' for p in self.file_problems):
            out.append('functions in another order')
        out += [p.text for p in self.data_problems(owned_data)]
        ours, theirs = self._static_order()
        if ours != theirs:
            out.append('static symbols: other ones or in another order')
        return out

    def data_problems(self, owned_data):
        """[DataProblem] of the named data of this object, in the order of its sections."""
        out, o, places = [], self.o, {}
        self.placed = []  # (section, symbol, its place in the original)

        def say(kind, name, text):
            out.append(DataProblem(kind, name, text, bool(COUNTED.match(name))))
        self.data_ok = 0
        for s in self.c.sections:
            if s.code or s.name in ('.drectve',) or s.name.startswith('.debug') or not s.size:
                continue
            if not s.symbols:
                say(EXTRA, '', f'section {s.number} ({s.name}) has no names')
                continue
            for y in s.symbols:
                rva = self._data_place(y)
                if rva is None and COUNTED.match(y.name):
                    continue  # compared from where it is used, or by its neighbours
                if rva is None:
                    say(EXTRA, y.name, f'data {y.name}: not in the original' + (' or not in this object' if y.static else ''))
                    continue
                places[y.name] = rva
                self.placed.append((s, y, rva))
                end = min([z.value for z in s.symbols if z.value > y.value] + [s.size])
                if s.flags & BSS:
                    sec = o.image.section_of(rva)
                    why = None if rva - sec.rva >= sec.rawsize or not o.image.read(rva, end - y.value).strip(b'\0') \
                        else 'zero at the start, in the original not'
                else:
                    why = self.block(s, y.value, end, rva, set())
                kind = CONTENT
                first = s.symbols[0]
                base = places.get(first.name)
                if why is None and base is not None and rva - y.value != base - first.value:
                    kind, why = PLACE, 'at another place among its neighbours'
                if why:
                    say(kind, y.name, f'data {y.name}: {why}')
                else:
                    self.data_ok += 1
        for row in owned_data:
            name = row[6]
            if not row[4]:
                say(UNDECIDED, name, f'data {name}: owner not decided, may be of any object from {row[2]} to {row[3]} (config/data_owners.csv)')
            elif not COUNTED.match(name) and name not in places:
                say(ABSENT, name, f'data {name}: missing')
        return out

    def _data_place(self, y):
        if y.static:
            return next((s.value for s in self.o.objects[self.obj - 1].symbols
                         if s.name == y.name and s.section > 1), None) if self.obj else None
        at = self.o.data_named.get(y.name, [])
        return at[0] if len(at) == 1 else None

    def _static_order(self):
        """The object's own symbols as they stand in the symbol table, numbers of $T left out."""
        def plain(n):
            return '$T' if n.startswith('$T') else n
        section_name = {s.number: s.name for s in self.c.sections}
        # an inline function that an earlier object has too: the linker threw away this copy with its symbols
        gone = {f.section.number for f, t in self.pairs if t and t.obj != self.obj}
        for s in self.c.sections:  # (what belongs to a section stands after it)
            if s.selection == ASSOCIATIVE and s.aux.number in gone:
                gone.add(s.number)
        ours = [plain(y.name) for y in self.c.symbols
                if y.static and y.section > 0 and y.section not in gone and not section_name[y.section].startswith(('.debug', '.drectve'))
                and (y.aux is None or y.name == '.text' and self.c.sections[y.section - 1].lines)]
        theirs = [plain(s.name) for s in self.o.objects[self.obj - 1].symbols if s.section > 0]
        return ours, theirs


def original_code(o, t):
    """The bytes the original's object had for a function, as far as they are known."""
    raw = o.image.read(t.rva, t.end - t.rva)
    return rebuild(raw, t.fields, t.addends) if t.addends else raw
