"""A kept result (tools/kept.py) is only used while nothing it was made from has changed.

    python tools/run_tests.py          these and all other checks, side by side
"""
import json
import shutil
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import kept
from pecoff import ROOT


class Kept(unittest.TestCase):
    def setUp(self):
        self.top = Path(tempfile.mkdtemp(prefix='test-', dir=ROOT / 'build'))
        self.addCleanup(shutil.rmtree, self.top, True)
        (self.top / 'tools').mkdir()
        (self.top / 'tools' / 'a.py').write_text('1')
        (self.top / 'data').mkdir()
        self.file = self.top / 'data' / 'x.csv'
        self.file.write_text('one')
        for name, value in (('ROOT', self.top), ('FOLDER', self.top / 'kept'), ('_BUILD', str(self.top / 'build').lower() + '\\'),
                            ('_OTHERS', (str(self.top / 'build').lower() + '\\',)), ('_KEPT', str(self.top / 'kept').lower() + '\\'), ('_files', set()), ('_folders', set())):
            p = mock.patch.object(kept, name, value)
            p.start()
            self.addCleanup(p.stop)
        self.made = 0

    def get(self, name='r', also=None, make=None):
        """The result, and whether it was made anew; as a new process would, which has no hash in memory."""
        def ours():
            self.made += 1
            return [self.file.read_text(), sorted(p.name for p in self.file.parent.iterdir())]
        kept._hash.cache_clear()
        kept._files.clear(), kept._folders.clear()
        was = self.made
        return kept.kept(name, make or ours, also), self.made > was

    def test_nothing_changed(self):
        first, made = self.get()
        self.assertTrue(made)
        self.assertEqual(self.get(), (first, False))

    def test_a_changed_file(self):
        self.get()
        self.file.write_text('two')  # as long as before
        self.assertEqual(self.get(), (['two', ['x.csv']], True))

    def test_a_file_more_or_gone(self):
        self.get()
        (self.top / 'data' / 'y.csv').write_text('')
        self.assertEqual(self.get(), (['one', ['x.csv', 'y.csv']], True))
        (self.top / 'data' / 'y.csv').unlink()
        self.assertTrue(self.get()[1])

    def test_a_changed_tool(self):
        self.get()
        (self.top / 'tools' / 'a.py').write_text('2')
        self.assertTrue(self.get()[1])
        (self.top / 'tools' / 'b.py').write_text('')
        self.assertTrue(self.get()[1])
        self.assertFalse(self.get()[1])

    def test_other_input(self):
        self.get(also=['a'])
        self.assertFalse(self.get(also=['a'])[1])
        self.assertTrue(self.get(also=['b'])[1])

    def test_a_damaged_result(self):
        self.get()
        p = self.top / 'kept' / 'r'
        p.write_bytes(p.read_bytes().replace(b'one', b'two'))
        self.assertEqual(self.get(), (['one', ['x.csv']], True))

    def test_made_with_another_kept_result(self):
        """The inner one is taken from its file; what it was made from counts for the outer one too."""
        self.get('inner')
        outer = lambda: kept.kept('inner', lambda: self.fail('it is there'))[0]
        self.get('outer', make=outer)
        note = json.loads((self.top / 'kept' / 'outer').read_bytes().split(b'\n')[0])
        self.assertIn(str(self.file).lower(), note['files'])

    def test_read_before_the_making(self):
        """A table that another tool has read into memory already."""
        kept._hash.cache_clear()
        text = self.file.read_text()
        self.assertEqual(kept.kept('early', lambda: text), 'one')
        self.file.write_text('two')
        self.assertEqual(self.get('early')[0][0], 'two')

    def test_from_the_build_folder(self):
        (self.top / 'build').mkdir()
        (self.top / 'build' / 'z').write_text('z')
        self.assertEqual(self.get(make=(self.top / 'build' / 'z').read_text)[0], 'z')
        self.assertFalse((self.top / 'kept' / 'r').exists())


if __name__ == '__main__':
    unittest.main()
