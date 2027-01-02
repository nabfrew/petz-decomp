"""Search single-source edits in vary.py format. All results are exploratory.
Run check.py --fresh on a promising change, then compare the full progress report.

    python tools/sweep.py src/Engine/XStack.cpp NAME --with build/ways.txt [--first-win]
"""

import argparse
import difflib
import hashlib
import itertools
import json
import re
import subprocess
import tempfile
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from time import perf_counter

import compile as cc
import effort
import funcdiff
import store
from check import object_number
from compare import MATCHED, Comparison
from original import original
from pecoff import EXE, EXE_SHA1, ROOT, game_dir
from vary import blind, places

from toolchain import toolchain


def digest(data):
    return hashlib.sha256(data).hexdigest()


def variants(src, edits, smart):
    axes = [range(len(e)) for e in edits]
    if smart:

        def sparse():
            yield (0,) * len(axes)
            for count in range(1, len(axes) + 1):
                for sel in itertools.combinations(range(len(axes)), count):
                    for picks in itertools.product(*(axes[i][1:] for i in sel)):
                        values = [0] * len(axes)
                        for i, k in zip(sel, picks):
                            values[i] = k
                        yield tuple(values)

        choices = sparse()
    else:
        choices = itertools.product(*axes)
    for choice in choices:
        text = src
        for options, pick in zip(edits, choice):
            if not options[0] or text.count(options[0]) != 1:
                raise ValueError(f"{choice}: expected one occurrence of {options[0][:60]!r}")
            text = text.replace(options[0], options[pick])
        yield choice, text.encode()


def is_win(base, row):
    if "error" in base:
        raise ValueError(base["error"])
    return row.get("match", False) and not (Counter(dict(base["names"])) - Counter(dict(row["names"])))


def rank(items, rows, first):
    base = rows[items[0][1]]
    if "error" in base:
        raise ValueError(base["error"])
    good = Counter(dict(base["names"]))
    seen = set()
    results = []
    order = []
    for choice, key in items:
        if key not in rows:
            break
        row = rows[key]
        if "error" in row:
            results.append(dict(choice=choice, error=row["error"]))
            continue
        new = Counter(dict(row["names"]))
        lost = list((good - new).elements())
        gained = list((new - good).elements())
        results.append(
            dict(
                choice=choice,
                match=row["match"],
                distance=row["distance"],
                lost=lost,
                gained=gained,
                group=row["group"],
            )
        )
        if row["group"] not in seen:
            seen.add(row["group"])
            order.append((len(lost), not row["match"], row["distance"], -len(gained), choice))
        if first and row["match"] and not lost:
            break
    return results, sorted(order)


def score(c, target, model, refs, distances):
    hits = [v for v in c.verdicts if v.name == target] or [v for v in c.verdicts if target in v.name]
    if len(hits) != 1 or not hits[0].theirs:
        return {"error": f"{len(hits)} candidates for {target}, need one with a reference"}
    v = hits[0]
    match = v.state == MATCHED
    names = sorted(Counter(t.name for t in c.verdicts if t.state == MATCHED).items())
    a = blind(funcdiff.ours(c, v.ours))
    key = (v.theirs.rva, tuple(a))
    if match:
        dist = 0
    elif key in distances:
        dist = distances[key]
    else:
        if v.theirs.rva not in refs:
            b = blind(funcdiff.theirs(model, v.theirs))
            refs[v.theirs.rva] = difflib.SequenceMatcher(None, [], b, autojunk=False)
        matcher = refs[v.theirs.rva]
        matcher.set_seq1(a)
        dist = max(len(a), len(matcher.b)) - sum(m.size for m in matcher.get_matching_blocks()) or 0.5
        distances[key] = dist
    group = hashlib.sha256(repr((a, v.ours.data, names, v.state)).encode()).hexdigest()
    return dict(match=match, distance=dist, names=names, group=group)


def compile_one(folder, parent, path, files, data, tc, flags, wibo):
    with tempfile.TemporaryDirectory(dir=parent) as trial:
        return compile_in(folder, Path(trial), path, files, data, tc, flags, wibo)


