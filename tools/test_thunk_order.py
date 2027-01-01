"""Objects that are complete but for the order of their thunks: what stands in that line, and what does not.

    python tools/run_tests.py          these and all other checks, side by side
"""
import json
import re
from unittest import main, mock

import compile as compiling
import kept
import progress
import thunk_order
from check import object_number
from compare import Comparison
from test_check import SOURCES, Case

TWO, ONE = 'Toyz/Sprite_Food.cpp', 'Toyz/Sprite_Bask.cpp'  # with two classes of several bases, and with one
OBJ = 175


class ThunkOrder(Case):
    @classmethod
    def setUpClass(cls):
        super().setUpClass()
        p = mock.patch.object(kept, 'FOLDER', cls.top / 'kept')
        p.start()
        cls.addClassCleanup(p.stop)
        cls.own = {}

    def setUp(self):
        for p in (self.top / 'src').rglob('*.cpp'):
            p.unlink()

    def names(self, right):
        """Further names in the source with which its thunks stand in the original's order, or not. Which numbers do
        hangs on the headers, so it is looked for."""
        first = re.findall(r'^#include.*\n', (SOURCES / TWO).read_text('utf-8'), re.M)[0]  # behind all headers they change nothing
        for n in range(40):
            if right in self.own:
                break
            change = first, first + ''.join(f'struct Own{i};\n' for i in range(n))
            why = self.compare(TWO, change).incomplete(self.o.owed_data(OBJ))
            self.assertIn(why, ([], thunk_order.ONLY))
            self.own.setdefault(not why, change)
        return self.own[right]

    def run_progress(self, *args):
        code, out = self.main(progress, *args)
        return code, out, re.search(r'objects +(\d+) of 220 complete.*\n +(\d+) more complete but for', out).groups()

    def test_moves_and_losses(self):
        first, second = self.top / 'first.json', self.top / 'second.json'
        self.put(TWO, self.names(True))
        code, out, n = self.run_progress('--save', first)
        self.assertEqual((code, n), (0, ('1', '0')), out)

        self.put(TWO, self.names(False))
        code, out, n = self.run_progress('--against', first, '--save', second)
        self.assertEqual((code, n), (0, ('0', '1')), out)  # never among the complete ones
        self.assertIn(': 0 lost, 0 objects no longer complete', out)
        self.assertIn(f'moved, not lost: object {OBJ}: from complete to complete but for the order of thunks', out)
        saved = json.loads(second.read_text())
        self.assertEqual((saved['objects'], saved['but_thunks']), ([], [OBJ]))
        with mock.patch.object(thunk_order, 'complete', side_effect=AssertionError('tried again')):
            self.run_progress()  # the trial is kept

        self.put(TWO, self.names(True))
        code, out, n = self.run_progress('--against', second)
        self.assertEqual((code, n), (0, ('1', '0')), out)
        self.assertIn(f'moved, not lost: object {OBJ}: from there to complete', out)

        text = (SOURCES / TWO).read_text('utf-8')  # the same order, and a function too many
        self.put(TWO, self.names(False), (text[-60:], text[-60:] + '\nvoid not_there() {}\n'))
        for was in first, second:
            code, out, n = self.run_progress('--against', was)
            self.assertEqual((code, n), (1, ('0', '0')), out)
            self.assertIn(f'NO LONGER COMPLETE: object {OBJ}', out)

    def test_not_shown(self):
        """No length gives the right order: then the object is in neither line."""
        self.put(TWO, self.names(False))
        with mock.patch.object(kept, 'FOLDER', self.top / 'other'), mock.patch.object(thunk_order, 'complete', return_value=False):
            self.assertEqual(self.run_progress()[2], ('0', '0'))

    def test_another_order(self):
        """Two inline functions the wrong way round, and no thunk: nothing is tried."""
        h = self.top / 'include' / 'Sprite_Bask.h'
        old = h.read_text('utf-8')
        a, b = (re.search(rf'^.* {n}\(\).*\n', old, re.M)[0] for n in ('GetMoreRoom', 'GetCleanUpOrder'))
        h.write_text(old.replace(a, '').replace(b, b + a), 'utf-8')
        try:
            r = self.compile(ONE)
        finally:
            h.write_text(old, 'utf-8', newline='\n')
        c = Comparison(self.o, r.object, object_number(ONE))
        self.assertEqual(c.incomplete(self.o.owed_data(c.obj)), thunk_order.ONLY)
        with mock.patch.object(thunk_order, 'complete', side_effect=AssertionError('tried')):
            self.assertIsNone(thunk_order.shown(self.o, r, c))

    def test_another_length_never_counts(self):
        self.compile(TWO).path.unlink()
        r = self.compile(TWO, work=compiling.WORK + 1)
        self.assertFalse(r.path.exists())  # nor is it kept
        p = progress.Progress(self.o, [r])
        self.assertFalse(p.matched or p.complete or p.but_thunks)
        self.assertRegex(p.failed[0], 'never counted')


if __name__ == '__main__':
    main()
