"""Compares the classes written in include/ with the map: size, place and size of every field, the vtables.
The compiler measures them, nothing is read off comments. No changes anywhere.
Where the exe settled a size against the map, config/class_sizes.csv says so with the reason, and that size counts.

    python tools/compare_headers.py            every header
    python tools/compare_headers.py Goal.h     only this one

Ends with an error if a header cannot be measured.
"""
import csv
import re
import struct
import sys
import time
from multiprocessing.pool import ThreadPool

import coff
from demangle import show
from evidence import Evidence
from original import original
from pecoff import ROOT
from room import Processors, free_memory
from toolchain import toolchain

INCLUDE, OUT = ROOT / 'include', ROOT / 'build' / 'classes'
FLAGS = '/nologo /c /MD /W0 /GX /GR /O2 /Ob0'.split()


def bare(text):
    return re.sub(r'//[^\n]*|/\*.*?\*/', '', text, flags=re.S)


def declared(text):
    """[(class, [field])] of the classes with a body, templates and macros left out; a nested class is Outer::Inner."""
    out, text = [], re.sub(r'(?m)^[ \t]*#(.*\\\n)*.*$', '', bare(text))
    i = 0
    while m := CLASS.search(text, i):
        i = closing(text, m.end())
        if not m[1]:
            out += members(m[2], text[m.end():i - 1])
    return out


CLASS = re.compile(r'(template\s*<[^{;]*>\s*)?\b(?:class|struct)\s+(\w+)\s*(?::[^{;()]*)?\{')
NO_FIELD = re.compile(r'\s*(typedef|friend|static|enum|using|template)\b|\s*(class|struct|union)\s+\w+\s*$')


def closing(text, i):
    """The place behind the } that closes a body whose { stands before i."""
    depth = 1
    while depth:
        depth += {'{': 1, '}': -1}.get(text[i], 0)
        i += 1
    return i


def members(name, body):
    """[(class, [field])] of one class and the classes within it. The bodies of functions are jumped over, so
    that what follows them is not taken for a part of them."""
    fields, nested, start, i = [], [], 0, 0
    while i < len(body):
        c = body[i]
        label = c == ':' and re.fullmatch(r'\s*(public|private|protected)\s*', body[start:i])
        if c == '{':
            head, end = body[start:i], closing(body, i + 1)
            kind = re.match(r'\s*(class|struct|union|enum)\b\s*(\w*)', head)
            if kind and '(' not in head:
                behind = body.index(';', end)
                own, rest = body[i + 1:end - 1], body[end:behind].strip()
                if kind[1] != 'enum' and kind[2]:
                    nested += members(f'{name}::{kind[2]}', own)
                elif kind[1] != 'enum' and not rest:  # without a name: its fields are those of the class around it
                    fields += members(name, own)[0][1]
                fields += field_names('int ' + rest) if rest else []
                end = behind + 1
            elif '(' not in head and not re.search(r'\boperator\b', head):
                raise ValueError(f'{name}: not understood: {head.strip()[:80]} {{')
            start = i = end
            continue
        i += 1
        if c == ';' or label:
            if c == ';':
                fields += field_names(body[start:i - 1])
            start = i
    return [(name, fields), *nested]


def field_names(text):
    """The fields that one declaration (without its ;) makes. None for a function, a type, a static member, and
    for bit fields and references, whose place cannot be asked for."""
    if NO_FIELD.match(text):
        return []
    while '<' in text:  # the arguments of templates, from the innermost outwards
        less = re.sub(r'<[^<>]*>', '', text)
        if less == text:
            break
        text = less
    if '(' in text:
        m = re.match(r'[^(]*\(\s*\*\s*(\w+)\s*(\[[^\]]*\]\s*)*\)\s*\(', text)  # a pointer to a function
        return [m[1]] if m else []
    found = [re.search(r'(\w+)\s*(?:\[[^\]]*\]\s*)*$', part) for part in text.split(',')]
    return [n[1] for n, part in zip(found, text.split(',')) if n and ':' not in part.replace('::', '') and '&' not in part]


# What some headers count on the source to have included before them.
BEFORE = (), ('PfVector.h', 'XPoint.h', 'XMemory.h', 'Sprites.h'), ('stdio.h', 'jpeglib.h')


def opening(header, before):
    return ['#include <windows.h>', '#include <iostream.h>', '#include <math.h>', '#define private public',
            '#define protected public', '#include "PetzCommon.h"', *(f'#include "{b}"' for b in before), f'#include "{header}"']


def compile_probe(header, lines, *more):
    OUT.mkdir(parents=True, exist_ok=True)
    probe = 'probe_' + header[:-2]
    (OUT / f'{probe}.cpp').write_text('\n'.join(lines) + '\n')
    (OUT / f'{probe}.obj').unlink(missing_ok=True)
    return toolchain().run('cl.exe', [*FLAGS, '/I' + str(INCLUDE), f'/Fo{probe}.obj', *more, f'{probe}.cpp'], OUT)


def preprocessed(header, before):
    """The header's own lines as the preprocessor leaves them: for one whose classes hang on macros and #if."""
    out, own = [], False
    for line in compile_probe(header, opening(header, before), '/E')[1].split('\n'):
        if m := re.match(r'#line \d+ "(.*)"', line):
            own = re.split(r'[\\/]', m[1])[-1].lower() == header.lower()
        elif own:
            out.append(line)
    return '\n'.join(out)


