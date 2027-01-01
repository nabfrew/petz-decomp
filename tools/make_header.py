"""Writes the declaration of a class out of the map (docs/classes/): bases, virtual functions in the order
in which they were declared, all other functions and statics, and the fields with filling in between.

    python tools/make_header.py XSprite                     the class as far as the map knows it
    python tools/make_header.py XSprite --spec FILE         with fields and bodies known by hand
    python tools/make_header.py XSprite --types             the forward declarations it needs, too

Order: new virtual functions by their slots (overloads of one name stand in the vtable the other way
round). Copies of inline functions stand in an object in the order of the class, so the inline functions
among the rest (overrides, plain ones) are put where their address shows; what is left follows at the end.
An inline function without a body is marked `NO BODY`. What the compiler made is left out, or marked `made`
where it is the first in its slot.

A spec has one entry a line, `#` begins a comment:
    field 0x140 16 XTRect<int, long> m_drawRect // comment      offset, size in bytes, declaration
    body GetDrawRect() const :: return m_drawRect;              inline; empty behind `::` for an empty body
    body SetHeft(int) [heft] :: m_heft = heft;                  with names for the parameters
    drop ~XSprite()                                             made by the compiler: not declared
    within PetSprite 0x3d60                                     part of that one: what is seen there counts too
    after GetIsAlpo() const :: int GetNeutral() const { return m_302c; }     a line of its own behind that
Offsets that only ../petz-re has are left out: they are noise. A function is named by its declaration from its name on, as the tool prints it.
"""
import argparse
import re
import sys

from classes import of, rows
from classmap import PRIVATE, ClassMap
from demangle import parse, split_scope
from dll_names import from_modules
from original import original
from prove_classes import Slots, declaration

DEFAULT = {1: 'bool', 2: 'short', 4: 'int', 8: 'double'}
SKIP = ('??_G', '??_E', '??_7', '??_8', '??_R')


def plain(t):
    """C++ as we write it: no `class` before a name, `const T &`, a space behind a comma, `()`."""
    t = re.sub(r'\b(class|struct|enum|union) ', '', t).replace('(void)', '()')
    t = re.sub(r',(?=\S)', ', ', t).replace('HINSTANCE__ *', 'HINSTANCE ').replace('HWND__ *', 'HWND ')
    name = r'[\w:]+(?:<(?:[^<>]|<[^<>]*>)*>)?'
    t = re.sub(rf'\b({name}) const (?=[&*])', r'const \1 ', t)
    t = re.sub(r'\b(HINSTANCE|HWND)  ?(?=(\w))', r'\1 ', t)
    return re.sub(r'(HINSTANCE|HWND) (?=[,)])', r'\1', t).replace('__thiscall ', '').replace('* *', '**')


def key(t):
    """`virtual bool GetIsAlpo() const` -> `GetIsAlpo() const`"""
    m = re.search(r'(operator\s*[^\s(]+(?: \*)?|operator\(\)|~?\w+)\(', t)
    return t[m.start():].removesuffix(' = 0')


def named(t, names):
    """The declaration with names for its parameters."""
    a = re.search(r'(operator\(\)|operator[^(]+|~?\w+)\(', t).end()
    depth, start, parts, i = 0, a, [], a
    while True:
        c = t[i]
        if c == ',' and not depth or c == ')' and not depth:
            parts.append(t[start:i].strip())
            start = i + 1
            if c == ')':
                break
        depth += (c in '<(') - (c in '>)')
        i += 1
    if len(parts) != len(names):
        raise ValueError(f'spec: {t}: {len(parts)} parameters, names {names}')
    return t[:a] + ', '.join(p + ('' if p[-1] in '*&' else ' ') + n if n else p for p, n in zip(parts, names)) + t[i:]


class Spec:
    def __init__(self, text=''):
        self.fields, self.bodies, self.drop, self.after, self.within = {}, {}, set(), {}, []
        self.names = {}
        for line in text.split('\n'):
            word, _, rest = line.strip().partition(' ')
            if word == 'field':
                at, size, decl = rest.split(None, 2)
                decl, _, note = decl.partition('//')
                self.fields[int(at, 16)] = int(size, 0), decl.strip(), note.strip()
            elif word == 'body':
                k, _, b = rest.partition(' ::')
                k, _, names = k.strip().removesuffix(']').partition(' [')
                self.names[k] = [x.strip() for x in names.split(',')] if names else []
                self.bodies[k] = b.strip().replace('\\n', '\n').replace('\\t', '\t')
            elif word == 'within':
                outer, at = rest.split()[:2]
                self.within.append((outer, int(at, 16)))
            elif word == 'drop':
                self.drop.add(rest.strip())
            elif word == 'after':
                k, _, b = rest.partition(' :: ')
                self.after.setdefault(k.strip(), []).append(b.strip().replace('\\n', '\n').replace('\\t', '\t'))
            elif word and not word.startswith('#'):
                raise ValueError(f'spec: {line}')
        self.used = set()


