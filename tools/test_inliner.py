"""Tests of the model of the inliner against the compiler."""
import unittest

import inliner


class Inliner(unittest.TestCase):
    def test_random_trees(self):
        for seed in (1001, 1002, 1003, 1004):
            n, bad = inliner.random_trees(seed)
            self.assertEqual((n, bad), (12, []))

    def test_cost(self):
        for units in (10, 50, 200):
            source = f'extern int w; inline void X(){{{"w=1;" * units}}}\n'
            self.assertEqual(inliner.measure(source, '', 'X()', '?X@@'), 12 + 4 * units)

    def in_place(self, source, name='?X@@'):
        obj = inliner.compile_text('extern int w;\n' + source)
        return not any(name in c for f in obj.functions for c in inliner.calls_in(f))

    def test_limit_without_inline(self):
        body = lambda cost: 'w=1;' * ((cost - 12) // 4)
        twice = 'void f(){X();} void g(){X();}\n'
        for word in ('', 'static '):
            self.assertTrue(self.in_place(f'{word}void X(){{{body(168)}}}\n{twice}'))
            self.assertFalse(self.in_place(f'{word}void X(){{{body(176)}}}\n{twice}'))
        # static with one call and no address taken: as if inline
        self.assertTrue(self.in_place(f'static void X(){{{body(996)}}}\nvoid f(){{X();}}\n'))
        self.assertFalse(self.in_place(f'static void X(){{{body(1004)}}}\nvoid f(){{X();}}\n'))
        self.assertFalse(self.in_place(f'static void X(){{{body(176)}}}\nvoid f(){{X();}}\nvoid (*p)()=X;\n'))
        self.assertFalse(self.in_place(f'void X(){{{body(176)}}}\nvoid f(){{X();}}\n'))


if __name__ == '__main__':
    unittest.main()
