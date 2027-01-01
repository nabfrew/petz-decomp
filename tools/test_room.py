"""How many parts the full check runs at once, and in which order.

    python tools/run_tests.py          these and all other checks, side by side
"""
import threading
import time
import unittest

import room
import run_tests
from run_tests import PROGRESS, Room, side_by_side

LINK = 'link_exe --links'


class Idle:
    def __init__(self, n):
        self.n = n

    def idle(self):
        return self.n


class Measured(unittest.TestCase):
    def free(self, working, idle, memory, started=(), most=12):
        r = Room(most, Idle(idle), lambda: memory, lambda: 100.0)
        r.started = list(started)
        return r.free(working)

    def test_an_idle_computer(self):
        self.assertEqual(self.free(0, 16, 9000), 12)
        self.assertEqual(self.free(9, 7, 9000), 3)

    def test_processors_stay_free(self):
        self.assertEqual(self.free(6, 5, 9000), 3)
        self.assertEqual(self.free(6, 5, 9000, [(99.5, 2)]), 1)  # what has just started does not show yet
        self.assertEqual(self.free(6, 5, 9000, [(90, 2)]), 3)

    def test_a_busy_computer_leaves_a_share(self):
        self.assertEqual(self.free(0, 0, 9000), 4)
        self.assertLess(self.free(4, 0, 9000), 1)

    def test_memory_stays_free(self):
        self.assertEqual(self.free(0, 16, 3349), 1)
        self.assertLess(self.free(1, 16, 3349), 1)
        self.assertEqual(self.free(1, 14, 3350), 11)
        self.assertLess(self.free(1, 14, 3400, [(99.5, 1)]), 1)

    def test_a_limit_given(self):
        self.assertEqual(self.free(0, 16, 9000, most=2), 2)

    def test_not_known(self):
        self.assertEqual(self.free(0, None, None), 12)

    def test_the_computer_can_be_measured(self):
        p = room.Processors()
        time.sleep(0.2)
        self.assertGreaterEqual(p.idle(), 0)
        self.assertGreater(room.free_memory(), 0)


class Order(unittest.TestCase):
    def run_all(self, parts, fail=()):
        """[(event, part)], and what came back."""
        seen, lock = [], threading.Lock()

        def work(names, compilers):
            with lock:
                seen.append(('start', names))
            time.sleep(0.05)
            with lock:
                seen.append(('end', names))
            return [(n, n not in fail, 0, '', 0) for n in names]
        out = list(side_by_side(parts, Room(12, Idle(16), lambda: 9000), work))
        return seen, [r[0] for rows in out for r in rows]

    def test_every_part_once(self):
        parts = run_tests.parts(run_tests.tests())
        seen, out = self.run_all(parts)
        self.assertEqual(sorted(out), sorted(n for p in parts for n in p))
        self.assertEqual(len(seen), 2 * len(parts))

    def test_the_link_waits_for_the_objects(self):
        for fail in ((), (PROGRESS,)):  # and it runs also if that part has failed
            seen, out = self.run_all([(LINK,), (PROGRESS,), ('x',)], fail)
            self.assertLess(seen.index(('end', (PROGRESS,))), seen.index(('start', (LINK,))))
            self.assertEqual(sorted(out), sorted([LINK, PROGRESS, 'x']))

    def test_alone_the_link_waits_for_nothing(self):
        self.assertEqual(self.run_all([(LINK,)])[1], [LINK])


if __name__ == '__main__':
    unittest.main()
