"""Tests of the measuring of the common header: what takes a number of the initialisers, and the table of the exe."""
import unittest

import header_measure as hm
from original import original

HEADER = (hm.INCLUDE / 'PetzCommon.h').read_text()


class HeaderMeasure(unittest.TestCase):
    def test_static_members_take_one_number_each(self):
        bare = hm.seen(HEADER)
        types = 'struct A { A(); int x; }; struct B { B(); ~B(); int x; };\n'
        for source, more in (('struct Z { static int a; };', 1), ('struct Z { static A a; static B b; static const int c; };', 3),
                             ('extern A a; extern B b;', 0), ('static const double d = 1.5; static int i[] = { 1, 2 };', 0),
                             ('inline int f() { static A a; return a.x; }', 1), ('static A a;', 3)):
            self.assertEqual(hm.seen(HEADER, types + source) - bare, more, source)

    def test_common_header_has_the_statics_of_the_exe(self):
        seen = {o.number: hm.statics(o) for o in original().objects}
        for n in (43, 48, 50, 52, 60):
            self.assertEqual(seen[n], hm.seen(HEADER), n)
        self.assertEqual((seen[47], seen[2], seen[36], seen[1]), (34, 40, 35, None))

    def test_places_of_the_initialisers(self):
        p = hm.places(HEADER)
        self.assertEqual(sorted(p), [18, 21, 24, 27, 30, 33, 36, 39])
        unit = 'extern int zz[]; inline void zz1() { zz[1] = 2; }\n'
        moved = hm.places(HEADER.replace('static const double M_PI =', unit * 1 + 'static const double M_PI =', 1))
        self.assertIn(moved[39] - p[39], (1, 2))
        self.assertEqual(moved[18], p[18])


if __name__ == '__main__':
    unittest.main()
