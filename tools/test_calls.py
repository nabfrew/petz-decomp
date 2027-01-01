"""Self-checks of the call map: they must pass on the game and fail on deliberate mistakes.

    python -m unittest discover -s tools -p test_calls.py -v
"""
import collections
import contextlib
import copy
import csv
import io
import tempfile
import types
import unittest
from pathlib import Path
from unittest import mock

import calls
import families
import flow
import make_calls
import mangled
import order
from original import original
from pecoff import ROOT


class Names(unittest.TestCase):
    def test_known(self):
        n = mangled.parse('?XSoundPlay@XSound@@QAE?AVDxSHandle@@PBDAAVXMemory@@ABVXSoundFX@@PBX@Z')
        self.assertEqual((n.scope, n.base, n.kind, n.conv, mangled.show(n.type)), ('XSound', 'XSoundPlay', 'method', 'thiscall', 'DxSHandle'))
        self.assertEqual([mangled.show(a) for a in n.args], ['const char *', 'XMemory &', 'const XSoundFX &', 'const void *'])
        self.assertEqual(mangled.pretty('??1?$pfvector@HPBD@@QAE@XZ'), 'pfvector<int,const char *>::~pfvector<int,const char *>')
        self.assertIsNone(mangled.parse('_malloc'))
        self.assertIsNone(mangled.parse('?Paint@XBallz@@UAEXPAVXDraw'))

    def test_all_functions_against_their_code(self):
        """`ret N` of every function must fit the parameters read from its name."""
        o = original()
        good, odd = 0, []
        for f in o.functions:
            n = mangled.parse(f.name)
            sizes = [mangled.arg_size(a) for a in n.args] if n and n.args is not None else [None]
            code = o.image.read(f.rva, f.size)
            if None in sizes or code[-3:-2] != b'\xc2' and code[-1:] != b'\xc3':
                continue
            pops = int.from_bytes(code[-2:], 'little') if code[-3:-2] == b'\xc2' else 0
            want = 0 if n.conv == 'cdecl' else sum(sizes) + 4 * (n.type is not None and n.type.what == 'class')
            good += pops == want
            if pops != want:
                odd.append((n, pops - want))
        self.assertGreater(good, 5000)
        self.assertLess(len(odd), 100)
        # a constructor with a virtual base gets one hidden argument; the others end in a catch or a table
        self.assertGreater(sum(n.base == 'ctor' and d == 4 for n, d in odd), 60)


class Flow(unittest.TestCase):
    OBJECTS = {91, 131, 172}

    @classmethod
    def setUpClass(cls):
        cls.o = original()
        cls.a = flow.Analysis(cls.o, cls.OBJECTS)
        cls.items = [f for f in cls.a.functions if f.obj in cls.OBJECTS and f.kind in ('record', 'made')]

    def test_tables(self):
        t = self.a.classes.tables['PetSprite']
        self.assertEqual(max(map(len, t.values())), 611)  # counted independently in petz-re
        self.assertIn('AlpoSprite', self.a.classes.bases['PetSprite'])
        self.assertIn('CatSprite', self.a.classes.derived['PetSprite'])

    def test_nothing_missed(self):
        self.assertEqual(flow.missed(self.a, self.items), [])
        f = next(f for f in self.items if len(self.a.facts[f.rva].data) > 1 and len(self.a.facts[f.rva].calls) > 1)
        k = self.a.facts[f.rva]
        saved = copy.copy(k.data), copy.copy(k.calls)
        k.data.pop(next(iter(k.data)))
        self.assertEqual(len(flow.missed(self.a, self.items)), 1)
        k.data = saved[0]
        k.calls.pop(next(c for c in k.calls if c[0] == 'call')) if any(c[0] == 'call' for c in k.calls) else k.calls.clear()
        self.assertEqual(len(flow.missed(self.a, self.items)), 1)
        k.calls = saved[1]

    def test_wrong_slot_upsets_the_stack(self):
        """If virtual calls were given the neighbouring slot, the stack would not come out even."""
        self.assertLess(self.a.balance['wrong'], 3)
        self.assertGreater(self.a.balance['right'], 100)
        real = flow.Classes.targets
        with mock.patch.object(flow.Classes, 'targets', lambda s, c, off, slot: real(s, c, off, slot + 1)):
            bad = flow.Analysis(self.o, self.OBJECTS)
        self.assertGreater(bad.balance['wrong'], 8)  # most neighbours take as many arguments

    def test_meeting_paths(self):
        p, q = ('p', 'A', 0, 'declared'), ('p', 'B', 0, 'declared')
        self.assertIsNone(flow.meet(p, q))
        self.assertEqual(flow.meet(p, flow.ZERO), p)
        self.assertEqual(flow.meet(p, p[:3] + ('inferred',))[3], 'inferred')

    def test_operands(self):
        self.assertEqual(flow.operand('dword ptr [esi + eax*4 - 0x10]'), ('m', 'esi', 'eax', -16, None))
        self.assertEqual(flow.operand('dword ptr fs:[0]'), ('m', None, None, 0, 'fs'))
        self.assertEqual(flow.operand('0x20'), ('i', 32))


