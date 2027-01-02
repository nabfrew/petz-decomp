"""Tests of tools/touches.py: what it must report, and what it must not."""
import unittest

import funcdiff
import jumps
import touches
from original import original


def listing(*texts):
    return [(i, 1, t) for i, t in enumerate(texts)]


class Touches(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.o = original()

    def lines(self, start):
        return funcdiff.theirs(self.o, self.o.named[next(n for n in self.o.named if n.startswith(start))][0])

    def changed(self, lines, *places):
        """The listing with faults put in by hand: (place, old, new)"""
        for at, old, new in places:
            self.assertEqual([t.count(old) for x, _, t in lines if x == at], [1], f'{at:x} {old}')
            lines = [(x, n, t.replace(old, new) if x == at else t) for x, n, t in lines]
        return lines

    def words(self, ours, theirs):
        return {n.split()[0] for n in touches.compare(self.o, ours, theirs)}

    def short(self, ours, theirs):
        return self.words(listing(*ours), listing(*theirs))

    def test_function_against_itself(self):
        for name in ('?RunUpdate@Sprite_Crab@@', '?UpdateFudgers@ScriptSprite@@', '?XCopyBitsTransparent@XDrawPort@@'):
            self.assertEqual(touches.compare(self.o, self.lines(name), self.lines(name)), [], name)

    def test_the_mistake_in_XCopyBitsTransparent(self):
        # parked as "works, compared line by line" until 2027-01-02: the rows counted from m_size.y, the exe has m_size.x
        theirs = self.lines('?XCopyBitsTransparent@XDrawPort@@')
        ours = self.changed(theirs, (0x183, '+ 0x14', '+ 0x18'), (0x19d, '+ 0x14', '+ 0x18'))
        self.assertIn('ROLE', self.words(ours, theirs))

    def test_the_mistake_in_DeliverOffspring(self):
        theirs = self.lines('?DeliverOffspring@PetSprite@@')
        self.assertEqual(self.words(self.changed(theirs, (0x367, '+ 0x14', '+ 0x18')), theirs), {'FIELD'})

    def test_constant_off_by_one_is_for_jumps(self):
        theirs = self.lines('?XCopyBitsTransparent@XDrawPort@@')
        at = next(x for x, _, t in theirs if t.endswith('0xfd'))
        ours = self.changed(theirs, (at, '0xfd', '0xfe'))
        self.assertNotEqual(jumps.compare(self.o, ours, theirs)[1], [])

    def test_field_exchanged(self):
        a = 'mov eax, dword ptr [ecx + 4]', 'mov edx, dword ptr [ecx + 8]', 'add eax, dword ptr [ecx + 4]', 'add edx, dword ptr [ecx + 8]', 'ret'
        b = *a[:3], 'add edx, dword ptr [ecx + 4]', 'ret'
        self.assertEqual(self.short(a, b), {'MOVED'})

    def test_order_and_registers_do_not_count(self):
        a = 'mov eax, dword ptr [ecx + 4]', 'mov edx, dword ptr [ecx + 8]', 'imul eax, edx', 'ret'
        b = 'mov esi, dword ptr [ecx + 8]', 'mov edi, dword ptr [ecx + 4]', 'imul esi, edi', 'ret'
        self.assertEqual(self.short(a, b), set())

    def test_signed_and_unsigned(self):
        a = 'mov eax, dword ptr [ecx + 4]', 'cmp eax, 5', 'jl @4', 'sar eax, 1', 'ret'
        self.assertEqual(self.short([t.replace('jl', 'jb') for t in a], a), {'SIGN'})
        self.assertIn('SIGN', self.short([t.replace('sar', 'shr') for t in a], a))
        self.assertEqual(self.short([t.replace('eax, 1', 'eax, 2') for t in a], a), {'SIGN'})
        a = 'movsx eax, word ptr [ecx + 4]', 'ret'
        self.assertEqual(self.short([t.replace('movsx', 'movzx') for t in a], a), {'WIDENED'})

    def test_size_call_and_float(self):
        a = 'mov eax, dword ptr [ecx + 4]', 'call {_rand}', 'fadd st(0), st(1)', 'ret'
        self.assertEqual(self.short(['mov ax, word ptr [ecx + 4]', *a[1:]], a), {'FIELD'})
        self.assertEqual(self.short([a[0], 'call {_srand}', *a[2:]], a), {'CALL'})
        self.assertEqual(self.short([*a[:2], 'fsub st(0), st(1)', a[3]], a), {'FLOAT'})

    def test_a_row_needs_the_mark(self):
        result = touches.verdict(self.o, listing('mov eax, dword ptr [ecx + 4]', 'ret'), listing('mov eax, dword ptr [ecx + 8]', 'ret'))
        row = {'file': 'a.cpp', 'function': 'f', 'state': 'works', 'tried': 'x. jumps read 123456'}
        wrong = lambda tried: jumps.wrong_rows([{**row, 'tried': tried}], {('a.cpp', 'f'): result}, 'touches')
        mark = jumps.mark(result[1], 'touches')
        self.assertEqual(len(wrong(row['tried'])), 1)
        self.assertEqual(len(wrong(row['tried'] + '. touches read 000000')), 1)
        self.assertEqual(wrong(row['tried'] + '. ' + mark), [])
        moved = [n.replace('(at 0', '(at 7') for n in result[1]]  # another place in the code is the same finding
        self.assertNotEqual(moved, result[1])
        self.assertEqual(jumps.mark(moved, 'touches'), mark)
