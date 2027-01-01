"""How tools/vary.py measures the distance between two versions of a function.

    python tools/run_tests.py          these and all other checks, side by side
"""
import unittest

import names
import vary
from compare import DIFFERS, MATCHED
from test_check import Case

SOUND = 'Engine/DxSound.cpp'
LABELS = '?PlayCachedSound@CDxSound@@QAE?BVDxSHandle@@PBDABVCDxSoundFX@@PBX@Z'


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