class Families(unittest.TestCase):
    @staticmethod
    def made(*codes):
        """Small functions with only what tools/families.py looks at."""
        items, facts = [], {}
        for i, (name, code, crc) in enumerate(codes):
            aux = types.SimpleNamespace(checksum=crc, length=len(code), relocs=0)
            items.append(types.SimpleNamespace(rva=i, name=name, size=len(code), record=types.SimpleNamespace(aux=aux)))
            facts[i] = types.SimpleNamespace(masked=code, shape=flow.shape(flow.decode(code, len(code))), feats={'branches': 0})
        return items, facts

    def test_levels(self):
        a, b = bytes.fromhex('8b4104c3'), bytes.fromhex('8b5108c3')  # mov eax,[ecx+4] / mov edx,[ecx+8]
        items, facts = self.made(('f', a, 1), ('g', a, 1), ('h', a, 2), ('i', b, 3), ('j', b'\xc3', 4))
        t = families.find(items, facts)
        self.assertEqual({k: [[f.name for f in v] for v in x.values()] for k, x in t.items()},
                         {'equal': [['f', 'g']], 'masked': [['f', 'g', 'h']], 'shape': [['f', 'g', 'h', 'i']], 'kin': []})
        self.assertEqual([len(v) for v in families.joined(items, t).values()], [4])

    def test_kin_needs_name_and_likeness(self):
        long = bytes.fromhex('8b4104' * 9 + 'c3')
        near = bytes.fromhex('8b4104' * 9 + '40c3')
        far = bytes.fromhex('404b' * 9 + 'c3')
        items, facts = self.made(('?Run@A@@QAEXXZ', long, 1), ('?Run@B@@QAEXXZ', near, 2), ('?Stop@C@@QAEXXZ', near + b'\x90', 3),
                                 ('?Run@D@@QAEXXZ', far, 4))
        self.assertEqual([[f.name[5] for f in v] for v in families.kin(items, {i: facts[i].shape for i in facts}).values()], [['A', 'B']])


class Order(unittest.TestCase):
    """A small made-up program of four objects."""
    def setUp(self):
        n = self.needs = object.__new__(order.Needs)
        n.home = {'A': 1, 'B': 2, 'C': 3, 'D': 4}
        n.objects = collections.defaultdict(set, {'A': {1, 2}, 'B': {2, 3}, 'C': {3}, 'D': {4}})
        n.bases, n.hubs, n.system = {}, set(), set()
        self.functions = {ob: [types.SimpleNamespace(obj=ob, size=100, rva=100 * ob + i) for i in range(4)] for ob in range(1, 5)}
        self.plan = order.schedule(n, order.pieces(n, self.functions, lambda f: 200, dict.fromkeys(range(1, 5), 'X')))

    def test_sound(self):
        self.assertEqual(order.conflicts(self.needs, self.plan), [])
        self.assertEqual(sum(len(p.functions) for p in self.plan), 16)
        self.assertTrue(all(p.parts == 2 for p in self.plan if p.functions))

    def test_broken_plans_are_noticed(self):
        real = {id(p): p.wave for p in self.plan}
        for p in self.plan:
            p.wave = 1
        text = ' '.join(order.conflicts(self.needs, self.plan))
        for word in ('pieces', 'both touch', 'out of turn', 'object in two pieces'):
            self.assertIn(word, text)
        for p in self.plan:
            p.wave = real[id(p)]
        first, second = (next(p for p in self.plan if p.objects == [1] and p.part == k) for k in (1, 2))
        first.wave, second.wave = second.wave, first.wave
        self.assertIn('out of turn', ' '.join(order.conflicts(self.needs, sorted(self.plan, key=lambda p: p.wave))))


class Fit(unittest.TestCase):
    def test_known_weights_come_back(self):
        import numpy as np
        m = np.random.default_rng(1).uniform(0, 50, (200, 3))
        y = m @ [2, 0, 0.5]
        v, share = make_calls.no_negatives(m / y[:, None])
        self.assertTrue(np.allclose(v, [2, 0, 0.5], atol=0.01), v)
        self.assertTrue(np.allclose(share, 1, atol=0.01))


class Files(unittest.TestCase):
    def test_difference_is_noticed(self):
        with tempfile.TemporaryDirectory() as d:
            (Path(d) / 'a.csv').write_bytes(b'x\r\n1\r\n')
            (Path(d) / 'b.csv').write_bytes(b'x\n2\n')
            files = {'a.csv': 'x\n1\n', 'b.csv': 'x\n1\n', 'c.csv': '', 'build/d.csv': ''}
            self.assertEqual(make_calls.different(files, Path(d)), ['b.csv', 'c.csv'])

    def test_committed_tables_agree(self):
        """Sums over different files that were not made from each other."""
        def rows(n):
            with open(ROOT / 'docs' / n, newline='') as h:
                return list(csv.DictReader(h))
        fs = rows('calls/functions.csv')
        old = [r for r in rows('map/functions.csv') if r['kind'] in ('record', 'made') and r['obj']]
        self.assertEqual([(r['addr'], r['size'], r['name']) for r in fs], [(r['addr'], r['size'], r['name']) for r in old])
        self.assertEqual(sum(int(r['functions']) for r in rows('calls/pieces.csv')), len(fs))
        self.assertEqual(sum(int(r['bytes']) for r in rows('calls/objects.csv')), sum(int(r['size']) for r in fs))
        dlls = [r for r in rows('map/modules.csv') if not r['file'].endswith('.exe')]
        self.assertEqual([(r['file'], r['functions']) for r in rows('calls/dlls.csv')], [(r['file'], r['records']) for r in dlls])

    def test_question(self):
        by = {f['addr']: f for f in calls.table('functions')}
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            calls.one_object(47, by, 25)
            calls.one_header('CharacterSprite', 5) if (calls.BUILD / 'members.csv').is_file() else None
        self.assertIn('object  74: 1 functions (3 calls)', out.getvalue())


if __name__ == '__main__':
    unittest.main()
