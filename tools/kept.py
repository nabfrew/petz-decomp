"""Results that take long to make, kept in build/kept/ until something they are made from changes.

    a = kept('analysis', lambda: Analysis(original()))
    kept(name, make, also=...)      `also`: what goes in besides files; anything whose repr() tells it apart

Never by hand: which files a result hangs on is not listed anywhere but seen. From the import of this module on,
Python tells of every file that is opened and of every folder that is listed; all those, up to the end of the making,
are written down with their content's hash. A kept result is only used if each of them has the same content, each
folder the same names, and if all of tools/*.py but the tests, the exe, Python and capstone are the same. What is not
seen that way: a mere question whether a file exists, and the environment (PETZ_GAME is in the key). What was read
of src/, include/ and build/ before the making begins does not count (another part of the program compiled it);
what the making itself reads there does, and with something from build/ the result is not kept at all.
Not kept: anything that is compiled from src/ (tools/compile.py has its own key), and nothing that make_map.py makes.
"""
import functools
import hashlib
import json
import os
import pickle
import sys
import tempfile
from pathlib import Path

import capstone

from pecoff import EXE_SHA1, ROOT
from store import own_tools

FOLDER = ROOT / 'build' / 'kept'
_files, _folders = set(), set()
_own = tuple(os.path.normcase(os.path.abspath(p)) + os.sep for p in {sys.prefix, sys.base_prefix})


def _place(p):
    """The full path, or None for what is in the key already or belongs to Python."""
    try:
        p = os.path.normcase(os.path.abspath(os.fsdecode(p)))
    except (TypeError, ValueError):
        return None
    if p.startswith(_own) or p.endswith('.pyc') or p == _ORIGINAL or p.startswith(_KEPT):
        return None
    return p


_ORIGINAL = os.path.normcase(str(ROOT / 'build' / 'original.pickle'))  # hangs on the exe and the tools alone
_BUILD = os.path.normcase(str(ROOT / 'build')) + os.sep
_OTHERS = _BUILD, *(os.path.normcase(str(ROOT / n)) + os.sep for n in ('src', 'include'))
_KEPT = os.path.normcase(str(FOLDER)) + os.sep  # each has what it hangs on in its own list


def _seen(event, args):
    if event == 'open':
        path, mode, flags = args
        if isinstance(path, int) or not isinstance(mode, str) and flags & (os.O_WRONLY | os.O_RDWR) or \
                isinstance(mode, str) and mode[:1] in ('w', 'a', 'x'):
            return
        if (p := _place(path)):
            _files.add(p)
    elif event in ('os.listdir', 'os.scandir'):
        if args and not isinstance(args[0], int) and (p := _place(args[0] or '.')):
            _folders.add(p)


sys.addaudithook(_seen)


@functools.lru_cache(None)
def _hash(path):
    with open(path, 'rb') as f:
        return hashlib.sha1(f.read()).hexdigest()


def _names(folder):
    return hashlib.sha1('\0'.join(sorted(os.listdir(folder))).encode('utf-8', 'surrogateescape')).hexdigest()


def _base(also):
    h = hashlib.sha1(f'{EXE_SHA1} {sys.version} {capstone.__version__} {os.environ.get("PETZ_GAME")} {also!r}'.encode())
    for p in own_tools(ROOT):
        h.update(p.name.encode() + b'\0' + p.read_bytes())
    return h.hexdigest()


class Note:
    """The small result of a trial with the compiler (tools/names.py, tools/thunk_order.py), a list that json can hold.
    key: the key of compile.build, which has the source with its headers, flags and compiler in it, and what else
    tells the trial apart. All of tools/ and the exe are in it besides."""
    def __init__(self, what, key):
        self.path = FOLDER / f'{what}_{_base(key)[:20]}'

    def read(self):
        """The list, None if there is none."""
        try:
            out = json.loads(self.path.read_text())
        except (OSError, ValueError):
            return None
        return out if isinstance(out, list) and out else None

    def write(self, out):
        FOLDER.mkdir(parents=True, exist_ok=True)
        f, temp = tempfile.mkstemp(dir=FOLDER)
        with open(f, 'w') as h:
            json.dump(out, h)
        try:
            os.replace(temp, self.path)
        except PermissionError:  # another process has it open, with the same in it
            os.unlink(temp)


def _same(note, base):
    return note['base'] == base and all(_names(p) == v for p, v in note['folders'].items()) and \
        all(_hash(p) == v for p, v in note['files'].items())


def kept(name, make, also=None):
    path, base = FOLDER / name, _base(also)
    try:
        with open(path, 'rb') as f:
            note = json.loads(f.readline())
            if _same(note, base):
                data = f.read()
                if hashlib.sha1(data).hexdigest() == note['data']:
                    _files.update(note['files'])  # what is made with this result hangs on them too
                    _folders.update(note['folders'])
                    return pickle.loads(data)
    except (OSError, ValueError, KeyError, EOFError, pickle.UnpicklingError, AttributeError, ImportError):
        pass
    before = [{p for p in s if not (p + os.sep).startswith(_OTHERS)} for s in (_files, _folders)]
    _files.clear(), _folders.clear()
    out = make()
    for s, was in zip((_files, _folders), before):
        if any(p.startswith(_BUILD) for p in s):
            return out
        s |= was
    files, folders = {}, {}
    try:
        for p in sorted(_files):
            files[p] = _hash(p)
        for p in sorted(_folders):
            folders[p] = _names(p)
    except OSError:  # something it was made from is gone again: not to be kept
        return out
    data = pickle.dumps(out, pickle.HIGHEST_PROTOCOL)
    note = {'base': base, 'data': hashlib.sha1(data).hexdigest(), 'files': files, 'folders': folders}
    FOLDER.mkdir(parents=True, exist_ok=True)
    part = path.with_name(f'{name}.{os.getpid()}')
    part.write_bytes(json.dumps(note).encode() + b'\n' + data)
    try:
        os.replace(part, path)
    except PermissionError:  # another process is reading it: that one is as good
        os.remove(part)
    return out
