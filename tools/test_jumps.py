"""Tests of tools/jumps.py: a question is the same only if it asks the same of the same things and the same follows."""
import contextlib
import io
import re
import sys
import unittest
from unittest import mock

import funcdiff
import jumps
import names
from check import object_number
from original import original
from pecoff import ROOT
import run_tests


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

    def test_the_parts_are_the_whole(self):
        """Each row that the full check has to compare stands in exactly one of its parts, and each part compares what it has."""
        rows = [r for r in jumps.table() if r['state'] == 'works']
        for of in (1, 2, 3, 7):
            parts = [jumps.share(rows, i + 1, of) for i in range(of)]
            self.assertCountEqual([(r['file'], r['function']) for p in parts for r in p], [(r['file'], r['function']) for r in rows])
            self.assertEqual(sum(map(len, parts)), len(rows))
            self.assertTrue(all(parts))
        asked = [re.fullmatch(r'jumps --check (\d)/(\d) --jobs 2', c) for c in run_tests.JUMPS]
        self.assertEqual([(int(m[1]), int(m[2])) for m in asked], [(i + 1, len(asked)) for i in range(len(asked))])
        self.assertEqual([c for c in run_tests.CHECKS if c.startswith('jumps')], list(run_tests.JUMPS))
        seen = []
        for c in run_tests.JUMPS:  # as the full check starts them
            with mock.patch.object(sys, 'argv', c.split()), contextlib.redirect_stdout(io.StringIO()), \
                    mock.patch.object(jumps, 'all_parked', lambda states, jobs, rows, one: seen.extend(rows) or {}):
                self.assertEqual(jumps.main(), 1)  # a row without a result is wrong, in every part
        self.assertCountEqual([(r['file'], r['function']) for r in seen], [(r['file'], r['function']) for r in rows])

    def test_parts_that_do_not_exist(self):
        for text in ('0/3', '4/3', '1', '1/0', '1/3/3', 'x'):
            with self.assertRaises(jumps.argparse.ArgumentTypeError):
                jumps.part_of(text)
        self.assertEqual(jumps.part_of('3/3'), (3, 3))

    def test_another_catch_is_wrong_even_if_read(self):
        notes = jumps.catches.notes([['...']], [['?AW4ErrorType@@']])
        self.assertEqual(len(notes), 2)
        self.assertEqual(jumps.catches.notes([['...']], [['...']]), [])
        code = listing('ret')
        r = jumps.compare(self.o, code, code, ([['...']], [['?AW4ErrorType@@']]))
        self.assertEqual((r[0], r[1]), ('look', notes))
        row = [{'file': 'a.cpp', 'function': 'f', 'state': 'works', 'tried': jumps.mark(notes)}]
        self.assertIn('catches something else', jumps.wrong_rows(row, {('a.cpp', 'f'): r})[0])
        row[0]['state'] = 'open'
        self.assertEqual(jumps.wrong_rows(row, {('a.cpp', 'f'): r}), [])

    def test_what_the_exe_catches(self):
        # ours had `...` in a row marked `works`; the code is the same byte for byte
        get = lambda start: jumps.catches.theirs(self.o, self.o.named[next(n for n in self.o.named if n.startswith(start))][0])
        self.assertEqual(get('?LoadDownloadedScripts@ScriptSprite@@'), [['?AW4ErrorType@@']])
        self.assertEqual(get('?LoadScripts@ScriptSprite@@'), [['?AW4ErrorType@@']])
        self.assertEqual(get('??0ScriptSprite@@'), [])  # only things to be destroyed
        self.assertEqual(get('?UpdateSwing@ScriptSprite@@'), [])  # no exception part

    def test_ours_and_theirs_read_the_same(self):
        # the one matched function with a catch there hangs on the number of names: read where it matches
        name = '?LoadDownloadedScripts@ScriptSprite@@QAE_NPBD_NPBVXLibraryList@@@Z'
        c = names.holds(self.o, ROOT / 'src/Engine/XScrSprt.cpp', object_number('Engine/XScrSprt.cpp'), name)[1]
        count = 0
        for v in c.verdicts:
            if v.state == 'matched' and v.theirs is not None:
                a, b = jumps.catches.ours(c, v.ours), jumps.catches.theirs(self.o, v.theirs)
                self.assertEqual(a, b, v.name)
                count += len(a)
        self.assertGreater(count, 0)

    def test_two_spellings_of_one_import(self):
        """stricmp and _stricmp are the same function of the library."""
        self.assertEqual(self.o.spelling('__imp__stricmp'), self.o.spelling('__imp___stricmp'))
        self.assertNotEqual(self.o.spelling('__imp__stricmp'), self.o.spelling('__imp__strnicmp'))
        self.assertEqual(self.o.spelling('__imp__GetMessageA@16'), '__imp__GetMessageA@16')

    def test_a_way_to_another_call(self):
        # as PlanPlayFetch and RunUpdateTugging were: the questions equal, one way leads to another call or constant
        a = ['cmp dword ptr [ecx + 4], 0', 'je @5', 'push 20', 'call {?F@@}', 'ret', 'push 12', 'call {?F@@}', 'ret']
        self.assertEqual(jumps.way_notes(listing(*a), listing(*a)), [])
        b = [a[0], 'je @2'] + a[2:]
        notes = jumps.way_notes(listing(*a), listing(*b))
        self.assertEqual(len(notes), 2)
        self.assertIn('?F@@(12)', notes[0])
        self.assertIn('?F@@(20)', notes[1])
        # the same call in another place is the same way
        c = a[:5] + ['push 20'] + a[6:]
        d = [c[0], 'je @2'] + c[2:]
        self.assertEqual(jumps.way_notes(listing(*c), listing(*d)), [])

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

    def numbers(self, *texts):
        """{constant: how often used}, whatever for among pushed, stored and chosen"""
        out = {}
        for (kind, n), places in jumps.Reader(self.o, listing(*texts)).numbers.items():
            k = n if kind in jumps.SAME_WAY else (kind, n)
            out[k] = out.get(k, 0) + len(places)
        return out

    def test_size_of_the_register(self):
        # GoalGreetUser::Execute chose 0x28e where the original has 0x18e, in a row marked `works`
        a = ['cmp dword ptr [ecx + 4], 1', 'sbb edx, edx', 'and edx, 0x36', 'add edx, 0x258', 'push edx', 'call {?A@@YAXH@Z}', 'ret']
        b = a[:2] + ['and dl, 0x36'] + a[3:]
        self.assertEqual({k for k in self.numbers(*a) if not isinstance(k, tuple)}, {0x258, 0x28e})
        self.assertEqual({k for k in self.numbers(*b) if not isinstance(k, tuple)}, {0x258, 0x18e})
        r = self.compare(a, b)
        self.assertEqual((r[0], words(r)), ('look', {'NUMBER'}))
        self.assertEqual([n.split()[1] for n in r[1]], ['0x18e:', '0x28e:'])

    def test_constant_in_a_register(self):
        # GoalWatchObject::Filter: 2 for 0, held in a register while the order differs
        a = ['nop', 'mov ebx, 2', 'push 5', 'push ebx', 'call {?A@@YAXHH@Z}', 'mov dword ptr [esi + 8], ebx', 'ret']
        b = ['xor edi, edi', 'mov dword ptr [esi + 8], edi', 'push 5', 'push edi', 'call {?A@@YAXHH@Z}', 'ret']
        self.assertIn('NUMBER', words(self.compare(a, b)))
        b[0] = 'mov edi, 2'
        self.assertEqual(jumps.number_notes(*(jumps.Reader(self.o, listing(*x)) for x in (a, b))), [])

    def test_the_mistake_in_ReactToYesNo(self):
        # `m_139 = true` for false, in a row marked `works` until 2027-01-01
        theirs = self.lines('?Execute@GoalReactToYesNo@@')
        line = 'mov byte ptr [esi + 0x139], bl'     # 0 is in bl
        self.assertEqual([x[2] for x in theirs].count(line), 1)
        ours = [(*x[:2], line.replace('bl', '1')) if x[2] == line else x for x in theirs]
        r = jumps.compare(self.o, ours, theirs)
        self.assertEqual((words(r), [n.split()[1] for n in r[1]]), ({'NUMBER'}, ['0x0:', '0x1:']))

    def test_forms_of_one_choice(self):
        end = ['push eax', 'call {?A@@YAXH@Z}', 'ret']
        ways = ['cmp dword ptr [ecx + 4], 3', 'jl @4', 'mov eax, 0x46', 'jmp @5', 'xor eax, eax'] + end
        mask = ['cmp dword ptr [ecx + 4], 3', 'sbb eax, eax', 'and eax, 0xffffffba', 'add eax, 0x46'] + end
        sete = ['xor eax, eax', 'cmp dword ptr [ecx + 4], 3', 'sete al', 'dec eax', 'and eax, 0x46'] + end
        pushed = ['nop', 'nop', 'cmp dword ptr [ecx + 4], 3', 'jl @7', 'push 0x46', 'call {?A@@YAXH@Z}', 'ret', 'push 0', 'call {?A@@YAXH@Z}', 'ret']
        only = lambda x: {k: n for k, n in self.numbers(*x).items() if not isinstance(k, tuple)}
        for form in ways, mask, sete, pushed:
            self.assertEqual(only(form), {0x46: 1, 0: 1}, form)

    def test_what_does_not_count(self):
        a = ['cmp dword ptr [ecx + 4], 3', 'jl @4', 'mov eax, 1', 'ret', 'mov eax, 2', 'ret']
        self.assertEqual(self.numbers(*a), self.numbers('cmp dword ptr [ecx + 4], 2', 'jle @4', *a[2:]))
        # the address of a field and room on the stack
        self.assertEqual(self.numbers('sub esp, 0x10', 'add ecx, 0x44', 'push ecx', 'call {?A@@YAXH@Z}', 'add esp, 0x14', 'ret'), {})
        # or -1 is a stored -1
        self.assertEqual(self.numbers('or dword ptr [ecx + 4], 0xffffffff', 'ret'), self.numbers('mov dword ptr [ecx + 4], 0xffffffff', 'ret'))

    def test_step_of_one_side(self):
        """HitColorGroupTest: the exe steps the counter only, ours the place of the spot too."""
        loop = lambda *more: ('mov ecx, 5', 'mov esi, dword ptr [esp + 4]', 'call {?f@@YAXXZ}', *more, 'dec ecx', 'jne @0x2', 'ret')
        a, b = loop('sub esi, 0x90'), loop('mov edi, edi')
        self.assertIn('STEP', words(self.compare(a, b)))
        self.assertIn('STEP', words(self.compare(b, a)))
        self.assertNotIn('STEP', words(self.compare(a, loop('lea esi, [esi - 0x90]'))))
        self.assertNotIn('STEP', words(self.compare(a, loop('add esi, 0xffffff70'))))
        self.assertNotIn('STEP', words(self.compare(a, loop('add esi, -0x90'))))
        outside = 'sub esi, 0x90', 'mov ecx, 5', 'call {?f@@YAXXZ}', 'dec ecx', 'jne @0x2', 'ret'
        self.assertNotIn('STEP', words(self.compare(outside, loop('mov edi, edi'))))

    def test_mark_without_places(self):
        a = ['NUMBER    0x3: ours stored 1 (at 156); original not there']
        self.assertEqual(jumps.mark(a), jumps.mark([a[0].replace('156', '20 3f')]))
        self.assertNotEqual(jumps.mark(a), jumps.mark([a[0].replace('0x3', '0x4')]))

    def test_nothing_to_pair(self):
        a = ['cmp dword ptr [ecx + 4], 3', 'je @3', 'ret', 'call {?A@@YAXXZ}', 'ret']
        b = ['cmp dword ptr [ecx + 0x1234], 0x77', 'jl @3', 'call {?Something@Else@@YAXXZ}', 'call {?B@Other@@QAEXXZ}', 'mov eax, 9', 'ret']
        self.assertEqual(self.compare(a, b)[0], 'not compared')


if __name__ == '__main__':
    unittest.main()
