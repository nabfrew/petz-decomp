"""Offline regression tests. No compiler, game data or live cache needed."""

import itertools
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest import mock

import sweep


def row(group, matched, copies):
    return dict(group=group, match=matched, distance=0 if matched else 1, names=[["f", copies]])


class SearchTests(unittest.TestCase):
    def test_sparse_order(self):
        edits = [["a", "x"], ["b", "y", "z"], ["c", "w"]]
        dense = list(sweep.variants("abc", edits, False))
        sparse = list(sweep.variants("abc", edits, True))
        self.assertEqual(len(sparse), 12)
        self.assertCountEqual(sparse, dense)
        self.assertEqual(sparse[0], ((0, 0, 0), b"abc"))
        sizes = [sum(i != 0 for i in choice) for choice, data in sparse]
        self.assertEqual(sizes, sorted(sizes))

    def test_ambiguous_change(self):
        for src in ["aa", "b"]:
            with self.assertRaises(ValueError):
                list(sweep.variants(src, [["a", "b"]], True))

    def test_safe_winner(self):
        rows = {
            "a": row("a", False, 2),
            "b": row("b", True, 1),
            "c": {"error": "compile failed"},
            "d": row("d", True, 2),
            "e": row("d", True, 2),
        }
        self.assertFalse(sweep.is_win(rows["a"], rows["b"]))
        self.assertFalse(sweep.is_win(rows["a"], rows["c"]))
        self.assertTrue(sweep.is_win(rows["a"], rows["d"]))
        items = [((i,), k) for i, k in enumerate(rows)]
        results, ranking = sweep.rank(items, rows, True)
        self.assertEqual(len(results), 4)
        self.assertEqual(results[1]["lost"], ["f"])
        self.assertEqual(ranking[0][-1], (3,))
        full, ranking = sweep.rank(items, rows, False)
        self.assertEqual((len(full), len(ranking)), (5, 3))
        reverse, _ = sweep.rank(items[1:2] + items[:1], rows, False)
        self.assertEqual(reverse[1]["gained"], ["f"])

    def test_context_changes(self):
        variants = itertools.product(
            ("compiler1", "compiler2"),
            ("a.cpp", "b.cpp"),
            (["/O2"], ["/O1"]),
            ({"x.h": "1"}, {"x.h": "2"}),
            (1, 2),
        )
        keys = {
            repr(sweep.context_key(SimpleNamespace(key=tc), rel, flags, headers, obj, None))
            for tc, rel, flags, headers, obj in variants
        }
        self.assertEqual(len(keys), 32)

    def test_cache_and_duplicate_choices(self):
        tc = SimpleNamespace(key="compiler", build=8447, right=True, banner=lambda: "test")
        path = sweep.ROOT / "src/Engine/XGUID.cpp"
        with tempfile.TemporaryDirectory() as d:
            parent = Path(d)
            ways = parent / "ways.txt"
            ways.write_text(f"@@ {path}\na\n====\nb\n====\nb\n", encoding="utf8")
            a = SimpleNamespace(
                file=path, ways=ways, name="f", jobs=3, first_win=False, fresh=False, limit=None, wibo=None
            )
            exe = parent / sweep.EXE
            exe.parent.mkdir(parents=True)
            exe.write_bytes(b"")
            fake = SimpleNamespace(product=11, build=8447)
            with (
                mock.patch.object(sweep, "game_dir", return_value=parent),
                mock.patch.object(sweep, "EXE_SHA1", sweep.hashlib.sha1(b"").hexdigest()),
                mock.patch.object(sweep, "toolchain", return_value=tc),
                mock.patch.object(sweep.cc, "closure", return_value=[(path, b"a")]),
                mock.patch.object(sweep.cc, "tools_in_place"),
                mock.patch.object(sweep.store, "FOLDER", parent / "shared"),
                mock.patch.object(sweep.effort, "add"),
                mock.patch.object(sweep, "compile_one", return_value=(b"object", None)) as compile_one,
                mock.patch.object(sweep.cc, "Object", return_value=fake),
                mock.patch.object(sweep, "original"),
                mock.patch.object(sweep, "Comparison"),
                mock.patch.object(sweep, "score", return_value=row("one", False, 1)),
            ):
                initial = sweep.search(a, parent)
                self.assertEqual(len(initial["results"]), 3)
                self.assertEqual(compile_one.call_count, 2)
                warm = sweep.search(a, parent)
                self.assertEqual(warm["results"], initial["results"])
                self.assertEqual(warm["stats"]["score_hits"], 2)
                a.name = "g"
                self.assertEqual(sweep.search(a, parent)["stats"]["object_hits"], 2)
                self.assertEqual(compile_one.call_count, 2)
                a.fresh = True
                self.assertEqual(sweep.search(a, parent)["stats"]["compiles"], 2)