class Maker:
    def __init__(self):
        self.cm = ClassMap(original())
        self.slots = Slots(self.cm, from_modules(self.cm)[2])
        self.types = {}  # name -> class, struct, enum
        self.kinds = {r['class']: r['tag'] or 'class' for r in rows('classes') if '<' not in r['class']}
        self.kinds.update({r['enum']: 'enum' for r in rows('enums')})
        self.inside = []  # fields of the map left out because another one covers them

    def _note_types(self, text):
        for kind, t in re.findall(r'\b(class|struct|enum|union) ([\w:]+)', text):
            if '<' not in t:
                self.types[t] = kind

    def functions(self, cls):
        """[(access, declaration, note, inline)] in the order of the source as far as it is known."""
        rows = {r['name']: r for r in of('functions', cls)}
        main, own = [], set()
        for access, t, slot in self.slots.lines(cls):
            self._note_types(t)
            if slot is not None:
                main.append([access, plain(t), slot])
                own.add(key(plain(t)))
        rest, info, seen = [], {}, set()
        overrides = {key(plain(t)): (a, plain(t)) for a, t, s in self.slots.lines(cls) if s is None}
        for n, r in rows.items():
            if n.startswith(SKIP) or 'dtor' in r['declaration'] or '`' in r['declaration']:
                continue
            p = parse(n)
            if p.kind == 'data' or not p.name and not p.special:
                continue
            raw = declaration(p, virtual=False)
            self._note_types(raw)
            t = plain(raw)
            k = key(t)
            if p.special == 'dtor':
                k = f'~{split_scope(cls)[-1]}()'
                t = k
            if k in info and info[k][2] == 'inline':
                continue
            info[k] = int(r['address'], 16), int(r['object'] or 0), r['kind']
            if k in own or k in seen:
                continue
            seen.add(k)
            virtual = 'virtual ' if r['member'] == 'virtual' else 'static ' if r['member'] == 'static' else ''
            rest.append([p.access, virtual + t, None])
        for k, (a, t) in overrides.items():
            if k not in seen and k not in own:
                rest.append([a, t, None])
        # inline ones among the rest go behind the inline function before them in the same object
        for x in sorted((x for x in rest if info.get(key(x[1]), (0, 0, ''))[2] == 'inline'), key=lambda x: info[key(x[1])][0]):
            a, obj, _ = info[key(x[1])]
            before = [(info[key(m[1])][0], i) for i, m in enumerate(main)
                      if key(m[1]) in info and info[key(m[1])][1:] == (obj, 'inline') and info[key(m[1])][0] < a]
            same = [i for i, m in enumerate(main) if key(m[1]) in info and info[key(m[1])][1:] == (obj, 'inline')]
            if before or same:
                main.insert(max(before)[1] + 1 if before else min(same), x)
                rest.remove(x)
        made = lambda x: info.get(key(x[1]), (0, 0, ''))[2] == 'made'  # not written in the source
        main, rest = [x for x in main if x[2] is not None or not made(x)], [x for x in rest if not made(x)]
        rest.sort(key=lambda x: (info.get(key(x[1]), (1 << 32,))[0]))
        return [(a, t, slot, info.get(key(t), (0, 0, 'none'))[2]) for a, t, slot in main + rest]

    def statics(self, cls):
        out = []
        for a, ns in self.cm.parsed.items():
            for n in ns:
                if n.cls == cls and n.kind == 'data':
                    raw = self.data(n)
                    self._note_types(raw)
                    out.append((n.access, 'static ' + plain(raw)))
        return out

    @staticmethod
    def data(n):
        from classes import undecorate
        t = undecorate(n.text)
        return re.sub(r'\b[\w:]+::(?=\w+(\s*\[|\)|$))', '', re.sub(r'^\w+: static ', '', t))

    def fields(self, cls, spec):
        c = self.cm.classes[cls]
        size = next(r for r in of('classes', cls))
        end = int(size['size'] or size['at_least'] or 0)
        virt = [b.offset for b in c.virtual_bases if b.offset is not None]
        end = min(virt) if virt else end
        have = {int(r['offset'], 16): r for r in of('fields', cls) if r['offset_is'] != 'petz-re'}
        for outer, at in spec.within:
            for r in of('fields', outer):
                rel = int(r['offset'], 16) - at
                if 0 <= rel < end and r['offset_is'] != 'petz-re' and r['type'] != cls and (rel not in have or not have[rel]['type'] or have[rel]['type'] == 'XDLink'):
                    have[rel] = r
        start = 0
        for b in c.bases:
            if not b.virtual and b.offset is not None:
                r = next(iter(of('classes', b.name)), None)
                s = int((r and (r['size'] or r['at_least'])) or 4)
                inner = [v.offset for v in self.cm.classes[b.name].virtual_bases if v.offset is not None]
                start = max(start, b.offset + (min(inner) if inner else s))
        if not start and c.vtables:
            start = 4
        vb = {b.vbptr for b in c.bases if b.virtual and b.vbptr >= start}
        todo = dict(spec.fields)
        for at, r in have.items():
            if at in todo or at >= end or any(a < at + int(r['size'] or 1) and at < a + s for a, (s, _, _) in spec.fields.items()):
                continue
            n = r['name_by_function']
            name = f'm_{n[0].lower()}{n[1:]}' if n else f'm_{at:04x}'
            s = int(r['size'] or 4)
            t = plain(r['type']) if r['type'] else DEFAULT.get(s, 'char')
            self._note_types(r['type'])
            t += '' if t.endswith('*') else ' '
            many = re.search(r'\[\d+\] ?$', t)
            t = t[:many.start()] + ' ' if many else t
            if any(re.search(rf'\b{name}$', d) for _, d, _ in todo.values()):
                name = f'm_{at:04x}'
            todo[at] = s, t + name + (many[0].strip() if many else f'[{s}]' if s not in DEFAULT and not r['type'] else ''), \
                '' if n else '?' if r['type_is'] == 'guess' else ''
        out, at = [], start
        for a in sorted(todo):
            s, decl, note = todo[a]
            if at in vb:
                at += 4
            if a < at:  # the map saw the inside of a field
                if a in spec.fields:
                    raise ValueError(f'{cls}: {decl} at {a:#x}, but the fields before end at {at:#x}')
                self.inside.append(f'{cls}: {decl} at {a:#x} lies inside the field before it')
                continue
            align = 1 if s % 2 or re.match(r'(bool|char)\b', decl) else 2 if s == 2 else 8 if decl.startswith('double') else 4
            if (at + align - 1) // align * align < a:
                out.append((f'char m_{at:04x}[{a - at:#x}]', at, 'not known'))
            out.append((decl, a, note))
            at = a + s
        if at in vb:
            at += 4
        if (at + 3) // 4 * 4 < end:
            out.append((f'char m_{at:04x}[{end - at:#x}]', at, 'not known'))
        return out

    def text(self, cls, spec=None):
        spec, c = spec or Spec(), self.cm.classes[cls]
        bases = [('private ' if b.flags & PRIVATE else 'public ') + ('virtual ' if b.virtual else '') + plain(b.name)
                 for b in c.bases]
        out = [f'{c.tag or "class"} {split_scope(cls)[-1]}' + (' : ' + ', '.join(bases) if bases else '') + ' {']
        last = '' if c.tag == 'class' or not c.tag else 'public'

        def put(access, line):
            nonlocal last
            if access != last:
                out.append(access + ':')
                last = access
            out.append(line)
        for access, t, slot, kind in self.functions(cls):
            k = key(t)
            if k in spec.drop:
                spec.used.add(k)
                continue
            note = [f'{4 * slot:#05x}'] if slot is not None else []
            if k in spec.bodies:
                spec.used.add(k)
                b, nl = spec.bodies[k], '\n'
                t = named(t, spec.names[k]) if spec.names[k] else t
                line = f'\t{t}\n\t{{\n{nl.join(b.strip(nl).split(nl))}\n\t}}' if '\n' in b else f'\t{t}{" " if b.startswith(":") else " { "}{b}{" }" if b and not b.startswith(":") else "" if b else "}"}'
                note = [] if '\n' in b else note
            else:
                line = f'\t{t};'
                note += ['NO BODY'] if kind == 'inline' else ['made'] if kind == 'made' else []
            put(access or 'public', line + (f'\t// {", ".join(note)}' if note else ''))
            for extra in spec.after.get(k, ()):
                spec.used.add(k)
                put(access or 'public', '\t' + extra)
        for access, t in self.statics(cls):
            put(access or 'public', f'\t{t};')
        for extra in spec.after.get('end', ()):
            put('public', '\t' + extra)
        fields = self.fields(cls, spec)
        if fields:
            if len(out) > 1:
                out.append('')
            for decl, at, note in fields:
                put('public', f'\t{decl};\t// {at:#06x}' + (f'  {note}' if note else ''))
        out.append('};')
        left = (set(spec.bodies) | spec.drop | set(spec.after)) - spec.used - {'end'}
        if left:
            raise ValueError(f'{cls}: no such function: {sorted(left)}')
        for word in set(re.findall(r'\w+', '\n'.join(re.sub(r'//.*', '', x) for x in out))) & set(self.kinds):
            self.types.setdefault(word, self.kinds[word])
        return '\n'.join(out)

    def forward(self):
        return '\n'.join(f'{k} {t};' for t, k in sorted(self.types.items(), key=lambda x: (x[1], x[0])) if '::' not in t)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('cls')
    ap.add_argument('--spec')
    ap.add_argument('--types', action='store_true')
    a = ap.parse_args()
    sys.stdout.reconfigure(encoding='utf-8')
    m = Maker()
    text = m.text(a.cls, Spec(open(a.spec, encoding='utf-8').read()) if a.spec else None)
    for line in m.inside:
        print('//', line, file=sys.stderr)
    print((m.forward() + '\n\n' if a.types else '') + text)


if __name__ == '__main__':
    main()
