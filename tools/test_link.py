"""Linking: the exe from stand-ins must be the original, ours must fit in, and a change must show.

    python tools/run_tests.py          these and all other checks, side by side
"""
import shutil
import struct
import tempfile
import unittest
from pathlib import Path

from check import object_number
from link_compare import Comparison, compare
from link_exe import Failed, Linking, unset
import name_order
from link_split import remainder
from model import data_owners
from pecoff import EXE, ROOT, Image, game_dir
from test_check import Case

STACK, ONLY, WAVE = 'Engine/XStack.cpp', 'Unknown/Obj196.cpp', 'Engine/Wave.cpp'


class LinkCase(Case):
    """Its own folder for the linker too."""

    @classmethod
    def setUpClass(cls):
        super().setUpClass()
        cls.work = Linking(cls.top / 'link')
        cls.original = Image(game_dir() / EXE)

    def exe(self, *results, **k):
        path = self.work.link({object_number(r.rel): r for r in results}, **k)
        return Comparison(self.original, Image(path))

    def assertSectionsEqual(self, c):
        self.assertTrue(c.sections_equal, c.report())
        self.assertEqual(c.code(), 3)


class Whole(LinkCase):
    def test_stand_ins_give_the_original(self):
        c = self.exe()
        self.assertSectionsEqual(c)
        self.assertTrue(c.rich and c.imports and c.exports and c.relocs, c.report())
        self.assertEqual([k for k, _, _ in c.header], ['timestamp'])
        self.assertFalse(c.symbols_lost or c.symbols_new)
        self.assertTrue(c.strings[3])
        self.assertIn('MADE WITH STAND-INS: 220 of 220', self.work.said[0])

    def test_our_object_196(self):
        c = self.exe(self.compile(ONLY))
        self.assertSectionsEqual(c)
        self.assertIn('219 of 220', self.work.said[0])
        # one constant changed in this object alone: just that double, in this object's place
        head = self.top / 'include' / 'PetzCommon.h'
        text = head.read_text('utf-8')
        self.addCleanup(head.write_text, text, 'utf-8')
        old = 'static const double M_PI_2 = 1.57079632679489661923;'
        self.assertEqual(text.count(old), 1)
        head.write_text(text.replace(old, 'static const double M_PI_2 = 1.625;'), 'utf-8')
        c = self.exe(self.compile(ONLY))
        at = [s.value for s in self.o.objects[195].symbols if s.name == '_M_PI_2']
        self.assertEqual(len(at), 1)
        self.assertTrue(c.real())
        self.assertTrue(set(c.real()) <= set(range(at[0], at[0] + 8)), c.report())
        self.assertEqual(struct.unpack('<d', c.b.read(at[0], 8))[0], 1.625)

    def test_our_object_63(self):
        """Real code. Two of its functions are known not to match (config/parked.csv): 6 and 9 bytes."""
        c = self.exe(self.compile(STACK))
        self.assertEqual(c.functions(), ['??0Stack@@QAE@XZ', '?RestoreState@Stack@@QAEXXZ'])
        self.assertEqual((len(c.real()), c.layout), (15, []))
        before = set(c.real())
        c = self.exe(self.compile(STACK, ('#define COMMAND_RAND 0x4000002f', '#define COMMAND_RAND 0x40000030')))
        new = sorted(set(c.real()) - before)
        self.assertEqual(c.functions(), ['??0Stack@@QAE@XZ', '?Skip@Stack@@QAEXH@Z', '?RestoreState@Stack@@QAEXXZ'])
        self.assertEqual(len(new), 1)
        self.assertEqual((c.a.read(new[0], 4), c.b.read(new[0], 4)), (b'\x2f\0\0\x40', b'\x30\0\0\x40'))
        self.assertTrue(before <= set(c.real()))


