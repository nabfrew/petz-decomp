"""Compile a file of src/ with its flags, or take the object from build/ if nothing has changed.

    from compile import build
    r = build('src/Engine/Wave.cpp')     r.object (coff.Object), r.data (its bytes), r.ok, r.output, r.cached

    python tools/compile.py src/Engine/Wave.cpp      only compile, show the messages

Flags: config/files.csv. Every row whose `file` fits (`*`, `Toyz/*`, `Engine/Wave.cpp`) is applied, from
top to bottom: its flags are added, a flag with `-` before it (`-/YX`) is taken away, and `=` as the
first word forgets all rows above. A row for one file may also give the object number, for a file
whose name differs from docs/map/objects.csv.

An object is taken from build/ only if all of this is the same: the source, every file of include/
or src/ that it includes, the flags, the programs and headers of the compiler, and the object itself.
Under the same key it is shared with the other worktrees (tools/store.py), and there trials with further names and
the like are kept too. fresh=True compiles in any case, and says if what is shared is not the same.

The compiler sees the file under the name it had for its authors, C:\\Petz\\Alpo\\Source\\<folder>\\<file>,
because __FILE__ is in the exe. Every file has its own precompiled header, made and thrown away: with /YX
the order of the functions depends on whether one is in use, not on where it comes from.

The order of some thunks in files with several bases hangs on the length of every path that the compiler
sees or works out, and on the size of its environment (docs/checker.md, "The same in every folder"). So it
works in a folder whose path always has WORK letters, with copies of just the files that closure() names,
and is itself a copy whose path has TOOLS letters, and its environment is made new.

Several processes may build the same file at once: each compiles in a folder of its own and then puts
the finished object in its place. So take the content from r.data or r.object; the file may be replaced any time.
"""
import contextlib
import csv
import fnmatch
import functools
import hashlib
import json
import os
import re
import shutil
import sys
import tempfile
import time
import uuid
from pathlib import Path

import store
from coff import Object
from pecoff import ROOT
from toolchain import toolchain

SRC, INCLUDE, BUILD = ROOT / 'src', ROOT / 'include', ROOT / 'build'  # the tests set others
ORIGINAL_SOURCE = 'C:\\Petz\\Alpo\\Source\\'
ALWAYS = ['/nologo', '/c']
WORK, TOOLS = 175, 150  # letters of the two paths; WORK is picked by trial, see docs/checker.md

FORBIDDEN = re.compile(r'\b(__asm|_asm|asm|__emit|_emit|__declspec\s*\(\s*(?:naked|allocate)|'
                       r'code_seg|alloc_text)\b')
INCLUDES = re.compile(r'^[ \t]*#[ \t]*include[ \t]*(?:[<"]([^>"\n]+)[>"]|(\S.*))', re.M)
TOKENS = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)


class Refused(Exception):
    """The source has something that may not be used to match."""


def bare(text):
    """The text without comments and strings, line breaks kept, lines ending in \\ joined."""
    text = re.sub(r'(?:\\|\?\?/)\r?\n', '', text)
    return TOKENS.sub(lambda m: '""' if m[0][0] == '"' else '\n' * m[0].count('\n') or ' ', text)


def forbidden(text):
    """Forbidden words in a source text. Pieces glued with ## are looked at glued."""
    t = bare(text)
    found = {m.group(1) for m in FORBIDDEN.finditer(t)}
    if '##' in t:
        pieces = set(re.findall(r'\w+', t))
        for word in ('__asm', '_asm', '__emit', '_emit'):
            if any(word[:i] in pieces and word[i:] in pieces for i in range(1, len(word))):
                found.add(word + ' (glued with ##)')
    return sorted(found)


@functools.lru_cache(None)
def settings():
    with open(ROOT / 'config' / 'files.csv', newline='', encoding='utf-8') as h:
        return list(csv.DictReader(h))


