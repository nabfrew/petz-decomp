"""Has the original compiler lay out all classes from what the map says, and compares what comes out with
the exe: every vtable slot by slot, the class descriptions (RTTI: bases, order, places, flags), the tables
of virtual bases, sizeof. Only bases, virtual functions and sizes are declared, fields are filling.

    python tools/prove_classes.py               all classes, a summary
    python tools/prove_classes.py CLASS ...     what differs in these

The generated file build/classes/skeleton.cpp is no source of the game and stays out of git.
"""
import collections
import re
import struct
import sys

import coff
from classmap import PRIVATE
from demangle import parse, show, show_args, split_scope, types_in
from evidence import template
from pecoff import ROOT
from toolchain import toolchain

OUT = ROOT / 'build' / 'classes'
FLAGS = '/nologo /c /MD /W0 /GX /GR /O1 /Ob0'.split()
NOT_OURS = {'type_info'}  # the compiler brings its own
# made from the library's streams, whose real headers are at hand: iostream.h, strstrea.h
STREAMS = {'chksum_ostream', 'chksum_streambuf', 'myistrstream', 'ostrstream', 'istrstream', 'ostream', 'istream', 'ios',
           'streambuf', 'strstreambuf', 'filebuf', 'ofstream', 'ifstream'}
DTOR = 'DTOR'


def deleting(text):
    return text.startswith(('??_G', '??_E'))


def same_dtor(text):
    """The compiler may point to either deleting destructor."""
    return re.sub(r'^\?\?_E', '??_G', text)


def declaration(n, pure=False, virtual=True):
    """Member function as C++, without its class."""
    if n.special == 'dtor' or n is DTOR:
        head = f'~{split_scope(n.cls)[-1]}()'
    else:
        inner = ('' if n.conv == '__thiscall' or n.member == 'static' and n.conv == '__cdecl' else n.conv + ' ')
        body = f'{n.name}({show_args(n.args)}){" " + n.const if n.const else ""}'
        head = inner + body if n.special in ('conversion', 'ctor') or not n.ret else show(n.ret, inner + body)
    return ('virtual ' if virtual else '') + head + (' = 0' if pure else '')


class Slots:
    """What each class has to declare: {class: [(access, text)]}: new virtual functions in the order of the
    slots, overloads of one name in opposite order; then the ones it overrides."""
    def __init__(self, cm, dll_slots=()):
        self.cm = cm
        self.new = collections.defaultdict(dict)  # class -> slot -> (Name or DTOR, pure)
        self.over = collections.defaultdict(dict)  # class -> text -> (Name, pure)
        self.dtor = set()
        self.source = {}  # (class, slot) -> where the name is from if no function of the class has it
        dll = {k: sorted(v)[0] for k, v in dict(dll_slots).items() if v}
        for c, v in cm.all_vtables:
            if v.offset is None:
                continue
            for s in v.slots:
                key = s.first, s.index
                own_table = s.first == c.name and v.offset == 0
                if s.index not in self.new[s.first] or own_table:
                    text = s.true or dll.get(key)
                    if text:
                        what = DTOR if deleting(text) else parse(text)
                        self.new[s.first][s.index] = what, s.pure and own_table
                        if own_table and s.pure or not own_table:
                            self.source[key] = text
                if s.own and not s.thunk or s.own and deleting(s.text):
                    if deleting(s.text):
                        self.dtor.add(c.name)
                    elif not own_table:
                        self.over[c.name][s.text] = s.name, False
                elif s.pure and not own_table:
                    p = cm.primary(s.first)
                    if p and s.index < len(p.slots) and not p.slots[s.index].pure:
                        self.over[c.name][p.slots[s.index].text] = p.slots[s.index].name, True
                between = s.name.cls if s.name and s.name.cls != c.name else None
                if between and between != s.first and not cm.primary(between) and not deleting(s.text) and v.offset == 0:
                    self.over[between][s.text] = s.name, False  # a base in between, without a table of its own
        # a destructor in slot 0 of a class without a vtable of its own
        for name, by in self.new.items():
            if any(w is DTOR for w, _ in by.values()):
                self.dtor.add(name)

    def lines(self, name):
        """[(access, declaration, slot or None)]"""
        out, by = [], self.new.get(name, {})
        own_name = split_scope(name)[-1]
        entries = []
        for i in range(min(by, default=0), max(by, default=-1) + 1):
            what, pure = by.get(i, (None, False))
            if what is None:
                entries.append(('public', f'virtual void Unknown_{i:03x}()', f'?{i}', i))
            elif what is DTOR:
                entries.append(('public', f'virtual ~{own_name}()', '~', i))
            else:
                entries.append((what.access, declaration(what, pure), what.name, i))
        i = 0
        while i < len(entries):
            j = i
            while j < len(entries) and entries[j][2] == entries[i][2]:
                j += 1
            out += [(a, t, k) for a, t, _, k in reversed(entries[i:j])]
            i = j
        have = {t for _, t, _ in out}
        for what, pure in self.over.get(name, {}).values():
            t = declaration(what, pure)
            if t not in have:
                have.add(t)
                out.append((what.access, t, None))
        if name in self.dtor and not any(w is DTOR for w, _ in by.values()):
            out.append(('public', f'virtual ~{own_name}()', None))
        return out


