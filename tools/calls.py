"""Who calls it, what it calls, which data, which family; and what an object needs.

    python tools/calls.py NAME|0xADDRESS|part-of-a-name     one function, or a global variable
    python tools/calls.py --obj N                           an object: headers, other objects, families, pieces
    python tools/calls.py --class NAME                      a header: who needs it, members and slots used
    python tools/calls.py --all ...                         without shortening lists

Reads docs/calls/ and build/calls/; the latter is made when missing or older than the tools (20 seconds).
"""
import argparse
import csv
import re
import sys

import mangled
from pecoff import ROOT

DOCS, BUILD = ROOT / 'docs' / 'calls', ROOT / 'build' / 'calls'
LIMIT = 25


def fresh():
    """Make the large lists if they are not there or a tool behind them is newer."""
    tools = [ROOT / 'tools' / n for n in ('flow.py', 'mangled.py', 'demangle.py', 'model.py', 'objbytes.py', 'make_calls.py')]
    lists = [BUILD / f'{n}.csv' for n in ('edges', 'data', 'targets', 'members')]
    if all(p.is_file() for p in lists) and min(p.stat().st_mtime for p in lists) >= max(p.stat().st_mtime for p in tools):
        return
    print('making build/calls/ (about 20 seconds) ...', file=sys.stderr, flush=True)
    import make_calls
    from pecoff import game_dir
    for name, text in make_calls.make(game_dir())[1].items():
        if name.startswith('build/'):
            (ROOT / name).parent.mkdir(parents=True, exist_ok=True)
            (ROOT / name).write_bytes(text.encode())


def table(name):
    folder = BUILD if name in ('edges', 'data', 'targets', 'members') else DOCS
    with open(folder / f'{name}.csv', newline='') as h:
        return list(csv.DictReader(h))


def show(title, lines, limit):
    lines = list(lines)
    if lines:
        print(f'{title} ({len(lines)}):')
        for text in lines[:limit]:
            print('  ' + text)
        if len(lines) > limit:
            print(f'  ... {len(lines) - limit} more, --all shows them')


def one_function(f, by, limit):
    print(f'{mangled.pretty(f["name"])}\n  {f["name"]}\n  {f["addr"]}, object {f["obj"]}, {f["size"]} bytes, {f["lines"] or "no"} source lines, '
          f'{f["points"]} points (alone {f["points_alone"]}), wave {f["wave"]}')
    print('  ' + ', '.join(f'{k} {f[k]}' for k in ('instrs', 'branches', 'loops', 'jump_tables', 'fp', 'stack', 'unwind', 'tries',
                                                   'callees', 'inlined', 'excess') if f[k] != '0'))
    edges, targets = table('edges'), table('targets')
    mine = [e for e in edges if e['function'] == f['addr']]

    def text(e):
        name = e['name'] if e['kind'] == 'virtual' else mangled.pretty(e['name'])
        return f'{e["kind"]:8} {e["times"]:>3} x  {e["target"]:10} ' + (f'obj {e["target_obj"]:>3}  ' if e['target_obj'] else '         ') + name
    show('calls', (text(e) for e in mine), limit)
    who = [e for e in edges if e['target'] == f['addr'] and e['kind'] != 'virtual']
    show('called or used by', (f'{e["kind"]:8} {e["times"]:>3} x  {e["function"]} obj {e["obj"]:>3}  '
                               f'{mangled.pretty(by[e["function"]]["name"]) if e["function"] in by else ""}' for e in who), limit)
    slots = {(t['class'], t['offset'], t['slot']) for t in targets if t['target'] == f['addr']}
    via = []
    for e in edges:
        m = re.match(r'(.*)\+(-?\d+) slot (\d+) (\w+), (\d+) possible', e['name']) if e['kind'] == 'virtual' else None
        if m and m.groups()[:3] in slots:
            via.append(f'{e["times"]:>3} x  {e["function"]} obj {e["obj"]:>3}  '
                       f'{mangled.pretty(by[e["function"]]["name"]) if e["function"] in by else ""}   [{m[1]} slot {m[3]}, {m[5]} possible]')
    show('can be called through a virtual table by', via, limit)
    show('data', (f'{d["use"]:8} {d["times"]:>3} x  {d["data"]} obj {d["data_obj"]:>3}  {mangled.pretty(d["name"])}'
                  for d in table('data') if d['function'] == f['addr']), limit)
    for level in ('equal', 'masked', 'shape', 'kin'):
        if f[level]:
            show(f'family: {level}', (f'{g["addr"]} obj {g["obj"]:>3} {g["size"]:>5} bytes  wave {g["wave"]:>2}  {mangled.pretty(g["name"])}'
                                      for g in by.values() if g[level] == f[level] and g is not f), limit)


