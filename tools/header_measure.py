"""How much a header declares, and how much code stands in its inline functions: both leave traces in the exe.

    python tools/header_measure.py                              the common header as it is, against the target
    python tools/header_measure.py --drop dsound.h --add typeinfo.h iomanip.h     the same with changes
    python tools/header_measure.py --scan 64                    which numbers of extra declarations let
                                                                start_pass_main and start_pass_1_quant match
    python tools/header_measure.py --statics                    static members that each object has seen (all 220)

Symbols: the first $T number of a small function behind the header. Code: how many functions `za[1] = 2;` fit
before each initialiser; with /YX the compiler sorts functions and initialisers by the place of their
intermediate code in the source and in the headers, each counted from its own start. See "The common
header" in docs/common_header.md. Statics: every declared static data member takes one number of the
initialisers, so an object's first number of its own, less 42, is how many it has seen. Changes are made in copies in build/, never in include/.
"""
import argparse
import itertools
import os
import re
from concurrent.futures import ThreadPoolExecutor

from coff import Object
from compile import BUILD, INCLUDE, SRC, flags, relative
from original import original
from toolchain import toolchain

MARKER = SRC / 'Engine' / 'x_jdmarker.cpp'
LOADS = {'x_jdmainct.cpp': '?start_pass_main@@YAXPAUjpeg_decompress_struct@@W4J_BUF_MODE@@@Z',
         'x_jquant1.cpp': '?start_pass_1_quant@@YAXPAUjpeg_decompress_struct@@E@Z'}
THROWS = '\nstruct ZzT { ZzT(); ~ZzT(); };\nvoid zzf(int);\nvoid zzprobe() { ZzT t; zzf(1); }\n'
RULER = '\nextern int za[];\n' + ''.join(f'void zf{i}() {{ za[1] = 2; }}\n' for i in range(900))
OWN = '\nextern double zzf(int); extern const double zzz; const double zzz = zzf(1);\n'
LAST = 39       # the last constant of the common header is _$E39 and takes 39 to 41
_count = itertools.count()


def compiled(header, source):
    """The object of `source`, which includes "PetzCommon.h", with this text for the header."""
    folder = BUILD / 'header_measure' / f'{os.getpid()}_{next(_count)}'
    folder.mkdir(parents=True)
    try:
        (folder / 'PetzCommon.h').write_text(header)
        (folder / 'x.cpp').write_text(source, encoding='latin1')
        code, out = toolchain().run('cl.exe', ['/nologo', '/c', *flags(relative(MARKER)), f'/I{folder}', f'/I{MARKER.parent}', f'/I{INCLUDE}',
                                               f'/Fd{folder}/x.pdb', f'/Fp{folder}/x.pch', f'/Fo{folder}/x.obj', folder / 'x.cpp'], cwd=folder)
        if code:
            raise SystemExit(out[:1500])
        return Object((folder / 'x.obj').read_bytes())
    finally:
        for p in folder.iterdir():
            p.unlink()
        folder.rmdir()


def code_order(ob):
    return [s.name for sec in ob.sections if sec.code
            for s in sorted((s for s in ob.symbols if s.section == sec.number and s.is_function), key=lambda s: s.value)]


def symbols(header):
    ob = compiled(header, '#include "PetzCommon.h"\n' + THROWS)
    return min(int(s.name[2:]) for s in ob.symbols if re.match(r'\$T\d+$', s.name))


def places(header):
    """{number of the initialiser: functions of the ruler before it}"""
    out, before = {}, 0
    for n in code_order(compiled(header, '#include "PetzCommon.h"\n' + RULER)):
        m = re.match(r'_\$E(\d+)$|\?zf(\d+)@', n)
        if m and m[1]:
            out[int(m[1])] = before
        elif m:
            before = int(m[2]) + 1
    return out


def short(names):
    out = []
    for n in names:
        if n.startswith('_$E'):
            out.append(n[2:])
        elif out and isinstance(out[-1], int):
            out[-1] += 1
        else:
            out.append(1)
    return ' '.join(map(str, out))


def scan(header, n):
    o = original()
    for file, name in LOADS.items():
        text, wanted = (SRC / 'Engine' / file).read_text('latin1'), o.named[name][0].record.aux.checksum

        def fits(k):
            ob = compiled(header + ''.join(f'extern int dummy{i};\n' for i in range(k)), text)
            return any(s.name == name and s.section > 0 and s.is_function and ob.sections[s.section - 1].aux.checksum == wanted for s in ob.symbols)
        with ThreadPoolExecutor(3) as pool:
            print(f'{file:16}', ''.join('=' if x else '.' for x in pool.map(fits, range(n))))


def statics(ob):
    """How many static data members the object has seen before its first own initialiser; None: it has none."""
    own = [int(f.name[3:]) for f in ob.functions if re.match(r'_\$E\d+$', f.name) and int(f.name[3:]) > LAST]
    return min(own) - LAST - 3 if own else None


def seen(header, source=''):
    """The same for a source text of ours behind this header."""
    names = [s.name for s in compiled(header, '#include "PetzCommon.h"\n' + source + OWN).symbols]
    return max(int(n[3:]) for n in names if re.match(r'_\$E\d+$', n)) - LAST - 3


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--add', nargs='*', default=[], help='system headers more, behind the last one')
    ap.add_argument('--drop', nargs='*', default=[], help='system headers less')
    ap.add_argument('--scan', type=int, default=0)
    ap.add_argument('--statics', action='store_true')
    a = ap.parse_args()
    if a.statics:
        o = original()
        print('our common header:', seen((INCLUDE / 'PetzCommon.h').read_text()))
        for ob in o.objects:
            n = statics(ob)
            if n is not None:
                numbers = sorted(int(f.name[3:]) for f in ob.functions if re.match(r'_\$E\d+$', f.name) and int(f.name[3:]) > LAST)
                print(f'{ob.number:4} {n:4}   ', ' '.join(map(str, numbers)))
        print('the other', sum(statics(ob) is None for ob in o.objects), 'objects have no initialiser of their own')
        return
    text = (INCLUDE / 'PetzCommon.h').read_text()
    for h in a.drop:
        if f'#include <{h}>\n' not in text:
            raise SystemExit(f'PetzCommon.h does not include <{h}>')
        text = text.replace(f'#include <{h}>\n', '')
    last = text.rindex('#include <')
    text = text[:last] + ''.join(f'#include <{h}>\n' for h in a.add) + text[last:]
    o = original()
    marker = next(x for x in o.objects if x.number == 18)
    print('symbols ', symbols(text), '  (an old estimate for the original: 59,500; better compare the $T numbers of objects 7, 65, 154)')
    p = places(text)
    print('code    ', ' '.join(f'E{k}:{v}' for k, v in sorted(p.items())), '  the original: E18 at most 390, E27 below 430, E30 430 or more')
    print('object 18', short(code_order(compiled(text, MARKER.read_text('latin1')))))
    print(' original', short(f.name for f in sorted(marker.functions, key=lambda f: f.rva)))
    if a.scan:
        scan(text, a.scan)


if __name__ == '__main__':
    main()
