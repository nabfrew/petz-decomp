"""The functions that hang on the names or inline functions of their headers: what is excused, and that nothing else is.

    python tools/run_tests.py          these and all other checks, side by side
"""
import json
import re
from concurrent.futures import ThreadPoolExecutor
from unittest import main, mock

import kept
import names
import progress
from compare import DIFFERS, MATCHED
from pecoff import ROOT
from test_check import SOURCES, Case

AT_ONCE = 3
HINT = ROOT / 'build' / 'names_test.json'
QUANT, MAIN = 'Engine/x_jquant1.cpp', 'Engine/x_jdmainct.cpp'
GENOME, BEHAVIOR, LOOKS = 'Petz/Genome.cpp', '??0BehaviorChromosome@@QAE@XZ', '??0LooksChromosome@@QAE@XZ'
FILTER = '?Filter@GoalRunAwayFromSprite@@UAEHAAVCharacterSprite@@W4GoalSearchContext@@W4EventName@@AAHAAV?$XTSmartPtr@PAVAlpoSprite@@@@4333@Z'
GIFT = FILTER.replace('RunAwayFromSprite', 'GiveGiftSolo')
HAIRBALL = FILTER.replace('RunAwayFromSprite', 'Hairball')
LEDGE = FILTER.replace('RunAwayFromSprite', 'BeOnLedge')
AROUND = FILTER.replace('RunAwayFromSprite', 'RunAround')
TUG = '?Execute@StateUserTugToyTugging@@UAEXAAVCharacterSprite@@_N1@Z'
TUGGING = 'Behavior/Tugging.cpp'
PASS = '?start_pass_1_quant@@YAXPAUjpeg_decompress_struct@@E@Z'
PASS_MAIN = '?start_pass_main@@YAXPAUjpeg_decompress_struct@@W4J_BUF_MODE@@@Z'
BEFORE = 'METHODDEF(void)\nstart_pass_1_quant (j_decompress_ptr cinfo, boolean is_pre_scan)'
OTHER = 'METHODDEF(void)\nnew_color_map_1_quant (j_decompress_ptr cinfo)'


class Table(Case):
    def rows(self, *rows):
        p = self.top / 'names.csv'
        p.write_text('function,obj,hangs_on,reason\n' + ''.join(r + '\n' for r in rows), 'utf-8')
        return p

    def test_exactly_these(self):
        self.assertEqual(names.table(), {
            '?PlayCachedSound@CDxSound@@QAE?BVDxSHandle@@PBDABVCDxSoundFX@@PBX@Z': (2, 'names'),
            '?start_pass_main@@YAXPAUjpeg_decompress_struct@@W4J_BUF_MODE@@@Z': (17, 'names'),
            '?start_pass_1_quant@@YAXPAUjpeg_decompress_struct@@E@Z': (31, 'names'),
            '?StreamOut@XFurInfo@@QBEXAAVostream@@@Z': (46, 'names'),
            '?LoadDownloadedScripts@ScriptSprite@@QAE_NPBD_NPBVXLibraryList@@@Z': (56, 'names'),
            BEHAVIOR: (130, 'inline functions'),
            LOOKS: (130, 'inline functions'),
            FILTER: (99, 'inline functions'),
            GIFT: (99, 'inline functions'),
            TUG: (113, 'inline functions'),
            HAIRBALL: (99, 'inline functions'),
            LEDGE: (99, 'inline functions'),
            AROUND: (99, 'inline functions')})
        self.assertEqual(names.table(), names.ALLOWED)
        self.assertEqual(names.KINDS, {'names': ('further', range(64)), 'inline functions': ('front', range(32))})

    def test_no_other_row(self):
        good = f'{PASS},31,names,why'
        self.assertEqual(names.table(self.rows(good)), {PASS: (31, 'names')})
        for wrong in ('?QuickCheckValid@CWave@@AAE_NXZ,4,names,why', f'{PASS},30,names,why', good, f'{PASS},31,names,',
                      f'{PASS},31,inline functions,why', f'{BEHAVIOR},130,names,why', '?LoadDownloadedScripts@ScriptSprite@@QAE_NPBD_NPBVXLibraryList@@@Z,56,inline functions,why', '?LoadDownloadedScripts@ScriptSprite@@QAE_NPBD_NPBVXLibraryList@@@Z,57,names,why', f'{LOOKS},130,names,why', f'{LOOKS},99,inline functions,why',
                      '??0Chromosome@@QAE@XZ,130,inline functions,why', FILTER.replace('RunAwayFrom', 'Sniff') + ',99,inline functions,why',
                      f'{GIFT},99,names,why', f'{GIFT},113,inline functions,why', f'{HAIRBALL},99,names,why', f'{LEDGE},99,names,why', f'{AROUND},99,names,why', f'{AROUND},113,inline functions,why',
                      FILTER.replace('RunAwayFromSprite', 'RunAwayFlirt') + ',99,inline functions,why', f'{TUG},113,names,why', f'{TUG},99,inline functions,why',
                      TUG.replace('Tugging', 'Winning') + ',113,inline functions,why'):
            with self.assertRaises(SystemExit):
                names.table(self.rows(good, wrong))