def compile_in(folder, parent, path, files, data, tc, flags, wibo):
    # Keep VC6 path lengths stable. Wibo presents absolute paths under Z:.
    work = cc.as_long_as(parent, "c", cc.WORK - (2 if wibo else 0))
    work.mkdir()
    rel = cc.relative(path)
    for f, content in files:
        dest = work / cc.in_the_copy(f)
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(data if f == path else content)
    (work / "include").mkdir(exist_ok=True)
    named = cc.ORIGINAL_SOURCE + rel.replace("/", "\\")
    (work / path.name).write_bytes(cc.under_its_old_name(data, named))
    obj = work / (path.name + ".obj")
    args = [
        *cc.ALWAYS,
        *flags,
        "/I" + str(Path("src", rel).parent).replace("/", "\\"),
        "/Iinclude",
        f"/Fd{path.stem}.pdb",
        f"/Fp{path.stem}.pch",
        f"/Fo{obj.name}",
        path.name,
    ]
    if wibo:
        rc, log = run_wibo(wibo, folder, work, args)
    else:
        rc, log = tc.run("cl.exe", args, cwd=work, folder=folder)
    if rc or not obj.is_file():
        error = next((line for line in log.splitlines() if "error C" in line), None)
        if error is None or rc < 0:
            raise RuntimeError(f"Compiler exited with {rc}. {log[-240:]}")
        return None, error
    return obj.read_bytes(), None


def run_wibo(wibo, folder, work, args):
    def win(part):
        return "Z:" + str(folder / part).replace("/", "\\")

    temp = Path(tempfile.mkdtemp(dir=work, prefix="t")).name
    env = {
        "SystemRoot": r"C:\windows",
        "PATH": win("bin") + r";C:\windows\System32;C:\windows",
        "LIB": win("lib") + ";" + win("mfc/lib"),
        "INCLUDE": win("include") + ";" + win("mfc/include"),
        "TEMP": temp,
        "TMP": temp,
    }
    r = subprocess.run(
        [wibo, folder / "bin/cl.exe", *args],
        cwd=work,
        env=env,
        stdin=subprocess.DEVNULL,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        timeout=300,
    )
    return r.returncode, r.stdout.decode("latin1")


def context_key(tc, rel, flags, headers, number, wibo):
    # store adds the game, all tool sources, Python and Capstone to this key.
    engine = digest(wibo.read_bytes()) if wibo else None
    return tc.key, rel, flags, sorted(headers.items()), number, engine


