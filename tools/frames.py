"""Write the declarations of whole class hierarchies into one header, from vtables and names in the exe.

    python tools/frames.py OUT.h CLASS.. [--skip CLASS..]

For each class, bases first: `class X : bases`, its new virtual functions in the order of the vtable, the
functions of its bases that it overrides, all others by name, and forward declarations of every type that
occurs. Where the class's own slot says __purecall the name comes from a class that derives from it. A
line `FIELDS_X` stands where the fields belong. Classes in --skip are used, not written.
Made once and then edited by hand: fields, sizes, inline functions, defaults of parameters.
"""
import argparse
import re

from classes import Classes, plain, undecorate


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('out')
    ap.add_argument('classes', nargs='+')
    ap.add_argument('--skip', nargs='*', default=[])
    a = ap.parse_args()
    c = Classes()
    every = sorted({m[1] for n in c.at for m in [re.fullmatch(r'\?\?_7([\w@?$]+?)@@6B.*@', n)] if m})
    main_of = {}

    def main_vtable(cls):
        """The vtable at offset 0: named after the first base that has virtual functions, or alone."""
        if cls not in main_of:
            vt = c.vtables(cls)
            b = [x for x in c.bases(cls) if x[3] < 0 and x[2] == 0]
            main_of[cls] = next((vt[x[0]] for x in reversed(b) if x[0] in vt), vt.get('') or vt.get(cls, []))
        return main_of[cls]

    def short(n):
        return n.startswith('??_G') or n.startswith('??_E')

    types, body = {}, []

    def text(cls, name):
        for kind, t in re.findall(r'\b(class|struct|enum|union) ([\w:]+)(?!\w*[<:])', undecorate(name)):
            types[t] = kind
        acc, t = plain(name)
        return acc, re.sub(r'\b%s::(?=[\w~]|operator)' % re.escape(cls), '', t, 1)

    for cls in a.classes:
        d = c.direct(cls)
        first = next((x for x in d if x[2] == 0 and x[3] < 0), None)
        vt, inherited = main_vtable(cls), 0
        if first:
            inherited = len(main_vtable(first[0]))
        lines, done = [], set()
        own = {n for _, n in c.members(cls)}
        for i in range(inherited, len(vt)):
            f = c.o.by_rva.get(vt[i])
            names = f.names if f else []
            n = next((x for x in names if x in own), None)
            if n is None:
                for other in every:
                    b = next((b for b in c.bases(other)[1:] if b[0] == cls), None)
                    v = [] if b is None else main_vtable(other) if b[2] == 0 and b[3] < 0 else c.vtables(other).get(cls, [])
                    if len(v) > i:
                        g = c.o.by_rva.get(v[i])
                        m = [x for x in (g.names if g else []) if '@' + other + '@@' in x]
                        if m:
                            n = m[0]
                            acc, t = text(other, n)
                            lines.append((acc, t + ' = 0;', f'{4 * i:#05x}'))
                            break
                else:
                    lines.append(('public', f'virtual void Unknown_{4 * i:03x}();', 'name not known'))
                continue
            done.add(n)
            if short(n):
                lines.append(('public', f'virtual ~{cls}();', f'{4 * i:#05x}'))
            else:
                acc, t = text(cls, n)
                lines.append((acc, t + ';', f'{4 * i:#05x}'))
        # this compiler puts overloaded virtual functions into the vtable in the opposite order
        name_of = lambda l: re.search(r'(operator\S+|[~\w]+)\(', l[1])[1]
        i = 0
        while i < len(lines):
            j = i
            while j < len(lines) and name_of(lines[j]) == name_of(lines[i]):
                j += 1
            lines[i:j] = lines[i:j][::-1]
            i = j
        dtor = any('~' in l[1] for l in lines)
        for f, n in c.members(cls):
            if n in done or short(n) or n.startswith('??_7'):
                continue
            acc, t = text(cls, n)
            if '~' in t:
                if dtor:
                    continue
                dtor = True
            if '`' in t:
                continue
            note = 'inline' if f.record and f.record.aux.selection == 2 else 'made by the compiler' if f.kind == 'made' else ''
            if note == 'made by the compiler':
                t = '// ' + t
            lines.append((acc, t + ';', note))
        for n in c.at:
            if re.match(r'\?\w+@%s@@[0-4]' % re.escape(cls), n):
                acc, t = text(cls, n)
                lines.append((acc, t + ';', ''))
        virtual = {b[0] for b in d if b[3] >= 0}
        body.append(f'\nclass {cls}' + (' : ' + ', '.join('public ' + ('virtual ' if b[0] in virtual else '') + b[0] for b in d) if d else '') + ' {')
        last = None
        for acc, t, note in lines:
            if acc != last:
                body.append(acc + ':')
                last = acc
            body.append('\t' + t + (f'\t// {note}' if note else ''))
        body.append(f'FIELDS_{cls}\n}};')
    head = []
    for t, kind in sorted(types.items(), key=lambda x: (x[1], x[0])):
        if t not in a.skip and '::' not in t:
            head.append(f'{kind} {t};')
        elif '::' in t:
            print('nested type', kind, t)
    with open(a.out, 'w', newline='\n') as h:
        h.write('\n'.join(head + body) + '\n')
    print(f'{a.out}: {len(a.classes)} classes, {len(body)} lines, {len(head)} types')


if __name__ == '__main__':
    main()