def measure(header, classes, before=()):
    """([(class, size, [(field, place, size)])], '') or (None, what the compiler said)."""
    w = [*opening(header, before), '#define F(c, m) (int)&((c *)0)->m, sizeof(((c *)0)->m)']
    for i, (c, fields) in enumerate(classes):
        w.append(f'extern "C" int probe_{i}[] = {{ sizeof({c}) ' + ''.join(f', F({c}, {f})' for f in fields) + ' };')
    code, text = compile_probe(header, w)
    if code:
        return None, text
    obj, out = coff.Object((OUT / f'probe_{header[:-2]}.obj').read_bytes()), []
    sym = {y.name: y for y in obj.symbols if y.section > 0}
    for i, (c, fields) in enumerate(classes):
        y = sym[f'_probe_{i}']
        v = struct.unpack_from(f'<{1 + 2 * len(fields)}i', obj.sections[y.section - 1].data, y.value)
        out.append((c, v[0], [(f, v[1 + 2 * k], v[2 + 2 * k]) for k, f in enumerate(fields)]))
    return out, ''


def measure_header(path):
    """As measure(), with what the header needs before it. First by its text, then by what the preprocessor makes of it."""
    said = []

    def of_text(before):
        return path.read_text('latin1')

    # GetDoor calls the three-argument GetAlpoList and needs the complete sprite type.
    contexts = (('Oberon.h', 'Sprite_Door.h'),) if path.name == 'DoorMatch.h' else BEFORE
    for read in of_text, lambda before: preprocessed(path.name, before):
        for before in contexts:
            try:
                classes = declared(read(before))
            except (ValueError, IndexError) as e:
                said.append(f'not read: {e}')
                continue
            if not classes and read is not of_text:  # a file that the preprocessor did not get to
                continue
            got, text = measure(path.name, classes, before) if classes else ([], '')
            if got is not None:
                return got, ''
            said.append(next((x for x in text.split('\n') if 'error' in x), text))
    return None, said[0]


NOT_THERE = 'no such class in the exe'
SETTLED = ROOT / 'config' / 'class_sizes.csv'


def settled():
    """{class: size} of the sizes that the exe settled against the map. A row without a reason is an error."""
    with SETTLED.open(newline='', encoding='utf-8') as f:
        rows = list(csv.DictReader(f))
    if bare_rows := [r['name'] for r in rows if not (r['reason'] or '').strip()]:
        raise ValueError(f'{SETTLED.name}: no reason given: ' + ', '.join(bare_rows))
    return {r['name']: int(r['size']) for r in rows}


def judge(ev, cls, size, fields, settled=None):
    s, out = ev.size.get(cls), []
    if s is None:
        return [NOT_THERE], 0
    if (right := (settled or {}).get(cls)) is not None:
        if size != right:
            out.append(f'sizeof {size}, settled is {right} ({SETTLED.name})')
    elif s.value is not None and size != s.value:
        out.append(f'sizeof {size}, the map says {s.value} ({s.certainty})')
    elif s.value is None and size < s.low:
        out.append(f'sizeof {size}, but byte {s.low - 1:#x} is used')
    elif s.value is None and s.slot is not None and size > s.slot:
        out.append(f'sizeof {size}, argument slot upper bound is {s.slot}')
    seen = 0
    for name, off, width in fields:
        own, rel, kind = ev.owner(cls, off)
        if own != cls:
            continue
        for r, d in ev.fields.get(cls, {}).items():
            if r < off < r + d.size and not d.step:
                out.append(f'{name} at {off:#x}: the code uses {d.size} bytes at {r:#x}')
        d = ev.fields.get(cls, {}).get(off)
        if d and re.match('m_?[a-z]', name):
            seen += 1
            if width not in d.sizes and width < d.size:
                out.append(f'{name} at {off:#x} has {width} bytes, the code uses {d.size}' + (
                    f' ({show(d.type)})' if d.type else ''))
    return out, seen


def workers():
    """How many compilers at a time: by the processors and the memory that are free now."""
    p = Processors()
    time.sleep(0.2)
    idle, memory = p.idle(), free_memory()
    return max(2, min(8, int(8 if idle is None else idle), 8 if memory is None else memory // 300))


def main():
    ev = Evidence(original())
    sizes = settled()
    total = bad = checked = unnamed = 0
    missing = []
    headers = [p for p in sorted(INCLUDE.glob('*.h')) if not sys.argv[1:] or p.name in sys.argv[1:]]
    if unknown := set(sys.argv[1:]) - {p.name for p in headers}:
        sys.exit('no such header: ' + ', '.join(sorted(unknown)))
    with ThreadPool(workers()) as pool:
        for p, (got, text) in zip(headers, pool.imap(measure_header, headers)):
            if got is None:
                missing.append(p.name)
                print(f'{p.name}: NOT MEASURED: {text[:200]}')
                continue
            for cls, size, fields in got:
                faults, seen = judge(ev, cls, size, fields, sizes)
                total, checked, bad = total + 1, checked + seen, bad + bool(faults)
                unnamed += faults == [NOT_THERE]
                for f in faults:
                    print(f'{p.name} {cls}: {f}')
    print(f'{total} classes measured, {checked} fields found in the code too, {bad} classes with a contradiction, '
          f'{unnamed} of them only that the exe does not name them')
    if missing:
        sys.exit(f'ERROR: {len(missing)} headers not measured: ' + ', '.join(missing))


if __name__ == '__main__':
    main()
