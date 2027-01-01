"""Compilers and linkers side by side must not get in each other's way.

    python tools/run_tests.py          these and all other checks, side by side
"""
import os
import subprocess
import sys
import threading
from concurrent.futures import ThreadPoolExecutor
from unittest import mock

import compile as compiling
from compile import build
from pecoff import ROOT
from test_check import WAVE, Case
from toolchain import toolchain

AT_ONCE = 3
ONE_OF_MANY = '''
import sys
from pathlib import Path
sys.path.insert(0, sys.argv[1])
import compile as c, store
store.FOLDER = None
top = Path(sys.argv[2])
c.SRC, c.INCLUDE, c.BUILD = top / 'src', top / 'include', top / 'build'
for i in range(4):
    r = c.build(sys.argv[3], fresh=True)
    assert r.ok, r.output
'''


class AnyPlace(Case):
    SHARED = False

    def test_the_same_order(self):
        """The order of the thunks in a file with several bases must not hang on where the checkout stands,
        nor on the environment (docs/checker.md)."""
        seen = set()
        for n in range(4):
            with mock.patch.object(compiling, 'SRC', ROOT / 'src'), mock.patch.object(compiling, 'INCLUDE', ROOT / 'include'), \
                    mock.patch.object(compiling, 'BUILD', self.top / ('b' * (3 * n + 1))), \
                    mock.patch.dict(os.environ, {'FURTHER': 'x' * 150 * n}):
                r = build(ROOT / 'src' / 'Toyz' / 'Sprite_TBox.cpp')
            self.assertTrue(r.ok, r.output)
            self.assertFalse(r.cached)
            seen.add(tuple(s.name for s in r.object.symbols))
        self.assertEqual(len(seen), 1)


class SideBySide(Case):
    SHARED = False

    def test_temporary_files(self):
        """Every run has its own TEMP, in the working folder, by a short relative name, and leaves nothing."""
        d = self.top / 'temp'
        d.mkdir()
        (d / 'x.bat').write_text('@echo %TEMP% %TMP%\n@echo x> "%TEMP%\\lnk1"\n@dir /b\n')
        tc, seen = toolchain(), []
        for _ in range(2):
            code, out = self.shell(tc, d)
            temp, tmp = out.split('\n')[0].split()
            self.assertEqual((code, temp), (0, tmp))
            self.assertLess(len(temp), 40)
            self.assertNotIn(':', temp)
            self.assertIn(temp, out.split('\n')[1:])
            seen.append(temp)
        self.assertNotEqual(*seen)
        self.assertEqual([p.name for p in d.iterdir()], ['x.bat'])

    @staticmethod
    def shell(tc, d):
        was, tc.bin = tc.bin, d
        try:
            return tc.run('x.bat', [], d)
        finally:
            tc.bin = was

    def test_linkers(self):
        """With a .res the linker and cvtres pass on a file through TEMP: this failed in 2 of 90 runs."""
        d = self.top / 'links'
        d.mkdir()
        tc = toolchain()
        (d / 'a.cpp').write_text('int main() { return 0; }\n')
        (d / 'a.rc').write_text('1 RCDATA { "x" }\n')
        (d / 'a.def').write_text('EXPORTS\n main\n')
        self.assertEqual(tc.run('cl.exe', ['/nologo', '/c', '/MD', 'a.cpp'], d)[0], 0)
        self.assertEqual(tc.run('rc.exe', ['/foa.res', 'a.rc'], d)[0], 0)

        def link(i):
            return tc.run('link.exe', ['/nologo', f'/out:{i}.exe', 'a.obj', 'a.res', '/def:a.def'], d)
        with ThreadPoolExecutor(AT_ONCE) as pool:
            bad = [out for code, out in pool.map(link, range(60)) if code]
        self.assertEqual(bad, [])

    def test_the_same_file(self):
        """Processes that compile the same file at once, and a reader that keeps opening the object."""
        path = self.put(WAVE)
        want = self.compile(WAVE)
        script = self.top / 'one.py'
        script.write_text(ONE_OF_MANY)
        done = threading.Event()

        def read():
            while not done.is_set():
                try:
                    want.path.read_bytes()
                except OSError:
                    pass
        reader = threading.Thread(target=read)
        reader.start()
        try:
            ps = [subprocess.Popen([sys.executable, '-B', str(script), str(ROOT / 'tools'), str(self.top), str(path)],
                                   stdout=subprocess.PIPE, stderr=subprocess.STDOUT) for _ in range(AT_ONCE)]
            for p in ps:
                out = p.communicate()[0].decode('latin1')
                self.assertEqual(p.returncode, 0, out)
        finally:
            done.set()
            reader.join()
        r = build(path)
        self.assertTrue(r.ok)
        self.assertEqual([(f.name, f.data) for f in r.object.functions], [(f.name, f.data) for f in want.object.functions])
        self.assertEqual(sorted(p.name for p in want.path.parent.iterdir()), ['Wave.cpp.json', 'Wave.cpp.obj'])
