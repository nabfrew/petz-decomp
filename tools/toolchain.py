"""The compiler folder: put it together from the CD's files, find it, and say which build it is.

    python tools/toolchain.py                       which compiler the tools would use now
    python tools/toolchain.py make                  toolchain/cd -> toolchain/vc6-8168
    python tools/toolchain.py make --sp3 FOLDER     the same with the files of Service Pack 3 laid over
                                                    them -> toolchain/vc6-8447

Nothing is installed: the programs are copied together into one folder and started with PATH,
INCLUDE and LIB set for that one process. FOLDER is Service Pack 3 unpacked, in any arrangement in
which the files keep their folders (.../VC98/BIN/..., .../VC98/INCLUDE/...).

Which folder is used: the environment variable PETZ_TOOLCHAIN, else toolchain/vc6-8447, looked for in
this checkout and in the folders above it (so from a worktree the main checkout's is found). Another
build is never taken silently: `check.py --build 8168` asks for the first release, to compare.
"""
import argparse
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from check_toolchain import C2_BUILDS, file_version, judge
from pecoff import ROOT

WANTED = 8447  # the build in the Rich header of Petz 4.exe
# the CD has names of 8 letters; these are what the headers themselves ask for
LONG = {'algrithm': 'algorithm', 'fctional': 'functional', 'stdxcept': 'stdexcept', 'streambf': 'streambuf',
        'xception': 'exception'}
PROGRAMS = ['cl.exe', 'c1.dll', 'c1xx.dll', 'c2.dll', 'link.exe', 'lib.exe', 'dumpbin.exe', 'editbin.exe', 'cvtres.exe']
SHARED = ['mspdb60.dll', 'rc.exe', 'rcdll.dll', 'msdis110.dll', 'msobj10.dll']  # COMMON/MSDEV98/BIN


def places(build=None):
    if build is None and os.environ.get('PETZ_TOOLCHAIN'):
        return [Path(os.environ['PETZ_TOOLCHAIN'])]
    return [t / 'toolchain' / f'vc6-{build or WANTED}' for t in [ROOT, *ROOT.parents]]


def base_dir():
    """The nearest `toolchain` folder that has the CD's files."""
    for t in [ROOT, *ROOT.parents]:
        if (t / 'toolchain' / 'cd' / 'VC98').is_dir():
            return t / 'toolchain'
    raise SystemExit('no toolchain/cd/VC98 in this checkout or above it')


