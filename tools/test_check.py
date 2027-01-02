"""The checker must pass on what is right and fail on deliberate mistakes.

    python tools/run_tests.py          these and all other checks, side by side
    python -m unittest discover -s tools -p test_check.py -v

Mistakes are made in two ways: in a copy of a source file that is then really compiled, and in the
object file as it was read, where one thing alone can be wrong and nothing else.
"""
import contextlib
import io
import json
import re
import os
import shutil
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import check
import compile as compiling
import progress
import store
from coff import REL32, DIR32, Object, Reloc
from compare import DIFFERS, FOREIGN, MATCHED, Comparison
from compile import Refused, build
from original import original
from pecoff import ROOT
from toolchain import toolchain

WAVE, STRUCT, LIBRARY, ONLY = 'Engine/Wave.cpp', 'Engine/XStruct.cpp', 'Engine/XLibraryList.cpp', 'Unknown/Obj196.cpp'
HOTC, STACK = 'Toyz/Sprite_HotC.cpp', 'Engine/XStack.cpp'
SOURCES = ROOT / 'src'


class Case(unittest.TestCase):
    """Works in a folder of its own: sources, headers and objects."""
    SHARED = True  # may an object made before from the very same source be taken? Not where it is the compiling itself that is tested

    @classmethod
    def setUpClass(cls):
        cls.o = original()
        (ROOT / 'build').mkdir(exist_ok=True)
        cls.top = Path(tempfile.mkdtemp(prefix='test-', dir=ROOT / 'build'))
        cls.addClassCleanup(shutil.rmtree, cls.top, True)
        shutil.copytree(ROOT / 'include', cls.top / 'include')
        if not cls.SHARED:
            p = mock.patch.object(store, 'FOLDER', None)
            p.start()
            cls.addClassCleanup(p.stop)
        for name, value in (('SRC', cls.top / 'src'), ('INCLUDE', cls.top / 'include'), ('BUILD', cls.top / 'build')):
            p = mock.patch.object(compiling, name, value)
            p.start()
            cls.addClassCleanup(p.stop)

    def put(self, rel, *changes):
        """A copy of a source file with changes [(old, new)]; each must fit exactly once."""
        text = (SOURCES / rel).read_text('utf-8')
        if rel == WAVE:  # one function is parked, one byte differs: the tests want only matched ones
            head, rest = text.split('\nint CWave::UnpackRiff()')
            text = head + '\nint CWave::ConvertToPCM()' + rest.split('\nint CWave::ConvertToPCM()')[1]
        if rel == LIBRARY:  # likewise: three functions are parked, the rest stays
            head, rest = text.split('\nXLibraryListSmall::~XLibraryListSmall()')
            text = head + '\nXLibraryListLarge::~' + rest.split('\nXLibraryListLarge::~')[1]
        for old, new in changes:
            self.assertEqual(text.count(old), 1, old)
            text = text.replace(old, new)
        p = self.top / 'src' / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text, 'utf-8', newline='\n')
        return p

    def compile(self, rel, *changes, **k):
        r = build(self.put(rel, *changes), **k)
        self.assertTrue(r.ok, r.output)
        return r

    def compare(self, rel, *changes, **k):
        return Comparison(self.o, self.compile(rel, *changes, **k).object, check.object_number(rel))

    def verdict(self, c, part):
        hits = [v for v in c.verdicts if part in v.name]
        self.assertEqual(len(hits), 1, part)
        return hits[0]

    def assertDiffers(self, v, *kinds, without=()):
        self.assertEqual(v.state, DIFFERS)
        have = {p.kind for p in v.problems}
        self.assertLessEqual(set(kinds), have, v.problems)
        self.assertFalse(have & set(without), v.problems)

    def main(self, module, *args):
        out = io.StringIO()
        with mock.patch.object(sys, 'argv', ['x', *map(str, args)]), contextlib.redirect_stdout(out):
            code = module.main()
        return code, out.getvalue()


