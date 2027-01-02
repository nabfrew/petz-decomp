"""How tools/vary.py measures the distance between two versions of a function.

    python tools/run_tests.py          these and all other checks, side by side
"""
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest import mock

import names
import vary
from compare import DIFFERS, MATCHED
from test_check import Case

SOUND = 'Engine/DxSound.cpp'
LABELS = '?PlayCachedSound@CDxSound@@QAE?BVDxSHandle@@PBDABVCDxSoundFX@@PBX@Z'


class Batch(unittest.TestCase):
    def setUp(self):
        self.addCleanup(vary.reference.cache_clear)
        self.addCleanup(vary.reference_lines.cache_clear)

    def test_command_line(self):
        result = subprocess.run([sys.executable, vary.__file__, '--help'], capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn('--with', result.stdout)

    def test_only_the_original_is_reused(self):
        v = SimpleNamespace(state=DIFFERS, ours=object(), theirs=object())
        with mock.patch.object(vary, 'original') as load, mock.patch.object(vary, 'theirs') as theirs, \
                mock.patch.object(vary, 'ours') as ours:
            theirs.side_effect = [[(0, 2, 'je @0x10')], [(0, 1, 'ret')]]
            ours.side_effect = [[(0, 2, 'je @20')], [(0, 1, 'ret')], [(0, 1, 'ret')]]
            self.assertEqual(vary.distance(vary.reference(), None, v), 0.5)
            self.assertEqual(vary.distance(vary.reference(), None, v), 1)
            v.theirs = object()
            self.assertEqual(vary.distance(vary.reference(), None, v), 0.5)
            load.assert_called_once_with()
            self.assertEqual(theirs.call_count, 2)

    def test_leave_another_run_alone(self):
        folders = []

        def run():
            return vary.try_all('src/a.cpp', ['f'], [], [()], 1)

        def overlap(work, jobs, chunksize):
            folder = jobs[0][0]
            folders.append(folder)
            marker = folder / 'in-use'
            marker.touch()
            if len(folders) == 1:
                other = run()
                self.assertNotEqual(folder, other)
                self.assertFalse(other.exists())
                self.assertTrue(marker.exists())
            return folder

        with tempfile.TemporaryDirectory() as d, mock.patch.object(vary, 'ROOT', Path(d)), \
                mock.patch.object(vary.multiprocessing, 'Pool') as pool:
            pool.return_value.__enter__.return_value.map.side_effect = overlap
            self.assertFalse(run().exists())


class Distance(Case):
    def sound(self):
        """The file with a number of names with which the function matches: it is one of the four of tools/names.py."""
        held = names.holds(self.o, self.put(SOUND), names.table()[LABELS][0], LABELS)
        self.assertTrue(held)
        return held[1]

    def test_labels(self):
        """Matched is 0, also where the disassembly names a label ($L123) that the original has as an address."""
        c = self.sound()
        v = self.verdict(c, LABELS)
        self.assertEqual((v.state, vary.distance(self.o, c, v)), (MATCHED, 0))

    def test_different(self):
        """The same function called different is never 0, however alike the lines are."""
        c = self.sound()
        v = self.verdict(c, LABELS)
        v.state = DIFFERS
        self.assertGreater(vary.distance(self.o, c, v), 0)


if __name__ == '__main__':
    unittest.main()
