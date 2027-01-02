"""Offline checks for the exploratory method filter."""

import threading
import time
import unittest
from collections import Counter
from types import SimpleNamespace as NS

from compare import MATCHED
from packed import Method, shortlist

SOURCE = b"int A::f(int n) const\n{\n    return n;\n}\n"
HEADER = b"class A { public: int f(int) const; };"
NAME = "?f@A@@QBEHH@Z"
TARGET = NS(name=NAME, ours=NS(data=b"a"), theirs=object(), state="differs")


def result(data, states):
    def check(f, t):
        assert t is TARGET.theirs
        return NS(state=states[f.section.number])

    return NS(
        code_twin={},
        verdicts=[
            NS(name=f"?SweepTrial{i}@A@@QBEHH@Z", ours=NS(data=x, section=NS(number=i)))
            for i, x in enumerate(data)
        ],
        _function=check,
    )


class PackedTests(unittest.TestCase):
    def test_copies(self):
        m = Method(SOURCE, HEADER, NAME)
        data, header = m.group([SOURCE, SOURCE.replace(b"return n", b"return 2")])
        self.assertIn(b"int SweepTrial1(int n) const;", header)
        self.assertIn(b"A::SweepTrial1(int n) const\n{\n    return 2;", data)
        self.assertIn(SOURCE, data)
        self.assertEqual(data.count(b"A::f("), 1)

    def test_wrong_scope(self):
        with self.assertRaises(ValueError):
            Method(SOURCE * 2, HEADER, NAME)
        with self.assertRaises(ValueError):
            Method(SOURCE, HEADER, "??0A@@QAE@XZ")
        m = Method(SOURCE, HEADER, NAME)
        for wrong in [SOURCE.replace(b"int n", b"long n"), SOURCE + b"int x;", b"//\n" + SOURCE]:
            with self.assertRaises(ValueError):
                m.group([wrong])

    def test_control(self):
        m = Method(SOURCE, HEADER, NAME)
        self.assertIsNone(m.screen(None, TARGET, 2))
        self.assertIsNone(m.screen(result([b"a"], ["differs"]), TARGET, 2))
        self.assertIsNone(m.screen(result([b"x", b"b"], ["differs", MATCHED]), TARGET, 2))
        self.assertIsNone(m.screen(result([b"a", b"b"], [MATCHED, MATCHED]), TARGET, 2))

    def test_recheck_and_fallback(self):
        def compile_group(data, header):
            if b"return 3;" in data:
                return None
            return result([b"a", b"b", b"c"], ["differs", "differs", MATCHED])

        todo = [(0, SOURCE)] + [(i, SOURCE.replace(b"return n", b"return %d" % i)) for i in range(1, 5)]
        stats = Counter()
        kept = shortlist(iter(todo), SOURCE, HEADER, TARGET, compile_group, 2, 2, stats)
        self.assertEqual(list(kept), [todo[i] for i in (0, 2, 3, 4)])
        self.assertEqual(stats, Counter(packed_builds=2, screened=4, fallback_trials=2))

    def test_no_group_runs_beside_the_caller(self):
        """Compilers of the groups and of the single builds together would be twice --jobs."""
        running, lock = [0], threading.Lock()

        def compile_group(data, header):
            with lock:
                running[0] += 1
            time.sleep(0.05 if b"return 1;" in data else 0.3)
            with lock:
                running[0] -= 1
            return None

        todo = [(0, SOURCE)] + [(i, SOURCE.replace(b"return n", b"return %d" % i)) for i in range(1, 4)]
        for _ in shortlist(iter(todo), SOURCE, HEADER, TARGET, compile_group, 1, 3, Counter()):
            self.assertEqual(running[0], 0)
