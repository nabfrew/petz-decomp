"""tools/data_check.py must see a wrong table under functions that match, and nothing in what is right."""
import unittest

import data_check
from compare import CONTENT, MATCHED
from data_check import SIZE, USED, judge, survey
from test_check import Case

CLOSET, CASE = 'Toyz/Sprite_TClo.cpp', 'Petz/Sprite_Case.cpp'
TABLE = 'c_TClo_SpotOffs[] = { 7, 8, 10, 10, 10 }'


class Data(Case):
    def found(self, rel, obj, *changes):
        c = self.compare(rel, *changes)
        self.assertEqual(c.obj, obj)
        return c, [f for f in survey(self.o, c) if f.kind in data_check.WRONG]

    def test_right(self):
        self.assertEqual(self.found(CLOSET, 152)[1], [])
        self.assertEqual(self.found(CASE, 146)[1], [])

    def test_wrong_table(self):
        """The mistake that was found on 2027-01-02: the numbers of the twin. No function shows it."""
        before = self.found(CLOSET, 152)[0]
        c, found = self.found(CLOSET, 152, (TABLE, 'c_TClo_SpotOffs[] = { 10, 10, 10, 11, 12 }'))
        self.assertEqual([f[:3] for f in found], [(152, CONTENT, '_c_TClo_SpotOffs')])
        self.assertEqual([v.name for v in c.verdicts if v.state == MATCHED], [v.name for v in before.verdicts if v.state == MATCHED])

    def test_short_table(self):
        found = self.found(CLOSET, 152, (TABLE, 'c_TClo_SpotOffs[] = { 7, 8, 10 }'))[1]
        self.assertEqual([f[:3] for f in found], [(152, SIZE, '_c_TClo_SpotOffs')])

    def test_long_zero_buffer(self):
        rel = 'Behavior/PetEmotions.cpp'
        before, good = self.found(rel, 98)
        self.assertEqual(good, [])
        after, wrong = self.found(rel, 98, ('static char buf[32];', 'static char buf[100];'))
        self.assertEqual([(f.obj, f.kind) for f in wrong], [(98, data_check.LONG)])
        self.assertIn('GetEmotionStringName', wrong[0].name)
        least = self.found(rel, 98, ('static char buf[32];', 'static char buf[40];'))[1]
        self.assertEqual([f.kind for f in least], [data_check.LONG])
        self.assertEqual([f.data for f in before.c.functions], [f.data for f in after.c.functions])

    def test_text_in_a_function_that_differs(self):
        found = self.found(CASE, 146, ('m_place = m_filmstrip->GetBounds("ToyzA");', 'm_place = m_filmstrip->GetBounds("ToyzQ");'))[1]
        self.assertEqual([(f.kind, f.name) for f in found], [(USED, '?FixRects@Sprite_Case@@UAEX_N@Z')])

    def test_exceptions(self):
        f = data_check.Finding(152, CONTENT, '_x', 'byte 0')
        self.assertEqual(judge([f], {}), ([f], []))
        self.assertEqual(judge([f], {f[:3]: 'why'}), ([], []))
        self.assertEqual(judge([], {f[:3]: 'why'}), ([], [f[:3]]))
        self.assertEqual(judge([f._replace(kind='missing')], {}), ([], []))

    def test_table_of_exceptions(self):
        data_check.excused()
        bad = self.top / 'bad.csv'
        bad.write_text('obj,kind,name,reason\n152,wrong content,_x,\n')
        with self.assertRaises(SystemExit):
            data_check.excused(bad)


if __name__ == '__main__':
    unittest.main()
