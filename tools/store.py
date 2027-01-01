"""Results shared by all worktrees of this repository, each under the hash of all that goes into it.

    store.get(what, key)            the bytes, None if there are none
    store.put(what, key, data)
    what: a short word; key: anything whose repr() tells the result apart by content, never by a path or a time

They stand in build/shared/ of the main checkout, so that checks that run in several worktrees find what another has
made. To every key come all of tools/*.py but the tests, the exe, Python and capstone: after a change of any tool nothing old is found.

Two writers cannot spoil a file: each writes one of its own and then puts it in its place, whole, and both hold the
same. Every file begins with the hash of what follows; one that does not fit is taken as not there. What was not
used for DAYS days is thrown away. Who has reason not to trust it can delete the folder at any time.

What may be kept here hangs on nothing but its key. `tools/progress.py --fresh`, a part of every full check, compiles
all sources without looking here, and fails if what is kept under the same key is not the same.
"""
import functools
import hashlib
import os
import sys
import tempfile
import time
import zlib
from pathlib import Path

from pecoff import EXE_SHA1, ROOT

DAYS = 3


def main_checkout(root=ROOT):
    """The checkout that this worktree belongs to, or root itself."""
    try:
        text = (root / '.git').read_text()
        top = Path(text.split('gitdir:', 1)[1].strip())
        common = (top / (top / 'commondir').read_text().strip()).resolve()
        return common.parent if common.name == '.git' and common.parent.is_dir() else root
    except (OSError, IndexError):  # .git is a folder: this is the main checkout
        return root


FOLDER = main_checkout() / 'build' / 'shared'  # None: nothing is shared (the tests of what is kept)


def own_tools(root):
    """All of tools/ but the tests, which no tool imports."""
    return sorted(p for p in (root / 'tools').glob('*.py') if not p.name.startswith('test_'))


@functools.lru_cache(None)
def base():
    import capstone
    h = hashlib.sha1(f'{EXE_SHA1} {sys.version} {capstone.__version__}'.encode())
    for p in own_tools(ROOT):
        h.update(p.name.encode() + b'\0' + p.read_bytes())
    return h.hexdigest()


def place(what, key):
    return FOLDER / (what + '_' + hashlib.sha1(f'{base()} {what} {key!r}'.encode()).hexdigest())


def get(what, key):
    if FOLDER is None:
        return None
    p = place(what, key)
    try:
        raw = p.read_bytes()
        if raw[:20] != hashlib.sha1(raw[20:]).digest():
            return None
        if time.time() - p.stat().st_mtime > 3600:
            os.utime(p)  # still in use
        return zlib.decompress(raw[20:])
    except (OSError, zlib.error):
        return None


def put(what, key, data):
    if FOLDER is None:
        return
    temp = None
    try:
        FOLDER.mkdir(parents=True, exist_ok=True)
        f, temp = tempfile.mkstemp(dir=FOLDER)
        packed = zlib.compress(data, 1)
        with open(f, 'wb') as h:
            h.write(hashlib.sha1(packed).digest() + packed)
        os.replace(temp, place(what, key))
    except OSError:  # another process reads it, with the same in it; or there is no room: it is only not kept
        if temp:
            try:
                os.unlink(temp)
            except OSError:
                pass


def clean(days=DAYS):
    """Throws away what nobody has used for so long."""
    if FOLDER is None:
        return
    try:
        for e in os.scandir(FOLDER):
            if time.time() - e.stat().st_mtime > days * 86400:
                os.unlink(e.path)
    except OSError:
        pass