def relative(path):
    try:
        return Path(path).resolve().relative_to(SRC.resolve()).as_posix()
    except ValueError:
        raise SystemExit(f'{path}: not in {SRC}')


def flags(rel):
    out = []
    for r in settings():
        if fnmatch.fnmatchcase(rel.lower(), r['file'].lower()):
            for w in r['flags'].split():
                if w == '=':
                    out = []
                elif w.startswith('-/'):
                    out = [x for x in out if x != w[1:]]
                else:
                    out.append(w)
    if not out:
        raise SystemExit(f'config/files.csv: no flags for {rel}')
    return out


def set_object(rel):
    """The object number that config/files.csv gives for exactly this file, or None."""
    return next((int(r['obj']) for r in settings() if r['file'].lower() == rel.lower() and r['obj']), None)


def sources():
    """All files of src/ that are compiled."""
    return sorted(p for p in SRC.rglob('*') if p.suffix.lower() in ('.cpp', '.c')) if SRC.is_dir() else []


@functools.lru_cache(4096)
def included(data):
    """[(name, macro)] of the #include lines of this content."""
    return INCLUDES.findall(data.decode('latin1'))


@functools.lru_cache(4096)
def forbidden_in(data):
    """forbidden() of this content; the same headers come with every file."""
    return forbidden(data.decode('latin1'))


def content_of(path):
    if _read is not None and path in _read:
        return _read[path]
    with open(path, 'rb') as h:
        data = h.read()
    if _read is not None:
        _read[path] = data
    return data


_read = None  # {path: content} while read_once() holds


@contextlib.contextmanager
def read_once():
    """In here every source and header is read once and then taken from memory: for a run over all sources, which
    open the same 200 headers 7,500 times. So all of them see the same state, too."""
    global _read
    was, _read = _read, {} if _read is None else _read
    try:
        yield
    finally:
        _read = was


def closure(path):
    """The file and all files of ours that it may include, whatever the #if's say:
    [(path, content)]. Files of the compiler are covered by the toolchain's key."""
    path, include = os.path.abspath(path), os.path.abspath(INCLUDE)
    todo, seen, asked, out = [path], set(), set(), []

    def ask(folder, name):  # each place once: nearly all headers ask for the same ones
        p = os.path.normpath(os.path.join(folder, name))
        if p not in asked:
            asked.add(p)
            if os.path.isfile(p):
                todo.append(p)
    while todo:
        p = todo.pop()
        k = os.path.normcase(p)
        if k in seen:
            continue
        seen.add(k)
        data = content_of(p)
        out.append((Path(p), data))
        for name, macro in included(data):
            if macro:  # #include MACRO: take everything
                todo += [str(q.absolute()) for top in (INCLUDE, SRC) if top.is_dir() for q in top.rglob('*') if q.is_file()]
            else:
                for folder in (os.path.dirname(p), os.path.dirname(path), include):
                    ask(folder, name)
    return sorted(out, key=lambda x: str(x[0]).lower())


def under_its_old_name(text, named, further=0, front=0):
    """The source as the compiler gets it: the file has its old name from below the last #include on.
    Not from the first line: a #line above them keeps the compiler from making a precompiled header.
    further: so many empty declarations stand between the two, only for tools/names.py.
    front: so many inline functions with a body stand before the first #include, only for tools/names.py."""
    lines = text.split(b'\n')
    at = max([i + 1 for i, l in enumerate(lines) if re.match(rb'[ \t]*#[ \t]*include\b', l)], default=0)
    names = [b' '.join(b'struct FurtherName%d;' % i for i in range(further))] if further else []
    own = [b' '.join(b'inline void FurtherFunction%d(int) {}' % i for i in range(front))] if front else []
    return b'\n'.join(own + lines[:at] + names + [b'#line %d "%s"' % (at + 1, named.replace('\\', '\\\\').encode('latin1'))] + lines[at:])


