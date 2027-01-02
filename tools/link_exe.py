"""Link the exe with the original linker from stand-in objects and our own, and compare it.

    python tools/link_exe.py                                    stand-ins only
    python tools/link_exe.py src/Unknown/Obj196.cpp ...         these objects compiled from source
    python tools/link_exe.py --no-standins                     link all sources with no whole or partial stand-ins
    python tools/link_exe.py --all                              every source file of ours that compiles
    ... --out FOLDER        in build/, default build/link
    ... --option "/FIXED"   more options for the linker;  --without "/FIXED:NO"  or fewer, to try
    python tools/link_exe.py --links                           run_tests.py checks both links, in build/link_src
                                                               and build/link_check, without comparing bytes
    ... --windows-runtime   the linker with today's msvcrt.dll instead of its own (see docs/linking.md)

SCAFFOLDING: the stand-ins are pieces of the original exe (tools/link_split.py). An exe made with
them shows how linking works and that our objects fit. It is never a decompiled program, and nothing
in it is counted. A source file that lacks functions of its object gets them from a stand-in of the
remainder; the output says so, and `Petz 4.map` names the object each function came from.

Exit code: as tools/link_compare.py, 2 if it could not be linked; with --no-standins 0 on success,
with --links 0 if both links and the long name order check pass (tools/name_order.py).
"""
import argparse
import re
import shutil
import sys
from pathlib import Path

from check import object_number
from compile import build as compile_source, read_once, sources
from link_compare import compare
from link_inputs import OLD_LIBS, exports, import_library, resources, with_symbols
from link_split import remainder, whole, write
from name_order import check
from original import original
from pecoff import ROOT
from toolchain import base_dir, toolchain

NAME = 'Petz 4.exe'
OPTIONS = '/SUBSYSTEM:WINDOWS /MACHINE:I386 /INCREMENTAL:NO /DEBUG /DEBUGTYPE:BOTH /FIXED:NO /NODEFAULTLIB'.split()
LIBRARIES = r'msvcrt.lib msvcirt.lib oldnames.lib kernel32.lib user32.lib gdi32.lib comdlg32.lib advapi32.lib ' \
            r'shell32.lib ole32.lib winmm.lib msacm32.lib rpcrt4.lib libs\verbassert.lib libs\UVocab.lib ' \
            r'libs\SMAPI.lib uuid.lib dxguid.lib'.split()
RUNTIME = 'MSVCR6.dll'


class Failed(Exception):
    pass


def linker_with_its_runtime(folder):
    """A copy of the linker that uses Service Pack 3's own msvcrt.dll.

    link.exe sorts with qsort from msvcrt.dll. Windows' present one leaves equal entries in another
    order than the one of 1999, and that order is seen in the exe. Windows always takes its own file
    for the name msvcrt.dll, so in the copy that one name is changed; nothing else is."""
    folder.mkdir(parents=True, exist_ok=True)
    tc = toolchain()
    for n in ('link.exe', 'cvtres.exe', 'mspdb60.dll'):
        data = (tc.bin / n).read_bytes()
        if n == 'link.exe':
            if data.count(b'MSVCRT.dll') != 1:
                raise Failed('link.exe: not the known one')
            data = data.replace(b'MSVCRT.dll', RUNTIME.encode())
        put(folder / n, data)
    put(folder / RUNTIME, (base_dir() / 'sp3/files/os/system/msvcrt.dll').read_bytes())
    return folder


def put(path, data):
    if not path.is_file() or path.read_bytes() != data:
        path.write_bytes(data)


def unset(rest, compiled):
    """Variables without a value in the file that the rest brings a second time: the initialisers set ours only."""
    ours = {s.name for s in compiled.symbols if s.section > 0}
    return sorted({s.name for p in rest if p.section == '.bss' for s in p.names if s.name in ours and s.name != '.bss'})