class Skeleton:
    def __init__(self, ev, dll_slots=()):
        self.ev, self.cm = ev, ev.cm
        self.slots = Slots(self.cm, dll_slots)
        # with tables or descriptions; library classes compiled without descriptions stay out
        self.classes = [n for n, c in self.cm.classes.items() if c.rtti and n not in NOT_OURS and n not in STREAMS]
        self.order = self._order()

    def _order(self):
        done, out, have = set(), [], set(self.classes)

        def visit(name):
            if name in done:
                return
            done.add(name)
            outer = '::'.join(split_scope(name)[:-1])
            if outer in have:
                visit(outer)
            for b in self.cm.classes[name].bases:
                visit(b.name)
            texts = [name] + [t for _, t, _ in self.slots.lines(name)]
            for x in re.findall(r'(?:class|struct|enum) ([\w:<>, *]+)', ' '.join(texts)):
                m = re.match(r'(\w+)::', x)  # a nested name can be used once the outer class is there
                if m and m[1] in have and m[1] != name.split('::')[0]:
                    visit(m[1])
            if name in have:
                out.append(name)
        for n in sorted(self.classes):
            visit(n)
        return out

    def virtual(self, name):
        """Every virtual base, direct or not: the class made whole constructs them."""
        out = []
        for b in self.cm.classes[name].bases:
            out += self.virtual(b.name) + ([b.name] if b.virtual else [])
        return list(dict.fromkeys(out))

    def start(self, name):
        """Where the class's own fields begin: behind its bases, which count with their least size where the
        true one is not known."""
        ends = [b.offset + (self.ev.part_size(b.name) or self.size(b.name)) for b in self.cm.classes[name].bases
                if not b.virtual and b.offset is not None and self.ev.size[b.name].value is None]
        return max([self.ev.own.get(name) or 0] + ends)

    def size(self, name):
        s = self.ev.size[name]
        least = (max(s.low, self.start(name)) + 3) // 4 * 4
        return s.value if s.value is not None else max(self.ev.ends.get(name, (0,))[0], least)

    def text(self):
        cm, out = self.cm, []
        w = out.append
        w('// GENERATED by tools/prove_classes.py from the map of the classes: not a source of the game.')
        w('// Fields are filling. Names Unknown_ and Tag_ are made up.')
        w('#pragma warning(disable: 4099 4584 4355)')
        w('struct Tag_;')
        nested = collections.defaultdict(list)
        templates = {}
        shells = []
        for n, c in cm.classes.items():
            parts = split_scope(n)
            if len(parts) > 1:
                nested['::'.join(parts[:-1])].append((c.tag or 'class', parts[-1]))
                continue
            head, args = template(n)
            if args:
                kinds = ', '.join('int' if re.fullmatch(r'-?\d+', a) else 'class' for a in args)
                templates.setdefault(head, (c.tag or 'class', kinds))
        for head, (tag, kinds) in sorted(templates.items()):
            w(f'template<{", ".join(f"{k} T{i}" for i, k in enumerate(kinds.split(", ")))}> {tag} {head};')
        for n, c in sorted(cm.classes.items()):
            if len(split_scope(n)) == 1 and not template(n)[1] and n not in NOT_OURS:
                w(f'{c.tag or "class"} {n};')
        enums = set(cm.enums) | {t[1] for by in self.slots.new.values() for x, _ in by.values() if x is not DTOR
                                 for t in types_in((x.ret, tuple(x.args or ()))) if t[0] == 'enum'}
        for k, e in enumerate(sorted(enums)):
            parts = split_scope(e)
            if len(parts) == 1:
                w(f'enum {e} {{ Tag_{k} }};')
            else:
                nested['::'.join(parts[:-1])].append(('enum', f'{parts[-1]} {{ Tag_{k} }}'))
        have = set(self.classes)
        for outer in sorted(nested, key=lambda n: len(split_scope(n))):
            if outer not in have and outer in cm.classes and outer not in NOT_OURS:
                w(f'{cm.classes[outer].tag or "class"} {outer} {{ public:')
                out.extend(f'\t{t} {n};' for t, n in nested[outer])
                w('};')
        for n in self.order:
            c, own_name = cm.classes[n], split_scope(n)[-1]
            short = template(own_name)[0]
            bases = [('private ' if b.flags & PRIVATE else 'public ') + ('virtual ' if b.virtual else '') + b.name
                     for b in c.bases]
            w(f'{c.tag or "class"} {n}' + (' : ' + ', '.join(bases) if bases else ''))
            w('{\npublic:')
            out.extend(f'\t{t} {x};' for t, x in nested.get(n, ()))
            w(f'\t{short}(Tag_ *);')
            last = 'public'
            for access, t, _ in self.slots.lines(n):
                if access != last:
                    w(f'{access}:')
                    last = access
                w(f'\t{t};')
            start, size = self.start(n), self.size(n)
            vb = [b.offset for b in c.virtual_bases if b.offset is not None]
            end = min(vb) if vb else size
            if end > start:
                w(f'private:\n\tchar pad_{start:x}[{end - start}];')
            w('};')
        for i, n in enumerate(self.order):
            c, own_name = cm.classes[n], split_scope(n)[-1]
            short = template(own_name)[0]
            need = [b.name for b in c.bases if not b.virtual] + self.virtual(n)
            init = ', '.join(f'{b}(t)' for b in need)
            w(f'{n}::{short}(Tag_ *t){" : " + init if init else ""} {{}}')
            w(f'extern "C" int sizeof_{i} = sizeof({n});')
        return '\n'.join(out) + '\n'

    def compile(self):
        OUT.mkdir(parents=True, exist_ok=True)
        (OUT / 'skeleton.cpp').write_text(self.text(), encoding='latin1', newline='\n')
        code, text = toolchain().run('cl.exe', [*FLAGS, '/Foskeleton.obj', 'skeleton.cpp'], OUT)
        if code:
            raise RuntimeError(f'the compiler refuses the skeleton:\n' + '\n'.join(text.split('\n')[:40]))
        return coff.Object((OUT / 'skeleton.obj').read_bytes())

    def compare(self, obj):
        """{class: [difference]} for every class; empty lists where all is the same. .checked: how many
        slots, tables and descriptions stood side by side."""
        cm, im, names = self.cm, self.cm.im, self.cm.o.names.at
        sym = {y.name: y for y in obj.symbols if y.section > 0}
        self.checked = collections.Counter()
        out = {n: [] for n in self.order}

        def ours(name):
            y = sym.get(name)
            if y is None:
                return None
            s = obj.sections[y.section - 1]
            return s, y.value

        def target(s, at):
            r = s.reloc_at.get(at)
            return r.symbol.name if r else None

        for c, v in cm.all_vtables:
            if c.name not in out or v.offset is None:
                continue
            bad, o = out[c.name], ours(v.name.text)
            if o is None:
                bad.append(f'vtable {v.name.text} is not made')
                continue
            s, a = o
            n = 0
            while a + 4 * n + 4 <= s.size and a + 4 * n in s.reloc_at and not (
                    n and any(y.value == a + 4 * n for y in s.symbols)):
                n += 1
            if n != len(v.slots):
                bad.append(f'{v.name.text}: {n} slots, in the exe {len(v.slots)}')
            for x in v.slots[:n]:
                t = target(s, a + 4 * x.index)
                real = {same_dtor(y.name) for y in names.get(x.rva, ())}
                self.checked['slots'] += 1
                if same_dtor(t) not in real:
                    bad.append(f'{v.name.text} slot {x.index}: {t}, in the exe {x.text}')
            self.checked['vtables'] += 1
            loc = target(s, a - 4)
            if loc:
                ls, la = ours(loc)
                mine = struct.unpack_from('<3I', ls.data, la)
                theirs = struct.unpack('<3I', im.read(cm.ptr(v.rva - 4), 12))
                if mine != theirs:
                    bad.append(f'{v.name.text}: locator {mine}, in the exe {theirs}')
        for n in self.order:
            c, bad = cm.classes[n], out[n]

            mark = self._mark(n)
            o = ours(f'??_R2{mark}8')
            theirs = [im_name for im_name in self._bases(mark)]
            if not theirs:  # without virtual functions: nothing of its own to compare, only as a base
                self.checked['only as a base'] += 1
            elif o is None:
                bad.append('no class description is made')
            else:
                s, a = o
                mine = []
                while (t := target(s, a + 4 * len(mine))):
                    mine.append(t)
                self.checked['descriptions'] += 1
                if mine != theirs:
                    d = next((i for i, (x, y) in enumerate(zip(mine, theirs)) if x != y), min(len(mine), len(theirs)))
                    bad.append(f'bases differ from number {d}: {mine[d:d + 1]}, in the exe {theirs[d:d + 1]}')
            for vb in c.vbtables:
                name = vb[1].text if isinstance(vb, tuple) else vb
                o = ours(name)
                if o is None:
                    bad.append(f'{name} is not made')
                    continue
                s, a = o
                rva = vb[0] if isinstance(vb, tuple) else None
                k = len(s.data) - a
                self.checked['tables of virtual bases'] += 1
                if s.data[a:] != im.read(rva, k):
                    bad.append(f'{name}: {struct.unpack(f"<{k // 4}i", s.data[a:])}, in the exe '
                               f'{struct.unpack(f"<{k // 4}i", im.read(rva, k))}')
            y = sym[f'_sizeof_{self.order.index(n)}']
            size, = struct.unpack_from('<I', obj.sections[y.section - 1].data, y.value)
            if size != max(self.size(n), 1):
                bad.append(f'sizeof {size}, the map says {self.size(n)}')
            self.checked['sizes'] += 1
        return out

    def _mark(self, name):
        if not hasattr(self, 'marks'):
            self.marks = {}
            for a, ns in self.cm.parsed.items():
                for n in ns:
                    if n.text.startswith('??_R2'):
                        self.marks[n.cls] = n.text[5:-1]
        return self.marks.get(name, '?')

    def _bases(self, mark):
        o, im = self.cm.o, self.cm.im
        if not hasattr(self, 'at'):
            self.at = {n.text: a for a, ns in self.cm.parsed.items() for n in ns}
        a = self.at.get(f'??_R2{mark}8')
        out = []
        while a is not None and im.u32(a):
            t = im.u32(a) - im.base
            name = next((y.name for y in o.names.at.get(t, ()) if y.name.startswith('??_R1')), None)
            if name is None:
                break
            out.append(name)
            a += 4
            if a in o.names.at:
                break
        return out


def main():
    from dll_names import from_modules
    from evidence import Evidence
    from original import original
    ev = Evidence(original())
    sk = Skeleton(ev, from_modules(ev.cm)[2])
    res = sk.compare(sk.compile())
    good = [n for n, bad in res.items() if not bad]
    print(f'{len(good)} of {len(res)} classes come out as in the exe;', dict(sk.checked))
    for n in sys.argv[1:] or [n for n in res if res[n]][:40]:
        print(n, '\n   '.join([''] + res.get(n, ['?'])[:4 if not sys.argv[1:] else 40]) or ' the same')


if __name__ == '__main__':
    main()