class NamesCase(Case):
    """x_jquant1.cpp, object 31, whole and matched, with true further names in it so that one of the functions does not match."""

    @classmethod
    def setUpClass(cls):
        super().setUpClass()
        cls.found, cls.hint = {}, names.last()  # the hint only says where to look first
        for module, name, value in ((names, 'LAST', cls.top / 'names.json'), (kept, 'FOLDER', cls.top / 'kept')):
            p = mock.patch.object(module, name, value)
            p.start()
            cls.addClassCleanup(p.stop)

    def own_names(self, rel, name, state):
        """The change of a source that gives it so many further names of its own that the function is in that state.
        Which numbers do hangs on the headers, so the tests may not take it for granted."""
        text = (SOURCES / rel).read_text('utf-8')
        last = re.findall(r'^#include.*\n', text, re.M)[-1]
        if (name, state) not in self.found:
            path, obj = self.put(rel), names.table()[name][0]
            with ThreadPoolExecutor(AT_ONCE) as pool:
                order = sorted(names.numbers(name), key=lambda n: (n != self.hint.get(name), n))
                for i in range(0, 64, AT_ONCE):
                    some = order[i:i + AT_ONCE]
                    fits = pool.map(lambda n: names.matches(self.o, path, obj, name, n), some)
                    hits = [n for n, c in zip(some, fits) if bool(c) == (state == MATCHED)]
                    if hits:
                        self.found[name, state] = hits[0]
                        break
                else:
                    self.fail(f'{name} is with no number of names: {state}')
        own = (last, last + ' '.join(f'struct Own{i};' for i in range(self.found[name, state])) + '\n')
        self.assertEqual(self.verdict(self.compare(rel, own), name).state, state)
        return own

    def saved(self):
        """What is matched when all is well."""
        for p in (self.top / 'src').rglob('*.cpp'):
            p.unlink()
        for rel, name in ((QUANT, PASS), (MAIN, PASS_MAIN)):
            self.put(rel, self.own_names(rel, name, MATCHED))
        p = self.top / 'saved.json'
        code, out = self.main(progress, '--save', p)
        self.assertEqual(code, 0)
        self.assertIn('hang on the number of names: 0 of 5 do not match now', out)
        self.assertEqual(json.loads(p.read_text())['objects'], [17, 31])
        return p

    def more_names(self, *changes):
        """The source with names of its own with which the function does not match."""
        self.put(QUANT, self.own_names(QUANT, PASS, DIFFERS), *changes)


class Excused(NamesCase):
    def test_named_apart(self):
        saved = self.saved()
        self.more_names()
        code, out = self.main(progress, '--against', saved)
        self.assertEqual(code, 0, out)
        self.assertIn('hang on the number of names: 1 of 5 do not match now', out)
        self.assertIn(': 0 lost, 0 objects no longer complete', out)
        self.assertRegex(out, r'not lost, but not matched now.*start_pass_1_quant')
        self.assertRegex(out, r'only because of such a function: object 31')
        self.assertRegex(out, r'objects +1 of 220 complete \(17\)')  # not counted
        again = self.top / 'again.json'
        self.main(progress, '--save', again)
        before, now = (json.loads(p.read_text()) for p in (saved, again))
        self.assertEqual([k.split()[1] for k in set(before['functions']) - set(now['functions'])], [PASS])
        self.assertEqual(now['objects'], [17])


