"""Decorated names in the short form that the tables in docs/calls/ use. The reading is done by
tools/demangle.py; here is only another way to write what it finds.

    parse('?Paint@XBallz@@UAEXPAVXDrawPort@@H@Z')
      -> Name(base='Paint', scope='XBallz', kind='virtual', conv='thiscall', type=Type of the result,
              args=[...])

`scope` is the class or namespace (`A::B`, `pfvector<ClothingInfo *,const char *>`), without `class`.
parse() gives None for a name without decoration or with something unknown in it.
"""
import collections
import functools

import demangle

Name = collections.namedtuple('Name', 'base scope kind access conv type args')
# what: 'basic' (text), 'class' (name), 'enum' (name), 'ptr' / 'ref' (to), 'func' (to = result, args), 'array' (to)
Type = collections.namedtuple('Type', 'what text to args')

UNUSED = 'type', 'base', 'string', 'local vtable'  # given back as unknown
BASES = {'base array': 'rtti bases', 'hierarchy': 'rtti hierarchy',
         'locator': 'rtti locator', 'vtable': 'vftable', 'conversion': 'operator cast', 'scalar dtor': 'scalar deleting dtor',
         'vector dtor': 'vector deleting dtor'}


class _Parser(demangle.Parser):
    """Writes the names inside templates and functions in the short form, too."""

    def write(self, t):
        return show(short(t))

    def join(self, name, args):
        return f'{name}<{",".join(args)}>'

    def inside(self, f, n):
        return f'{"::".join(f.scope + (_base(f),))}()#{n}'


def described(name):
    """The class that a type description `??_R0..` is of; None if it cannot be read."""
    try:
        return short(_Parser(name).symbol().type).text
    except (ValueError, KeyError, IndexError):
        return None


def _base(n):
    return n.special if n.special in ('ctor', 'dtor') else BASES.get(n.special) or (
        n.name if n.special in (None, 'operator') else n.special)


def short(t):
    """A type of tools/demangle.py as Type."""
    if t is None:
        return None
    k = t[0]
    if len(t) == 1:
        return Type('basic', k, None, None)
    if k in ('class', 'struct', 'union'):
        return Type('class', t[1], None, None)
    if k == 'enum':
        return Type('enum', t[1], None, None)
    if k == 'cv':
        s = short(t[2])
        return s._replace(text=f'{t[1]} {s.text}') if s.what in ('basic', 'class') else s
    if k == 'array':
        return Type('array', ''.join(f'[{d}]' for d in t[1]), short(t[2]), None)
    if k == 'func':
        return Type('func', t[1].lstrip('_'), short(t[2]), tuple(map(short, t[3])))
    cv, to = t[2][1:] if t[2][0] == 'cv' else (t[2][1] if t[2][0] == 'ptr' else '', t[2])
    if to[0] == 'memfunc':
        return Type('member', to[1], short(('func',) + to[3:]), None)
    return Type(k, cv and cv + ' ', short(to), None)


def show(t):
    if t is None:
        return ''
    if t.what in ('basic', 'class', 'enum'):
        return t.text
    if t.what == 'array':
        return show(t.to) + t.text
    if t.what in ('ptr', 'ref'):
        if t.to.what == 'func':
            return show(t.to.to) + ' (*)(' + ','.join(map(show, t.to.args)) + ')'
        return t.text + show(t.to) + (' *' if t.what == 'ptr' else ' &')
    if t.what == 'member':
        return f'{show(t.to.to)} ({t.text}::*)({",".join(map(show, t.to.args))})'
    return '?'


@functools.lru_cache(None)
def parse(name):
    p = _Parser(name)
    try:
        n = p.symbol()
    except (ValueError, KeyError, IndexError):
        return None
    scope = '::'.join(n.scope)
    if n.kind == 'function' and len(n.thunk or ()) < 2:
        kind = {'': 'method' if n.access else 'free'}.get(n.member, n.member)
        if n.thunk:
            kind = 'thunk'
        return Name(_base(n), scope, kind, n.access, n.conv.lstrip('_'), short(n.ret), tuple(map(short, n.args)))
    if n.kind == 'data':  # a const of its own is not told
        return Name(_base(n), scope, 'data', n.access, '', short(n.type[2] if n.type[0] == 'cv' else n.type), None)
    if n.special in UNUSED:
        return None
    if n.target is not None and n.special != 'base':
        return Name(_base(n), scope, 'table', n.target[0] if n.target else '', '', None, None)
    return Name(_base(n), scope, 'other', '', '', None, None)


def pretty(name):
    """`XBallz::Paint` for reading; the name itself when it is not decorated."""
    n = parse(name)
    if n is None:
        return name
    base = {'ctor': n.scope.split('::')[-1], 'dtor': '~' + n.scope.split('::')[-1]}.get(n.base, n.base)
    return f'{n.scope}::{base}' if n.scope else base


def classes_in(t, out=None, direct=True):
    """{class name: True if the type holds the class itself, False if only a pointer or reference}"""
    out = {} if out is None else out
    if t is None:
        return out
    if t.what == 'class':
        n = t.text.replace('const ', '', 1) if t.text.startswith('const ') else t.text
        out[n] = out.get(n, False) or direct
    elif t.what == 'member':
        out[t.text] = out.get(t.text, False)
    if t.to is not None:
        classes_in(t.to, out, direct and t.what == 'array')
    for a in t.args or ():
        classes_in(a, out, False)
    return out


def pointee(t):
    """Class name if t is a pointer or reference to a class."""
    if t is not None and t.what in ('ptr', 'ref') and t.to.what == 'class':
        n = t.to.text
        return n[6:] if n.startswith('const ') else n
    return None


def arg_size(t):
    """Bytes on the stack; None for a class passed by value (size unknown here)."""
    if t.what == 'class' or t.text == '...':
        return None
    return 8 if t.what == 'basic' and t.text in ('double', 'long double', '__int64', 'unsigned __int64') else 4
