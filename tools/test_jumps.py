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

    def table(self, *places, byte=None):
        """A switch over [this+4], values 3 and on: lines with the addresses they have."""
        a = ['mov eax, dword ptr [ecx + 4]', 'add eax, -3', f'cmp eax, {len(byte or places) - 1:#x}', 'ja @14']
        a += ['xor edx, edx', 'mov dl, byte ptr [eax]   ; {@0x1c}'] if byte else ['nop', 'nop']
        a += [f'jmp dword ptr [{"edx" if byte else "eax"}*4]   ; {{@0x10}}', 'nop']
        a += ['mov ebx, 6', 'jmp @13', 'mov ebx, 1', 'jmp @13', 'nop', 'call {?A@@YAXXZ}', 'ret', 'nop']
        out = listing(*a) + [(16 + 4 * i, 4, f'dd {{@{p:#x}}}') for i, p in enumerate(places)]
        if byte:
            out = out[:16] + [(0x10 + 4 * i, 4, f'dd {{@{p:#x}}}') for i, p in enumerate(places)]
            out += [(0x1c + i, 4, 'db ' + ' '.join(f'{b:02x}' for b in byte[i:i + 4])) for i in range(0, len(byte), 4)]
        return out

    def test_switch_by_addresses(self):
        a, b = self.table(8, 10, 14), self.table(10, 8, 14)
        s = jumps.Reader(self.o, a).switches
        self.assertEqual([(x.form, x.to) for x in s], [('[this+0x4]', {3: 8, 4: 10, 5: 14, None: 14})])
        self.assertEqual(jumps.compare(self.o, a, a)[:2], ('same', []))
        # the same calls, stores and questions follow; only the number in the register is another
        r = jumps.compare(self.o, a, b)
        self.assertEqual((r[0], words(r)), ('look', {'SWITCH'}))
        self.assertTrue(any('case 3: in registers: 0x6' in n for n in r[1]), r[1])

    def test_switch_by_bytes(self):
        # four functions had SE_ERR_DLLNOTFOUND (32), the last value of the table, with the rest
        theirs = self.table(8, 10, 14, byte=[0, 0, 2, 1, 2, 2, 0])
        ours = self.table(8, 10, 14, byte=[0, 0, 2, 1, 2, 2, 2])
        r = jumps.compare(self.o, ours, theirs)
        self.assertEqual(words(r), {'SWITCH'})
        self.assertTrue(all('case 9 (elsewhere' in n for n in r[1]), r[1])
        # numbered in another order, with the same meaning
        self.assertEqual(jumps.compare(self.o, self.table(14, 8, 10, byte=[1, 1, 0, 2, 0, 0, 1]), theirs)[:2], ('same', []))
        # a table on one side alone
        self.assertIn('SWITCH', words(jumps.compare(self.o, listing('mov eax, dword ptr [ecx + 4]', 'ret'), theirs)))

    def test_switch_in_the_exe(self):
        # GoalEat::Filter had cases 20 and 21 for 19 and 21
        theirs = self.lines('?Filter@GoalEat@@')
        s = jumps.Reader(self.o, theirs).switches[-1]
        there = s.to[3]
        self.assertEqual([v for v, to in s.to.items() if to == there], [3, 5, 6, 19, 21])
        self.assertNotIn(None, s.to.values())
        at, n, t = theirs[-1]
        b = t.split()[1:]
        self.assertEqual(at + n, 0x54f)
        b[-3], b[-2] = b[-2], b[-3]
        r = jumps.compare(self.o, theirs[:-1] + [(at, n, 'db ' + ' '.join(b))], theirs)
        self.assertEqual(words(r), {'SWITCH'})
        self.assertTrue(any('case 19 ' in x for x in r[1]) and any('case 20 ' in x for x in r[1]), r[1])

    def test_nothing_to_pair(self):
        a = ['cmp dword ptr [ecx + 4], 3', 'je @3', 'ret', 'call {?A@@YAXXZ}', 'ret']
        b = ['cmp dword ptr [ecx + 0x1234], 0x77', 'jl @3', 'call {?Something@Else@@YAXXZ}', 'call {?B@Other@@QAEXXZ}', 'mov eax, 9', 'ret']
        self.assertEqual(self.compare(a, b)[0], 'not compared')


if __name__ == '__main__':
    unittest.main()
