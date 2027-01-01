"""Decorated names of Visual C++ 6 taken apart, and types written as C++ again.

    from demangle import parse
    n = parse('?GetType@ClothingInfo@@SA?AW4EClothType@@PBD@Z')
    n.scope, n.name, n.kind, n.access, n.member, n.const, n.conv, n.ret, n.args

    python tools/demangle.py NAME ...

Types are tuples, so they can be compared and searched:
    ('int',)  ('ptr', cv, type)  ('ref', cv, type)   cv of the pointer itself: '', 'const', ...
    ('cv', 'const', type)   ('class'|'struct'|'union'|'enum', 'Outer::Name')
    ('array', (dims), type)   ('func', conv, ret, args)   ('memfunc', class, cv, conv, ret, args)
The tests compare the result with Windows' own UnDecorateSymbolName for every name of the exe.
"""
import functools
import re
import sys

BASIC = {'X': 'void', 'D': 'char', 'C': 'signed char', 'E': 'unsigned char', 'F': 'short', 'G': 'unsigned short',
         'H': 'int', 'I': 'unsigned int', 'J': 'long', 'K': 'unsigned long', 'M': 'float', 'N': 'double',
         'O': 'long double', 'Z': '...'}
BASIC2 = {'N': 'bool', 'J': '__int64', 'K': 'unsigned __int64', 'W': 'wchar_t'}
CV = {'A': '', 'B': 'const', 'C': 'volatile', 'D': 'const volatile'}
CONV = {'A': '__cdecl', 'C': '__pascal', 'E': '__thiscall', 'G': '__stdcall', 'I': '__fastcall'}
OPERATORS = {'2': 'new', '3': 'delete', '4': '=', '5': '>>', '6': '<<', '7': '!', '8': '==', '9': '!=', 'A': '[]',
             'C': '->', 'D': '*', 'E': '++', 'F': '--', 'G': '-', 'H': '+', 'I': '&', 'J': '->*', 'K': '/', 'L': '%',
             'M': '<', 'N': '<=', 'O': '>', 'P': '>=', 'Q': ',', 'R': '()', 'S': '~', 'T': '^', 'U': '|', 'V': '&&',
             'W': '||', 'X': '*=', 'Y': '+=', 'Z': '-=', '_0': '/=', '_1': '%=', '_2': '>>=', '_3': '<<=', '_4': '&=',
             '_5': '|=', '_6': '^=', '_U': 'new[]', '_V': 'delete[]'}
SPECIAL = {'_7': 'vtable', '_8': 'vbtable', '_C': 'string', '_D': 'vbase dtor', '_E': 'vector dtor',
           '_F': 'default ctor closure', '_G': 'scalar dtor', '_H': 'vector ctor iterator',
           '_I': 'vector dtor iterator', '_J': 'vector vbase ctor iterator', '_L': 'eh vector ctor iterator',
           '_M': 'eh vector dtor iterator', '_N': 'eh vector vbase ctor iterator', '_O': 'copy ctor closure',
           '_S': 'local vtable', '_9': 'vcall'}
RTTI = {'0': 'type', '1': 'base', '2': 'base array', '3': 'hierarchy', '4': 'locator'}


class Name:
    """kind: function, data, vtable, vbtable, rtti ...; special: ctor, dtor, operator, conversion,
    or one of SPECIAL's values for compiler-made functions."""
    __slots__ = 'text kind scope name special access member const conv ret args type target thunk'.split()

    def __init__(self, text):
        for s in self.__slots__:
            setattr(self, s, None)
        self.text = text

    @property
    def cls(self):
        return '::'.join(self.scope)


class Bad(ValueError):
    pass


