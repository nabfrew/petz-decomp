"""Self-checks of the symbol tools: they must pass on the game and fail on deliberate mistakes.

    python -m unittest discover -s tools -v        (about 15 seconds)
"""
import csv
import os
import random
import tempfile
import unittest
import zlib
from pathlib import Path
from unittest import mock

import make_map
from model import Model
from objbytes import Field, find_fields, rebuild, restore
from pecoff import EXE, ROOT, Image, SymbolIndex, game_dir, section_crc


class Checksum(unittest.TestCase):
    def test_known_value(self):
        # CRC-32 of the usual test text with start 0 and no inversion
        self.assertEqual(section_crc(b'123456789'), 0x2DFD2D88)

    def test_other_variants_differ(self):
        self.assertNotEqual(section_crc(b'123456789'), zlib.crc32(b'123456789'))

    def test_same_table_twice(self):
        # The address in both instructions lies several names before the start of the array.
        names = SymbolIndex([mock.Mock(value=a, section=2) for a in (100, 104, 108, 112, 196)])
        fields = [Field(2, 'abs', 100), Field(9, 'abs', 100)]
        code = bytes(16)
        checksum = section_crc(rebuild(code, fields, [-96, -96]))
        result = restore(code, fields, checksum, names, lambda a: False)
        self.assertEqual(result[:2], ([-96, -96], 'searched-table'))
        # Without a symbol for that array the same checksum is not enough.
        other = section_crc(rebuild(code, fields, [-92, -92]))
        self.assertEqual(restore(code, fields, other, names, lambda a: False)[1], 'open')