class WrongSource(Case):
    """Real compilations of files with one mistake."""

    def test_right(self):
        """A whole file gives 0, the same with its last function taken out 3: the rest of the object is missing."""
        source = (SOURCES / STRUCT).read_text('utf-8')
        last = source[source.rindex('\nint CXRGBColor::GetPaletteIndex()'):]
        for rel, changes, missing in ((STRUCT, (), 0), (HOTC, (), 0), (STRUCT, [(last, '')], 1)):
            c = self.compare(rel, *changes)
            self.assertEqual([(v.name, v.problems) for v in c.verdicts if v.state != MATCHED], [])
            self.assertEqual(c.file_problems, [])
            self.assertEqual(len(c.missing), missing)
            self.assertEqual(check.exit_code(c), 3 if missing else 0)

    def test_filling_of_the_linker(self):
        """A thunk of a virtual destructor has no record of its length and no filling of its own."""
        c = self.compare(HOTC)
        name = '??_ESprite_HotC@@WDGEM@AEPAXI@Z'
        self.assertEqual(self.verdict(c, name).problems, [])
        f = c.c.by_name(name)
        for data, kind in ((f.data[:2] + b'\x4d' + f.data[3:], 'bytes'), (f.data + b'\x90', 'bytes'), (f.data[:-1], 'length')):
            with mock.patch.object(f.section, 'data', data), mock.patch.object(f, 'end', len(data)):
                self.assertDiffers(self.verdict(Comparison(self.o, c.c, 179), name), kind)

    def test_symbols_of_copies_thrown_away(self):
        """The object has inline functions of an earlier object too: the exe does not have their symbols."""
        c = self.compare(HOTC)
        self.assertTrue(any(t and t.obj != 179 for f, t in c.pairs))
        self.assertEqual(c.incomplete(self.o.owed_data(179)), [])
        label = next(y for y in c.c.symbols if y.name.startswith('$T'))
        with mock.patch.object(c.c, 'symbols', [y for y in c.c.symbols if y is not label]):
            self.assertTrue(any('static symbols' in x for x in c.incomplete(self.o.owed_data(179))))

    def test_changed_constant(self):
        c = self.compare(WAVE, ('< 12', '< 13'))
        self.assertDiffers(self.verdict(c, 'QuickCheckValid'), 'bytes', 'checksum')
        self.assertEqual(sum(v.state != MATCHED for v in c.verdicts), 1)
        self.assertEqual(check.exit_code(c), 1)

    def test_changed_text(self):
        c = self.compare(WAVE, ('"%s", text', '"%d", text'))
        self.assertDiffers(self.verdict(c, 'ShowError'), 'symbol')

    def test_wrong_symbol_with_equal_bytes(self):
        c = self.compare(STRUCT, ('theCosTable[angle + 128]', 'theOther[angle + 128]'),
                         ('theSinTable[angle + 128]', 'theCosTable[angle + 128]'), ('void Randomize()', 'extern long theOther[257];\nvoid Randomize()'))
        # the bytes and even the checksum are those of the original
        self.assertDiffers(self.verdict(c, 'NormalizeVector'), 'symbol', without=['bytes', 'checksum', 'length', 'addend'])
        self.assertEqual(check.exit_code(c), 1)

    def test_wrong_addend(self):
        c = self.compare(STRUCT, ('theSinTable[angle + 128]', 'theSinTable[angle + 127]'))
        self.assertDiffers(self.verdict(c, 'NormalizeVector'), 'addend', without=['bytes', 'length', 'symbol'])

    def test_swapped_order(self):
        text = (SOURCES / STRUCT).read_text('utf-8')
        a, b, c = (text.index(x) for x in ('void Randomize', 'int ReflectAngle', 'void NormalizeVector'))
        c = self.compare(STRUCT, (text[a:c], text[b:c] + text[a:b]))
        self.assertTrue(all(v.state == MATCHED for v in c.verdicts))
        self.assertEqual([p.kind for p in c.file_problems], ['order'])
        self.assertEqual(check.exit_code(c), 1)

    def test_missing_function(self):
        text = (SOURCES / STRUCT).read_text('utf-8')
        c = self.compare(STRUCT, (text[text.index('int ReflectAngle'):text.index('void NormalizeVector')], ''))
        self.assertIn('?ReflectAngle@@YAHH@Z', [v.name for v in c.missing])
        self.assertNotEqual(check.exit_code(c), 0)
        self.assertTrue(c.incomplete(self.o.owed_data(c.obj)))

    def test_missing_data_that_the_exe_gives_to_two(self):
        """The bounds leave s_DLLsToFree to 47 or 48; config/data_owners.csv says 48, whose source has it."""
        name, line = '?s_DLLsToFree@XLibraryList@@2V?$pfvector@PAUHINSTANCE__@@PBD@@A', 'HINSTANCE, const char *> XLibraryList::s_DLLsToFree;'
        def about(c, *table):
            return [x for x in c.incomplete(self.o.owed_data(c.obj, *table)) if name in x and 'data ' in x]
        c = self.compare(LIBRARY)
        self.assertEqual(about(c), [])
        self.assertEqual([r for r in self.o.owed_data(47) if r[6] == name], [])
        nobody = self.top / 'owners.csv'
        nobody.write_text('name,obj,reason\n', 'utf-8')
        self.assertRegex(about(c, nobody)[0], 'owner not decided, may be of any object from 47 to 48')
        self.assertEqual(len([r for r in self.o.owed_data(47, nobody) if r[6] == name]), 1)
        without = self.compare(LIBRARY, ('pfvector<' + line, ''))
        self.assertEqual(about(without), [f'data {name}: missing'])

    def test_nothing_undecided_is_passed_over(self):
        """An object that is whole but for the question whose a variable is does not count."""
        c = self.compare(STRUCT)
        self.assertEqual(c.incomplete(self.o.owed_data(66)), [])
        nobody = self.top / 'owners.csv'
        nobody.write_text('name,obj,reason\n', 'utf-8')
        self.assertTrue(all('owner not decided' in x for x in c.incomplete(self.o.owed_data(66, nobody))))
        self.assertTrue(c.incomplete(self.o.owed_data(66, nobody)))

    def test_parked_twice(self):
        table = self.top / 'parked.csv'
        rows = 'file,function,state,tried\na.cpp,f,open,x\na.cpp,g,open,x\n'
        table.write_text(rows, 'utf-8')
        self.assertEqual(len(progress.parked(table)), 2)
        table.write_text(rows + 'a.cpp,f,works,y\n', 'utf-8')
        with self.assertRaisesRegex(SystemExit, 'more than one line for f$'):
            progress.parked(table)

    def test_stale_rows(self):
        rows = [{'function': f} for f in ('matched', 'turns', 'parked')]
        self.assertEqual(progress.stale(rows, {'matched', 'turns', 'other'}, {'turns': (2,)}), ['matched'])

    def test_missing_in_a_complete_object(self):
        self.assertEqual(check.exit_code(self.compare(ONLY)), 0)
        h = self.top / 'include' / 'PetzCommon.h'
        old = h.read_text('utf-8')
        line = next(l for l in old.split('\n') if 'M_RAD_PER_DEG' in l)
        try:
            h.write_text(old.replace(line + '\n', ''), 'utf-8', newline='\n')
            c = self.compare(ONLY)
        finally:
            h.write_text(old, 'utf-8', newline='\n')
        self.assertNotEqual(check.exit_code(c), 0)
        self.assertTrue(c.missing)

    def test_function_that_does_not_belong(self):
        c = self.compare(WAVE, ('void CWave::Free()', 'int Added(int a) { return a * 3; }\n\nvoid CWave::Free()'))
        self.assertEqual(self.verdict(c, 'Added').state, FOREIGN)
        self.assertEqual(check.exit_code(c), 1)

    def test_function_of_another_object(self):
        c = self.compare(WAVE, ('void CWave::Free()', 'int ReflectAngle(int angle)\n{\n\tif (angle > 0)\n\t\treturn 128 - angle;'
                                '\n\treturn -128 - angle;\n}\n\nvoid CWave::Free()'))
        self.assertEqual(self.verdict(c, 'ReflectAngle').problems[0].kind, 'wrong object')

    def test_inline_instead_of_ordinary(self):
        c = self.compare(STRUCT, ('int ReflectAngle(int angle)\n', 'inline int ReflectAngle(int angle)\n'),
                         ('int rand2(', 'int (*user)(int) = ReflectAngle;\nint rand2('))
        self.assertDiffers(self.verdict(c, 'ReflectAngle@@'), 'kind of function', without=['bytes', 'checksum'])

    def test_static_instead_of_ordinary(self):
        h = self.top / 'include' / 'XStruct.h'
        old = h.read_text('utf-8')
        try:
            h.write_text(old.replace('int ReflectAngle', 'static int ReflectAngle'), 'utf-8', newline='\n')
            c = self.compare(STRUCT, ('int rand2(', 'int (*user)(int) = ReflectAngle;\nint rand2('))
        finally:
            h.write_text(old, 'utf-8', newline='\n')
        self.assertDiffers(self.verdict(c, 'ReflectAngle@@'), 'static', without=['bytes', 'checksum'])

    def test_no_exceptions(self):
        r = build(self.put(LIBRARY), ['/GX-'])
        c = Comparison(self.o, r.object, check.object_number(LIBRARY))
        self.assertDiffers(self.verdict(c, '??1XLibraryListLarge'), 'exceptions')

    def test_other_flags(self):
        r = build(self.put(WAVE), ['/O1'])
        c = Comparison(self.o, r.object, check.object_number(WAVE))
        self.assertTrue(any(v.state == DIFFERS for v in c.verdicts))

    def test_not_compiled(self):
        p = self.put(WAVE, ('void CWave::Free()', 'void CWave::Fre()'))
        code, out = self.main(check, p)
        self.assertEqual(code, 2)
        self.assertIn('NOT COMPILED', out)


