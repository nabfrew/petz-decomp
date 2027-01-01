"""Checks of make_behaviour.py: the headers are what the map gives, a class that does not fit is refused,
and the compiler makes from the headers the vtables of the exe for every goal, plan and state."""
import collections
import re
import unittest
from unittest import mock

import make_behaviour
from classes import rows
from coff import Object
from compile import ALWAYS, INCLUDE, flags
from pecoff import ROOT
from toolchain import toolchain


class Headers(unittest.TestCase):
    def test_same_as_the_map(self):
        families = make_behaviour.families()
        self.assertEqual({b: len(v) for b, v in families.items()}, {'Goal': 109, 'Plan': 111, 'State': 85})
        for base, classes in families.items():
            path = ROOT / 'include' / make_behaviour.BASES[base][0]
            self.assertEqual(path.read_text(encoding='utf-8'), make_behaviour.text(base, classes), path.name)

    def test_what_does_not_fit_is_refused(self):
        true = make_behaviour.table

        def changed(name, change):
            return lambda n: [change(dict(r)) for r in true(n)] if n == name else true(n)

        def bigger(r):
            return {**r, 'size': '48'} if r['class'] == 'GoalEat' else r

        def renamed(r):
            return {**r, 'name': r['name'].replace('?Execute@', '?Excute@')} if r['class'] == 'StateHeld' else r

        for name, change in (('classes.csv', bigger), ('functions.csv', renamed)):
            with mock.patch.object(make_behaviour, 'table', changed(name, change)), self.assertRaises(SystemExit):
                make_behaviour.families()
        with mock.patch.dict(make_behaviour.OWN, clear=True), self.assertRaises(SystemExit):
            make_behaviour.families()

    def test_vtables(self):
        classes = [c for v in make_behaviour.families().values() for _, _, c in v]
        out = ROOT / 'build' / 'headers'
        out.mkdir(parents=True, exist_ok=True)
        cpp, obj = out / 'behaviour.cpp', out / 'behaviour.obj'
        obj.unlink(missing_ok=True)
        cpp.write_text('#include "PetzCommon.h"\n#include "XStruct.h"\n#include "Sprites.h"\n#include "Goals.h"\n'
                       '#include "Plans.h"\n#include "States.h"\n' +
                       ''.join(f'{c}::{c}() {{}}\n' for c in classes), encoding='latin1')
        code, text = toolchain().run('cl.exe', [*ALWAYS, *flags('Behavior/SBehaviorRegistry.cpp'), f'/I{INCLUDE}',
                                                f'/Fd{out / "behaviour.pdb"}', f'/Fp{out / "behaviour.pch"}',
                                                f'/Fo{obj}', cpp], cwd=out)
        self.assertEqual(code, 0, text)
        theirs = collections.defaultdict(dict)
        own = set(classes)
        size = {}
        for r in rows('slots'):
            if r['class'] in own:
                if r['slot'] == 'all':
                    size[r['class']] = int(r['what'])
                else:
                    theirs[r['class']][r['slot']] = r['name']
        dtor = lambda n: re.sub(r'^\?\?_[EG]', '??_G', n)
        seen = set()
        for s in Object(obj.read_bytes()).sections:
            for y in s.symbols:
                cls = y.name[4:].split('@@')[0]
                if not y.name.startswith('??_7') or cls not in own:
                    continue
                ours = [dtor(s.reloc_at[a].symbol.name) for a in range(y.value, len(s.data), 4)]
                want = [dtor(theirs[cls][str(i)]) for i in range(size[cls])]
                self.assertEqual(ours, want, cls)
                seen.add(cls)
        self.assertEqual(seen, own)


if __name__ == '__main__':
    unittest.main()