class Exe(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = Image(game_dir() / EXE)
        cls.m = Model(cls.image)
        cls.recorded = [f for f in cls.m.functions if f.record]

    def bytes_of(self, f):
        return self.image.read(f.rva, f.end - f.rva)

    def solve(self, f, code, fields, checksum=None):
        return restore(code, fields, f.record.aux.checksum if checksum is None else checksum,
                       self.m.names, self.m.in_text)

    def test_variant(self):
        plain = [f for f in self.recorded if not f.record.aux.relocs]
        fits = {name: sum(crc(self.bytes_of(f)) == f.record.aux.checksum for f in plain) for name, crc in {
            'start 0': section_crc,
            'start ffffffff': lambda b: section_crc(b, 0xffffffff),
            'start 0, inverted': lambda b: section_crc(b) ^ 0xffffffff,
            'usual': zlib.crc32}.items()}
        self.assertEqual(fits, {'start 0': 1375, 'start ffffffff': 0, 'start 0, inverted': 0, 'usual': 0})

    def test_all_proven(self):
        how = [f.how for f in self.recorded]
        self.assertEqual((len(how), how.count('rule'), how.count('open'), how.count('count')), (6040, 6013, 0, 0))
        for f in self.recorded:
            self.assertEqual(section_crc(rebuild(self.bytes_of(f), f.fields, f.addends)), f.record.aux.checksum)

    def test_chance_is_small(self):
        # all combinations ever tried, against 2**32 possible checksums
        self.assertLess(sum(f.tried for f in self.recorded) / 2 ** 32, 0.01)

    def test_wrong_byte_wrong_checksum_wrong_fields(self):
        rnd = random.Random(1)
        some = rnd.sample([f for f in self.recorded if f.how == 'rule' and f.fields and f.end - f.rva < 1500], 150)
        accepted = 0
        for f in some:
            code = bytearray(self.bytes_of(f))
            fixed = {f_.offset + k for f_ in f.fields for k in range(4)}
            at = rnd.choice([i for i in range(len(code)) if i not in fixed])
            code[at] ^= 1 << rnd.randrange(8)
            accepted += self.solve(f, bytes(code), f.fields)[1] in ('rule', 'searched-1')
            code = self.bytes_of(f)
            accepted += self.solve(f, code, f.fields, rnd.getrandbits(32))[1] in ('rule', 'searched-1')
            real = [i for i, x in enumerate(f.fields) if x.kind != 'seh']
            if real:  # without one of its fields the linked value stays in
                i = rnd.choice(real)
                accepted += self.solve(f, code, f.fields[:i] + f.fields[i + 1:])[1] in ('rule', 'searched-1')
        self.assertEqual(accepted, 0)

    def test_wrong_addend(self):
        f = next(f for f in self.recorded if len(f.fields) > 3)
        for i in range(len(f.fields)):
            a = list(f.addends)
            a[i] += 4
            self.assertNotEqual(section_crc(rebuild(self.bytes_of(f), f.fields, a)), f.record.aux.checksum)

    def test_static_sizes(self):
        sizes = [(f.size, f.static.aux.size) for f in self.recorded if f.static]
        self.assertEqual(len(sizes), 130)
        self.assertTrue(all(a == b for a, b in sizes))

    def test_text_adds_up_and_notices_a_hole(self):
        make_map.text_table(self.m)
        f = self.m.functions[1000]
        with mock.patch.object(self.m, 'functions', [g for g in self.m.functions if g is not f]):
            self.assertRaises(ValueError, make_map.text_table, self.m)
        with mock.patch.object(self.m, 'funclets', self.m.funclets[:50] + self.m.funclets[51:]):
            self.assertRaises(ValueError, make_map.text_table, self.m)

    def test_wrong_owner_is_noticed(self):
        make_map.any_table(self.m)
        f = next(f for f in self.recorded if f.record.aux.selection == 2 and f.obj < 100)
        real = f.obj
        try:
            f.obj = real + 60
            self.assertRaises(ValueError, make_map.any_table, self.m)
        finally:
            f.obj = real

    def test_link_order_is_checked(self):
        a, b = self.m.objects[40], self.m.objects[90]
        try:
            a.symbols, b.symbols = b.symbols, a.symbols
            self.assertRaises(ValueError, self.m._data)
        finally:
            a.symbols, b.symbols = b.symbols, a.symbols
            self.m._data()

    def test_self_call_is_a_field(self):
        f = next(f for f in self.recorded if any(x.kind == 'rel' and x.target == f.rva for x in f.fields))
        fields, _ = find_fields(self.bytes_of(f), f.rva, self.m.relocs, self.image.base)
        self.assertEqual(len(fields), f.record.aux.relocs)


class Files(unittest.TestCase):
    def test_names_ascend_in_each_run(self):
        with open(ROOT / 'docs/map/objects.csv', newline='') as h:
            rows = [r for r in csv.DictReader(h) if r['certainty'] != 'guess']
        # Utility.cpp and the three window files stand in the run of the other folder's files
        for lo, hi in ((1, 68), (69, 73), (117, 159), (160, 195)):
            names = [r['file'].lower() for r in rows if lo <= int(r['obj']) <= hi]
            self.assertEqual(names, sorted(names))

    def test_wrong_exe_is_refused(self):
        with tempfile.TemporaryDirectory() as t:
            p = Path(t) / EXE
            p.parent.mkdir()
            d = bytearray((game_dir() / EXE).read_bytes())
            d[0x5000] ^= 1
            p.write_bytes(d)
            with mock.patch.dict(os.environ, PETZ_GAME=t):
                self.assertRaises(SystemExit, make_map.make, game_dir(), False)

    def test_not_a_pe_file(self):
        with tempfile.TemporaryDirectory() as t:
            p = Path(t) / 'x'
            p.write_bytes(b'hello' * 100)
            self.assertRaises(ValueError, Image, p)

    def test_changed_map_is_noticed(self):
        with tempfile.TemporaryDirectory() as t:
            (Path(t) / 'm.csv').write_text('a\n1\n')
            for text, code in (('a\n1\n', 0), ('a\n2\n', 1)):
                with mock.patch.object(make_map, 'make', lambda *_: (mock.Mock(functions=[]), {'m.csv': text})), \
                        mock.patch.object(make_map, 'ROOT', Path(t)), mock.patch('sys.argv', ['x', '--check']), \
                        mock.patch('builtins.print'):
                    with self.assertRaises(SystemExit) as e:
                        make_map.main()
                self.assertEqual(e.exception.code, code)


if __name__ == '__main__':
    unittest.main()
