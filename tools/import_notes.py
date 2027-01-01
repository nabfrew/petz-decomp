"""Collects what petz-re's documents, notes and labels say about offsets in classes into
tools/class_notes.csv, once: class, offset, what is said, where. Only reads there. The names in these
sentences are petz-re's own, not the original's.

    python tools/import_notes.py ../petz-re
"""
import csv
import re
import sys
from pathlib import Path

from classmap import ClassMap
from original import original
from pecoff import ROOT

HEX = r'\+ ?0x([0-9A-Fa-f]{1,5})\b(?!-)'
CLASS = r'\b([A-Z]\w*(?:::[A-Z]\w*)*)'


def clean(t):
    t = re.sub(r'[`*]', '', t)
    t = re.sub(r'^[\s|:=()/,-]+|[\s|(,;:/-]+$', '', re.sub(r'\s+', ' ', t))
    return t if len(t) < 110 else t[:107].rsplit(' ', 1)[0] + ' ...'


def sentence(t):
    """What stands behind an offset, to the end of the thought."""
    t = t.lstrip('`* ')
    m = re.match(r'\s*\(([^()]*(?:\([^()]*\)[^()]*)*)\)', t) or re.match(r'\s*(?:=|:|is|holds)\s+([^;|.]*)', t)
    return clean(m[1]) if m else ''


def before(t):
    """The last words in front of an offset: `the drop height (+0x3C70`."""
    m = re.search(r"([A-Za-z][\w'-]*(?: [\w'-]+){0,4}) ?\(?`?$", t.rstrip('`* ('))
    return clean(m[1]) if m else ''


def near(text, cls, out, where, how):
    """Offsets without a class, in a line about one class only."""
    for m in re.finditer(r'(?:^|[\s(,;=`]|this ?)' + HEX, text):
        said = sentence(text[m.end():])
        if not re.search('[A-Za-z]{2}', said):
            said = before(text[:m.start() + 1])
        if said:
            out.append((cls, int(m[1], 16), said, where, how))


def from_text(path, classes, out):
    head = None
    for line in path.read_text('utf-8', 'replace').split('\n'):
        if line.startswith('#') or re.match(r'\s*\*\*`?[A-Z]\w+', line):
            found = [c for c in re.findall(CLASS, line) if c in classes]
            head = found[0] if len(set(found)) == 1 else None
        row = re.match(r'\|\s*`?' + HEX + r'(?:\[\w+\])?`?\s*\|(.*)\|\s*$', line)
        if row and head:
            cells = [clean(c) for c in row[2].split('|')]
            out.append((head, int(row[1], 16), clean(': '.join(c for c in cells if c)), path.name, 'table'))
        for m in re.finditer(CLASS + r'`? ?' + HEX, line):
            if m[1] in classes and (said := sentence(line[m.end():])):
                out.append((m[1], int(m[2], 16), said, path.name, 'text'))
        here = {c for c in re.findall(CLASS, line) if c in classes}
        if not row and (len(here) == 1 or not here and head):
            near(line, here.pop() if here else head, out, path.name, 'near the name')


def from_labels(path, classes, out):
    with path.open(encoding='utf-8', errors='replace', newline='') as f:
        for r in csv.DictReader(f):
            text, name = r.get('comment') or '', r.get('name') or ''
            for m in re.finditer(CLASS + '`? ?' + HEX, text):
                if m[1] in classes and (said := sentence(text[m.end():])):
                    out.append((m[1], int(m[2], 16), said, path.name, 'text'))
            cls = name.rpartition('::')[0]
            if cls in classes:
                near(text, cls, out, path.name, 'label of ' + name)


def main():
    root = Path(sys.argv[1])
    classes = set(ClassMap(original()).classes)
    out = []
    for p in sorted([*(root / 'docs').glob('*.md'), *(root / 'notes').glob('*.md')]):
        from_text(p, classes, out)
    for p in sorted([*root.glob('labels*.csv'), *(root / 'notes').glob('labels*.csv')]):
        from_labels(p, classes, out)
    seen, rows = set(), []
    for c, off, said, where, how in out:
        if (c, off, said) not in seen and re.search('[A-Za-z]{2}', said):
            seen.add((c, off, said))
            rows.append((c, f'0x{off:04x}', said, where, how))
    rows.sort(key=lambda r: (r[0], int(r[1], 16)))
    with (ROOT / 'tools/class_notes.csv').open('w', encoding='utf-8', newline='') as f:
        w = csv.writer(f, lineterminator='\n')
        w.writerow('class offset said file how'.split())
        w.writerows(rows)
    print(len(rows), 'statements about', len({r[:2] for r in rows}), 'offsets of', len({r[0] for r in rows}), 'classes')


if __name__ == '__main__':
    main()