class Mistake(NamesCase):
    def test_a_real_mistake_is_caught(self):
        """A constant wrong in one of them: it matches with none of the 64 numbers, and is lost."""
        saved = self.saved()
        source = (SOURCES / QUANT).read_text('utf-8')
        body = source[source.index(BEFORE):]
        line = re.search(r'^.*cquantize->row_index = 0;.*\n', body, re.M)[0]
        self.put(QUANT, self.own_names(QUANT, PASS, MATCHED), (BEFORE + body[len(BEFORE):body.index(line)] + line,
                         BEFORE + body[len(BEFORE):body.index(line)] + line.replace('= 0', '= 1')))
        code, out = self.main(progress, '--against', saved)
        self.assertEqual(code, 1)
        self.assertRegex(out, r'MATCHES WITH NO NUMBER OF NAMES: \?start_pass_1_quant')
        self.assertIn('0 of 5 do not match now', out)
        self.assertRegex(out, r'  LOST .*start_pass_1_quant')
        self.assertIn('NO LONGER COMPLETE: object 31', out)


class Caught(NamesCase):
    def test_another_function_is_still_lost(self):
        """One of the five and another in the same file: the other is a loss, and so is the object."""
        saved = self.saved()
        source = (SOURCES / QUANT).read_text('utf-8')
        code_ = re.search(r'ERREXIT\(cinfo, JERR_MODE_CHANGE\);', source[source.index(OTHER):])[0]
        rest = source[source.index(OTHER):]
        self.more_names((rest, rest.replace(code_, code_ + code_)))
        code, out = self.main(progress, '--against', saved)
        self.assertEqual(code, 1)
        self.assertRegex(out, r': 1 lost, 1 objects no longer complete')
        self.assertRegex(out, r'  LOST .*new_color_map_1_quant')
        self.assertNotRegex(out, r'  LOST .*start_pass_1_quant')
        self.assertIn('NO LONGER COMPLETE: object 31', out)

    def test_an_object_wrong_in_something_else(self):
        """The function is excused, the object is not: it has a function too many."""
        saved = self.saved()
        source = (SOURCES / QUANT).read_text('utf-8')
        self.more_names((source[source.index(BEFORE):], source[source.index(BEFORE):] + '\nvoid not_there() {}\n'))
        code, out = self.main(progress, '--against', saved)
        self.assertEqual(code, 1)
        self.assertRegex(out, r': 0 lost, 1 objects no longer complete')
        self.assertIn('NO LONGER COMPLETE: object 31', out)

    def test_an_object_with_further_names_never_counts(self):
        self.compile(QUANT).path.unlink()
        r = self.compile(QUANT, further=5)
        self.assertFalse(r.path.exists())  # nor is it kept
        p = progress.Progress(self.o, [r])
        self.assertFalse(p.matched or p.complete)
        self.assertRegex(p.failed[0], 'never counted')
        r = self.compile(QUANT, front=5)
        self.assertFalse(r.path.exists())
        p = progress.Progress(self.o, [r])
        self.assertFalse(p.matched or p.complete)
        self.assertRegex(p.failed[0], '5 further inline functions, that is never counted')


class InlineCase(NamesCase):
    """Genome.cpp, object 130, with true inline functions more in a header."""

    def header(self, count):
        text = (ROOT / 'include' / 'PetzCommon.h').read_text('utf-8')
        mark = '#define PETZCOMMON_H\n'
        self.assertEqual(text.count(mark), 1)
        (self.top / 'include' / 'PetzCommon.h').write_text(
            text.replace(mark, mark + ''.join(f'inline void OwnFunction{i}(int) {{}}\n' for i in range(count))), 'utf-8')

    def states(self):
        """{(does BehaviorChromosome() match, does LooksChromosome()): a number of inline functions more in the header}
        The numbers that held last are tried first; they are only where the search begins."""
        out = {}
        self.put(GENOME)
        try:
            first = [n for n in json.loads(HINT.read_text()) if n in names.numbers(BEHAVIOR)]
        except (OSError, ValueError):
            first = []
        for n in [*first, *(n for n in names.numbers(BEHAVIOR) if n not in first)]:
            self.header(n)
            c = self.compare(GENOME)
            out.setdefault(tuple(self.verdict(c, name).state == MATCHED for name in (BEHAVIOR, LOOKS)), n)
            if {(True, False), (False, True)} <= set(out):
                HINT.write_text(json.dumps([out[True, False], out[False, True]]))
                return out
        self.fail(f'not both found: {out}')

    def saved(self, behaviour):
        """(the numbers, a file with what is matched while BehaviorChromosome() or its twin is)"""
        # Rows of its own, for the two in this file: a function that turns may have one while it matches.
        p = mock.patch.object(progress, 'parked', lambda: [{'function': name, 'state': 'works'} for name in (BEHAVIOR, LOOKS)])
        p.start()
        self.addCleanup(p.stop)
        n, file = self.states(), self.top / 'saved.json'
        self.header(n[behaviour, not behaviour])
        code, out = self.main(progress, '--save', file)
        self.assertEqual(code, 0, out)
        self.assertIn('hang on the number of inline functions: 1 of 8 do not match now', out)
        return n, file


