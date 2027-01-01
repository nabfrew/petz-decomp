"""What the worktrees share (tools/store.py): found only under the same content, never spoilt, and checked.

    python tools/run_tests.py          these and all other checks, side by side
"""
import os
import shutil
import tempfile
import time
import unittest
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from unittest import mock

import compile as compiling
import progress
import store
from compile import build
from pecoff import ROOT
from test_check import STRUCT, Case


class Store(unittest.TestCase):
    def setUp(self):
        self.top = Path(tempfile.mkdtemp(prefix='test-', dir=ROOT / 'build'))
        self.addCleanup(shutil.rmtree, self.top, True)
        p = mock.patch.object(store, 'FOLDER', self.top / 'shared')
        p.start()
        self.addCleanup(p.stop)

    def test_key(self):
        self.assertIsNone(store.get('a', 'k'))
        store.put('a', 'k', b'one')
        self.assertEqual(store.get('a', 'k'), b'one')
        self.assertIsNone(store.get('a', 'l'))
        self.assertIsNone(store.get('b', 'k'))
        with mock.patch.object(store, 'base', lambda: 'a tool has changed'):
            self.assertIsNone(store.get('a', 'k'))

    def test_every_tool_is_in_the_key(self):
        (self.top / 'tools').mkdir()
        file, seen = self.top / 'tools' / 'x.py', set()
        for text in ('1', '2'):
            file.write_text(text)
            with mock.patch.object(store, 'ROOT', self.top):
                seen.add(store.base.__wrapped__())
        file.rename(file.with_name('y.py'))
        with mock.patch.object(store, 'ROOT', self.top):
            seen.add(store.base.__wrapped__())
            (self.top / 'tools' / 'test_x.py').write_text('a test')
            seen.add(store.base.__wrapped__())
        self.assertEqual(len(seen), 3)

    def test_no_tool_imports_a_test(self):
        """That is why a test is not in the key."""
        for p in store.own_tools(ROOT):
            self.assertNotRegex(p.read_text('utf-8'), r'(?m)^\s*(import|from) test_', p.name)

    def test_a_spoilt_file_is_not_there(self):
        store.put('a', 'k', b'one' * 100)
        p = store.place('a', 'k')
        good = p.read_bytes()
        for bad in (b'', good[:10], good[:-1], good[:30] + b'x' + good[31:]):
            p.write_bytes(bad)
            self.assertIsNone(store.get('a', 'k'))
        store.put('a', 'k', b'one' * 100)
        self.assertEqual(store.get('a', 'k'), b'one' * 100)

    def test_many_writers(self):
        data = bytes(range(256)) * 2000

        def work(i):
            store.put('a', 'k', data)
            return store.get('a', 'k')
        with ThreadPoolExecutor(8) as pool:
            self.assertEqual({x for x in pool.map(work, range(200)) if x is not None}, {data})  # one just replaced may be missed
        self.assertEqual(store.get('a', 'k'), data)
        self.assertEqual(len(list(store.FOLDER.iterdir())), 1)

    def test_old_ones_go(self):
        for k in 'kl':
            store.put('a', k, b'one')
        old = time.time() - (store.DAYS + 1) * 86400
        os.utime(store.place('a', 'k'), (old, old))
        store.clean()
        self.assertEqual((store.get('a', 'k'), store.get('a', 'l')), (None, b'one'))

    def test_main_checkout(self):
        main, tree = self.top / 'main', self.top / 'tree'
        own = main / '.git' / 'worktrees' / 'tree'
        own.mkdir(parents=True), tree.mkdir()
        (own / 'commondir').write_text('../..\n')
        (tree / '.git').write_text(f'gitdir: {own}\n')
        self.assertEqual(store.main_checkout(tree), main.resolve())
        self.assertEqual(store.main_checkout(main), main)
        self.assertEqual(store.main_checkout(self.top), self.top)


class SharedObjects(Case):
    SHARED = False

    def test_taken_and_checked(self):
        with mock.patch.object(store, 'FOLDER', self.top / 'shared'):
            first = self.compile(STRUCT)
            self.assertFalse(first.cached or first.other)
            shutil.rmtree(self.top / 'build')
            again = self.compile(STRUCT)  # as another worktree would
            self.assertTrue(again.cached)
            self.assertEqual((again.data, again.output), (first.data, first.output))
            self.assertEqual(again.path.read_bytes(), first.data)
            shared = list(store.FOLDER.iterdir())
            self.assertEqual(len(shared), 1)

            anew = self.compile(STRUCT, fresh=True)
            self.assertFalse(anew.cached or anew.other)
            self.assertFalse(self.compile(STRUCT, ('\nint CXRGBColor::GetPaletteIndex()', '\n\nint CXRGBColor::GetPaletteIndex()')).cached)

            # a wrong one under the right key: compiling anew finds it, and then nothing counts
            self.put(STRUCT)
            at = next(s for s in anew.object.sections if s.name == '.text')
            wrong = anew.data.replace(at.data, bytes([at.data[0] ^ 1]) + at.data[1:], 1)
            self.assertNotEqual(wrong, anew.data)
            shutil.rmtree(store.FOLDER)
            with mock.patch.object(store, 'get', lambda what, key: b'\0' + wrong):
                r = build(self.top / 'src' / STRUCT, fresh=True)
            self.assertTrue(r.other)
            p = progress.Progress(self.o, [r])
            self.assertFalse(p.matched or p.complete)
            self.assertRegex(p.failed[0], 'another object than the one kept')

    def test_read_once(self):
        """Only inside it a changed file is not seen."""
        self.put(STRUCT)
        with compiling.read_once():
            first = self.compile(STRUCT).key
            self.put(STRUCT, ('\nint CXRGBColor::GetPaletteIndex()', '\n\nint CXRGBColor::GetPaletteIndex()'))
            self.assertEqual(build(self.top / 'src' / STRUCT).key, first)
        self.assertNotEqual(build(self.top / 'src' / STRUCT).key, first)

    def test_trials_have_a_key_of_their_own(self):
        with mock.patch.object(store, 'FOLDER', self.top / 'shared2'):
            path = self.put(STRUCT)
            shutil.rmtree(self.top / 'build', True)
            seen = [build(path, **k) for k in ({}, {'further': 3}, {'front': 3}, {'work': compiling.WORK + 4})]
            self.assertFalse(any(r.cached for r in seen))
            self.assertEqual(len(list(store.FOLDER.iterdir())), 4)
            r = build(path, further=3)
            self.assertTrue(r.cached)
            self.assertEqual((r.data, r.further), (seen[1].data, 3))  # progress.py still knows it for a trial


if __name__ == '__main__':
    unittest.main()