class Cheating(Case):
    """Assembler and raw bytes."""

    def refused(self, *changes, extra=()):
        with self.assertRaises(Refused):
            build(self.put(STRUCT, *changes), extra)

    def test_words(self):
        for body in ('__asm { nop }', '_asm nop', '__asm _emit 0x90', '__asm __emit 0x90', '__as\\\nm nop', '__as??/\nm nop',
                     '/* */__asm/**/nop'):
            with self.subTest(body):
                self.refused(('	srand(', f'	{body}\n	srand('))
        for line in ('#define GLUE(a, b) a##b\n#define X GLUE(__a, sm) nop', '#define X _asm nop', '__declspec(naked) void f() {}',
                     '#pragma code_seg(".mine")', '__declspec( allocate(".text") ) int x;'):
            with self.subTest(line):
                self.refused(('void Randomize()', f'{line}\nvoid Randomize()'))

    def test_in_a_header(self):
        (self.top / 'include' / 'cheat.h').write_text('#define NOP __asm nop\n')
        self.refused(('#include "XStruct.h"', '#include "XStruct.h"\n#include "cheat.h"'))
        self.refused(('#include "XStruct.h"', '#include "XStruct.h"\n#define H "cheat.h"\n#include H'))

    def test_by_flags(self):
        self.refused(extra=['/DX=__asm'])
        self.refused(extra=['/FIcheat.h'])

    def test_words_in_comments_are_allowed(self):
        r = self.compile(STRUCT, ('	srand(', '	// not __asm, nor "_emit"\n	/* __emit */ srand('))
        self.assertTrue(r.ok)

    def test_said_by_the_command(self):
        code, out = self.main(check, self.put(STRUCT, ('	srand(', '	__asm nop\n	srand(')))
        self.assertEqual(code, 2)
        self.assertIn('REFUSED', out)

    def test_bytes_among_the_code(self):
        for line in ('#pragma const_seg(".text")\nextern const unsigned char raw[] = { 0x90, 0xc3 };\n#pragma const_seg()',
                     '#pragma data_seg(".text")\nunsigned char raw[] = { 0x90, 0xc3 };\n#pragma data_seg()'):
            with self.subTest(line):
                r = build(self.put(STRUCT, ('void Randomize()', f'{line}\nvoid Randomize()')))
                c = r.ok and Comparison(self.o, r.object, check.object_number(STRUCT))
                self.assertTrue(not r.ok or any(p.kind == 'data in code' for p in c.file_problems) and check.exit_code(c) == 1)

    def test_bytes_instead_of_a_function(self):
        text = (SOURCES / STRUCT).read_text('utf-8')
        f = text[text.index('int ReflectAngle'):text.index('void NormalizeVector')]
        c = self.compare(STRUCT, (f, 'extern "C" const unsigned char raw[] = { 0x8b, 0x4c, 0x24, 0x04, 0xb8, 0x80 };\n'))
        self.assertIn('?ReflectAngle@@YAHH@Z', [v.name for v in c.missing])


