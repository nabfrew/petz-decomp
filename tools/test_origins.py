"""Tests of tools/origins.py and of what it needs from slots.py: where a value on the stack comes from."""
import unittest

import origins
import slots
from original import original


def listing(*texts):
    return [(i, 1, t) for i, t in enumerate(texts)]


TWO = ('sub esp, 8', 'push 1', 'call {?A@@YAHH@Z}', 'add esp, 4', 'mov dword ptr [esp], eax',
       'push 2', 'call {?A@@YAHH@Z}', 'add esp, 4', 'mov dword ptr [esp + 4], eax')
END = 'jl @0xd', 'mov dword ptr [{?g@@3HA}], 7', 'add esp, 8', 'xor eax, eax', 'ret'


class Origins(unittest.TestCase):
    def notes(self, a, b):
        return origins.compare(original(), listing(*a), listing(*b))

    def test_two_locals_exchanged(self):
        # gravity and weight in DoDefaultPhysics, found only by chance on 2027-01-02: jumps.py and touches.py are silent
        a = *TWO, 'mov ecx, dword ptr [esp]', 'cmp ecx, 0x32', *END
        b = *TWO, 'mov ecx, dword ptr [esp + 4]', 'cmp ecx, 0x32', *END
        self.assertEqual([n.split(':')[0] for n in self.notes(a, b)], ['ORIGIN   asked 50'])
        self.assertEqual(self.notes(a, a), [])

    def test_another_place_for_the_same(self):
        a = *TWO, 'mov ecx, dword ptr [esp]', 'cmp ecx, 0x32', *END
        b = *(t.replace('[esp]', '[S]').replace('[esp + 4]', '[esp]').replace('[S]', '[esp + 4]') for t in TWO), \
            'mov esi, dword ptr [esp + 4]', 'cmp esi, 0x32', *END
        self.assertEqual(self.notes(a, b), [])

    def test_function_against_itself(self):
        import funcdiff
        o = original()
        for name in ('?RunUpdate@Sprite_Crab@@', '?TestMate@@'):
            lines = funcdiff.theirs(o, o.named[next(n for n in o.named if n.startswith(name))][0])
            self.assertEqual(origins.compare(o, lines, lines), [], name)


class Heights(unittest.TestCase):
    def test_long_functions(self):
        # a frame that ends with mov esp, ebp; __chkstk; call esi; a table of a switch; calls through tables whose arguments nobody names
        import funcdiff
        o = original()
        for name in ('?DoDefaultPhysics@AlpoSprite@@', '?TestMate@@', '??0CShlGlobals@@QAE@', '?getToken@@', '?Execute@StateDropped@@'):
            lines = funcdiff.theirs(o, o.named[next(n for n in o.named if n.startswith(name))][0])
            self.assertEqual(slots.heights(o, lines, 1_000_000)[1], [], name)


if __name__ == '__main__':
    unittest.main()
