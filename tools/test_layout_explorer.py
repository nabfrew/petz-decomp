"""Local tests without a compiler, shell or game files."""
import unittest
from types import SimpleNamespace as Box

from header_optimizer import moves
from layout_explorer import delta, edits, probe, rank, type_order, validate


class LayoutTrials(unittest.TestCase):
    def test_paired_edits(self):
        src = {'a': b'A B', 'h': b'C'}
        edits_here = [('a', ['A', 'X']), ('h', ['C', 'Y'])]
        rows = list(edits(src, edits_here, True))
        self.assertEqual(rows, [([0, 0], {}), ([1, 1], {'a': b'X B', 'h': b'Y'})])
        self.assertEqual(len(list(edits(src, edits_here, False))), 4)
        with self.assertRaises(ValueError):
            list(edits(src, edits_here + [('a', ['B', '1', '2'])], True))

    def test_reject_bad_inputs(self):
        with self.assertRaises(ValueError):
            list(edits({'a': b'A A'}, [('a', ['A', 'Y'])], False))
        with self.assertRaises(ValueError):
            validate({'a': b''}, {'a': b'#include "new.h"'})
        with self.assertRaises(ValueError):
            validate({'a': b''}, {'a': b'__asm nop'})
        with self.assertRaises(ValueError):
            probe('Stack;', [])

    def test_include_blocks(self):
        a, b, c = (b'#include "' + x + b'.h"\n' for x in (b'A', b'B', b'C'))
        tail = b'#endif\n' + a
        self.assertEqual(list(moves(a + b + tail)), [([1, 2], b + a + tail)])
        self.assertIn(([1, 3], c + b + a + tail), list(moves(a + b + c + tail, True)))
        self.assertIn(([1, 3], b + c + a + tail), list(moves(a + b + c + tail)))

    def test_order_and_missing(self):
        a, b = '??_R2A', '??_R2B'
        game = Box(owed_data=lambda n: [[0, 0, 0, 0, n, '', t] for t in (a, b)], data_named={a: [1], b: [2]})
        obj = Box(symbols=[Box(section=1, name=t) for t in (b, a)])
        c = Box(obj=1, c=obj)
        self.assertEqual(type_order(game, c), 1)
        obj.symbols.reverse()
        self.assertEqual(type_order(game, c), 0)
        obj.symbols.pop()
        self.assertEqual(type_order(game, c), 1)

    def test_protect_matches(self):
        from collections import Counter
        base = dict(names=Counter(['1 f', '1 f']), complete=[], distance=2, order=0, problems={}, rtti=0)
        loss = dict(base, names=Counter(['1 f', '2 f']), distance=0)
        worse = delta(base, loss)
        self.assertEqual(worse['lost'], ['1 f'])
        self.assertLess(rank(delta(base, base.copy())), rank(worse))