class WrongObject(Case):
    """One thing wrong in the object as it was read, everything else right."""

    def fresh(self, rel):
        data = self.compile(rel).path.read_bytes()
        return Object(data), check.object_number(rel)

    def state(self, obj, n, name):
        c = Comparison(self.o, obj, n)
        return next(v for v in c.verdicts if v.name == name)

    def test_every_byte(self):
        for rel in (WAVE, LIBRARY, STRUCT):
            obj, n = self.fresh(rel)
            for f in obj.functions:
                s, good = f.section, f.section.data
                own = {a + k for a in s.reloc_at for k in range(4)}
                for i in range(f.start, f.end, 1 if f.end - f.start < 40 else 7):
                    s.data = good[:i] + bytes([good[i] ^ 1]) + good[i + 1:]
                    v = Comparison._function(self.shell(obj, n), f, self.twin(obj, n, f))
                    self.assertEqual(v.state, DIFFERS, (f.name, i))
                    # seen without the checksum, too
                    self.assertTrue({p.kind for p in v.problems} - {'checksum'}, (f.name, i, i in own))
                s.data = good

    def shell(self, obj, n):
        if getattr(self, '_for', None) is not obj:
            self._for, self._shell = obj, Comparison(self.o, obj, n)
        return self._shell

    def twin(self, obj, n, f):
        return next(t for g, t in self.shell(obj, n).pairs if g is f)

    def test_every_relocation(self):
        for rel in (WAVE, LIBRARY, STRUCT):
            obj, n = self.fresh(rel)
            other = next(y for y in obj.symbols if y.name.startswith('__imp__') or y.name == '??3@YAXPAX@Z')
            for f in obj.functions:
                s, good = f.section, list(f.section.relocs)
                for k, r in enumerate(good):
                    wrong = [Reloc(r.offset, REL32 if r.type == DIR32 else DIR32, r.symbol)]
                    if r.symbol is not other:
                        wrong.append(Reloc(r.offset, r.type, other))
                    for w in wrong:
                        s.relocs = good[:k] + [w] + good[k + 1:]
                        v = Comparison._function(self.shell(obj, n), f, self.twin(obj, n, f))
                        self.assertEqual(v.state, DIFFERS, (f.name, r, w))
                        self.assertNotIn('checksum', [p.kind for p in v.problems])
                    s.relocs = good[:k] + good[k + 1:]  # one left out
                    self.assertDiffers(Comparison._function(self.shell(obj, n), f, self.twin(obj, n, f)), 'relocation places')
                s.relocs = good

    def test_exception_part(self):
        obj, n = self.fresh(LIBRARY)
        self.assertGreaterEqual(len(obj.funclets), 2)
        for s in obj.funclets.values():
            good = s.data
            s.data = good[:2] + bytes([good[2] ^ 4]) + good[3:]
            self.assertTrue(any(v.state == DIFFERS for v in Comparison(self.o, obj, n).verdicts))
            s.data = good
        for s in obj.sections:  # the tables that the exception part points to
            if s.name == '.xdata$x':
                good = s.data
                s.data = good[:4] + bytes([good[4] ^ 1]) + good[5:]
                self.assertTrue(any('exception table' in [p.kind for p in v.problems] for v in Comparison(self.o, obj, n).verdicts))
                s.data = good

    def test_data(self):
        obj, n = self.fresh(ONLY)
        self.assertEqual(Comparison(self.o, obj, n).incomplete(self.o.owed_data(n)), [])
        for s in obj.sections:
            if s.name in ('.rdata', '.CRT$XCU'):
                good, relocs = s.data, s.relocs
                s.data = good[:1] + bytes([good[1] ^ 1]) + good[2:]
                self.assertTrue(Comparison(self.o, obj, n).incomplete(self.o.owed_data(n)), s.name)
                s.data = good

    def test_order_of_initialisers(self):
        obj, n = self.fresh(ONLY)
        obj.functions[0], obj.functions[1] = obj.functions[1], obj.functions[0]
        self.assertTrue(Comparison(self.o, obj, n).incomplete(self.o.owed_data(n)))


