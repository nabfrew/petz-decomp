"""Tests of the reading and measuring of the headers: templates, nested classes, functions with a body."""
import contextlib
import io
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import compare_headers as ch

HEADER = """
#include "PfVector.h"
#define MACRO(x) class x { \\
	int m_no; };
class Outer : public XObject {	// class Comment { int m_no; };
public:
	struct Inner { HINSTANCE m_list[3]; } m_inner;
	class Later {
	public:
		pfvector<pfvector<int, const char *>, const char *> m_sets;
		char m_end;
	};
	Outer(int a) : m_inner(), m_number(a) { if (a) { m_number = 2; } }
	int GetNumber() const { return m_number; }
	int m_number;
	pfvector<HINSTANCE, const char *> m_list, *m_lists[2];
	static pfvector<int, const char *> s_all;
	union { int m_whole; char m_parts[4]; };
	int m_bit : 1;
	Linez &m_linez;
	void (*m_call)(int a, int b);
	enum Kind { eOne, eTwo } m_kind;
	virtual void Draw(XPoint *p, int = 2);
};
template <class T> class Left { T m_out; };
"""


class CompareHeaders(unittest.TestCase):
    def test_reading(self):
        self.assertEqual(ch.declared(HEADER), [
            ('Outer', ['m_inner', 'm_number', 'm_list', 'm_lists', 'm_whole', 'm_parts', 'm_call', 'm_kind']),
            ('Outer::Inner', ['m_list']), ('Outer::Later', ['m_sets', 'm_end'])])

    def test_measuring_a_template_and_a_nested_class(self):
        got, text = ch.measure('XLibraryList.h', [('XLibraryListSmall::Instances', ['m_list']), ('XLibraryListLarge', ['m_lists', 'm_instances'])])
        self.assertEqual((got, text), ([('XLibraryListSmall::Instances', 12, [('m_list', 0, 12)]),
                                        ('XLibraryListLarge', 28, [('m_lists', 4, 12), ('m_instances', 16, 12)])], ''))

    def test_door_match_with_its_dependencies(self):
        got, text = ch.measure_header(ch.INCLUDE / 'DoorMatch.h')
        self.assertEqual((got, text), ([('DoorMatch', 16, [])], ''))

    def test_argument_limits(self):
        from evidence import Size, argument_bounds
        s = Size()
        argument_bounds(s, 4, 'f')
        ev = mock.Mock(size={'Color': s}, fields={})
        for n in (3, 4):
            self.assertEqual(ch.judge(ev, 'Color', n, [])[0], [])
        self.assertIn('upper bound', ch.judge(ev, 'Color', 5, [])[0][0])

    def test_header_that_cannot_be_measured_is_an_error(self):
        with tempfile.TemporaryDirectory() as d:
            (Path(d) / 'Broken.h').write_text('class Broken { NoSuchType m_x; };')
            with mock.patch.object(ch, 'INCLUDE', Path(d)), mock.patch.object(ch.sys, 'argv', ['']), \
                    mock.patch.object(ch, 'Evidence'), contextlib.redirect_stdout(io.StringIO()) as out:
                with self.assertRaises(SystemExit) as e:
                    ch.main()
        self.assertIn('Broken.h', str(e.exception.code))
        self.assertIn('NOT MEASURED', out.getvalue())

    def test_settled_size_stands_above_the_map(self):
        ev = mock.Mock(size={'Ball': mock.Mock(value=392, certainty='likely', low=392)}, fields={})
        self.assertIn('the map says 392', ch.judge(ev, 'Ball', 2440, [], {})[0][0])
        self.assertEqual(ch.judge(ev, 'Ball', 2440, [], {'Ball': 2440}), ([], 0))
        self.assertIn('settled is 2440', ch.judge(ev, 'Ball', 392, [], {'Ball': 2440})[0][0])

    def test_settled_size_needs_a_reason(self):
        self.assertEqual(ch.settled()['XBallzQuick'], 2440)
        with tempfile.TemporaryDirectory() as d:
            (Path(d) / 'sizes.csv').write_text('name,size,reason\nBall,3,\n')
            with mock.patch.object(ch, 'SETTLED', Path(d) / 'sizes.csv'), self.assertRaises(ValueError):
                ch.settled()


if __name__ == '__main__':
    unittest.main()