class InlineFunctions(InlineCase):
    def test_excused_by_its_own_kind_only(self):
        n, saved = self.saved(True)
        twin = self.top / 'twin.json'
        self.header(n[False, True])  # off now, and the twin on: excused, listed, not counted
        code, out = self.main(progress, '--against', saved)
        self.assertEqual(code, 0, out)
        self.assertIn('hang on the number of inline functions: 1 of 8 do not match now', out)
        self.assertIn(': 0 lost, 0 objects no longer complete', out)
        self.assertRegex(out, r'not lost, but not matched now, hangs on the number of inline functions: \S+ \?\?0BehaviorChromosome@@QAE@XZ')
        with mock.patch.object(names, 'matches', side_effect=AssertionError('tried again')):  # the result is kept
            code, out = self.main(progress, '--save', twin)
        self.assertEqual(code, 0, out)
        have = [k.split()[1] for k in json.loads(twin.read_text())['functions']]
        self.assertNotIn(BEHAVIOR, have)
        self.assertIn(LOOKS, have)

        self.header(n[True, False])  # the twin the same way, with a number of its own
        code, out = self.main(progress, '--against', twin)
        self.assertEqual(code, 0, out)
        self.assertRegex(out, r'not lost, but not matched now, hangs on the number of inline functions: \S+ \?\?0LooksChromosome@@QAE@XZ')
        self.assertIn(': 0 lost', out)

    def test_kinds_are_kept_apart(self):
        """Each is tried with further ones of its own kind and no other."""
        for name, (obj, what) in names.ALLOWED.items():
            with mock.patch.object(names, 'build') as made, mock.patch.object(names, 'Comparison') as compared:
                made.return_value.ok, compared.return_value.verdicts = True, []
                self.assertIsNone(names.holds(self.o, 'x', obj, name))
            counts = {'names': ('further', 64), 'inline functions': ('front', 32)}[what]
            self.assertEqual(sorted(c.kwargs[counts[0]] for c in made.call_args_list), list(range(counts[1])))
            self.assertTrue(all(set(c.kwargs) == {'tc', counts[0]} for c in made.call_args_list))


class InlineTwinWrong(InlineCase):
    def test_a_mistake_is_a_loss(self):
        n, twin = self.saved(False)
        self.header(n[True, False])     # where it does not match anyway
        self.put(GENOME, ('LooksChromosome() : Chromosome(eTrait_Count)', 'LooksChromosome() : Chromosome(eTrait_Count + 1)'))  # a mistake in the twin: a loss
        code, out = self.main(progress, '--against', twin)
        self.assertEqual(code, 1)
        self.assertRegex(out, r'  LOST \S+ \?\?0LooksChromosome@@QAE@XZ')
        self.assertRegex(out, r'  LOST \S+ \?\?0Genome@@QAE@XZ')  # it has the twin in place
        self.assertIn(': 2 lost', out)


class InlineBodyWrong(InlineCase):
    def test_no_number_helps_another_body(self):
        n, saved = self.saved(True)
        self.put(GENOME, ('c_BehaviorAlleles = 22;', 'c_BehaviorAlleles = 23;'))  # another body: no number helps
        code, out = self.main(progress, '--against', saved)
        self.assertEqual(code, 1)
        self.assertRegex(out, r'MATCHES WITH NO NUMBER OF INLINE FUNCTIONS: \?\?0BehaviorChromosome')
        self.assertRegex(out, r'  LOST \S+ \?\?0BehaviorChromosome@@QAE@XZ')


class InlineStateWrong(NamesCase):
    def test_a_mistake_in_a_state_is_caught(self):
        """StateUserTugToyTugging::Execute holds with some number, and with a wrong constant in it with none."""
        self.assertIsNotNone(names.holds(self.o, self.put(TUGGING), 113, TUG, workers=AT_ONCE))
        wrong = self.put(TUGGING, ('pet.PushDogLayeredAction(0x2d3, 1, 2);', 'pet.PushDogLayeredAction(0x2d4, 1, 2);'))
        self.assertIsNone(names.holds(self.o, wrong, 113, TUG, workers=AT_ONCE))


if __name__ == '__main__':
    main()