class WrongCompiler(Case):
    def test_right_one_is_named(self):
        code, out = self.main(check, self.put(WAVE))
        self.assertIn('build 8447 (Service Pack 3)', out.split('\n')[0])
        self.assertNotIn('NOT THE COMPILER', out)
        self.assertTrue(toolchain().right)

    def test_other_one_is_named(self):
        code, out = self.main(check, self.put(WAVE), '--build', 8168)
        self.assertIn('build 8168', out)
        self.assertIn('NOT THE COMPILER OF THE GAME', out)

    def test_never_silently(self):
        old = toolchain(8168).folder
        with mock.patch.dict(os.environ, PETZ_TOOLCHAIN=str(old)):
            self.assertFalse(toolchain().right)
            code, out = self.main(progress)
        self.assertEqual(code, 2)
        self.assertNotIn('of 1,494,992', out)

    def test_never_counted(self):
        self.put(WAVE)
        code, out = self.main(progress, '--build', 8168, '--save', self.top / 'saved')
        self.assertIn('do not count', out)
        self.assertFalse((self.top / 'saved').exists())

    def test_stamp_of_the_object(self):
        r = self.compile(WAVE)
        for product, number in ((11, 8168), (10, 8447), (11, 9782), (0, 0)):
            r.object.product, r.object.build = product, number
            p = progress.Progress(self.o, [r])
            self.assertEqual((p.bytes, len(p.failed)), (0, 1))
            with mock.patch.object(check, 'build', return_value=r):
                self.assertEqual(self.main(check, self.put(WAVE))[0], 2)

    def test_mixed_folder(self):
        # the right number, but one program is another one
        t = toolchain()
        with mock.patch('toolchain.judge', side_effect=lambda n, p: ('bad', '', '', '', 'test') if n == 'c1xx.dll' else ('ok', '', '', '', '')):
            self.assertFalse(type(t)(t.folder).right)


