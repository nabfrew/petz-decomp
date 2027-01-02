"""Tests of tools/origins.py and of what it needs from slots.py: where a value on the stack comes from."""
import unittest

import jumps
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

    def test_a_statement_jumped_over(self):
        # RunClicks of both closets until 2027-01-02: m_waits.SetZero() only if the first piece had moved
        head = 'cmp dword ptr [ecx + 0x8a4], edx', 'je @{}', 'mov dword ptr [ecx + 0x20], 1', 'mov dword ptr [ecx + 0x30], 1', 'inc dword ptr [ecx + 0x86c]', 'ret'
        a, b = ([t.format(n) for t in head] for n in (4, 3))
        self.assertEqual([n.split(':')[0] for n in self.notes(a, b)], ['WAY      a jump leads to'])
        self.assertEqual(self.notes(b, b), [])

    def test_the_mistakes_in_the_closets(self):
        import funcdiff
        o = original()
        for name, at, old, new in (('?Draw@Sprite_TClo@@', 0x2d9, '0x34', '0x3c'), ('?RunClicks@Sprite_TClo@@', 0x45c, '0x491', '0x4a1')):
            lines = funcdiff.theirs(o, o.named[next(n for n in o.named if n.startswith(name))][0])
            self.assertIn(old, next(t for a, _, t in lines if a == at))
            self.assertTrue(origins.compare(o, [(a, n, t.replace(old, new) if a == at else t) for a, n, t in lines], lines), name)

    def test_two_flags_exchanged(self):
        flag = lambda f, s: [f'mov byte ptr [esp + {s}], 0', f'cmp dword ptr [ecx + {f}], 5', 'jne @{}', f'mov byte ptr [esp + {s}], 1']
        def whole(s):
            t = ['sub esp, 8', *flag(0x10, 1), *flag(0x20, 2), f'mov al, byte ptr [esp + {s}]', 'test al, al', 'je @13', 'mov dword ptr [ecx + 0x40], 7', 'add esp, 8', 'ret']
            return [x.format(i + 2) for i, x in enumerate(t)]
        self.assertTrue([n for n in self.notes(whole(1), whole(2)) if n.startswith('ORIGIN   asked')])
        self.assertEqual(self.notes(whole(1), whole(1)), [])

    def test_rectangle_moved_by_a_call_or_in_place(self):
        fill = 'sub esp, 0x10', *(f'mov eax, dword ptr [ecx + {0x10 + n}]|mov dword ptr [esp + {n}], eax' for n in (0, 4, 8, 12))
        fill = [x for t in fill for x in t.split('|')]
        end = 'mov eax, dword ptr [esp + 4]', 'cmp eax, dword ptr [esp + 0xc]', 'setl al', 'add esp, 0x10', 'ret 4'
        move = '??Y?$XTRect@HJ@@QAEAAU0@ABU?$XTPoint@H@@@Z'
        self.assertEqual(origins.alike(listing('call {' + move + '}'), listing('ret')), {move})
        self.assertEqual(origins.alike(listing('call {' + move + '}'), listing('call {' + move + '}')), set())
        ask = lambda lines: dict(origins.summary(origins.Origins(original(), listing(*lines), {move})))['asked']
        called = ask([*fill, 'mov eax, dword ptr [esp + 0x14]', 'push eax', 'lea ecx, [esp + 4]', 'call {' + move + '}', *end])
        inside = ask([*fill, 'mov edx, dword ptr [esp + 0x14]', 'mov eax, dword ptr [edx + 4]', 'add dword ptr [esp + 4], eax', 'add dword ptr [esp + 0xc], eax', *end])
        self.assertEqual(set(called), set(inside))

    def test_nothing_given_back(self):
        for name, gives in (('?RunClicks@Sprite_TClo@@UAEXXZ', False), ('??1PetzInternals@@QAE@XZ', False), ('?GetHoardSize@PetSprite@@QAEHXZ', True), ('_WinMain@16', True)):
            self.assertEqual(origins.gives_back(name), gives, name)

    def test_place_for_the_result_of_a_virtual_function(self):
        self.assertEqual([t is not None for n, t in origins.at_slot()[0x3e4]], [True])      # ProjectPointGivenRotation
        self.assertEqual(origins.virtual('call dword ptr [edx + 0x3e4]'), 0x3e4)
        self.assertIsNone(origins.virtual('call dword ptr [esp + 0x3e4]'))

    def test_what_one_side_alone_has(self):
        line = 'ORIGIN   argument 0 of f: {[arg4+0x8], g(1, 2).0} (at 178) | original {[arg4+0x4], [arg4+0x8], g(1, 2).0} (at 15b 178)'
        self.assertEqual(origins.one_sided(line), [('original', '[arg4+0x4]')])
        self.assertEqual(origins.one_sided('WAY      a jump leads to: nothing (at 1) | original a call (at 2)'), [])

    def test_a_row_needs_the_mark(self):
        a = *TWO, 'mov ecx, dword ptr [esp]', 'cmp ecx, 0x32', *END
        b = *TWO, 'mov ecx, dword ptr [esp + 4]', 'cmp ecx, 0x32', *END
        result = origins.verdict(original(), listing(*a), listing(*b))
        row = {'file': 'a.cpp', 'function': 'f', 'state': 'works', 'tried': 'x. jumps read 123456'}
        wrong = lambda tried: jumps.wrong_rows([{**row, 'tried': tried}], {('a.cpp', 'f'): result}, 'origins')
        mark = jumps.mark(result[1], 'origins')
        self.assertEqual(len(wrong(row['tried'])), 1)
        self.assertEqual(len(wrong(row['tried'] + '. origins read 000000')), 1)
        self.assertEqual(wrong(row['tried'] + '. ' + mark), [])
        self.assertEqual(jumps.mark([n.replace('(at a', '(at b') for n in result[1]], 'origins'), mark)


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
