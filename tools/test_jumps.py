"""Tests of tools/jumps.py: a question is the same only if it asks the same of the same things and the same follows."""
import unittest

import funcdiff
import jumps
from original import original


def listing(*texts):
    return [(i, 1, t) for i, t in enumerate(texts)]


def words(result):
    return {n.split()[0] for n in result[1] if not n.startswith(' ')}


class Jumps(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.o = original()

    def lines(self, start):
        return funcdiff.theirs(self.o, self.o.named[next(n for n in self.o.named if n.startswith(start))][0])

    def compare(self, a, b):
        return jumps.compare(self.o, listing(*a), listing(*b))

    def test_function_against_itself(self):
        for name in ('?RunClicks@AlpoSprite@@', '?Do2DPhysics@AlpoSprite@@', '?UpdateFudgers@ScriptSprite@@', '?Execute@PlanPlayFetch@@'):
            r = jumps.compare(self.o, self.lines(name), self.lines(name))
            self.assertEqual((r[0], r[1]), ('same', []), name)
            self.assertEqual(r[2], r[3])

    def test_the_mistake_in_RunClicks(self):
        # as the source had it in 663fb83: == where the original has !=, parked as "works"
        theirs = self.lines('?RunClicks@AlpoSprite@@')
        ours = [(at, n, t.replace('je', 'jne') if at == 0x201 else t) for at, n, t in theirs]
        self.assertNotEqual(ours, theirs)
        r = jumps.compare(self.o, ours, theirs)
        self.assertEqual(words(r), {'TURNED'})
        self.assertIn(' 201 ', r[1][0])

    def test_turned_with_its_ways_is_the_same(self):
        a = 'cmp dword ptr [ecx + 4], 0', 'je @5', 'mov eax, 1', 'ret', 'nop', 'mov eax, 2', 'ret'
        b = 'mov edx, dword ptr [ecx + 4]', 'test edx, edx', 'jne @6', 'mov eax, 2', 'ret', 'nop', 'mov eax, 1', 'ret'
        self.assertEqual(self.compare(a, b)[:2], ('same', []))
        self.assertEqual(words(self.compare(a, [t.replace('jne', 'je') for t in b])), {'TURNED'})

    def test_limits(self):
        a = ['cmp dword ptr [ecx + 4], 3', 'jl @4', 'mov eax, 1', 'ret', 'mov eax, 2', 'ret']
        b = ['cmp dword ptr [ecx + 4], 2', 'jle @4'] + a[2:]
        self.assertEqual(jumps.Reader(self.o, listing(*a)).jumps[0].question, jumps.Reader(self.o, listing(*b)).jumps[0].question)
        self.assertNotIn('TURNED', words(self.compare(a, b)))
        self.assertIn('OTHER', words(self.compare(a, [b[0], 'jl @4'] + a[2:])))
        self.assertIn('OTHER', words(self.compare(a, [a[0], 'jb @4'] + a[2:])))

    def test_arguments(self):
        # GoalCatNap::Execute had DetachSprites(0x29a, -1) for (-1, 0x29a)
        a = ['push 0x29a', 'push -1', 'mov ecx, esi', 'call dword ptr [eax + 0x3a4]', 'ret']
        r = self.compare([a[1], a[0]] + a[2:], a)
        self.assertEqual((r[0], words(r)), ('look', {'ARGUMENT'}))
        self.assertIn('virtual +0x3a4 (-1, 0x29a)', r[1][1])
        self.assertNotIn('ARGUMENT', words(self.compare(['push ebx'] + a[1:], a)))  # what is in ebx is not known here

    def test_rows_must_be_read(self):
        notes = ['ONE SIDE  ours     9c je   [this+0x4] == 0x0', 'ONLY      ours     constant: 0x3']
        moved = [notes[0].replace(' 9c ', ' a0 '), notes[1]]
        row = lambda state, tried: [{'file': 'a.cpp', 'function': 'f', 'state': state, 'tried': tried}]
        found = {('a.cpp', 'f'): ('look', notes, 1, 2, '')}
        self.assertEqual(jumps.mark(notes), jumps.mark(moved))
        self.assertEqual(jumps.wrong_rows(row('works', 'x. ' + jumps.mark(notes)), found), [])
        self.assertEqual(jumps.wrong_rows(row('open', ''), found), [])
        self.assertIn('not read', jumps.wrong_rows(row('works', 'x'), found)[0])
        self.assertIn('changed', jumps.wrong_rows(row('works', jumps.mark(notes[:1])), found)[0])
        self.assertEqual(len(jumps.wrong_rows(row('works', ''), {})), 1)
        self.assertEqual(jumps.wrong_rows(row('works', ''), {('a.cpp', 'f'): ('same', [], 2, 2, '')}), [])

    def test_field_and_side(self):
        a = ['mov eax, dword ptr [ecx + 4]', 'cmp eax, dword ptr [ecx + 8]', 'jl @5', 'mov eax, 1', 'ret', 'mov eax, 2', 'ret']
        b = ['mov eax, dword ptr [ecx + 8]', 'cmp eax, dword ptr [ecx + 4]', 'jg @5'] + a[3:]
        self.assertEqual(self.compare(a, b)[0], 'same')
        self.assertEqual(self.compare(a, b[:2] + ['jge @5'] + a[3:])[0], 'look')
        r = self.compare(a, [a[0], 'cmp eax, dword ptr [ecx + 0xc]'] + a[2:])
        self.assertTrue({'OTHER', 'ONLY'} <= words(r), r[1])

    def test_numbers_with_a_point(self):
        a = ['fld qword ptr [ecx + 8]', 'fcomp qword ptr [ecx + 0x10]', 'fnstsw ax', 'test ah, 1', 'je @7', 'mov eax, 1', 'ret', 'mov eax, 2', 'ret']
        b = ['fld qword ptr [ecx + 0x10]', 'fcomp qword ptr [ecx + 8]', 'fnstsw ax', 'test ah, 0x41', 'jne @7'] + a[5:]
        self.assertEqual(self.compare(a, b)[0], 'same')
        self.assertEqual(self.compare(a, b[:4] + ['je @7'] + a[5:])[0], 'look')

    def test_nothing_to_pair(self):
        a = ['cmp dword ptr [ecx + 4], 3', 'je @3', 'ret', 'call {?A@@YAXXZ}', 'ret']
        b = ['cmp dword ptr [ecx + 0x1234], 0x77', 'jl @3', 'call {?Something@Else@@YAXXZ}', 'call {?B@Other@@QAEXXZ}', 'mov eax, 9', 'ret']
        self.assertEqual(self.compare(a, b)[0], 'not compared')


if __name__ == '__main__':
    unittest.main()
