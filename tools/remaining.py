"""Make an exact queue from a local progress.py --save snapshot. No object bytes are exported."""

import argparse
import csv
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1]


def table(filename):
    with (root / filename).open(encoding="utf8", newline="") as h:
        return list(csv.DictReader(h))


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("snapshot", type=Path)
    snapshot = ap.parse_args().snapshot
    matched = set(json.loads(snapshot.read_text())["functions"])
    parked = {r["function"]: r for r in table("config/parked.csv")}
    sensitive = {r["function"]: r["hangs_on"] for r in table("config/names.csv")}
    paths = {r["obj"]: r["run"] + "/" + r["file"] for r in table("docs/map/objects.csv")}
    paths.update({r["obj"]: r["file"] for r in table("config/files.csv") if r["obj"] and "*" not in r["file"]})
    rows = []
    for r in table("docs/map/functions.csv"):
        name = r["name"]
        if r["kind"] != "record" or r["addr"] + " " + name in matched:
            continue
        p = parked.get(name, {})
        rows.append(
            {
                "bytes": int(r["end"], 16) - int(r["addr"], 16),
                "file": p.get("file", paths[r["obj"]]),
                "state": p.get("state", "unlisted"),
                "sensitive_to": sensitive.get(name, ""),
                "address": r["addr"],
                "function": name,
                "notes": p.get("tried", ""),
            }
        )
    path = root / "build/remaining.csv"
    path.parent.mkdir(exist_ok=True)
    with path.open("w", encoding="utf8", newline="") as h:
        out = csv.DictWriter(h, ["bytes", "file", "state", "sensitive_to", "address", "function", "notes"])
        out.writeheader()
        out.writerows(sorted(rows, key=lambda r: -r["bytes"]))
    print(len(rows), "recorded functions,", sum(x["bytes"] for x in rows), "unmatched bytes written to", path)


if __name__ == "__main__":
    main()