def in_the_copy(p):
    """Where a file of include/ or src/ stands in the folder that the compiler works in."""
    p = os.path.abspath(p)
    for top, name in (INCLUDE, 'include'), (SRC, 'src'):
        top = os.path.abspath(top) + os.sep
        if os.path.normcase(p).startswith(os.path.normcase(top)):
            return os.path.join(name, p[len(top):])
    raise Refused(f'{p}: neither in {INCLUDE} nor in {SRC}')


def in_place(folder, r, note):
    """The object of r comes to its place, and beside it what it hangs on. folder: for what is not ready yet."""
    tag = uuid.uuid4().hex[:8]
    made, text = folder / f'{r.path.name}.{tag}', folder / f'{note.name}.{tag}'
    made.write_bytes(r.data)
    text.write_text(json.dumps({'key': r.key, 'object': hashlib.sha1(r.data).hexdigest(), 'output': r.output,
                                'flags': r.flags, 'toolchain': r.toolchain.build}))
    patiently(note.unlink, True)
    patiently(os.replace, made, r.path)
    patiently(os.replace, text, note)


def as_long_as(folder, start, length):
    """A new name in the folder, so that the whole path has this length."""
    n = length - len(str(folder)) - 1 - len(start)
    if n < 8:
        raise SystemExit(f'{folder}: {8 - n} letters too long for the compiler, see docs/checker.md; '
                         'move the checkout to a shorter path')
    return folder / (start + uuid.uuid4().hex[:8].ljust(n, '_'))


@functools.lru_cache(None)
def tools_in_place(tc):
    """The compiler and its headers, copied once into build/, at a path of always the same length."""
    top = (ROOT / 'build').resolve()
    there = top / f'vc-{tc.build}-{tc.key[:12]}-'.ljust(TOOLS - len(str(top)) - 1, '_')
    if len(str(there)) != TOOLS:
        raise SystemExit(f'{top}: too long for the compiler, see docs/checker.md')
    if not there.is_dir():
        top.mkdir(parents=True, exist_ok=True)
        new = Path(tempfile.mkdtemp(prefix='v', dir=top))
        try:
            for part in ('bin', 'include', 'mfc/include'):
                shutil.copytree(tc.folder / part, new / part)
            try:
                patiently(os.rename, new, there)
            except OSError:
                if not there.is_dir():  # else another process was first
                    raise
        finally:
            shutil.rmtree(new, ignore_errors=True)
    return there


class Result:
    __slots__ = 'rel ok output cached object data toolchain flags path further front work key other'.split()


def patiently(do, *args):
    """Windows refuses to replace or delete a file while another process has it open: wait for it."""
    end = time.monotonic() + 30
    while True:
        try:
            return do(*args)
        except PermissionError:
            if time.monotonic() > end:
                raise
            time.sleep(0.01)


def content(obj):
    """All that an object holds but its time and what stands there for a debugger, which names the folder."""
    return [(s.name, s.flags, s.data, [(y.name, y.value, y.type, y.cls) for y in s.symbols], [(r.offset, r.type, r.symbol.name) for r in s.relocs])
            for s in obj.sections if not s.name.startswith('.debug')]


def from_store(key):
    """(object as bytes, messages) or None"""
    was = store.get('object', key)
    if was is None:
        return None
    output, data = was.split(b'\0', 1)
    return data, output.decode('utf-8')