def search(a, parent):
    tc = toolchain()
    print(tc.banner())
    if not tc.right:
        raise RuntimeError(tc.banner())
    if hashlib.sha1((game_dir() / EXE).read_bytes()).hexdigest() != EXE_SHA1:
        raise ValueError("Wrong reference executable")
    path = a.file.resolve()
    rel = cc.relative(path)
    flags = cc.flags(rel)
    words = " ".join(flags)
    if cc.forbidden(words) or re.search(r"(?:^|\s)[/-](?:FI|T[cCpP]|Yu|link)|@", words):
        raise ValueError("Unsupported compiler flags")
    number = object_number(rel)
    files = cc.closure(path)
    if any(cc.forbidden_in(b) for _, b in files):
        raise ValueError("Forbidden source in inputs")
    src = dict(files)[path].decode("utf8").replace("\r\n", "\n")
    includes = cc.included(src.encode())
    ps = places(a.ways.read_text("utf8"))
    if not ps or any(Path(p).resolve() != path for p, _ in ps):
        raise ValueError("Use one or more @@ sections naming only the given source file")
    todo = itertools.islice(variants(src, [w for _, w in ps], a.first_win), a.limit)
    headers = {cc.in_the_copy(p).lower(): digest(b) for p, b in files if p != path}
    wibo = a.wibo.resolve() if a.wibo else None
    context = context_key(tc, rel, flags, headers, number, wibo)
    if wibo:
        folder = cc.as_long_as(parent, "v", cc.TOOLS - 2)
        folder.mkdir()
        for name in ("bin", "include", "mfc"):
            (folder / name).symlink_to((tc.folder / name).resolve(), target_is_directory=True)
    else:
        folder = cc.tools_in_place(tc)
    rows, items, refs, distances = {}, [], {}, {}
    stats = Counter(compiles=0, score_hits=0, object_hits=0)
    model = None
    reference = None
    if getattr(a, "pack_header", None):
        import packed

        header = a.pack_header.resolve()
        if header == path or header not in dict(files):
            raise ValueError("pack-header must be an included header")
        if a.first_win:
            raise ValueError("use --pack-header without --first-win")
        reference = original()

        def build(data, changed=None):
            inputs = files if changed is None else [(p, changed if p == header else b) for p, b in files]
            blob, error = compile_one(folder, parent, path, inputs, data, tc, flags, wibo)
            if error:
                if changed is None:
                    raise ValueError(error)
                return None
            obj = cc.Object(blob)
            if (obj.product, obj.build) != (11, tc.build):
                raise RuntimeError("Unexpected compiler output")
            return Comparison(reference, obj, number)

        baseline = build(src.encode())
        hits = [v for v in baseline.verdicts if a.name in v.name and v.theirs]
        if len(hits) != 1:
            raise ValueError("packing needs one target with a reference")
        stats["control_builds"] = 1
        todo = packed.shortlist(todo, src.encode(), dict(files)[header], hits[0],
                                build, a.pack_size, a.jobs, stats)
        print("Packed search: only controls, fallback trials and possible matches are ranked.")
        print("A negative screen can miss matches. Repeat without --pack-header for exhaustive results.")
    # Bound speculation and memory on large products. Score in input order on the main thread.
    with ThreadPoolExecutor(a.jobs + 1) as pool:
        while batch := list(itertools.islice(todo, a.jobs)):
            pending = {}
            for choice, data in batch:
                key = context, digest(data)
                k = key[1]
                items.append((choice, k))
                if k in rows or k in pending:
                    continue
                if cc.included(data) != includes or cc.forbidden_in(data):
                    raise ValueError(f"{choice} changes includes or contains forbidden source")
                hit = None if a.fresh else store.get("sweep", (key, a.name))
                if hit is not None:
                    rows[k] = json.loads(hit)
                    stats["score_hits"] += 1
                    continue
                if reference is None and model is None:
                    model = pool.submit(original)
                blob = None if a.fresh else store.get("sweepobj", key)
                if blob is not None:
                    pending[k] = blob, None
                    stats["object_hits"] += 1
                else:
                    task = pool.submit(compile_one, folder, parent, path, files, data, tc, flags, wibo)
                    pending[k] = None, task
                    stats["compiles"] += 1
            for k, (blob, task) in pending.items():
                key = context, k
                if task:
                    blob, error = task.result()
                    if error:
                        rows[k] = {"error": error}
                        continue
                obj = cc.Object(blob)
                if (obj.product, obj.build) != (11, tc.build):
                    raise RuntimeError("Unexpected compiler output")
                if task:
                    store.put("sweepobj", key, blob)
                if reference is None:
                    reference = model.result()
                c = Comparison(reference, obj, number)
                row = rows[k] = score(c, a.name, reference, refs, distances)
                if "error" not in row:
                    store.put("sweep", (key, a.name), json.dumps(row).encode())
            base = rows[items[0][1]]
            if "error" in base:
                raise ValueError(base["error"])
            if a.first_win and any(is_win(base, rows[k]) for _, k in items[-len(batch) :]):
                break
    for _ in range(stats["compiles"] + stats["packed_builds"] + stats["control_builds"]):
        effort.add("try", f"sweep {rel}")
    results, ranked = rank(items, rows, a.first_win)
    return dict(source=rel, target=a.name, results=results, ranked=ranked, stats=stats)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("file", type=Path)
    ap.add_argument("name")
    ap.add_argument("--with", dest="ways", type=Path, required=True)
    ap.add_argument(
        "--first-win", action="store_true", help="try fewer edits first, stop at a match without losses"
    )
    ap.add_argument("--fresh", action="store_true", help="ignore saved scores and objects")
    ap.add_argument("--wibo", type=Path, help="optional experimental Wibo executable on a Unix host")
    ap.add_argument("--limit", type=int, help="maximum number of choices to examine")
    ap.add_argument("--jobs", type=int, default=3)
    ap.add_argument("--json", type=Path)
    ap.add_argument("--pack-header", type=Path, help="screen member bodies together using this class header")
    ap.add_argument("--pack-size", type=int, default=64, help="trial copies per group (default 64)")
    a = ap.parse_args()
    if a.pack_size < 1:
        ap.error("pack-size must be positive")
    if a.jobs < 1 or (a.limit is not None and a.limit < 1):
        ap.error("jobs and limit must be positive")
    start = perf_counter()
    build = ROOT / "build"
    build.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=build) as tmp:
        report = search(a, Path(tmp).resolve())
    report["stats"]["seconds"] = round(perf_counter() - start, 3)
    print("Provisional. Recheck with check.py --fresh.")
    for lost, differs, distance, gain, choice in report["ranked"][:6]:
        print(choice, "diff" if differs else "match", distance, "lost", lost, "gained", -gain)
    errors = [r for r in report["results"] if "error" in r]
    for r in errors[:3]:
        print(r["choice"], r["error"])
    print(len(report["results"]), "trials,", len(errors), "failed,", dict(report["stats"]))
    if a.json:
        a.json.write_text(json.dumps(report, indent=2), encoding="utf8")


if __name__ == "__main__":
    main()