class Parts(LinkCase):
    def test_a_file_that_is_not_whole(self):
        r = self.compile(WAVE)
        path = self.work.link({4: r})
        self.assertIn('1 more supplemented', self.work.said[0])
        self.assertIn('NOT whole', self.work.said[1])
        origin = self.work.origin()
        ours = [f.name for f in r.object.functions if f.name in origin]
        self.assertGreater(len(ours), 10)
        rest = [s.name for p in remainder(self.work.split, 4, r.object) for s in p.names
                if p.section == '.text' and s.name in origin]
        self.assertTrue(rest)
        self.assertFalse(set(ours) & set(rest))
        mine = [n for n in ours if origin[n].lower() == 'wave.cpp.obj']
        self.assertGreater(len(mine), 5)  # others also stand in earlier objects, and those come first
        self.assertEqual({origin[n].lower() for n in rest}, {'004.rest.standin.obj'})
        self.assertEqual(compare(path).code(), 1)  # the functions stand in another order now

    def test_built_variables_belong_to_the_builder(self):
        """s_DLLsToFree lies between 47 and 48; the initialisers that build and destroy it are in 48."""
        owner = {s.name: n for n, ps in self.work.split.of.items() for p in ps for s in p.names
                 if p.section in ('.bss', '.data')}
        self.assertEqual(owner['?s_DLLsToFree@XLibraryList@@2V?$pfvector@PAUHINSTANCE__@@PBD@@A'], 48)
        self.assertEqual(owner['?_identity@XIntRotation@@2V1@A'], 50)
        self.assertEqual(owner['?c_InvalidID@XGUID@@2V1@B'], 47)
        remainder(self.work.split, 47, self.compile('Engine/XGUID.cpp').object)  # raises if a part is missing

    def test_initialisers_with_other_numbers(self):
        """`_$E221` of the exe is `_$E181` in ours: the same initialiser, as it builds the same variable. Taken
        for a missing one it brought the variables along, which were then defined twice (2, 43, 87)."""
        split = self.work.split
        for n, rel, built in ((2, 'Engine/DxSound.cpp', ()), (43, 'Engine/XDrawPort.cpp', ()),
                              (87, 'Behavior/SBehaviorRegistry.cpp', ('Goals', 'Plans', 'States'))):
            with self.subTest(rel):
                compiled = self.compile(rel).object
                rest = remainder(split, n, compiled)
                ours = {s.name for s in compiled.symbols if s.section > 0}
                self.assertEqual([p for p in rest if p.kind == 'init'], [])
                self.assertEqual([s.name for p in rest if not p.selection for s in p.names if s.name in ours], [])
                if not built:
                    continue
                names = {f.name for f in compiled.functions if f.name.startswith('_$E')}
                theirs = {s.name for p in split.of[n] if p.kind == 'init' for s in p.names}
                self.assertTrue(names - theirs and theirs - names)  # else this shows nothing
                f = next(f for f in compiled.functions for r in f.relocs
                         if f.name in names and 's_registered' + built[0] in r.symbol.name)
                compiled.functions.remove(f)  # an initialiser that is truly missing is not passed over
                with self.assertRaisesRegex(ValueError, 's_registered' + built[0]):
                    remainder(split, n, compiled)

    def test_no_standins(self):
        direct = Linking(self.top / 'no-standins', standins=False)
        self.assertFalse((direct.folder / 'standin').exists())
        r = self.compile(WAVE)
        with self.assertRaisesRegex(Failed, 'object 1 has no source'):
            direct.objects({4: r})
        direct.numbers = [4]
        files, _ = direct.objects({4: r})
        self.assertEqual(files, ['own\\004\\' + r.path.name])
        self.assertTrue((direct.folder / 'own' / '004' / r.path.name).exists())

    def test_variables_that_nothing_sets_are_named(self):
        """Object 75 without the one function that uses pi: the stand-in brings it, and the variables with it."""
        text = (ROOT / 'src' / 'Unknown' / 'Obj075.cpp').read_text('utf-8')
        function = '\nvoid PetSprite::PotatoBug2(' + text.split('\nvoid PetSprite::PotatoBug2(')[1].split('\n}\n')[0] + '\n}\n'
        r = self.compile('Unknown/Obj075.cpp')
        self.assertEqual(unset(remainder(self.work.split, 75, r.object), r.object), [])
        r = self.compile('Unknown/Obj075.cpp', (function, '\n'))
        self.assertEqual(unset(remainder(self.work.split, 75, r.object), r.object),
                         ['_M_ANG_PER_RAD', '_M_DEG_PER_RAD', '_M_RAD_PER_ANG', '_M_RAD_PER_DEG', '_halfpi', '_pi', '_twoPi'])
        good, said = self.work.usable({75: r})
        self.assertIn(75, good)
        self.assertRegex(said[0], '^NOT FOR PLAYING: .*Obj075.*_pi')
        r = self.compile('Behavior/SBehaviorRegistry.cpp')
        self.assertEqual(self.work.usable({87: r}), ({87: r}, []))

    def test_static_members_belong_to_their_class(self):
        """The rule must agree with every member whose object is certain, and it decides two of WarnErr."""
        split, home, agree = self.work.split, self.work.split.homes(), 0
        for a, kind, lo, hi, best, how, name in data_owners(split.o):
            h = home.get(split.static_member_of(name), ()) if kind in ('bss', 'data') else ()
            if len(h) == 1 and (lo == hi or how == 'static'):
                self.assertEqual(min(h), best, name)
                agree += 1
        self.assertGreater(agree, 30)
        owner = {s.name: n for n, ps in split.of.items() for p in ps for s in p.names if p.section == '.bss'}
        self.assertEqual(owner['?s_ErrorPrologID@WarnErr@@2HA'], 70)
        self.assertEqual(owner['?s_ErrorCaptionID@WarnErr@@2HA'], 70)

    def test_named_owners(self):
        """config/data_owners.csv decides what the exe leaves open, and may not contradict it."""
        rows = [(1, 'bss', '', 65, 66, 'a'), (2, 'bss', 66, 66, 66, 'b'), (3, 'bss', '', 1, 9, 'c')]
        split, table = self.work.split, self.top / 'owners.csv'
        table.parent.mkdir(parents=True, exist_ok=True)
        for text, want in (('a,66,x\nb,66,x\n', {1: 66, 2: 66}), ('a,67,x\n', None), ('b,65,x\n', None), ('c,10,x\n', None)):
            table.write_text('name,obj,reason\n' + text, 'utf-8')
            if want:
                self.assertEqual(split.shown(rows, table), want)
            else:
                with self.assertRaisesRegex(ValueError, 'cannot be from object'):
                    split.shown(rows, table)
        owner = {s.name: n for n, ps in split.of.items() for p in ps for s in p.names if p.section == '.bss'}
        self.assertEqual(owner['?theSinTable@@3PAJA'], 66)

    def test_our_object_70(self):
        """Whole and matched: nothing may differ."""
        c = self.exe(self.compile('Shell/WarnErr.cpp'))
        self.assertSectionsEqual(c)
        self.assertIn('219 of 220', self.work.said[0])

    def test_an_object_too_few(self):
        """Nothing hides what is missing: without object 63 the linker must complain."""
        files, _ = self.work.objects({})
        self.work.objects = lambda own: ([f for f in files if '063' not in f], [])
        self.addCleanup(delattr, self.work, 'objects')
        with self.assertRaisesRegex(Failed, 'unresolved external'):
            self.work.link()

    def test_only_in_build(self):
        with self.assertRaises(Failed):
            Linking(ROOT / 'docs')


