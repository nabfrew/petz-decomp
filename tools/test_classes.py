"""Checks of the map of the classes: the reader of names against Windows, the map against headers of
matched objects, and that wrong facts are found out."""
import re
import unittest

import classes
import demangle
from original import original
from pecoff import ROOT

INCLUDE = ROOT / 'include'


class Names(unittest.TestCase):
    def test_as_windows_writes_them(self):
        """Every decorated name of the exe. Windows leaves out a const that stands outermost."""
        o, bad, n = original(), [], 0
        flat = lambda t: re.sub(r'\bconst\b|\s+', '', t.replace('(void)', '()'))
        for syms in o.names.at.values():
            for s in syms:
                if s.name.startswith('?') and not s.name.startswith('??_') and '@' in s.name:
                    n += 1
                    p = demangle.parse(s.name)
                    mine, theirs = flat(demangle.full(p)), flat(classes.undecorate(s.name))
                    if p.special in ('ctor', 'dtor') and '<' in p.scope[-1]:  # Windows repeats the arguments
                        theirs = theirs.replace(flat(p.scope[-1]) + '(', flat(p.scope[-1].split('<')[0]) + '(')
                    if mine != theirs:
                        bad.append(s.name)
        self.assertGreater(n, 6000)
        self.assertEqual(bad, [])

    def test_wrong_names_are_refused(self):
        for t in ('?GetVal@XBrain@@UBEHX', '?GetVal@XBrain@@UBEHXZZ', 'GetVal'):
            with self.assertRaises(Exception):
                if not demangle.parse(t).kind or t == 'GetVal' and demangle.parse(t).kind != 'plain':
                    raise ValueError(t)


class Tables(unittest.TestCase):
    """The committed tables among themselves, and with what is known from matched objects."""
    @classmethod
    def setUpClass(cls):
        cls.rows = {r['class']: r for r in classes.rows('classes')}

    def test_padded_argument(self):
        from evidence import Size, argument_bounds
        for slot in (4, 8, 16):
            s = Size()
            argument_bounds(s, slot, 'f')
            self.assertEqual((s.low, s.high, s.value), (slot - 3, slot, None))
        s = Size()
        s.low, s.high, s.value = 3, 3, 3
        argument_bounds(s, 4, 'f')
        self.assertEqual((s.low, s.high, s.value, s.conflict), (3, 3, 3, ''))
        argument_bounds(s, 8, 'g')
        self.assertTrue(s.conflict)
        for name in ('CXRGBColor', 'XRGBColor_tag'):
            r = self.rows[name]
            self.assertLessEqual(int(r['at_least']), 3)
            self.assertEqual(r['at_most'], '4')
            self.assertFalse(r['size'])

    def test_sizes_known_from_matched_objects(self):
        for name, size in (('XBrain', 44), ('StateMachine', 68), ('SliderWindow', 924), ('WatchWindow', 532)):
            self.assertEqual(int(self.rows[name]['size']), size, name)

    def test_fields_of_XBrain(self):
        """Offsets written by hand into a header whose object matches whole."""
        text = (INCLUDE / 'XBrain.h').read_text('latin1')
        want = {int(x, 16) for x in re.findall(r'm_\w+;\s*// (0x\w+)', text)}
        have = {int(r['offset'], 16) for r in classes.of('fields', 'XBrain')}
        self.assertEqual(len(want), 10)
        self.assertEqual(have, want)

    def test_every_class_has_a_place(self):
        placed = {r['header'] for r in classes.rows('headers')}
        for n, r in self.rows.items():
            self.assertTrue(r['header_is'] == 'known' or r['header'] in placed, n)
            self.assertIn(r['size_is'], ('proven', 'likely', 'unknown'), n)

    def test_order_of_headers(self):
        seen = set()
        for r in classes.rows('headers'):
            for need in r['needs'].split():
                self.assertTrue(need in seen or need in r['ring'], f'{r["header"]} needs {need} before it')
            seen.add(r['header'])

    def test_no_bytes_of_the_game(self):
        for p in (ROOT / 'docs/classes').glob('*.csv'):
            text = p.read_bytes().decode('utf-8')
            self.assertFalse(re.search(r'[\x00-\x08\x0e-\x1f]', text), p)


class Query(unittest.TestCase):
    def text(self, name):
        out = []
        self.assertTrue(classes.card(name, out.append))
        return '\n'.join(out)

    def test_card(self):
        t = self.text('XSprite')
        for part in ('472 bytes', 'public XSound', 'public virtual XSmartObject /* 0x1cc', 'slot 2, new', 'm_shouldIBeDeleted'):
            self.assertIn(part, t)
        self.assertFalse(classes.card('NoSuchClass', print))

    def test_every_class_can_be_shown(self):
        whole = {n: list(classes.rows(n)) for n in ('classes', 'bases', 'slots', 'functions', 'fields', 'uses')}
        by = {n: {} for n in whole}
        for n, rs in whole.items():
            for r in rs:
                by[n].setdefault(r['class'], []).append(r)
        keep, classes.of = classes.of, lambda n, c: by[n].get(c, [])
        try:
            for c in by['classes']:
                self.assertIn('};', self.text(c))
        finally:
            classes.of = keep

    def test_frames_of_part_1b(self):
        """tools/frames.py builds on these."""
        c = classes.Classes()
        self.assertEqual([b[0] for b in c.direct('ScriptSprite')], ['XSprite'])
        self.assertEqual(len(c.vtables('XBrain')['']), 16)
        out = []
        classes.show(c, 'XBrain', out.append)
        self.assertIn('virtual int GetCenterVal();', '\n'.join(out))
        import frames
        self.assertTrue(callable(frames.main))


class WrongFacts(unittest.TestCase):
    """The compiler's proof must notice a wrong base, a wrong order and a wrong size."""
    @classmethod
    def setUpClass(cls):
        from dll_names import from_modules
        from evidence import evidence
        cls.ev = evidence()
        cls.slots = from_modules(cls.ev.cm)[2]

    def differences(self, change):
        from prove_classes import Skeleton
        sk = Skeleton(self.ev, self.slots)
        undo = change(sk)
        try:
            return {n for n, bad in sk.compare(sk.compile()).items() if bad}
        finally:
            if undo:
                undo()

    def test_all(self):
        def swap(sk):  # two slots of XBrain
            new = sk.slots.new['XBrain']
            new[4], new[5] = new[5], new[4]

        def grow(sk):  # XSound 4 bytes longer: everything behind it moves
            s = self.ev.size['XSound']
            s.value += 4
            return lambda: setattr(s, 'value', s.value - 4)

        def cousin(sk):  # one base in between left out
            c = self.ev.cm.classes['GoalToken']
            keep, c.bases = c.bases, [self.ev.cm.classes['BehaviorToken'].bases[0]]
            return lambda: setattr(c, 'bases', keep)
        def all_three(sk):  # one run of the compiler; the three have nothing to do with each other
            undo = [change(sk) for change in (swap, grow, cousin)]
            return lambda: [u() for u in undo if u]
        bad = self.differences(all_three)
        for name in ('XBrain', 'XSprite', 'GoalToken'):
            self.assertIn(name, bad)
        for name in ('Goal', 'XLibraryListSmall', 'Filmstrip', 'BehaviorToken'):
            self.assertNotIn(name, bad)


if __name__ == '__main__':
    unittest.main()