def build(path, extra=(), fresh=False, tc=None, further=0, front=0, work=None):
    """Raises Refused; a compile error gives a result with ok = False.
    fresh: compiled in any case; r.other tells if the one shared under the same key is another.
    further: with so many further empty declarations in the copy that the compiler gets (tools/names.py). Such
    an object never comes to its place in build/, and tools/progress.py refuses to count it.
    front: with so many further inline functions in front of that copy (tools/names.py); the same holds.
    work: another length than WORK for the path of the folder, only for tools/thunk_order.py; the same holds."""
    tc = tc or toolchain()
    r = Result()
    r.rel, r.toolchain, r.object, r.data, r.cached, r.other = relative(path), tc, None, None, False, False
    r.further, r.front = further, front
    r.work = work or WORK
    trial = further or front or r.work != WORK
    r.flags = flags(r.rel) + list(extra)
    words = ' '.join(r.flags)
    if forbidden(words) or re.search(r'(?:^|\s)[/-](?:FI|T[cCpP]|Yu|link)|@', words):
        raise Refused(f'flags not allowed: {words}')  # these would bring in what is not looked at here
    files = closure(path)
    for p, data in files:
        bad = forbidden_in(data)
        if bad:
            raise Refused(f'{p}: not allowed here: {", ".join(bad)}')
    h = hashlib.sha1((tc.key + '\0' + '\0'.join(r.flags) + '\0' + Path(__file__).read_text('utf-8')).encode())
    for p, data in files:
        h.update(f'\0{in_the_copy(p).lower()}\0{len(data)}\0'.encode() + data)
    key = r.key = h.hexdigest()
    shared = key, r.rel, r.further, r.front, r.work
    stem = BUILD / f'obj-{tc.build}' / r.rel
    r.path = stem.with_name(stem.name + '.obj')
    note = stem.with_name(stem.name + '.json')
    if not fresh and not trial:
        try:
            was = json.loads(note.read_text())
            data = r.path.read_bytes()
            if was['key'] == key and was['object'] == hashlib.sha1(data).hexdigest():
                r.ok, r.output, r.cached, r.data, r.object = True, was['output'], True, data, Object(data)
                return r
        except (OSError, ValueError, KeyError):
            pass
    stem.parent.mkdir(parents=True, exist_ok=True)
    was = from_store(shared)
    if was and not fresh:
        r.ok, r.cached, (r.data, r.output) = True, True, was
        r.object = Object(r.data)
        if not trial:
            in_place(stem.parent, r, note)
        return r
    named = ORIGINAL_SOURCE + r.rel.replace('/', '\\')
    own = as_long_as(stem.parent.resolve(), 'c', r.work)  # a new one: another process may compile the same file now
    own.mkdir()
    try:
        for p, data in files:
            copy = own / in_the_copy(p)
            copy.parent.mkdir(parents=True, exist_ok=True)
            copy.write_bytes(data)
        (own / 'include').mkdir(exist_ok=True)
        temp, made = own / stem.name, own / r.path.name
        temp.write_bytes(under_its_old_name(Path(path).read_bytes(), named, further, front))
        code, out = tc.run('cl.exe', [*ALWAYS, *r.flags, '/I' + str(Path('src', r.rel).parent), '/Iinclude',
                                      f'/Fd{temp.stem}.pdb', f'/Fp{temp.stem}.pch', f'/Fo{made.name}', temp.name],
                           cwd=own, folder=tools_in_place(tc))
        out = '\n'.join(l for l in out.split('\n') if l.strip() and l.strip() != temp.name)
        r.output = out.replace(named, 'src/' + r.rel)
        r.ok = code == 0 and made.is_file()
        if r.ok:
            data = r.data = made.read_bytes()
            r.object = Object(data)
            r.other = bool(was) and content(Object(was[0])) != content(r.object)
            if not was:
                store.put('object', shared, r.output.encode('utf-8') + b'\0' + data)
        if trial:
            return r
        if r.ok:
            in_place(own, r, note)
        else:
            patiently(note.unlink, True)
            patiently(r.path.unlink, True)
    finally:
        shutil.rmtree(own, ignore_errors=True)
    return r


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    try:
        r = build(sys.argv[1], fresh=True)
    except Refused as e:
        sys.exit(f'REFUSED: {e}')
    print(r.toolchain.banner())
    print('flags:', ' '.join(r.flags))
    print(r.output or 'no messages')
    print(r.path if r.ok else 'FAILED')
    sys.exit(not r.ok)


if __name__ == '__main__':
    main()