class NameOrder(unittest.TestCase):
    def test_a_complete_object_needs_a_reason(self):
        found = {5: [(['a'], [], 'x')], 7: [(['b'], ['c'], 'x')] * 2}
        said, wrong = name_order.judge(found, {4, 5}, {})
        self.assertIn('2 complete objects, 1 of them', said[0])
        self.assertEqual(len(wrong), 1)
        self.assertIn('object 5 ', wrong[0])
        self.assertEqual(name_order.judge(found, {4, 5}, {5: 'known'})[1], [])
        self.assertEqual(len(name_order.judge(found, {4}, {7: 'not complete'})[1]), 1)
        self.assertEqual(name_order.judge({}, {4, 5}, {})[1], [])

    def test_what_turns_by_chance_is_a_notice(self):
        moved = lambda *names: {5: [(list(names), [], 'x'), ([], list(names), 'y')]}
        said, wrong = name_order.judge(moved('??_R2A@@8', '??_R4A@@6B@'), {5}, {})
        self.assertEqual(wrong, [])
        self.assertRegex(said[1], r'turns with any declaration: 5$')
        for found in (moved('??_R4A@@6B@', '?f@@YAXXZ'), moved('??_R0?AVA@@@8'), {5: [(['??_R4A@@6B@'], ['??_R4B@@6B@'], 'x')]}):
            self.assertEqual(len(name_order.judge(found, {5}, {})[1]), 1, found)


class Compare(unittest.TestCase):
    """The comparison must see every kind of difference; tried on changed copies of the original."""

    @classmethod
    def setUpClass(cls):
        cls.a = Image(game_dir() / EXE)
        cls.top = Path(tempfile.mkdtemp(prefix='test-', dir=ROOT / 'build'))
        cls.addClassCleanup(shutil.rmtree, cls.top, True)

    def changed(self, at, new):
        d = bytearray(self.a.data)
        d[at:at + len(new)] = new
        p = self.top / 'changed.exe'
        p.write_bytes(d)
        return Comparison(self.a, Image(p))

    def file_at(self, rva):
        s = self.a.section_of(rva)
        return s.raw + rva - s.rva

    def test_same(self):
        self.assertEqual(Comparison(self.a, self.a).code(), 0)

    def test_one_byte_in_each_section(self):
        for s in self.a.sections:
            with self.subTest(s.name):
                at = s.raw + min(s.vsize, s.rawsize) // 4
                if s.name == '.reloc':
                    at = s.raw + 9
                c = self.changed(at, bytes([self.a.data[at] ^ 1]))
                self.assertEqual((c.code(), c.real()), (1, [s.rva + at - s.raw]))
                self.assertEqual(c.functions() != [], s.name == '.text')

    def test_time_stamp_is_excused_but_told(self):
        pe = struct.unpack_from('<I', self.a.data, 0x3c)[0]
        c = self.changed(pe + 8, b'\1\2\3\4')
        self.assertEqual((c.code(), [k for k, _, _ in c.header]), (3, ['timestamp']))
        self.assertEqual(self.changed(self.file_at(self.a.dirs[0][0] + 4), b'\1\2\3\4').code(), 3)
        self.assertEqual(self.changed(self.file_at(self.a.dirs[0][0] + 8), b'\1\2\3\4').code(), 1)

    def test_symbols_and_names(self):
        n = self.a.symptr + 18 * 5 + 8
        c = self.changed(n, bytes([self.a.data[n] ^ 1]))
        self.assertTrue(c.symbols_lost and c.symbols_new and c.code() == 3)
        n = self.a.symptr + 18 * self.a.nsyms + 6
        c = self.changed(n, b'#')
        self.assertFalse(c.strings[3])


if __name__ == '__main__':
    unittest.main()