class Linking:
    """One folder with everything for the linker. link() may be called again with other objects."""

    def __init__(self, folder=ROOT / 'build' / 'link', *, standins=True):
        self.folder = Path(folder).resolve()
        if ROOT / 'build' not in self.folder.parents:
            raise Failed('only in build/: made from the game')
        self.split, objects = whole() if standins else (None, {})
        self.numbers = sorted(o.number for o in original().objects)
        f = self.folder
        (f / 'libs').mkdir(parents=True, exist_ok=True)
        if standins:
            (f / 'standin').mkdir(exist_ok=True)
        for n, data in objects.items():
            (f / self.standin(n)).write_bytes(data)
        im = with_symbols(original())
        (f / 'petz4.res').write_bytes(resources(im)[0])
        (f / 'petz4.def').write_text(exports(im)[0])
        for dll in OLD_LIBS:
            (f / 'libs' / (dll[:-4] + '.lib')).write_bytes(import_library(im, dll))
        self.linker = linker_with_its_runtime(f / 'linker')
        (f / 'READ ME.txt').write_text('This build uses resources from the original game. '
                                       'Never put it into git or give it away.\n' if not standins else
                                       'SCAFFOLDING: made from pieces of the original game. Not a decompiled '
                                       'program. Never to be put into git or given away.\n')

    @staticmethod
    def standin(n, rest=False):
        return f'standin\\{n:03}.{"rest" if rest else "whole"}.standin.obj'

    def objects(self, own):
        """own: {object number: compile.Result}. The list for the linker, and a line on each of ours."""
        files, said = [], []
        for n in self.numbers:
            r = own.get(n)
            if r is None:
                if self.split is None:
                    raise Failed(f'object {n} has no source in a link without stand-ins')
                files.append(self.standin(n))
                continue
            mine = f'own\\{n:03}\\{r.path.name}'  # a copy: another process may replace the one in build/ now
            (self.folder / mine).parent.mkdir(parents=True, exist_ok=True)
            put(self.folder / mine, r.data)
            files.append(mine)
            if self.split is None:
                continue
            rest = remainder(self.split, n, r.object)
            if rest:
                write(self.split, n, self.folder / self.standin(n, True), rest)
                files.append(self.standin(n, True))
            count = sum(p.section == '.text' for p in rest)
            said.append(f'object {n:3} from src/{r.rel}: ' + ('the whole object' if not rest else
                        f'NOT whole, {count} functions and {len(rest) - count} other pieces from a stand-in'))
        return files, said

    def usable(self, own):
        """Those of `own` that can stand in, and a line on each that cannot or only with a flaw."""
        good, bad = {}, []
        for n, r in own.items():
            try:
                names = unset(remainder(self.split, n, r.object), r.object)
                good[n] = r
                if names:
                    bad.append(f'NOT FOR PLAYING: src/{r.rel}: object {n}: the functions it lacks come from the stand-in with '
                               f'a copy of their own of variables that nothing sets there (they stay 0): {", ".join(names)}')
            except ValueError as e:
                bad.append(f'LEFT OUT: src/{r.rel}: {e}')
        return good, bad

    def link(self, own={}, more=(), without=(), windows_runtime=False):
        """Returns the path of the exe; self.said tells what it is made of."""
        f = self.folder
        unknown = set(without) - set(OPTIONS)
        if unknown:
            raise Failed(f'not among the options: {unknown}')
        for n in (NAME, 'Petz 4.pdb', 'Petz 4.map', 'Petz 4.lib', 'Petz 4.exp', 'Petz 4.ilk'):
            (f / n).unlink(missing_ok=True)
        files, said = self.objects(own)
        whole_count = sum(x.endswith('.whole.standin.obj') for x in files)
        partial = sum(x.endswith('.rest.standin.obj') for x in files)
        if whole_count or partial:
            summary = (f'MADE WITH STAND-INS: {whole_count} of {len(self.numbers)} objects wholly from the original, '
                       f'{partial} more supplemented (scaffolding, not decompiled)')
        else:
            summary = f'NO STAND-IN OBJECTS: {len(self.numbers)} objects from source, resources and library inputs still from the game'
        self.said = [summary, *said]
        lines = ['/NOLOGO', *(o for o in OPTIONS if o not in without), *more, f'"/OUT:.\\{NAME}"', '"/PDB:Petz 4.pdb"',
                 '/DEF:petz4.def', '"/MAP:Petz 4.map"', *(f'"{x}"' for x in files), 'petz4.res', *LIBRARIES]
        (f / 'link.rsp').write_text('\n'.join(lines))
        tc = toolchain()
        keep = tc.bin
        try:
            tc.bin = keep if windows_runtime else self.linker
            code, out = tc.run('link.exe', ['@link.rsp'], cwd=f)
        finally:
            tc.bin = keep
        # LNK4200: the stand-ins' line numbers are only counted, their contents are not known; 4099: our own
        # objects' .pdb is not kept, and the exe has nothing from it
        self.output = '\n'.join(l for l in out.split('\n') if l.strip() and not re.search('LNK4200|LNK4099', l) and 'Creating library' not in l)
        if code or not (f / NAME).is_file():
            raise Failed(f'link.exe: exit code {code}\n{self.output}')
        return f / NAME

    def origin(self):
        """{symbol: object file}, from the linker's own map."""
        out = {}
        for l in (self.folder / 'Petz 4.map').read_text('latin1').splitlines():
            m = re.match(r' [0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+[0-9a-f]{8} (?:f| ) (?:i| )\s*(\S+)$', l)
            if m:
                out[m[1]] = m[2]
        return out


def compiled(paths):
    own = {}
    for p in paths:
        r = compile_source(p)
        if not r.ok:
            raise Failed(f'{p}: not compiled\n{r.output}')
        n = object_number(r.rel)
        if not n:
            raise Failed(f'{p}: which object of the original is it?')
        own[n] = r
    return own


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('files', nargs='*')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--links', action='store_true')
    ap.add_argument('--no-standins', action='store_true', help='link every source without supplementing any object')
    ap.add_argument('--out')
    ap.add_argument('--option', action='append', default=[])
    ap.add_argument('--without', action='append', default=[])
    ap.add_argument('--windows-runtime', action='store_true')
    a = ap.parse_args()
    if a.no_standins and (a.files or a.links):
        ap.error('--no-standins takes all sources and cannot be combined with --links or a file list')
    every = a.all or a.links or a.no_standins
    try:
        with read_once():
            own = compiled(sources() if every else a.files)
        if a.no_standins or a.links:
            folder = a.out if a.no_standins and a.out else ROOT / 'build' / 'link_src'
            direct = Linking(folder, standins=False)
            path = direct.link(own, a.option, a.without, a.windows_runtime)
            print(direct.said[0], path, sep='\n')
            if direct.output:
                print(direct.output)
            if a.no_standins:
                return 0
        work = Linking(a.out or ROOT / 'build' / ('link_check' if a.links else 'link'))
        own, bad = work.usable(own)
        if not every and len(own) < len(a.files):
            raise Failed('\n'.join(bad))
        path = work.link(own, a.option, a.without, a.windows_runtime)
    except Failed as e:
        print(e)
        return 2
    if a.links:
        print(work.said[0],
              *(l if len(l) < 200 else l[:200] + ' ...' for l in bad), *([work.output] if work.output else []), sep='\n')
        said, wrong = check(work.folder, own)
        print(*said, *wrong, sep='\n')
        return 1 if wrong else 0
    print('\n'.join(work.said + bad), *([work.output] if work.output else []), sep='\n')
    result = compare(path)
    print(path)
    print(result.report())
    return result.code()


if __name__ == '__main__':
    sys.exit(main())
