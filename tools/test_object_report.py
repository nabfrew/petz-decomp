"""Offline tests of object selection, ordering and comparison reporting."""
import unittest
from types import SimpleNamespace as Box

import link_trials
import object_report


class Reports(unittest.TestCase):
    def test_inversions_skip_other_owners_and_unknowns(self):
        f = lambda n, r: (None, Box(name=str(r), rva=r, obj=n))
        c = Box(obj=3, pairs=[f(3, 20), f(2, 1), (None, None), f(3, 10), f(3, 30)])
        self.assertEqual(object_report.inversions(c), [['20', '10']])

    def test_structural(self):
        self.assertTrue(object_report.structural(dict(complete=False, unmatched=0)))
        self.assertFalse(object_report.structural(dict(complete=True, unmatched=0)))
        self.assertFalse(object_report.structural(dict(complete=False, unmatched=1)))

    def test_groups(self):
        self.assertEqual(list(link_trials.groups({1}, [3, 2], True)), [[], [3], [2], [3, 2]])
        self.assertEqual(list(link_trials.groups(set(), [2], True)), [[], [2]])
        for bad in ([], [1], [2, 2]):
            with self.assertRaises(ValueError):
                list(link_trials.groups({1}, bad, False))

    def test_export_change_matters_with_equal_sections(self):
        c = Box(real=lambda *args: [], sections={'.text': []}, layout=[], sections_equal=True,
                imports=True, exports=False, relocs=True)
        self.assertFalse(link_trials.measure(c)['equal'])
        c.exports = True
        self.assertTrue(link_trials.measure(c)['equal'])
