"""One class as the map in docs/classes/ knows it, written like a C++ declaration: bases with places,
virtual functions with slots, all other functions, fields with offsets, and how sure each thing is.

    python tools/classes.py XBallz              the class (from docs/classes/*.csv, at once)
    python tools/classes.py XBrain --frame      its frame out of the exe, to copy into a header and complete
    python tools/classes.py XBrain --vtables    every vtable with places and full names, inherited ones too

Marks behind a field: `!` type proven, `~` likely, `?` guess; no type: only the size is known. Names of
fields are made up (f_ and the offset, or from GetX/SetX); names of functions are true. Not known: the
order of functions that are not virtual, inline functions that were never compiled apart.
"""
import argparse
import csv
import ctypes
import functools
import re
import struct

from original import original
from pecoff import ROOT

_dbghelp = ctypes.windll.dbghelp


@functools.lru_cache(None)
def undecorate(name, flags=0):
    buf = ctypes.create_string_buffer(4096)
    return buf.value.decode() if _dbghelp.UnDecorateSymbolName(name.encode(), buf, 4096, flags) else name


def plain(name):
    """`public: virtual int XBrain::GetVal(void) const` -> (access, 'virtual int GetVal() const')."""
    t = undecorate(name)
    m = re.match(r'(public|protected|private): (.*)', t)
    access, t = (m[1], m[2]) if m else ('public', t)
    t = re.sub(r'\b(class|struct|enum|union) ', '', t.replace('__thiscall ', '').replace('__cdecl ', '')
               .replace('(void)', '()'))
    return access, t


class Classes:
    def __init__(self):
        self.o = original()
        self.im = self.o.image
        self.at = {}  # name -> rva
        for a, syms in self.o.names.at.items():
            for s in syms:
                self.at.setdefault(s.name, a)

    def ptr(self, rva):
        return self.im.u32(rva) - self.im.base

    def bases(self, cls):
        """[(name, depth path as number of contained bases, mdisp, pdisp, vdisp)], the class first."""
        a = self.at.get(f'??_R3{cls}@@8')
        if a is None:
            return []
        n, arr = self.im.u32(a + 8), self.ptr(a + 12)
        out = []
        for i in range(n):
            d = self.ptr(arr + 4 * i)
            name = self.im.read(self.ptr(d) + 8, 200).split(b'\0')[0].decode()
            contained, m, p, v = struct.unpack('<Iiii', self.im.read(d + 4, 16))
            out.append((re.sub(r'^\.\?A[VU](.*)@@$', r'\1', name), contained, m, p, v))
        return out

    def direct(self, cls):
        b, out, i = self.bases(cls), [], 1
        while i < len(b):
            out.append(b[i])
            i += b[i][1] + 1
        return out

    def vtables(self, cls):
        """{base name or '': [rva of each function]}"""
        out = {}
        every = sorted(self.o.names.addr)
        for name, a in self.at.items():
            m = re.fullmatch(r'\?\?_7%s@@6B(?:(.*)@@|(0)@)?@' % re.escape(cls), name)
            if not m:
                continue
            fs, p = [], a
            while p == a or p not in self.o.names.at:
                t = self.ptr(p)
                if not self.o.in_text(t):
                    break
                fs.append(t)
                p += 4
            out[m[1] or (cls if m[2] else '')] = fs
        return out

    def fname(self, rva):
        f = self.o.by_rva.get(rva)
        if f is None:
            return f'0x{rva + self.im.base:08X}'
        return next((n for n in f.names if not n.startswith('??_E')), f.names[0] if f.names else '')

    def members(self, cls):
        out = []
        for f in self.o.functions:
            for n in f.names:
                if re.match(r'\?(\?_?\w|\w+@)%s@@[A-Z]' % re.escape(cls), n):
                    out.append((f, n))
        return out