class Toolchain:
    def __init__(self, folder):
        self.folder = Path(folder)
        self.bin = self.folder / 'bin'
        for n in ('cl.exe', 'c1xx.dll', 'c2.dll', 'mspdb60.dll'):
            if not (self.bin / n).is_file():
                raise SystemExit(f'{self.folder}: bin/{n} is missing')
        h = hashlib.sha1()
        for n in PROGRAMS + SHARED:
            p = self.bin / n
            if p.is_file():
                h.update(n.encode() + hashlib.sha1(p.read_bytes()).digest())
        for top in ('include', 'mfc/include'):  # by name, size and time: read in no time
            for r, dirs, files in os.walk(self.folder / top):
                dirs.sort()
                for f in sorted(files):
                    s = os.stat(os.path.join(r, f))
                    h.update(f'{f} {s.st_size} {s.st_mtime_ns};'.encode())
        self.key = h.hexdigest()
        self.build = int(file_version((self.bin / 'c2.dll').read_bytes()).split('.')[2])
        self.states = {n: judge(n, self.bin / n) for n in ('cl.exe', 'c1xx.dll', 'c2.dll', 'link.exe', 'mspdb60.dll')
                       if (self.bin / n).is_file()}
        self.right = self.build == WANTED and all(s[0] == 'ok' for s in self.states.values())

    def env(self, folder=None):
        """Nothing is taken over from the caller: the size of the environment can change the object."""
        folder = folder or self.folder
        root = os.environ.get('SystemRoot', r'C:\Windows')
        return {'SystemRoot': root,
                'PATH': os.pathsep.join([str(folder / 'bin'), root + r'\System32', root]),
                'INCLUDE': os.pathsep.join([str(folder / 'include'), str(folder / 'mfc' / 'include')]),
                'LIB': os.pathsep.join([str(folder / 'lib'), str(folder / 'mfc' / 'lib')])}

    def run(self, program, args, cwd=None, folder=None):
        """(exit code, output). No window, no input. Every call has a folder of its own for temporary files.

        In a shared one the linker takes the first free name of lnk1, lnk2, ..., and two linkers at once
        take the same ("cannot open ...\\lnk2"). The folder is given relative to cwd, because with /YX the
        compiler ends in an internal error (msc1.cpp, line 1794) if its path has more than about 50 letters.
        folder: a copy of this one to be used in its place (compile.tools_in_place)."""
        temp = Path(tempfile.mkdtemp(prefix='t', dir=cwd or '.'))
        try:
            p = subprocess.run([str((folder / 'bin' if folder else self.bin) / program), *map(str, args)], cwd=cwd, stdin=subprocess.DEVNULL,
                               env={**self.env(folder), 'TEMP': temp.name, 'TMP': temp.name},
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=300,
                               creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
        finally:
            shutil.rmtree(temp, ignore_errors=True)
        return p.returncode, p.stdout.decode('latin1').replace('\r', '')

    def banner(self):
        what = C2_BUILDS.get(self.build, 'unknown')
        line = f'compiler: Visual C++ 6.0 build {self.build} ({what}), {self.folder}'
        if self.right:
            return line
        bad = [f'{n} {s[1]} ({s[4]})' for n, s in self.states.items() if s[0] != 'ok']
        if self.build == WANTED:
            return line + '\n  WARNING: not all programs are the known ones: ' + '; '.join(bad)
        return (line + f'\n  NOT THE COMPILER OF THE GAME (that is build {WANTED}, Service Pack 3): "matched" is still proven,'
                '\n  "differs" may be the fault of this compiler')


_found = {}


def toolchain(build=None):
    tried = places(build)
    for p in tried:
        if (p / 'bin').is_dir():
            if p not in _found:
                _found[p] = Toolchain(p)
            return _found[p]
    raise SystemExit('no compiler folder; looked for ' + ', '.join(map(str, tried)) +
                     '\nmake one with: python tools/toolchain.py make')


# -- putting it together

def _copy(src, dst):
    """dst gets the content of src, under a lower-case name. A plain copy: the CD's files stay alone."""
    dst.parent.mkdir(parents=True, exist_ok=True)
    if not dst.is_file() or dst.stat().st_size != src.stat().st_size or dst.read_bytes() != src.read_bytes():
        shutil.copyfile(src, dst)


def _long(rel):
    parts = [LONG.get(p, p) for p in str(rel).replace('\\', '/').lower().split('/')]
    return '/'.join(parts)


def _tree(src, dst):
    n = 0
    for p in src.rglob('*'):
        if p.is_file():
            _copy(p, dst / _long(p.relative_to(src)))
            n += 1
    return n


def make(cd, out, sp3=None):
    vc, dev = cd / 'VC98', cd / 'COMMON' / 'MSDEV98' / 'BIN'
    for n in PROGRAMS:
        _copy(vc / 'BIN' / n.upper(), out / 'bin' / n)
    for n in SHARED:
        _copy(dev / n.upper(), out / 'bin' / n)
    parts = {'include': 'include', 'lib': 'lib', 'mfc/include': 'mfc/include', 'mfc/lib': 'mfc/lib'}
    for s, d in parts.items():
        print(f'{_tree(vc / s, out / d):5} files  {d}')
    if sp3:
        n = 0
        for p in sorted(sp3.rglob('*')):
            if not p.is_file():
                continue
            rel = _long(p.relative_to(sp3))
            name = rel.rsplit('/', 1)[-1]
            hit = next((d for s, d in sorted(parts.items(), key=lambda x: -len(x[0])) if f'vc98/{s}/' in '/' + rel), None)
            if name == 'msvcep.dll':  # the code generator's name in the service pack
                _copy(p, out / 'bin' / 'c2.dll')
            elif hit:
                _copy(p, out / hit / rel.split(f'vc98/{next(s for s, d in parts.items() if d == hit)}/', 1)[1])
            elif f'/vc98/bin/{name}' in '/' + rel and name in PROGRAMS or \
                    f'/common/msdev98/bin/{name}' in '/' + rel and name in SHARED:  # not VB98/link.exe
                _copy(p, out / 'bin' / name)
            else:
                continue
            n += 1
        print(f'{n:5} files  from {sp3}')
    t = Toolchain(out)
    print(t.banner())
    named = out.name.rsplit('-', 1)[-1]
    if named.isdigit() and int(named) != t.build:
        raise SystemExit(f'the folder is called {out.name}, but the code generator in it is build {t.build}')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('what', nargs='?', choices=['show', 'make'], default='show')
    ap.add_argument('--cd', type=Path)
    ap.add_argument('--sp3', type=Path)
    ap.add_argument('--out', type=Path)
    a = ap.parse_args()
    if a.what == 'show':
        t = toolchain()
        print(t.banner())
        sys.exit(not t.right)
    base = base_dir() if not (a.cd and a.out) else None
    make(a.cd or base / 'cd', a.out or base / f'vc6-{WANTED if a.sp3 else 8168}', a.sp3)


if __name__ == '__main__':
    main()