class Parser:
    def __init__(self, text):
        self.s, self.i, self.names, self.types = text, 0, [], []

    def peek(self, n=1):
        return self.s[self.i:self.i + n]

    def take(self, n=1):
        r = self.s[self.i:self.i + n]
        if len(r) < n:
            raise Bad(f'{self.s}: ends too early')
        self.i += n
        return r

    def eat(self, t):
        if self.s.startswith(t, self.i):
            self.i += len(t)
            return True
        return False

    def fail(self, why):
        raise Bad(f'{self.s}: {why} at {self.i}: {self.s[self.i:self.i + 20]}')

    # -- how names that hold other names are written; tools/mangled.py has its own way
    def write(self, t):
        return show(t)

    def join(self, name, args):
        t = ','.join(args)
        return f'{name}<{t}{" " if t.endswith(">") else ""}>'

    def inside(self, f, n):
        """The scope inside a function."""
        return f'`{f.cls + "::" if f.scope else ""}{f.name}\'::`{n}\''

    def number(self):
        sign = -1 if self.eat('?') else 1
        c = self.take()
        if c.isdigit():
            return sign * (int(c) + 1)
        v = 0
        while c != '@':
            if not 'A' <= c <= 'P':
                self.fail('bad number')
            v = v * 16 + ord(c) - 65
            c = self.take()
        v *= sign
        return v - (1 << 32) if v >= 1 << 31 else v  # 32 bits, some written without the sign

    def piece(self):
        """One part of a qualified name."""
        if self.peek().isdigit():
            return self.names[int(self.take())]
        if self.eat('?$'):
            r = self.template()
        elif self.peek() == '?' and self.peek(2)[1:].isdigit() or re.match(r'\?[A-P]+@\?', self.s[self.i:]):
            self.take()
            n = self.number()
            if not self.eat('?'):
                self.fail('scope')
            inner = type(self)(self.s[self.i:])
            f = inner.symbol()
            self.i += inner.i
            return self.inside(f, n)
        else:
            e = self.s.find('@', self.i)
            if e < 0:
                self.fail('name without end')
            r = self.s[self.i:e]
            self.i = e + 1
        self.remember(r)
        return r

    def remember(self, name):
        if name not in self.names and len(self.names) < 10:
            self.names.append(name)

    def template(self):
        """After `?$`: a name and its arguments, with back references of its own."""
        outer = self.names, self.types
        self.names, self.types = [], []
        name = self.piece()
        args = []
        while not self.eat('@'):
            if self.eat('$0'):
                args.append(str(self.number()))
            elif self.eat('$1'):
                inner = Parser(self.s[self.i:])
                f = inner.symbol()
                self.i += inner.i
                args.append('&' + '::'.join(f.scope + (f.name,)))
            else:
                args.append(self.write(self.arg()))
        self.names, self.types = outer
        return self.join(name, args)

    def qualified(self):
        """Outer to inner."""
        parts = []
        while not self.eat('@'):
            parts.append(self.piece())
        return tuple(reversed(parts))

    def udt(self):
        c = self.take()
        if c == 'W':
            self.take()  # the size: always 4 (int)
        return {'T': 'union', 'U': 'struct', 'V': 'class', 'W': 'enum'}[c], '::'.join(self.qualified())

    def type(self):
        c = self.peek()
        if c in 'TUVW':
            return self.udt()
        if self.eat('?'):  # a class or enum by value as result
            cv = CV[self.take()]
            t = self.type()
            return ('cv', cv, t) if cv else t
        self.take()
        if c == '_':
            return BASIC2[self.take()],
        if c in 'PQRSA':
            own = {'P': '', 'Q': 'const', 'R': 'volatile', 'S': 'const volatile', 'A': ''}[c]
            what = 'ref' if c == 'A' else 'ptr'
            if self.eat('6'):
                return what, own, self.function_type()
            if self.eat('8'):
                cls = '::'.join(self.qualified())
                cv = CV[self.take()]
                return what, own, ('memfunc', cls, cv) + self.function_type()[1:]
            k = self.take()
            if k in 'QRST':
                cls = '::'.join(self.qualified())
                return what, own, ('member', cls, self.type())
            cv = CV[k]
            t = self.array() if self.peek() == 'Y' else self.type()
            if t[0] == 'ptr' and t[1] == cv:  # PBQ..: the const of the pointer pointed to, said twice
                cv = ''
            return what, own, ('cv', cv, t) if cv else t
        if c in BASIC:
            return BASIC[c],
        self.i -= 1
        self.fail('unknown type')

    def array(self):
        self.take()
        dims = tuple(self.number() for _ in range(self.number()))
        return 'array', dims, self.type()

    def arg(self):
        if self.peek().isdigit():
            return self.types[int(self.take())]
        a = self.i
        t = self.type()
        if self.i - a > 1 and len(self.types) < 10:
            self.types.append(t)
        return t

    def args(self):
        if self.eat('X'):
            return ()
        out = []
        while True:
            if self.eat('@'):
                return tuple(out)
            if self.eat('Z'):
                return tuple(out) + (('...',),)
            out.append(self.arg())

    def function_type(self):
        conv = CONV[self.take()]
        ret = None if self.eat('@') else self.type()
        args = self.args()
        if not self.eat('Z'):
            self.fail('throw list')
        return 'func', conv, ret, args

    def symbol(self):
        n = Name(self.s)
        if not self.eat('?'):
            self.fail('not decorated')
        rtti = None
        if self.eat('?_R'):
            rtti = self.take()
            n.kind, n.special = 'rtti', RTTI[rtti]
            if rtti == '0':
                n.type = self.type()
                n.scope, n.name = tuple(split_scope(n.type[1])), ''
                self.eat('@8')
                return n
            if rtti == '1':
                n.target = tuple(self.number() for _ in range(4))  # mdisp, pdisp, vdisp, attributes
            n.scope, n.name = self.qualified(), ''
            if rtti == '4':
                n.kind = 'rtti'
                self.take(2)  # 6B
                n.target = self.targets()
            else:
                self.eat('8')
            return n
        if self.eat('?'):
            if self.eat('$'):
                n.name = self.template()
                self.remember(n.name)
            else:
                c = self.take()
                if c == '_':
                    c += self.take()
                if c in '01':
                    n.special = 'ctor' if c == '0' else 'dtor'
                elif c == 'B':
                    n.special, n.name = 'conversion', 'operator '
                elif c in OPERATORS:
                    n.special, n.name = 'operator', 'operator' + (' ' if OPERATORS[c][0].isalpha() else '') + OPERATORS[c]
                elif c in SPECIAL:
                    n.special, n.name = SPECIAL[c], f'`{SPECIAL[c]}\''
                    if c == '_C':
                        n.kind, n.scope = 'string', ()
                        self.i = len(self.s)
                        return n
                else:
                    self.fail(f'unknown special name {c}')
        else:
            n.name = self.piece()
        n.scope = self.qualified()
        if n.special == 'ctor':
            n.name = bare(n.scope[-1])
        elif n.special == 'dtor':
            n.name = '~' + bare(n.scope[-1])
        c = self.take()
        if c in '01234':
            n.kind = 'data'
            n.access = {'0': 'private', '1': 'protected', '2': 'public'}.get(c, '')
            n.member = 'static' if c in '012' else 'local static' if c == '4' else ''
            t = self.type() if self.peek() != 'Y' else self.array()
            cv = CV[self.take()]  # of a pointer: what it points to, once more, not the pointer itself
            n.type = ('cv', cv, t) if cv and t[0] not in ('ptr', 'ref') else t
            n.const = cv
        elif c in '67':
            n.kind = 'vtable' if c == '6' else 'vbtable'
            self.take()
            n.target = self.targets()
        elif c in 'YZ':
            n.kind, n.access, n.member = 'function', '', ''
            _, n.conv, n.ret, n.args = self.function_type()
        elif 'A' <= c <= 'X':
            k = ord(c) - 65
            n.kind = 'function'
            n.access = ('private', 'protected', 'public')[k // 8]
            n.member = ('', 'static', 'virtual', 'virtual')[k % 8 // 2]
            if k % 8 // 2 == 3:
                n.thunk = (self.number(),)
            n.const = '' if n.member == 'static' else CV[self.take()]
            _, n.conv, n.ret, n.args = self.function_type()
        elif c == '$' and self.eat('B'):  # calls the virtual function at a place in the vtable
            n.kind = 'vcall'
            self.number()
            self.take(2)
        elif c == '$' and self.peek() in '012345':
            k = int(self.take())
            n.kind, n.member = 'function', 'virtual'
            n.access = ('private', 'protected', 'public')[k // 2]
            n.thunk = (self.number(), self.number())  # vtordisp, adjustment
            n.const = CV[self.take()]
            _, n.conv, n.ret, n.args = self.function_type()
        else:
            self.i -= 1
            self.fail('unknown symbol code')
        if n.special == 'conversion':
            n.name = 'operator ' + show(n.ret)
        return n

    def targets(self):
        out = []
        while not self.eat('@'):
            out.append('::'.join(self.qualified()))
        return tuple(out)


def split_scope(name):
    """'A<B::C>::D' -> ['A<B::C>', 'D']"""
    out, depth, start, i = [], 0, 0, 0
    while i < len(name):
        c = name[i]
        depth += (c in '<`') - (c in '>\'')
        if name.startswith('::', i) and not depth:
            out.append(name[start:i])
            start = i = i + 2
            continue
        i += 1
    return out + [name[start:]]


def bare(name):
    return name.split('<')[0]


def show(t, inner=''):
    """The type as C++, around the declared thing `inner`."""
    if t is None:
        return inner
    k = t[0]
    sp = ' ' + inner if inner and inner[0] not in ')' else inner
    if len(t) == 1:
        return k + sp
    if k in ('class', 'struct', 'union', 'enum'):
        return f'{k} {t[1]}{sp}'
    if k == 'cv':
        if t[2][0] in ('ptr', 'ref'):
            return show(t[2], t[1] + sp)
        if t[2][0] == 'array':
            return show((t[2][0], t[2][1], ('cv', t[1], t[2][2])), inner)
        return show(t[2], t[1] + sp)
    if k in ('ptr', 'ref'):
        mark = '*' if k == 'ptr' else '&'
        own = f'{mark}{t[1]}' + (' ' if t[1] and inner else '') + inner
        to = t[2]
        base = to[2] if to[0] == 'cv' else to
        if base[0] == 'array':
            return show(to, f'({own})')
        if base[0] == 'func':
            return show(base[2], f'({base[1]} {own})({show_args(base[3])})')
        if base[0] == 'memfunc':
            return show(base[4], f'({base[3]} {base[1]}::{own})({show_args(base[5])}){base[2] and " " + base[2]}')
        if base[0] == 'member':
            return show(base[2], f'{base[1]}::{own}')
        return show(to, own)
    if k == 'array':
        return show(t[2], inner + ''.join(f'[{d}]' for d in t[1]))
    raise ValueError(t)


def show_args(args):
    return ','.join(show(a) for a in args) if args else 'void'


@functools.lru_cache(None)
def parse(text):
    p = Parser(text)
    n = p.symbol()
    if p.i != len(text):
        p.fail('left over')
    return n


def full(n):
    """As Windows writes it, for comparing."""
    s = '::'.join(n.scope + (n.name,)) if n.name else n.cls
    if n.kind == 'data':
        return (f'{n.access}: ' if n.access else '') + ('static ' if n.member == 'static' else '') + show(n.type, s)
    if n.kind == 'function':
        head = (f'{n.access}: ' if n.access else '') + (n.member + ' ' if n.member else '')
        tail = f'({show_args(n.args)})' + (n.const or '')
        name = f'{n.conv} {s}{tail}'
        if n.special == 'conversion':
            return head + name
        return head + (show(n.ret, name) if n.ret else name)
    return s


def types_in(t):
    """All (tag, name) of classes and enums inside a type."""
    if not isinstance(t, tuple):
        return
    if len(t) == 2 and t[0] in ('class', 'struct', 'union', 'enum') and isinstance(t[1], str):
        yield t
        return
    if t and t[0] == 'memfunc':
        yield 'class', t[1]
    for x in t:
        yield from types_in(x)


if __name__ == '__main__':
    for a in sys.argv[1:]:
        print(full(parse(a)))
