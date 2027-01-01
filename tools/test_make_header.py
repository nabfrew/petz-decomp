"""Checks of make_header.py, and of the headers written with it: the vtables that the compiler makes from them
are those of the exe."""
import collections
import re
import unittest

from classes import rows
from coff import Object
from compile import ALWAYS, INCLUDE, flags
from make_header import Maker, Spec, named
from pecoff import ROOT
from toolchain import toolchain

# classes with a constructor that is not inline: with it given, the compiler writes their vtables
CLASSES = 'XSound XSprite ScriptSprite Host AlpoSprite PetSprite CursorSprite ToySprite MouseSprite'.split()


class Generated(unittest.TestCase):
    def test_a_class(self):
        spec = Spec('body Match(EMatch) [match] :: m_match = match;\nbody Test(AlpoSprite *, int) const :: return true;\n'
                    'drop ScreenAlpo(AlpoSprite *) const\nfield 0xc 4 EMatch m_match // kind')
        m = Maker()
        t = m.text('Match', spec)
        order = [t.index(x) for x in ('class Match : public XSmartObject {', '*Clone(', ' Test(', 'EMatch m_match;')]
        self.assertEqual(order, sorted(order))
        self.assertIn('Match(EMatch match) { m_match = match; }', t)
        self.assertIn('// 0x000c  kind', t)
        self.assertNotIn('ScreenAlpo', t)
        self.assertEqual(m.types['EMatch'], 'enum')
        self.assertIn('NO BODY', m.text('Match'))

    def test_wrong_specs_are_refused(self):
        m = Maker()
        for t in ('body Tset() :: return true;', 'field 0xc 4 int m_a\nfield 0xe 4 int m_b'):
            with self.assertRaises(ValueError):
                m.text('Match', Spec(t))
        with self.assertRaises(ValueError):
            Spec('fild 0xc 4 int m_a')
        with self.assertRaises(ValueError):
            named('void F(int, int)', ['a'])


class Headers(unittest.TestCase):
    def test_vtables(self):
        out = ROOT / 'build' / 'headers'
        out.mkdir(parents=True, exist_ok=True)
        cpp, obj = out / 'vtables.cpp', out / 'vtables.obj'
        obj.unlink(missing_ok=True)
        cpp.write_text('#include "PetzCommon.h"\n#include "XStruct.h"\n#include "Sprites.h"\n#include "Match.h"\n' +
                       ''.join(f'{c}::{c}() {{}}\n' for c in CLASSES), encoding='latin1')
        code, text = toolchain().run('cl.exe', [*ALWAYS, *flags('Behavior/Goals.cpp'), f'/I{INCLUDE}', f'/Fd{out / "vtables.pdb"}',
                                                f'/Fp{out / "vtables.pch"}', f'/Fo{obj}', cpp], cwd=out)
        self.assertEqual(code, 0, text)
        theirs, size = collections.defaultdict(dict), {}
        for r in rows('slots'):
            at = r['class'], r['vtable']
            if r['slot'] == 'all':
                size[at] = int(r['what'])
            elif not r['pure']:
                theirs[at][int(r['slot'])] = r['name']
        dtor = lambda n: re.sub(r'^\?\?_[EG]', '??_G', n)
        seen, bad = set(), []
        for s in Object(obj.read_bytes()).sections:
            for y in s.symbols:
                if not y.name.startswith('??_7') or '?$' in y.name:
                    continue
                cls = y.name[4:].split('@@')[0]
                ours = [s.reloc_at[a].symbol.name for a in range(y.value, len(s.data), 4)]
                near = [[i for i, n in t.items() if n and ours[i] != '__purecall' and dtor(n) != dtor(ours[i])]
                        for at, t in theirs.items() if at[0] == cls and size.get(at) == len(ours)]
                if near and min(near, key=len):
                    bad.append((y.name, min(near, key=len)))
                seen |= {cls} if near else set()
        self.assertEqual(bad, [])
        self.assertLessEqual(set(CLASSES) | {'CharacterSprite', 'BannerAble'}, seen)


if __name__ == '__main__':
    unittest.main()