def one_object(n, by, limit):
    o = next((o for o in table('objects') if o['obj'] == str(n)), None)
    if o is None:
        sys.exit('objects are numbered 1 to 220')
    print(f'object {n}: {o["run"]}/{o["file"]}, {o["functions"]} functions, {o["bytes"]} bytes, {o["points"]} points, '
          f'longest function {o["longest"]} bytes, {o["copies"]} functions ({o["copy_bytes"]} bytes) resemble an earlier one')
    print(f'  waves {o["waves"]}, pieces {o["pieces"]}')
    heads = [h for h in table('object_headers') if h['obj'] == str(n)]
    settled = {h['header']: h['settled_in_wave'] for h in table('headers')}
    for where, title in (('own', 'defines the classes'), ('hub', 'needs prepared headers'), ('other', 'needs headers whose home is another object'),
                         ('no home', 'needs headers without ordinary functions'), ('system', 'needs system headers')):
        rows = sorted((h for h in heads if h['where'] == where and h['need'] == 'full'),
                      key=lambda h: -sum(int(h[k]) for k in ('calls', 'virtual', 'members', 'inline')))
        show(title, (f'{h["header"]:28} ' + ', '.join(f'{h[k]} {k}' for k in ('own', 'inline', 'calls', 'virtual', 'members', 'tables')
                                                       if h[k] != '0') + (f'; settled in wave {settled[h["header"]]}' if settled.get(h['header']) else '')
                     for h in rows), limit)
    show('only the names of', [', '.join(h['header'] for h in heads if h['need'] == 'name')] if any(h['need'] == 'name' for h in heads) else [], limit)
    links = table('object_links')
    show('uses other objects', (f'object {e["needs"]:>3}: {e["functions"]} functions ({e["calls"]} calls), {e["data"]} data'
                                for e in sorted((e for e in links if e['obj'] == str(n)), key=lambda e: -int(e['calls']))
                                if e['functions'] != '0' or e['data'] != '0'), limit)
    show('is used by', (f'object {e["obj"]:>3}: {e["functions"]} functions ({e["calls"]} calls), {e["data"]} data'
                        for e in sorted((e for e in links if e['needs'] == str(n)), key=lambda e: -int(e['calls']))
                        if e['functions'] != '0' or e['data'] != '0'), limit)
    show('hardest functions', (f'{float(f["points"]):6.1f} points {f["size"]:>6} bytes  {mangled.pretty(f["name"])}' for f in
                               sorted((f for f in by.values() if f['obj'] == str(n)), key=lambda f: -float(f['points']))), min(limit, 10))


def one_header(name, limit):
    h = next((h for h in table('headers') if h['header'] == name), None)
    if h is None:
        near = [h['header'] for h in table('headers') if name.lower() in h['header'].lower()]
        sys.exit('no such header' + ('; perhaps ' + ', '.join(near[:12]) if near else ''))
    print(f'{name}: ' + ('prepared before the first wave, ' if h['hub'] else '') + (f'home object {h["home_obj"]}, settled in wave {h["settled_in_wave"]}'
          if h['home_obj'] else 'no home (only inline functions or data)'))
    print(f'  bases: {h["bases"] or "none known"}\n  needed in full by {h["objects_needing"]} objects: {h["objects"]}')
    seen = {}
    for m in table('members'):
        if re.sub(r'<.*', '', m['class'].split('::')[0]) == name:
            e = seen.setdefault((m['class'], int(m['offset'])), [0, set(), m['type_if_known']])
            e[0] += int(m['times'])
            e[1].add(m['obj'])
    show('members used', (f'{c}+0x{off:X}  {n} x in {len(obs)} objects' + (f'  {t} *' if t else '')
                          for (c, off), (n, obs, t) in sorted(seen.items())), limit)
    show('slots called', (f'{v["class"]}+{v["offset"]} slot {v["slot"]}: {int(v["calls_declared"]) + int(v["calls_inferred"])} x, {v["possible"]} possible  '
                          f'{mangled.pretty(v["name"])}' for v in table('virtual') if v['class'].split('::')[0] == name), limit)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('name', nargs='?')
    ap.add_argument('--obj', type=int)
    ap.add_argument('--class', dest='header')
    ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    if not (a.name or a.obj or a.header):
        ap.error('a name, --obj or --class')
    fresh()
    limit = 10 ** 9 if a.all else LIMIT
    if a.header:
        return one_header(a.header, limit)
    by = {f['addr']: f for f in table('functions')}
    if a.obj and not a.name:
        return one_object(a.obj, by, limit)
    if re.fullmatch(r'0x[0-9a-fA-F]+', a.name):
        v = int(a.name, 16)
        hits = [f for f in by.values() if int(f['addr'], 16) <= v < int(f['addr'], 16) + int(f['size'])]
    else:
        hits = [f for f in by.values() if f['name'] == a.name] or [f for f in by.values() if mangled.pretty(f['name']) == a.name] or \
            [f for f in by.values() if a.name in f['name'] or a.name in mangled.pretty(f['name'])]
    if a.obj:
        hits = [f for f in hits if f['obj'] == str(a.obj)]
    if not hits:
        uses = [d for d in table('data') if a.name in d['name'] or a.name.lower() == d['data'].lower()]
        for name in sorted({d['name'] for d in uses})[:limit]:
            show(f'{mangled.pretty(name)} is used by', (f'{d["use"]:8} {d["times"]:>3} x  {d["function"]} obj {d["obj"]:>3}  '
                 f'{mangled.pretty(by[d["function"]]["name"]) if d["function"] in by else ""}' for d in uses if d['name'] == name), limit)
        if not uses:
            sys.exit('no such function or data')
    for f in hits[:limit] if len(hits) > 3 else ():
        print(f'{f["addr"]} obj {f["obj"]:>3} {f["size"]:>6} bytes  {mangled.pretty(f["name"])}')
    if len(hits) > limit:
        print(f'... {len(hits) - limit} more')
    if len(hits) <= 3:
        for f in hits:
            one_function(f, by, limit)


if __name__ == '__main__':
    main()
