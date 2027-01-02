"""How many parts the full check runs at once, and in which order.

    python tools/run_tests.py          these and all other checks, side by side
"""
import contextlib
import io
import subprocess
import sys
import tempfile
import threading
import time
import unittest
from pathlib import Path

import room
import run_tests
from run_tests import PROGRESS, Room, side_by_side

LINK = 'link_exe --links'


class Idle:
    def __init__(self, n):
        self.n = n

    def idle(self):
        return self.n


class OnceMore(unittest.TestCase):
    def go(self, first, second):
        self.ran = []
        def work(names):
            self.ran.append(names)
            return [[n, *second, 1.0] for n in names]
        with contextlib.redirect_stdout(io.StringIO()) as out:
            done = [r for d in run_tests.once_more(iter(first), work) for r in d]
        self.said = out.getvalue()
        return done

    def test_lack_of_resources_runs_again_at_the_end(self):
        lack = ['a', False, 0, 'OSError: [WinError 1450] Insufficient system resources', 1.0]
        done = self.go([[lack], [['b', True, 1, '', 1.0]]], (True, 3, ''))
        self.assertEqual([(r[0], r[1]) for r in done], [('b', True), ('a', True)])
        self.assertEqual(self.ran, [['a']])
        self.assertIn('WinError 1450', self.said)

    def test_a_failure_stays_one(self):
        lack = ['a', False, 0, 'concurrent.futures.process.BrokenProcessPool: a worker died', 1.0]
        done = self.go([[lack]], (False, 0, 'BrokenProcessPool'))
        self.assertEqual(([r[1] for r in done], self.ran), ([False], [['a']]))     # once more, not twice
        self.assertIn('second run', done[0][3])

    def test_other_failures_do_not_run_again(self):
        for text in ('AssertionError: 1450 != 1451', 'FAILED (failures=1)', 'no result, exit code 1', ''):
            done = self.go([[['a', False, 1, text, 1.0]]], (True, 1, ''))
            self.assertEqual(([r[1] for r in done], self.ran), ([False], []), text)

    def test_what_passed_is_left_alone(self):
        self.go([[['a', True, 1, 'caught: MemoryError', 1.0]]], (False, 0, ''))
        self.assertEqual(self.ran, [])


class Turn(unittest.TestCase):
    OTHER = ('import sys, time, pathlib; sys.path.insert(0, sys.argv[1]); import room\n'
             'with room.turn(pathlib.Path(sys.argv[2]), "the other"):\n    print("in", flush=True); time.sleep(60)')

    def test_waits_until_the_other_is_gone(self):
        """Also when it was killed."""
        with tempfile.TemporaryDirectory() as d:
            path, said = Path(d) / 'lock', []
            other = subprocess.Popen([sys.executable, '-c', self.OTHER, str(run_tests.HERE), str(path)], stdout=subprocess.PIPE)
            try:
                self.assertEqual(other.stdout.readline().strip(), b'in')
                say = lambda text, flush: said.append(text)
                with room.turn(path, 'me', most=0.2, every=0.05, say=say):
                    self.assertIn('the other', said[0])
                    self.assertIn('goes on beside', said[1])
                threading.Timer(0.5, other.kill).start()
                t = time.time()
                with room.turn(path, 'me', every=0.05, say=say):
                    self.assertGreater(time.time() - t, 0.3)
                    self.assertIn('its turn', said[-1])
            finally:
                other.kill()
                other.wait()
                other.stdout.close()

    def test_nobody_there(self):
        with tempfile.TemporaryDirectory() as d:
            for _ in range(2):
                with room.turn(Path(d) / 'lock', 'me', say=self.fail):
                    pass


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