def show(c, cls, out=print):
    bases = c.bases(cls)
    d = c.direct(cls)
    for name, contained, m, p, v in bases[1:]:
        out(f'//   base {name}: ' + (f'at {m:#x}' if p < 0 else f'virtual, vbtable at {p:#x} slot {v // 4}, then {m:#x}'))
    vt = c.vtables(cls)
    for k, fs in vt.items():
        out(f'//   vtable for {k or "itself"}: {len(fs)} functions')
    virtual = [b[0] for b in d if b[3] >= 0]
    out(f'class {cls}' + (' : ' + ', '.join('public ' + ('virtual ' if b[0] in virtual else '') + b[0] for b in d) if d else '') + ' {')
    known = {n for _, n in c.members(cls)}
    done = set()
    first = d[0][0] if d and d[0][3] < 0 else None
    main = vt.get('') or next(iter(vt.values()), [])
    inherited = 0
    if first:
        b = c.vtables(first)
        inherited = max((len(x) for x in b.values() if len(x) <= len(main)), default=0)
    last = None
    lines = []
    for i, r in enumerate(main):
        n = c.fname(r)
        if n not in known and i < inherited:
            continue
        done.add(n)
        if n not in known:
            lines.append(('public', f'virtual void Unknown_{i:02x}();', f'slot {i} {n}'))
        elif '??_G' in n or '??_E' in n:
            lines.append(('public', f'virtual ~{cls}();', f'slot {i}'))
        else:
            a, t = plain(n)
            lines.append((a, t.replace(cls + '::', '', 1) + ';', f'slot {i}'))
    for k, fs in vt.items():
        if fs is main:
            continue
        for i, r in enumerate(fs):
            n = c.fname(r)
            if n in known and n not in done and '??_' not in n:
                done.add(n)
                a, t = plain(n)
                lines.append((a, t.replace(cls + '::', '', 1) + ';', f'in {k} slot {i}'))
    for f, n in c.members(cls):
        if n in done or n.startswith(('??_G', '??_E')):
            continue
        a, t = plain(n)
        lines.append((a, t.replace(cls + '::', '', 1) + ';', f'object {f.obj}' + (', inline' if f.record and f.record.aux.selection == 2 else ', compiler-made' if f.kind == 'made' else '')))
    for a, t, note in lines:
        if a != last:
            out(a + ':')
            last = a
        out(f'\t{t}\t// {note}')
    out('};')


def rows(name):
    with (ROOT / 'docs' / 'classes' / f'{name}.csv').open(encoding='utf-8', newline='') as h:
        yield from csv.DictReader(h)


def of(name, cls):
    return [r for r in rows(name) if r['class'] == cls]


