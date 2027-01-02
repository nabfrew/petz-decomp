"""Rank a progress snapshot's outstanding functions by instruction distance in the current checkout.
Run python tools/triage.py build/current.json after saving progress.
Uses current compiler inputs, emits no binary code. Distances ignore jump targets and are estimates only.
"""

import argparse
import csv
import difflib
import json
from collections import defaultdict
from pathlib import Path

import compile as cc
from check import object_number
from compare import MATCHED, Comparison
from funcdiff import TARGET, kinds, ours, theirs
from original import original
from pecoff import ROOT

from toolchain import toolchain


def distance(left, right):
    a, b = ([TARGET.sub("@", i[2]) for i in rows] for rows in (left, right))
    matches = difflib.SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks()
    return max(len(a), len(b)) - sum(m.size for m in matches)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("snapshot", type=Path)
    snapshot = json.loads(ap.parse_args().snapshot.read_text("utf8"))
    keys = set(snapshot["functions"])
    targets = defaultdict(list)
    with (ROOT / "docs/map/functions.csv").open(encoding="utf-8", newline="") as h:
        for f in csv.DictReader(h):
            if f["kind"] == "record" and f["addr"] + " " + f["name"] not in keys:
                targets[int(f["obj"])].append(f)
    model = original()
    tc = toolchain()
    print(tc.banner())
    summary = []
    with cc.read_once():
        for path in cc.sources():
            rel = cc.relative(path)
            n = object_number(rel)
            if not targets.get(n):
                continue
            r = cc.build(path, tc=tc)
            if not r.ok:
                raise RuntimeError(r.output[-500:])
            c = Comparison(model, r.object, n)
            by_name = {v.name: v for v in c.verdicts}
            for f in targets.pop(n):
                v = by_name.get(f["name"])
                d = None
                category = "not emitted in this object"
                if v and v.state == MATCHED:
                    category = "owner matches, check other copies and snapshot"
                elif v and v.theirs:
                    a, b = ours(c, v.ours), theirs(model, v.theirs)
                    d = distance(a, b)
                    category = " / ".join(kinds(a, b)) or "check relocations, exceptions and padding"
                summary.append(
                    dict(
                        distance=d,
                        bytes=int(f["end"], 16) - int(f["addr"], 16),
                        file=rel,
                        function=f["name"],
                        address=f["addr"],
                        category=category,
                    )
                )
    if targets:
        raise ValueError(f"No corresponding source for objects {list(targets)}")
    summary.sort(key=lambda r: (r["distance"] if r["distance"] is not None else 10**9, -r["bytes"]))
    with (ROOT / "build/triage.csv").open("w", encoding="utf-8", newline="") as h:
        out = csv.DictWriter(h, fieldnames=["distance", "bytes", "file", "function", "address", "category"])
        out.writeheader()
        out.writerows(summary)
    print(
        len(summary),
        "records;",
        sum(r["bytes"] for r in summary),
        "bytes;",
        sum(r["distance"] is not None and r["distance"] <= 3 for r in summary),
        "within 3 instructions",
    )


if __name__ == "__main__":
    main()