class CacheAndProgress(Case):
    SHARED = False

    def test_cache(self):
        own = '#include "Wave.h"\n', '#include "Wave.h"\n// only test_cache\n'  # no other test has compiled this text
        first = self.compile(WAVE, own)
        self.assertFalse(first.cached)
        self.assertTrue(self.compile(WAVE, own).cached)
        self.assertFalse(self.compile(WAVE, own, fresh=True).cached)
        self.assertFalse(build(self.put(WAVE, own), ['/Oy-']).cached)
        self.assertFalse(self.compile(WAVE, own).cached)
        r = self.compile(WAVE, own)
        self.assertTrue(r.cached)
        data = bytearray(r.path.read_bytes())  # an object changed by hand
        data[len(data) // 2] ^= 1
        r.path.write_bytes(data)
        self.assertFalse(self.compile(WAVE, own).cached)

    def test_changed_header(self):
        self.compile(WAVE)
        h = self.top / 'include' / 'Wave.h'
        old = h.read_text('utf-8')
        h.write_text(old + '\n// changed\n', 'utf-8')
        try:
            self.assertFalse(self.compile(WAVE).cached)
        finally:
            h.write_text(old, 'utf-8', newline='\n')

    def test_failed_leaves_nothing(self):
        r = self.compile(WAVE)
        self.assertFalse(build(self.put(WAVE, ('void CWave::Free()', 'void CWave::Fre()'))).ok)
        self.assertFalse(r.path.exists())

    def test_numbers(self):
        a, b = self.compile(WAVE), self.compile(ONLY)
        p = progress.Progress(self.o, [a, b])
        self.assertEqual(p.complete, [196])
        self.assertEqual(p.bytes, sum(f.record.aux.length for f in p.recorded))
        self.assertEqual(len({f.rva for f in p.matched}), len(p.matched))
        self.assertEqual(len(p.matched), len(p.recorded) + len(p.unrecorded))
        twice = progress.Progress(self.o, [a, a])  # nothing counts twice
        self.assertEqual(twice.bytes, progress.Progress(self.o, [a]).bytes)
        self.assertTrue(twice.failed)

    # cprintf is inline and in objects 4 (Wave) and 37 or later (XStack): the linker kept Wave's.
    def with_other_body(self, rel):
        """The file compiled with another body of cprintf in the header."""
        h = self.top / 'include' / 'PetzCommon.h'
        was = h.read_text('utf-8')
        old = 'inline void cprintf(unsigned long, const char *, ...) {}'
        self.assertEqual(was.count(old), 1)
        h.write_text(was.replace(old, old[:-1] + ' rand(); }'), 'utf-8', newline='\n')
        try:
            return self.compile(rel)
        finally:
            h.write_text(was, 'utf-8', newline='\n')

    def counted(self, *results):
        p = progress.Progress(self.o, list(results))
        self.assertFalse(p.failed)
        return p, any('cprintf' in f.name for f in p.matched)

    def test_later_copy_that_differs(self):
        owner, later = self.compile(WAVE), self.with_other_body(STACK)
        for order in ((owner, later), (later, owner)):
            p, counts = self.counted(*order)
            self.assertTrue(counts)
            self.assertEqual([(x, y) for _, x, y in p.warnings], [(WAVE, STACK)])
            self.assertFalse(p.conflicts)
        self.assertEqual(p.keys, self.counted(owner, self.compile(STACK))[0].keys)
        self.assertFalse(self.counted(owner, self.compile(STACK))[0].warnings)

    def test_owner_that_differs_blocks(self):
        p, counts = self.counted(self.with_other_body(WAVE), self.compile(STACK))
        self.assertFalse(counts)
        self.assertEqual([(x, y) for _, x, y in p.conflicts], [(STACK, WAVE)])
        self.assertFalse(p.warnings)

    def test_later_copy_alone_never_counts_if_it_differs(self):
        p, counts = self.counted(self.with_other_body(STACK))
        self.assertFalse(counts)
        self.assertFalse(p.warnings)

    def test_row_of_a_matched_function(self):
        r = [self.compile(WAVE)]
        name = next(f.name for f in progress.Progress(self.o, r).recorded if 'QuickCheckValid' in f.name)
        rows = [{'function': n, 'state': 'works'} for n in (name, '?NotHere@@YAXXZ')]
        with mock.patch.object(progress, 'compile_all', lambda *a: r), mock.patch.object(progress, 'parked', lambda: rows):
            code, out = self.main(progress)
            self.assertEqual(code, 1)
            self.assertEqual([x.split()[-1] for x in out.split('\n') if 'STALE ROW' in x], [name])
            with mock.patch.dict(progress.names.ALLOWED, {name: (4, 'names')}), mock.patch.object(progress.names, 'table', lambda: {name: (4, 'names')}):
                self.assertEqual(self.main(progress)[0], 0)

    def test_warning_is_always_shown(self):
        r = [self.compile(WAVE), self.with_other_body(STACK)]
        with mock.patch.object(progress, 'compile_all', lambda *a: r):
            code, out = self.main(progress)
            self.assertEqual(code, 0)
            self.assertRegex(out, r'warning +1 later copies')
            self.assertNotIn('LATER COPY DIFFERS', out)
            self.assertRegex(self.main(progress, '--later')[1], r'LATER COPY DIFFERS: .*cprintf')
        r[1] = self.compile(STACK)
        with mock.patch.object(progress, 'compile_all', lambda *a: r):
            self.assertRegex(self.main(progress)[1], r'warning +0 later copies')

    def test_lost(self):
        for rel in (WAVE, STRUCT):
            self.put(rel)
        saved = self.top / 'saved.json'
        self.assertEqual(self.main(progress, '--save', saved)[0], 0)
        self.assertEqual(self.main(progress, '--against', saved)[0], 0)
        self.put(WAVE, ('< 12', '< 13'))
        code, out = self.main(progress, '--against', saved)
        self.assertEqual(code, 1)
        self.assertRegex(out, r'LOST .*QuickCheckValid')
        self.assertGreater(len(json.loads(saved.read_text())['functions']), 20)
        for p in (self.top / 'src').rglob('*.cpp'):
            p.unlink()

    def test_a_worse_order_is_a_notice(self):
        from compare import out_of_place
        for places, n in (([], 0), ([1, 2, 3], 0), ([2, 1, 3], 1), ([3, 1, 2], 1), ([3, 2, 1], 2), ([1, 5, 2, 3, 4], 1)):
            self.assertEqual(out_of_place(places), n, places)
        text = (SOURCES / STRUCT).read_text('utf-8')
        first, second = re.findall(r'^\w[^\n;]*\)\n\{\n.*?^\}\n', text, re.M | re.S)[:2]
        saved, turned = self.top / 'saved.json', self.top / 'turned.json'
        self.put(STRUCT)
        self.assertEqual(self.main(progress, '--save', saved)[0], 0)
        self.assertNotIn('worse order', self.main(progress, '--against', saved)[1])
        self.put(STRUCT, (first, '@'), (second, first), ('@', second))
        code, out = self.main(progress, '--against', saved, '--save', turned)
        self.assertRegex(out, r': 0 lost')
        self.assertRegex(out, r'notice, functions in a worse order: object 66: 1 out of place, before 0')
        self.put(STRUCT)  # better is not worth a notice
        code, out = self.main(progress, '--against', turned)
        self.assertEqual(code, 0)
        self.assertNotIn('worse order', out)
        was = json.loads(saved.read_text())
        del was['out_of_place']
        saved.write_text(json.dumps(was))  # as an older version saved it
        code, out = self.main(progress, '--against', saved)
        self.assertEqual(code, 0)
        self.assertIn('order of the functions not known', out)
        (self.top / 'src' / STRUCT).unlink()

    def test_an_object_no_longer_complete_is_a_loss(self):
        self.put(STRUCT)
        saved = self.top / 'saved.json'
        self.assertEqual(self.main(progress, '--save', saved)[0], 0)
        before = json.loads(saved.read_text())
        saved.write_text(json.dumps({'functions': before['functions'], 'objects': [18]}))  # no function lost
        code, out = self.main(progress, '--against', saved)
        self.assertEqual(code, 1)
        self.assertRegex(out, r': 0 lost, 1 objects no longer complete')
        self.assertRegex(out, r'NO LONGER COMPLETE: object 18')
        saved.write_text(json.dumps(before['functions']))  # the old form is read, and says what it cannot tell
        code, out = self.main(progress, '--against', saved)
        self.assertEqual(code, 0)
        self.assertIn('objects not known', out)
        (self.top / 'src' / STRUCT).unlink()

    def test_a_refused_file_does_not_count(self):
        self.put(STRUCT, ('	srand(', '	__asm nop\n	srand('))
        code, out = self.main(progress)
        self.assertEqual(code, 1)
        self.assertIn('REFUSED', out)
        (self.top / 'src' / STRUCT).unlink()

    def test_no_such_file(self):
        self.assertEqual(self.main(check, 'src/Engine/Nothing.cpp')[0], 2)


if __name__ == '__main__':
    unittest.main()