def card(cls, out=print):
    """The class from the tables; False if there is none."""
    c = next(iter(of('classes', cls)), None)
    if c is None:
        return False
    u, bases = of('uses', cls)[0], of('bases', cls)
    size = f'{c["size"]} bytes, {c["size_is"]}' if c['size'] else (
        f'size not known, at least {c["at_least"] or 0}' + (f', at most {c["at_most"]}' if c['at_most'] else ''))
    out(f'// {size}' + (f' ({c["size_evidence"]})' if c['size_evidence'] else ''))
    if c['contradiction']:
        out(f'// CONTRADICTION: {c["contradiction"]}')
    out(f'// header {c["header"]} ({c["header_is"]})' + (f', functions in object {c["home_obj"]} {c["home_file"]}' if c['home_obj'] else '')
        + f'; used by {u["objects"]} objects: {u["list"]}')
    if c['compiler']:
        out(f'// laid out by the compiler from this map: {c["compiler"]} as in the exe' if c['compiler'] == 'same' else
            '// laid out by the compiler from this map: DIFFERS')
    heads = [('private ' if b['access'] != 'public' else 'public ') + (b['virtual'] + ' ' if b['virtual'] else '') + b['base'] +
             f' /* {b["offset"] or "?"}{", pointer at " + b["pointer_at"] if b["virtual"] else ""}'
             f'{", " + b["certainty"] if b["certainty"] != "proven" else ""} */' for b in bases]
    out(f'{c["tag"]} {cls}' + (' :\n\t' + ',\n\t'.join(heads) if heads else '') + '\n{')
    fs, text = of('functions', cls), {}
    for f in fs:
        text.setdefault(f['name'], f)
    slots, done, last = of('slots', cls), set(), None

    def line(access, words, note):
        nonlocal last
        if access and access != last:
            out(access + ':')
            last = access
        out(f'\t{words}' + (f'\t// {note}' if note else ''))
    for s in slots:
        if s['slot'] == 'all':
            out(f'// vtable {s["vtable"]} at {s["offset"] or "?"} for {s["serves_or_declared_by"]}: {s["what"]} slots')
            continue
        f, pure = text.get(s['name']), ' = 0' if s['pure'] else ''
        if s['name'].startswith(('??_G', '??_E')):
            words, access = f'virtual ~{re.sub("<.*", "", cls.split("::")[-1])}()', 'public'
        elif f:
            words, access = 'virtual ' + f['declaration'], f['access']
        elif s['name'].startswith('?'):
            access, t = plain(s['name'])
            words = re.sub(r'[\w:]+::(~?\w+\()', r'\1', t)
        else:
            words, access = 'virtual void Unknown()', 'public'
        done.add(s['name'])
        line(access, words + pure + ';', f'slot {s["slot"]}' + (f' of {s["serves_or_declared_by"]}' if s['what'] == 'overrides' else ', new')
             + (f', {s["name_from"]}' if s['name_from'] else ''))
    made = []
    for f in fs:
        if f['name'] in done:
            continue
        if f['kind'] == 'made' or f['name'].startswith('??_'):
            made.append(f['declaration'])
            continue
        note = ', '.join(x for x in (f['address'], f'object {f["object"]}' if f['object'] else '',
                                     'inline' if f['kind'] == 'inline' else '', f['source']) if x)
        line(f['access'] or 'public', ('static ' if f['member'] == 'static' else 'virtual ' if f['member'] == 'virtual' else '')
             + f['declaration'] + ';', note)
    if made:
        out('// made by the compiler, so not written in the source: ' + ', '.join(sorted(set(made))))
    fields = of('fields', cls)
    if fields:
        out('// fields')
    for f in fields:
        name = f'm_{f["name_by_function"][0].lower()}{f["name_by_function"][1:]}' if f['name_by_function'] else f'f_{int(f["offset"], 16):x}'
        kind = f['type'] or {'1': 'char', '2': 'short', '4': 'int', '8': 'double'}.get(f['size'], 'char')
        mark = {'proven': '!', 'likely': '~', 'guess': '?'}.get(f['type_is'], ' (size only)')
        note = [f'{f["offset"]}{mark}']
        if f['reads'] or f['writes']:
            note.append(f'read {f["reads"]}, written {f["writes"]}')
        note += [x for x in (f['array'], f'where: {f["offset_is"]}' if f['offset_is'] != 'proven' else '',
                             f'petz-re: {f["petz_re"]}' if f['petz_re'] else '') if x]
        out(f'\t{kind} {name};\t// ' + '; '.join(note))
    out('};')
    return True


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('cls')
    ap.add_argument('--vtables', action='store_true')
    ap.add_argument('--frame', action='store_true')
    a = ap.parse_args()
    if a.vtables or a.frame:
        c = Classes()
        if a.frame:
            show(c, a.cls)
        for k, fs in c.vtables(a.cls).items() if a.vtables else ():
            print(f'vtable of {a.cls} for {k or "itself"}')
            for i, r in enumerate(fs):
                print(f'  {4 * i:#05x} {plain(c.fname(r))[1]}')
    elif not card(a.cls):
        near = [r['class'] for r in rows('classes') if a.cls.lower() in r['class'].lower()]
        raise SystemExit(f'no class {a.cls}' + (': perhaps ' + ', '.join(near[:20]) if near else ''))


if __name__ == '__main__':
    main()
