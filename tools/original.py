"""The original exe, ready for comparing: what tools/model.py finds, kept in build/ so that it loads
in half a second. The copy is made again when the exe, one of the tools behind it, Python or capstone changes.

    from original import original
    o = original()           # the Model, plus o.named, o.of_object, o.funclets_of, o.text_of(...)
"""
import collections
import functools
import hashlib
import os
import pickle
import re
import sys

import capstone

from model import Model, data_owners
from pecoff import EXE, EXE_SHA1, ROOT, Image, game_dir

# names in which the compiler counted: the number says nothing about the source
COUNTED = re.compile(r'^(\$T|\$L|\$SG|\$S|_\$E|_\$S)\d+$')


class Original(Model):
    def __init__(self, image):
        super().__init__(image)
        self.named = collections.defaultdict(list)  # every name of a function -> functions
        for f in self.functions:
            for n in f.names:
                self.named[n].append(f)
        self.funclets_of = {u.parent.rva: u for u in self.funclets}
        self.static_owner = {s.value: o.number for o in self.objects for s in o.symbols
                             if s.section > 0 and s.name != '.text'}
        self.data_named = collections.defaultdict(list)
        for a, syms in self.names.at.items():
            if not self.in_text(a):
                for s in syms:
                    self.data_named[s.name].append(a)

        self.data_of = collections.defaultdict(list)  # object -> rows of data_owners()
        self.open_data = []  # the rows without a certain object
        for row in data_owners(self):
            (self.data_of[row[4]] if row[4] else self.open_data).append(row)

    def owed_data(self, obj, table=None):
        """The rows of data_owners() that object obj must bring. Besides those with a certain object: where the
        exe leaves a choice, what config/data_owners.csv gives to obj, and, with the object left empty, what is
        not decided and may be obj's. Not among these: strings, vtables and the like, which several objects
        bring and which are compared from where they are used."""
        from link_split import RUNTIME, SHARED, Split
        shown = Split.shown([(r[0], r[1], r[4], r[2], r[3], r[6]) for r in self.open_data], *([table] if table else []))
        rows = [[*r[:4], shown.get(r[0], ''), *r[5:]] for r in self.open_data if r[2] <= obj <= r[3]]
        return self.data_of[obj] + [r for r in rows if r[4] in ('', obj) and r[6] not in RUNTIME
                                    and not r[6].startswith(SHARED) and not COUNTED.match(r[6])]

    def symbol_names(self, rva):
        return [s.name for s in self.names.at.get(rva, ())]

    def spelling(self, name):
        """An import can have two names (stricmp, _stricmp); which one the source used, the code does not show.
        This gives the one that label() gives."""
        return self.imported.get(name, name)

    @functools.cached_property
    def imported(self):
        return {s.name: l[0].name for l in self.names.at.values() if len(l) > 1 for s in l if s.name.startswith('__imp_')}

    def label(self, rva):
        """`name` or `name+0x12` of an address."""
        near = self.names.below(rva)
        if near is None:
            return f'0x{self.image.base + rva:08X}'
        name = self.names.at[near][0].name
        return name if near == rva else f'{name}+{rva - near:#x}'

    def find(self, text, obj=None):
        """Functions by exact name, address (0x00401000), or part of a name."""
        if re.fullmatch(r'0x[0-9a-fA-F]+', text):
            rva = int(text, 16) - self.image.base
            return [f for f in self.functions if f.rva <= rva < f.end]
        hits = self.named.get(text) or [f for f in self.functions if text in f.name]
        return [f for f in hits if obj is None or f.obj == obj]


def _key():
    h = hashlib.sha1(f'{EXE_SHA1} {sys.version} {capstone.__version__}'.encode())
    for n in ('pecoff.py', 'objbytes.py', 'model.py', 'original.py'):
        h.update((ROOT / 'tools' / n).read_bytes())
    return h.hexdigest()


def original():
    path = ROOT / 'build' / 'original.pickle'
    key = _key()
    exe = game_dir() / EXE
    data = exe.read_bytes()
    if hashlib.sha1(data).hexdigest() != EXE_SHA1:
        raise SystemExit(f'{exe}: not the known Petz 4.exe')
    try:
        with open(path, 'rb') as h:
            if h.read(40).decode('latin1') == key:
                return pickle.load(h)
    except (OSError, EOFError, pickle.UnpicklingError, AttributeError):
        pass
    o = Original(Image(exe))
    path.parent.mkdir(parents=True, exist_ok=True)
    part = path.with_suffix(f'.{os.getpid()}')
    with open(part, 'wb') as h:
        h.write(key.encode())
        pickle.dump(o, h, pickle.HIGHEST_PROTOCOL)
    try:
        os.replace(part, path)
    except PermissionError:  # another process is reading it: that one is as good
        os.remove(part)
    return o
