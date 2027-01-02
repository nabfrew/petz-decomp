"""Tests of tools/slots.py: places on the stack are the same place only if they lie equally far from the
return address, whatever was pushed in between."""
import unittest

import slots
from original import original


def listing(*texts):
    return [(i, 1, t) for i, t in enumerate(texts)]


class Slots(unittest.TestCase):
    def test_pop_moves_the_place(self):
        # the end of BehaviorDescriptor::Similarity: the same text, another variable
        head = 'sub esp, 8', 'push ebx', 'mov eax, dword ptr [esp + 4]', 'mov dword ptr [esp + 8], eax'
        ours = listing(*head, 'mov eax, dword ptr [esp + 4]', 'pop ebx', 'add esp, 8', 'ret')
        theirs = listing(*head, 'pop ebx', 'mov eax, dword ptr [esp + 4]', 'add esp, 8', 'ret')
        lost, notes = slots.look(original(), ours, theirs)
        self.assertEqual(lost, [])
        self.assertTrue(any('loc-8' in n for n in notes) and any('loc-4' in n for n in notes), notes)

    def test_same_place_after_a_push(self):
        a = listing('push ecx', 'mov eax, dword ptr [esp + 8]', 'push esi', 'pop esi', 'pop ecx', 'ret 4')
        b = listing('push ecx', 'push esi', 'mov eax, dword ptr [esp + 0xc]', 'pop esi', 'pop ecx', 'ret 4')
        texts = lambda l: [t for _, _, t in slots.named(l, slots.heights(original(), l)[0]) if '[' in t]
        self.assertEqual(texts(a), ['mov eax, dword ptr [arg+4]'])
        self.assertEqual(texts(a), texts(b))

    def test_results_between_arguments(self):
        """f(a->GetOrigin().x, b->GetOrigin().x): each call takes the place for its result and no more, so the
        arguments already pushed stay (`DrawFilmstripImage`, the four calls before Rectangle)."""
        one = 'lea eax, [esp + 0x10]', 'push eax', 'mov ecx, esi', 'call dword ptr [edx + 0x14]', 'mov ecx, dword ptr [eax]', 'push ecx'
        l = listing('sub esp, 0x40', *one * 4, 'push 7', 'call dword ptr [{__imp__Rectangle@20}]', 'add esp, 0x40', 'ret')
        seen, bad = slots.heights(original(), l)
        self.assertEqual(bad, [])
        self.assertEqual([seen[1 + 6 * k] for k in range(4)], [-0x40, -0x44, -0x48, -0x4c])

    def test_wrong_height_is_said(self):
        self.assertTrue(slots.heights(original(), listing('push esi', 'ret'))[1])

    def test_search_ends_by_itself(self):
        # the returns cannot both be right, whatever the calls take
        l = listing(*('push eax', 'call dword ptr [eax]') * 30, 'je @0x3e', 'ret', 'push esi', 'ret')
        lost, _ = slots.look(original(), l, l, most=5000)
        self.assertEqual(sum('given up' in x for x in lost), 2, lost)
        self.assertFalse(any('given up' in x for x in slots.look(original(), l[:4], l[:4], most=5000)[0]))

    def test_function_against_itself(self):
        import funcdiff
        o = original()
        for name in ('?Similarity@BehaviorDescriptor@@QBEHABV1@@Z', '?AddGoal@GoalManager'):
            f = o.named[next(n for n in o.named if n.startswith(name))][0]
            lines = funcdiff.theirs(o, f)
            self.assertEqual(slots.look(o, lines, lines), ([], []))


if __name__ == '__main__':
    unittest.main()
