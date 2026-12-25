"""The game's functions as C++ that compiles, each one checked: a tested first version to write units from.

  translate.py infer              works out the types of arguments and results that no header has (build/auto/types.json)
  translate.py MODULE...          writes build/auto/MODULE.cpp and what became of each function (MODULE.json)
  translate.py MODULE FIRST [LAST]   the same for a stretch of code, printed
  translate.py [MODULE...] --retry   again, what didn't work out before
  translate.py --summary
  translate.py --show REGEX COUNT    examples of functions whose result matches

The words in brackets after a result say what the version that worked did without: `calls` narrow types of other functions,
`own` its own, `bytes` bools as such, `raw` every type.

The output is made from the game's code by a program: it stays in build/. A unit in src/ is written by someone who has read
and understood it. Here methods are plain functions with their object as `self`, what no class describes yet is
field<type>(object, offset), and fn_/lbl_ stand for what has no name or no declaration.
"""
import collections
import concurrent.futures as cf
import ctypes
import functools
import json
import os
import re
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check  # noqa: E402
import draft  # noqa: E402
from armir import M32  # noqa: E402
from draft import SIZE, Function, World, flip, inverse, leaves, s32, tidy  # noqa: E402
from game import ROOT  # noqa: E402
from headers import CLANGXX, REFERENCE, STUBS, Headers  # noqa: E402

AUTO = os.path.join(ROOT, 'build', 'auto')
TYPES = os.path.join(AUTO, 'types.json')
FLAGS = [f for f in check.FLAGS if not f.startswith(('-std', '-W'))] + ['-std=gnu++20', '-w', '-fno-access-control', '-ferror-limit=0', '-Wno-reserved-user-defined-literal', '-I' + STUBS, '-I' + os.path.join(AUTO, 'patched')]
RUNS = 48
PRELUDE = '''#pragma once
// What the translated functions need besides the declarations.
#include <nsmb.hpp>

template <class T> inline T& field(const volatile void* p, long offset) { return *(T*)((unsigned char*)p + offset); }
template <class T> inline T& field(unsigned long p, long offset) { return *(T*)(p + offset); }
template <class T> inline volatile T& io(unsigned long address) { return *(volatile T*)address; }
template <class R, class F, class... A> inline R call(F f, A... a) { return ((R (*)(A...))(unsigned long)f)(a...); }
template <class R, class O, class... A> inline R vcall(O* o, long slot, A... a) { return (*(R (**)(O*, A...))(*(unsigned char**)o + slot))(o, a...); }
struct MemberFunction { s32 fn, adjust; };
struct Any { unsigned long v; template <class T> operator T*() const { return (T*)v; } };
template <class T> inline Any any(T f) { Any a = { (unsigned long)f }; return a; }
template <class T> inline s32 bits(T t) { return *(s32*)&t; }
inline s32 mul12(s32 a, s32 b) { return (s32)(((s64)a * b + 0x800) >> 12); }
inline s32 mul12t(s32 a, s32 b) { return (s32)((s64)a * b >> 12); }
inline s32 mulhi(s32 a, s32 b) { return (s32)((s64)a * b >> 32); }
inline u32 mulhiu(u32 a, u32 b) { return (u32)((u64)a * b >> 32); }
inline u32 carry(u32 a, u32 b) { return (u32)(a + b) < b; }
inline u32 ror(u32 a, u32 n) { n &= 31; return n ? a >> n | a << (32 - n) : a; }
template <int N> inline void copy(void* to, const void* from) { struct Words { u32 w[N / 4]; }; *(Words*)to = *(const Words*)from; }
inline s32 clz(u32 v) { return v ? __builtin_clz(v) : 32; }
inline u32 cpsr() { u32 v; asm volatile("mrs %0, cpsr" : "=r"(v)); return v; }
inline void cpsr(u32 v) { asm volatile("msr cpsr_c, %0" : : "r"(v) : "memory"); }
template <int N, int M, int O> inline u32 cp15() { u32 v; asm volatile("mrc p15, %c1, %0, c%c2, c%c3, %c4" : "=r"(v) : "i"(O >> 3), "i"(N), "i"(M), "i"(O & 7)); return v; }
template <int N, int M, int O> inline void cp15(u32 v) { asm volatile("mcr p15, %c1, %0, c%c2, c%c3, %c4" : : "r"(v), "i"(O >> 3), "i"(N), "i"(M), "i"(O & 7) : "memory"); }
inline s64 join(u32 lo, u32 hi) { return (s64)((u64)hi << 32 | lo); }
'''
SIGNED = {'s8', 's16', 's32', 'fx32', 'fx16', 'char', 's64'}
NARROW = {'s8': (-128, 127), 'u8': (0, 255), 's16': (-32768, 32767), 'u16': (0, 65535), 'fx16': (-32768, 32767), 'bool': (0, 1), 'char': (-128, 127)}
C_NAMES = {'s8': 'signed char', 'u8': 'unsigned char', 'char': 'char', 's16': 'short', 'u16': 'unsigned short', 'fx16': 'short', 's32': 'long',
           'fx32': 'long', 'u32': 'unsigned long', 's64': 'long long', 'u64': 'unsigned long long', 'bool': 'bool', 'void': 'void', 'this': 'void'}


# The compiler's own helpers that take or give 64 bits.
HELPERS = {'_ull_div': 'u64', '_ll_udiv': 'u64', '_ull_mod': 'u64', '_ll_mod': 's64', '_ll_div': 's64'}


class Hard(Exception):
    """Something the translation doesn't know how to write."""


def ptr(t):
    return bool(t) and t.endswith('*')


def wrap(s, p, need):
    return f'({s})' if p < need else s


class Facts(World):
    """What is known about everything around a function: the reference's declarations, then what was worked out."""

    def __init__(self, game=None):
        super().__init__(game, Headers(mine=False))
        self.guess, self.fixed, self.plain = {}, {}, set()
        if os.path.exists(TYPES):
            got = json.load(open(TYPES))
            self.guess, self.fixed = ({(m, int(a)): g for m, d in got[k].items() for a, g in d.items()} for k in ('guess', 'fixed'))

    def known(self, f):
        """The mangled name under which the headers declare a function, or None."""
        for n in f.names:
            if n in self.h.k['functions']:
                return n
        for n in f.names:
            p = self.pretty.get(n)
            if p and not n.startswith('_ZT'):
                got = [m for m in self.byname.get(self.nice(n), []) if self.h.signature([m]) == World.signature(self, f)]
                if got:
                    return got[0]
        return None

    real = {}

    def signature(self, f):
        key = (f.module, f.addr)
        if key not in self.real:
            self.real[key] = s = super().signature(f)
            h = next((HELPERS[n] for n in f.names if n in HELPERS), None)
            if h:
                self.real[key] = ('', h, [('a', h), ('b', h)], False)
            elif s:                                     # an object that is passed by value: its words
                ps = []
                if key in self.byaddress:
                    self.plain.add(key)
                for n, t in s[2]:
                    if t in self.h.k['records'] or t == 'MemberFunction':
                        self.plain.add(key)
                        size = self.h.sizeof(t)
                        ps += [(f'{n}_{i:X}' if size > 4 else n, 's32') for i in range(0, max(size, 1), 4)]
                    else:
                        ps.append((n, t))
                self.real[key] = (s[0], s[1], ps, s[3])
            if self.real[key] and key in self.fixed:
                g = self.fixed[key]
                self.plain.add(key)
                self.real[key] = (g[0], g[1], [tuple(p) for p in g[2]], self.real[key][3])
        s = self.real[key]
        if s:
            return s
        g = self.guess.get(key)
        return (g[0], g[1], [tuple(p) for p in g[2]], key in self.dotted) if g else None

    def base_of(self, a):
        bases = self.h.k['virtuals'].get(a, ([], []))[0]
        return self.h.find(re.sub(r'^(class|struct) ', '', bases[0]), a)[1] if bases else None

    def chain(self, a):
        out = []
        while a and a not in out:
            out.append(a)
            a = self.base_of(a)
        return out

    def common(self, ts):
        """The class that all of these pointer types are, or None; and the most derived one if they are in one line."""
        cs = [self.chain(t[:-1]) for t in ts]
        shared = next((c for c in cs[0] if all(c in x for x in cs)), None)
        deep = max(cs, key=len)
        return shared and shared + '*', deep[0] + '*' if all(x[0] in deep for x in cs) else None


class Cpp(Function):
    def __init__(self, world, f, policy=()):
        self.policy = policy
        super().__init__(world, f)
        if 'own' in policy:
            self.sig = self.widen(self.sig)
        if 'raw' in policy:
            self.sig = self.words(self.sig)
        self.decls, self.globals, self.vt, self.hint, self.busy = {}, {}, {}, {}, set()
        self.want, self.raw, self.arity, self.split = {}, set(), {}, set()
        self.objects, self.slots, self.stored, self.fixed_args = {}, {}, {}, 0

    def widen(self, sig):
        """A signature with whole words for what is narrower."""
        if not sig:
            return sig
        word = lambda t: 's32' if t in NARROW or t and self.is_enum(t) and self.w.h.sizeof(t) < 4 else t
        return sig[0], word(sig[1]), [(n, word(t)) for n, t in sig[2]], sig[3]

    def words(self, sig):
        """A signature of whole words and the text it needs otherwise."""
        if not sig or sig[3]:
            return sig
        this, ret, ps, _ = sig
        out = [('ret', 's32')] if self.big(ret) else []
        out += [('this_', 's32')] if this else []
        for n, t in ps:
            k = 1 if ptr(t) else max(1, (self.w.h.sizeof(t) + 3) // 4)
            out += [(n if k == 1 else f'{n}_{i}', 's32') for i in range(k)]
        return '', ret if ret in ('s64', 'u64', 'void') else 's32' if not self.big(ret) else 'void', out, False

    def sig_of(self, f):
        s = self.w.signature(f)
        if 'raw' in self.policy:
            return self.words(s)
        return self.widen(s) if 'calls' in self.policy else s

    def params(self):
        out = super().params()
        if 'through' in self.policy and not (self.sig and self.sig[3]):
            for r in range(4):
                if r not in out and not (r and r - 1 not in out):
                    out[r] = (f'a{r}', None)
        return out

    def callee(self, target):
        name, sig, n = super().callee(target)
        return name, self.words(sig) if 'raw' in self.policy else self.widen(sig) if 'calls' in self.policy else sig, n

    # ---- types

    def typeof(self, e, deep=0):
        if 'raw' in self.policy and e[0] in ('ld', 'sp', '+', 'c'):
            return None
        if e[0] == 'w':
            v = self.value.get(e)
            return self.typeof(self.open(v) if v[0] != 'call' else v, deep + 1) if v is not None and deep < 12 else self.vtype(e) if v is None else None
        if e[0] == 'sp':
            t = self.objects.get(e[1]) if hasattr(self, 'objects') else None
            return t[0] + '*' if t and t[0] else None
        t = super().typeof(e, deep)
        return None if t in ('?', 'void', '?*') else t

    def is_enum(self, t):
        return t in self.w.h.k['enums']

    def is_record(self, t):
        return t in self.w.h.k['records']

    def vtype(self, w):
        """The type of a value with a name."""
        if w in self.vt:
            return self.vt[w]
        given = None
        if w[1][0] == 'in' and self.params().get(w[1][2], (0, 0))[1] == 'code*':
            given = 'void*'
        elif w[1][0] == 'in':
            given = self.params().get(w[1][2], (0, None))[1]
            given = None if given in ('?', None) or self.is_record(given) else given
        self.vt[w] = given or self.hint.get(w) or 's32'
        ts, consts = set(), []
        if given or w[1][0] == 'in':
            ts.add(given or self.hint.get(w) or 's32')
        for _, bk, i in self.count.get(w, []):
            o = self.blocks[bk].out[i]
            t = None
            if o[0] == 'set':
                e = self.open(next(x for v, x in o[2] if v == w))
                if e[0] == 'c' and not 0x01FF8000 <= e[1] < 0x03000000:
                    consts.append(s32(e[1]))
                    continue
                t = self.kind(e)
            elif o[0] == 'call' and o[6] == w:
                t = self.typeof(('call', o)) or 's32'
                t = 's32' if t in ('s64', 'u64') else t
                if t in ('void*', 'code*'):
                    t = 'u32' if t == 'code*' else t
            ts.add(t or 's32')
        t = self.merge(ts, consts, self.hint.get(w), w)
        t = 'u8' if t == 'bool' and w in self.raw and not given else given if t == 's32' and given == 'fx32' else t
        self.vt[w] = t
        return t

    def merge(self, ts, consts, hint, w=None):
        ts = {'s32' if t in ('fx32', '?', 'void', 'code*', 'MemberFunction') or self.is_record(t) else t for t in ts}
        ptrs = {t for t in ts if ptr(t)}
        if hint and (not ptrs or ptrs <= {'void*', 'u8*'}) and not ts & {'bool'}:
            if all(c == 0 for c in consts) and not {t for t in ts if t in NARROW or self.is_enum(t)}:
                return hint
        if ptrs:
            if len(ptrs) == 1 and all(c == 0 for c in consts):
                return ptrs.pop()
            if len(ptrs) > 1 and all(self.is_record(t[:-1]) for t in ptrs):
                return self.w.common(sorted(ptrs))[0] or 'u8*'
            return 'u8*' if not ts - ptrs else 'u32'
        if len(ts) == 1:
            t = next(iter(ts))
            if t in NARROW:
                return t if all(NARROW[t][0] <= c <= NARROW[t][1] for c in consts) else 's32'
            return t
        if not ts and consts and set(consts) <= {0, 1} and w in self.want:
            return self.want[w]
        return 's32'

    def kind(self, e):
        """The C++ type an expression gets."""
        try:
            return self.x(e)[1]
        except Hard:
            return 's32'

    # ---- expressions: (text, type, precedence)

    def text(self, e, need=0):
        s, _, p = self.x(e)
        return wrap(s, p, need)

    def const(self, v):
        if 0x01FF8000 <= v < 0x03000000 and (self.w.game.owner(v, self.mod) or self.w.game.zeroed(v, self.mod)):
            f = self.w.function(v, self.mod)
            if f and f.addr == v & ~1 and (v & 1) == f.thumb:
                return self.fn(f), 'code*', 10
            if v & 3 == 0 or self.w.data(v, self.mod):
                t = self.address(v)
                if t:
                    return t
        s = s32(v)
        if s == -0x80000000:
            return '(s32)0x80000000', 's32', 9
        return (str(s) if -10 < s < 10 else hex(s)), 's32', 10 if s >= 0 else 9

    def address(self, v):
        d = self.w.data(v, self.mod) if 'raw' not in self.policy else None
        if d and d[1] and '+' not in d[0]:
            t = re.sub(r'\[\d*\]', '', d[1], count=1)
            arr = '[' in d[1]
            if '[' in t:
                return f'(u8*){d[0]}', 'u8*', 9
            return (d[0] if arr else '&' + d[0]), t + '*', 10 if arr else 9
        self.globals.setdefault(v, set()).add('address')
        return f'lbl_{v:08X}', 'u8*', 10

    def glob(self, v, size, kind):
        d = self.w.data(v, self.mod, size) if 'raw' not in self.policy else None
        if d and d[1] and '+' not in d[0] and not d[0].endswith('vtable') and not self.is_record(d[1]) and '[' not in d[1]:
            return d[0], d[1], 10
        self.globals.setdefault(v, set()).add(kind)
        uses = self.uses_of.get(v)
        if uses is None or len(uses) > 1 or 'address' in uses:
            return f'field<{kind}>(lbl_{v:08X}, 0)', kind, 10
        return f'lbl_{v:08X}', kind, 10

    def fn(self, f):
        """The plain name of a function of the game, declared as such."""
        s = self.sig_of(f)
        name = f'fn_{f.addr:08X}'
        if f.name and not f.name.startswith(('_Z', 'fn_')) and re.fullmatch(r'[A-Za-z_]\w*', f.name) and f.name not in self.w.h.k['functions']:
            name = f.name if f.name not in ('memcpy', 'memset') else name
        ret, ps = 's32', []
        if s:
            this, r, args, _ = s
            ret = r if r is not None and r != '?' else 's32'
            if self.big(ret):
                ps.append(ret + '*')
                ret = 'void'
            if this:
                ps.append(this + '*')
            ps += [self.ctype(t) for _, t in args]
        else:
            ps = ['s32'] * self.w.needs.get((f.module, f.addr), 0)
        ps = [p.replace('code*', 'void*') for p in ps][:self.arity.get(f.addr, 99) if not self.w.known(f) else 99]
        self.decls[name] = f'extern "C" {self.ctype(ret).replace("code*", "void*")} {name}({", ".join(ps)});' + (f'  // {self.w.nice(f.name)}' if f.name.startswith('_Z') else '')
        return name

    def ctype(self, t):
        t = t or 's32'
        if t in ('?', 'code', 'MemberFunction'):
            return 's32'
        if t == 'code*':
            return t
        if 'code' in t or '?' in t:
            return 'void*'
        if self.is_record(t):
            if self.w.h.sizeof(t) <= 4:
                return 's32'
            raise Hard(f'a {t} by value')
        return t

    def num(self, e, sign=None, need=0):
        e = self.open(e)
        if e[0] == 'c':
            s, t, p = self.const(e[1])
            if t == 's32':
                if sign == 'u' and e[1] >> 31:
                    return hex(e[1])
                return wrap(s, p, need)
        else:
            s, t, p = self.x(e)
        if ptr(t):
            s, t, p = f'(u32){wrap(s, p, 9)}', 'u32', 9
        elif self.is_enum(t):
            s, t, p = f'(s32){wrap(s, p, 9)}', 's32', 9
        if sign == 's' and t == 'u32':
            s, p = f'(s32){wrap(s, p, 9)}', 9
        if sign == 'u' and t not in ('u32', 'u8', 'u16', 'bool'):
            s, p = f'(u32){wrap(s, p, 9)}', 9
        elif sign == 'u' and t != 'u32':
            s, p = f'(u32){wrap(s, p, 9)}', 9
        return wrap(s, p, need)

    def coerce(self, e, t, need=0):
        """The text of a value as a type."""
        e = self.open(e)
        t = self.ctype(t)
        if e[0] == 'c' and not ptr(t):
            if t == 'bool' and e[1] in (0, 1):
                return ('false', 'true')[e[1]]
            if t in SIGNED | {'u8', 'u16'}:
                return wrap(*self.const(e[1])[::2], need) if self.const(e[1])[1] == 's32' else self.num(e, None, need)
            if t == 'u32':
                return self.num(e, 'u' if e[1] >> 31 else None, need)
        s, have, p = self.x(e)
        if have == 'bool' and t != 'bool' and e[0] == 'ld' and not ptr(t):
            return wrap(f'*(u8*)&{wrap(s, p, 9)}', 9, need)
        if ptr(t):
            if t == 'code*':
                return f'any({s})'
            if have == 'code*':
                return wrap(f'(void*){wrap(s, p, 9)}', 9, need)
            if e == ('c', 0):
                return 'NULL'
            if have == t and not (s.startswith(('&', 'lbl_')) or p == 10 and '::' in s) or t == 'void*' and ptr(have) and have != 'code*' and '::' not in s:
                return wrap(s, p, need)
            if have == t and self.is_record(t[:-1]) and s.startswith('&loc'):
                return wrap(s, p, need)
            return wrap(f'({t}){wrap(s, p, 9)}', 9, need)
        if ptr(have) and t not in ('u32', 's32', 'fx32'):
            s, p = f'(u32){wrap(s, p, 9)}', 9
        if have == t or t in ('s32', 'fx32') and have in ('s32', 'fx32', 'u32', *NARROW) or t == 'u32' and have in ('s32', 'fx32', *NARROW):
            return wrap(s, p, need)
        if t in NARROW and t != 'bool' and (have in NARROW or have in ('s32', 'u32', 'fx32')):
            return wrap(s, p, need)
        if t == 'bool' and re.search(r' (==|!=|<|>|<=|>=|&&|\|\|) ', s) and p < 6:
            return wrap(s, p, need)
        return wrap(f'({t}){wrap(s, p, 9)}', 9, need)

    BIN = {'*': 8, '+': 7, '-': 7, '<<': 6, '>>': 6, '>>u': 6, '&': 4, '^': 3, '|': 2}

    def x(self, e):
        e = self.open(e)
        k = e[0]
        if k == 'w':
            v = self.value.get(e)
            if v is not None:
                return self.x(v)
            if e[1] == ('in', 0, 14) and e not in self.count:
                return '(s32)__builtin_return_address(0)', 's32', 9
            if self.junk(e):                            # what an earlier call left there: the callee doesn't look at it
                return '0', 's32', 10
            if e not in self.names:
                raise Hard('a value that nothing sets')
            if self.names[e].startswith('in_') and e not in self.count:
                raise Hard('a register that nothing sets')
            return self.names[e], self.vtype(e), 10
        if k == 'c':
            return self.const(e[1])
        if k == 'sp':
            s, t = self.slot(e[1], 0)
            return s, t, 9 if s[0] == '&' else 7 if '+' in s else 10
        if k == 'ld':
            s, t, p = self.place(e[2], SIZE[e[1]])
            if e[1][0] == 's' and t in ('u8', 'u16', 'bool', 'char') or e[1] in ('u8', 'u16') and t in ('s8', 's16', 'fx16', 'char'):
                return f'({e[1]}){wrap(s, p, 9)}', e[1], 9
            if e[1] == 's8' and t == 's8' or t == 'MemberFunction':
                pass
            if t == 'code*':
                return f'(u32){wrap(s, p, 9)}', 'u32', 9
            return s, 's32' if t in ('?', 'code', 'MemberFunction') else t, p
        if k == 'call':
            s, t, p = self.callx(e[1])
            return (f'(s32){wrap(s, p, 9)}', 's32', 9) if t in ('s64', 'u64') else (s, t, p)
        if k == '+':
            a, b = self.open(e[1]), self.open(e[2])
            t = self.typeof(a)
            t = t if ptr(t) and ptr(self.kind(a)) else None
            if t is None and a[0] == 'c' and self.const(a[1])[1] != 's32':
                t = self.const(a[1])[1]
            if ptr(t) and t != 'code*':
                return self.offset(a, t, b)
            t2 = self.typeof(b)
            if ptr(t2) and t2 != 'code*' and ptr(self.kind(b)):
                return self.offset(b, t2, a)
            if b[0] == 'c' and self.const(b[1])[1].endswith('*'):
                return self.offset(b, self.const(b[1])[1], a)
            if b[0] == 'c' and s32(b[1]) < 0 and b[1] != 0x80000000:
                return f'{self.num(a, None, 7)} - {self.const(-b[1] & M32)[0]}', self.sign(a), 7
        if k in self.BIN:
            p = self.BIN[k]
            if k in ('>>', '>>u'):
                sg = 's' if k == '>>' else 'u'
                return f'{self.num(e[1], sg, 6)} >> {self.num(e[2], None, 7)}', 's32' if sg == 's' else 'u32', 6
            return f'{self.num(e[1], None, p)} {k} {self.num(e[2], None, p + 1)}', self.sign(e[1], *(e[2:] if k != '<<' else ())), p
        if k == 'neg':
            return '-' + self.num(e[1], None, 9), self.sign(e[1]), 9
        if k == 'not':
            return '~' + self.num(e[1], None, 9), self.sign(e[1]), 9
        if k in ('u8', 's8', 'u16', 's16'):
            return f'({k}){self.num(e[1], None, 9)}', k, 9
        if k == 'bits':
            lo, n = e[2][1], e[3][1]
            if e[4] == '>>':
                return f'(s32)({self.num(e[1], None, 6)} << {32 - lo - n}) >> {32 - n}', 's32', 6
            return f'{self.num(e[1], "u", 6)} >> {lo} & {(1 << n) - 1:#x}' if lo else f'{self.num(e[1], None, 4)} & {(1 << n) - 1:#x}', 'u32', 4
        if k == 'FX_Mul' or k == 'FX_MulT':
            return f'{"mul12" if k == "FX_Mul" else "mul12t"}({self.num(e[1])}, {self.num(e[2])})', 's32', 10
        if k == 'lo':
            return f'{self.num(e[2], None, 8)} * {self.num(e[3], None, 9)}', self.sign(e[2], e[3]), 8
        if k == 'hi':
            return f'{"mulhi" if e[1] else "mulhiu"}({self.num(e[2])}, {self.num(e[3])})', 's32' if e[1] else 'u32', 10
        if k == 'adc' and e[3][0] == 'carry':
            return f'{self.num(e[1], None, 7)} + {self.num(e[2], None, 8)} + carry({self.num(e[3][1])}, {self.num(e[3][2])})', 'u32', 7
        if k in ('adc', 'sbc') and e[3] == ('cy',) and self.fl:
            _, _, kind, a, b = self.fl
            if kind in ('adds', 'cmp'):
                c = f'carry({self.num(a)}, {self.num(b)})' if kind == 'adds' else f'({self.num(a, "u", 6)} >= {self.num(b, "u", 6)})'
                return (f'{self.num(e[1], None, 7)} + {self.num(e[2], None, 8)} + {c}' if k == 'adc' else
                        f'{self.num(e[1], None, 7)} - {self.num(e[2], None, 8)} - !{c}'), 'u32', 7
        if k == 'shr64':
            return f'(s32)(join({self.num(e[1])}, {self.num(e[2])}) >> {self.num(e[3], None, 7)})', 's32', 9
        if k == 'clz':
            return f'clz({self.num(e[1])})', 's32', 10
        if k == 'psr':
            return 'cpsr()', 'u32', 10
        if k == 'cp15':
            return f'cp15<{e[1][1]}, {e[2][1]}, {e[3][1]}>()', 'u32', 10
        if k == 'ror':
            return f'ror({self.num(e[1])}, {self.num(e[2])})', 'u32', 10
        raise Hard(k)

    fl = None

    def junk(self, w):
        ds = [self.blocks[bk].out[i] for _, bk, i in self.count.get(w, [])]
        left = all(o[0] == 'call' and o[6] != w and not (o[4] or '').endswith('_div_f') and not self.wide(o) for o in ds)
        return left and (w[1][2] not in self.params() if w[1][0] == 'in' else bool(ds))

    def wide(self, o):
        """Whether a call gives 64 bits."""
        sig = o[5] or self.virtual(o[2])[1]
        return bool(sig and sig[1] in ('s64', 'u64'))

    def sign(self, *es):
        for e in es:
            e = self.open(e)
            if e[0] == 'c':
                if self.const(e[1])[1] != 's32':
                    return 'u32'
                continue
            t = self.kind(e)
            if t == 'u32' or ptr(t):
                return 'u32'
        return 's32'

    def offset(self, a, t, b):
        """A pointer and a distance."""
        h = self.w.h
        s, _, p = self.x(a)
        el = t[:-1]
        n = h.sizeof(el) if el != 'void' else 0
        if b[0] == 'c':
            d = s32(b[1])
            if d >= 0 and self.is_record(el):
                q = h.path(el, d)
                if q and q[0] and '[' not in q[1] and not q[0].endswith('.vtable') and '(' not in q[0] and q[1] not in ('?', 'MemberFunction'):
                    return f'&{self.member(s, p, q[0])}', q[1] + '*', 9
            if n and d % n == 0 and not self.is_record(el):
                return f'{wrap(s, p, 7)} {"-" if d < 0 else "+"} {self.const(abs(d) // n)[0]}', t, 7
            return f'(u8*){wrap(s, p, 9)} {"-" if d < 0 else "+"} {self.const(abs(d))[0]}', 'u8*', 7
        i = self.index(b, n) if n else None
        if i is not None and i[0] != 'c':
            return f'{wrap(s, p, 7)} + {self.num(i, None, 8)}', t, 7
        return f'(u8*){wrap(s, p, 9)} + {self.num(b, None, 8)}', 'u8*', 7

    @staticmethod
    def member(s, p, path):
        if s.startswith('&') and p == 9:
            return s[1:] + path if path[0] == '.' else f'({s}){path}'
        return wrap(s, p, 10) + ('->' + path[1:] if path[0] == '.' else path)

    def place(self, a, size):
        s, t, p = self.place_(a, size)
        return (f'*(u8*)&{wrap(s, p, 9)}', 'u8', 9) if t == 'bool' and 'bytes' in self.policy else (s, t, p)

    def place_(self, a, size):
        """(text, type, precedence) of what is at an address."""
        a, h = self.open(a), self.w.h
        kind = {1: 'u8', 2: 'u16', 4: 's32'}[size]
        if a[0] == 'sp':
            s, t = self.slot(a[1], size)
            return s, t, 9 if s[0] == '*' else 10
        if a[0] == 'c':
            v = a[1]
            if v >> 24 == 4:
                return f'io<{"u32" if size == 4 else kind}>({v:#x})', 'u32' if size == 4 else kind, 10
            if v < 0x01FF8000 or v >= 0x03000000:
                return f'field<{kind}>({v:#x}ul, 0)', kind, 10
            return self.glob(v, size, kind)
        base, off = (self.open(a[1]), a[2][1]) if a[0] == '+' and a[2][0] == 'c' else (a, 0)
        if 0x01FF8000 <= off < 0x03000000 and not ptr(self.typeof(base)):
            base, off = ('+', ('c', off), base), 0
        if base[0] == '+' and base[2][0] != 'c':                # an element of an array
            x, i, at = self.open(base[1]), self.open(base[2]), off
            if x[0] == '+' and x[2][0] == 'c':
                x, at = self.open(x[1]), at + x[2][1] & M32
            if x[0] == 'c' and at:
                x, at = ('c', x[1] + at & M32), 0
            found = self.element(x, at, i, size)
            if found:
                return found
        t = self.typeof(base)
        if ptr(t) and off < 0x80000000 and t not in ('void*', 'code*') and ptr(self.kind(base)):
            el = t[:-1]
            if h.sizeof(el) == size and not self.is_record(el):
                s, _, p = self.x(base)
                n = off // size
                if off % size == 0:
                    if off == 0:
                        return (s[1:], el, 10) if s.startswith('&') and p == 9 else ('*' + wrap(s, p, 9), el, 9)
                    return f'{wrap(s, p, 10)}[{n}]', el, 10
            q = h.path(el, off, size) if self.is_record(el) else None
            if q and q[0] and not q[0].endswith('vtable') and '(' not in q[0] and not self.is_record(q[1]) and '[' not in q[1] and h.sizeof(q[1]) == size:
                s, _, p = self.x(base)
                return self.member(s, p, q[0]), q[1], 10
        s, t, p = self.x(base)
        so = s32(off)
        if t == 's32' or self.is_enum(t) or t in NARROW or t == 'u32':
            s = self.num(base, 'u')
        return f'field<{kind}>({s}, {so if -10 < so < 10 else hex(so)})', kind, 10

    def element(self, x, at, i, size):
        h = self.w.h
        for n in dict.fromkeys((size, self.stride(i))):
            k = self.index(i, n) if n else None
            if k is None or k[0] == 'c':
                continue
            if x[0] == 'c':
                d = self.w.data(x[1], self.mod)
                if d and d[1] and '[' in d[1] and '+' not in d[0]:
                    el = re.sub(r'\[\d*\]', '', d[1], count=1)
                    if h.sizeof(el) == n:
                        q = ('', el) if n == size and not self.is_record(el) else h.path(el, at, size)
                        if q and not q[0].endswith('vtable') and '[' not in q[1] and not self.is_record(q[1]) and h.sizeof(q[1]) == size:
                            return f'{d[0]}[{self.num(k)}]{q[0]}', q[1], 10
                continue
            xt = self.typeof(x)
            if not ptr(xt) or xt in ('void*', 'code*'):
                continue
            el = xt[:-1]
            if h.sizeof(el) == n and at < n:
                q = ('', el)
            elif self.is_record(el):
                q = h.path(el, at - at % n)
                while q and q[1].endswith(']') and h.sizeof(re.sub(r'\[\d*\]', '', q[1], count=1)) != n:
                    q = (q[0] + '[0]', re.sub(r'\[\d*\]', '', q[1], count=1))
                if q and q[1].endswith(']'):
                    q = (q[0], re.sub(r'\[\d*\]', '', q[1], count=1))
                elif not q or not q[0].endswith('[0]'):
                    continue
                else:
                    q = (q[0][:-3], q[1])
            else:
                continue
            if h.sizeof(q[1]) != n:
                continue
            r = ('', q[1]) if n == size and not self.is_record(q[1]) else h.path(q[1], at % n, size)
            if r and not r[0].endswith('vtable') and '[' not in r[1] and not self.is_record(r[1]) and h.sizeof(r[1]) == size:
                s, _, p = self.x(x)
                return (self.member(s, p, q[0]) if q[0] else wrap(s, p, 10)) + f'[{self.num(k)}]{r[0]}', r[1], 10
        return None

    # ---- the stack

    def frame(self):
        """What the function keeps on the stack: offsets whose address is taken are objects, the others single values."""
        self.objects, taken, types, plain_, kinds = {}, {}, {}, set(), {}
        top = 0
        for a, o in self.blocks[(self.f.addr, 0)].ops:
            if o[0] == 'sp' and o[1] < 0 and o[2] and a < self.f.addr + 12:
                top += o[1]
            elif o[0] != 'set':
                break

        read = set()

        def look(e, direct=False):
            e = self.open(e)
            if e[0] == 'ld' and self.open(e[2])[0] == 'sp':
                read.add(self.open(e[2])[1])
            if e[0] == 'sp':
                if not direct:
                    taken.setdefault(e[1], None)
                else:
                    plain_.add(e[1])
                    kinds.setdefault(e[1] & ~3, set()).add((e[1] & 3, direct))
                return
            if e[0] == 'ld':
                return look(e[2], SIZE[e[1]])
            if e[0] == '+' and direct and e[1][0] == 'sp' and e[2][0] == 'c':
                return look(('sp', e[1][1] + s32(e[2][1])), direct)
            if e[0] == 'call':
                return args(e[1])
            for y in e[1:]:
                if isinstance(y, tuple):
                    look(y)

        def args(o):
            for j, a in enumerate(o[3]):
                a = self.open(a)
                t = self.argtypes(o)
                if a[0] == 'sp' and j < len(t) and ptr(t[j]) and t[j] not in ('void*', 'u8*', 'code*', '?*'):
                    types.setdefault(a[1], t[j][:-1])
                if not (j >= 4 and a[0] == 'ld'):
                    look(a)
        for b in self.order:
            for o in b.out:
                if o[0] == 'set':
                    for w, e in o[2]:
                        if w not in self.value:
                            look(e)
                elif o[0] == 'st':
                    look(o[3], SIZE[o[2]])
                    look(o[4])
                elif o[0] == 'fl':
                    look(o[3])
                    look(o[4])
                elif o[0] == 'raw':
                    for e in o[3]:
                        look(e)
                elif o[0] == 'call' and o[6] not in self.value:
                    args(o)
            for e in b.term[1:] if b.term[0] == 'ret' else b.term[1:2] if b.term[0] == 'switch' else ():
                if e:
                    look(e)
        self.fixed_args = 0
        if self.bare:
            self.fixed_args = 4
            taken = {k: v for k, v in taken.items() if k < 0}
        elif self.varargs:
            n = [(k + 16) // 4 for k in taken if -16 <= k < 0]
            self.fixed_args = len(self.sig[2]) + bool(self.sig[0]) if self.sig else max(n, default=0) + 1
            top = -16 + top if top > -16 else top
            taken = {k: v for k, v in taken.items() if k < -16}
        if self.saved:
            top = min(top, -16)
        if any(k % 4 or 16 + k // 4 not in self.params() for k in taken if k >= 0):
            raise Hard('the address of an argument')
        at = sorted(k for k in taken if k < top)
        if any(top <= k < 0 for k in taken):
            raise Hard('the address of a saved register')
        inside = set()
        for i, k in enumerate(at):
            end = at[i + 1] if i + 1 < len(at) else top
            t = types.get(k)
            n = self.w.h.sizeof(t) if t else 0
            if n and not self.is_record(t) and any(k + n <= q < end for q in plain_):
                t, n = None, 0
            if 'raw' in self.policy:
                t, n = None, top - k
            if k not in inside and any(k < q[0] + q[1] for q in [(a, self.objects[a][1]) for a in self.objects]):
                raise Hard('an address inside an object on the stack')
            if k in inside:
                continue
            if not n or n > top - k:
                known = [q for q in at[i + 1:] if types.get(q) or types.get(k)]
                t, n = None, (known[0] if known else top) - k
                inside |= {q for q in at if k < q < k + n}
            elif n > end - k:                                       # another object starts inside: only when nothing knows better
                if any(types.get(q) for q in at[i + 1:] if q < k + n):
                    t, n = None, end - k
                else:
                    at[i + 1:] = [q for q in at[i + 1:] if q >= k + n]
            self.objects[k] = (t, n)
        for k, uses in kinds.items():               # a word and parts of it
            if k < min(top, 0) and len({s for _, s in uses}) > 1 and any(a[0] < b[0] + b[1] and b[0] < a[0] + a[1] for a in uses for b in uses if a != b) and \
                    not any(q < k + 4 and k < q + n for q, (_, n) in self.objects.items()):
                self.objects[k] = (None, 4)
        self.slots = {}
        self.stored = {}
        for b in self.order:
            for o in b.out:
                if o[0] == 'st':
                    a = self.open(o[3])
                    if a[0] == 'sp':
                        self.stored.setdefault(a[1], []).append(o)

    def slot(self, off, size):
        """(text, type) of a place on the stack, or of its address for size 0."""
        i = 0
        if self.varargs and off >= (0 if self.bare else -16):
            self.fixed_args = 4 if self.bare else max(self.fixed_args, 1)
            i = (off + 16) // 4 - self.fixed_args
        if self.varargs and off >= (0 if self.bare else -16) and not (size and i < 0):
            if off % 4 or size and size != 4:
                raise Hard('part of an argument on the stack')
            at = 'rest' if i == 0 else f'rest {"+" if i > 0 else "-"} {abs(i)}'
            return ('*rest' if i == 0 else f'rest[{i}]', 's32') if size else (at, 's32*')
        if off >= 0 or off >= -16 and (self.saved or i < 0):
            p = self.params().get(16 + off // 4 if off >= 0 else (off + 16) // 4)
            if not p:
                raise Hard('an argument on the stack')
            t = self.ctype(p[1])
            if off < 0 and self.count.get(('w', self.find(('in', 0, (off + 16) // 4)))):     # the register changes, this doesn't
                self.split.add((off + 16) // 4)
                p = (p[0] + '_', p[1])
            if not size and off % 4 == 0:
                return '&' + p[0], t + '*'
            if size and off % 4 == 0 and (size == 4 and t not in NARROW or self.w.h.sizeof(t) == size):
                return p[0], t
            kind = {0: '', 1: 'u8', 2: 'u16', 4: 's32'}[size]
            if size and t not in NARROW:
                return f'field<{kind}>(&{p[0]}, {off % 4})', kind
            raise Hard('part of an argument on the stack')
        k = next((k for k, (t, n) in self.objects.items() if k <= off < k + n), None)
        kind = {0: '', 1: 'u8', 2: 'u16', 4: 's32'}[size]
        if k is None:
            if not size:
                raise Hard('an address on the stack')
            if off not in self.slots:
                self.slots[off] = 's32'
                ts, cs = set(), []
                for o in self.stored.get(off, []):
                    e = self.open(o[4])
                    cs.append(s32(e[1])) if e[0] == 'c' else ts.add(self.kind(e))
                t = self.merge(ts, cs, None) if ts or cs else 's32'
                self.slots[off] = t if self.w.h.sizeof(t) == size and not self.is_enum(t) else kind if t not in NARROW or size != 4 else 's32'
            t = self.slots[off]
            name = f'loc{-off:X}'
            if self.w.h.sizeof(t) != size:
                return f'field<{kind}>(&{name}, 0)', kind
            return name, t
        t, n = self.objects[k]
        name, d = f'loc{-k:X}', off - k
        self.slots.setdefault(k, 'object')
        if t:
            if not size:
                if d == 0:
                    return '&' + name, t + '*'
                q = self.w.h.path(t, d)
                return f'(u8*)&{name} + {d:#x}', 'u8*'
            if d == 0 and self.w.h.sizeof(t) == size and not self.is_record(t):
                return name, t
            q = self.w.h.path(t, d, size)
            if q and q[0] and not q[0].endswith('vtable') and not self.is_record(q[1]) and '[' not in q[1] and self.w.h.sizeof(q[1]) == size:
                return name + q[0], q[1]
            return f'field<{kind}>(&{name}, {d:#x})', kind
        if not size:
            return (name, 'u32*') if d == 0 else (f'(u8*){name} + {d:#x}', 'u8*')
        return (f'(s32){name}[{d // 4}]' if False else f'field<{kind}>({name}, {d:#x})'), kind

    # ---- calls

    def argtypes(self, o):
        """The types a call's arguments have by the callee's declaration."""
        sig = o[5] or self.virtual(o[2])[1]
        if not sig:
            return []
        this, ret, ps, _ = sig
        out = ([ret + '*'] if self.big(ret) else []) + ([this + '*'] if this else [])
        for _, t in ps:
            out += [t] * max(1, (self.w.h.sizeof(t) + 3) // 4 if not ptr(t) else 1)
        return out

    def callx(self, o):
        _, _, t, args, name, sig, _, _ = o
        args = [self.open(a) for a in args]
        if name in ('_s32_div_f', '_u32_div_f') and len(args) == 2:
            u = name[1] == 'u'
            return f'{self.num(args[0], "su"[u], 8)} / {self.num(args[1], "su"[u], 9)}', 'u32' if u else 's32', 8
        t = self.open(t)
        f = self.w.function(t[1], self.mod) if t[0] == 'c' else None
        if f and (sig[3] if sig else self.w.dots(f)):
            self.decls[f'fn_{f.addr:08X}'] = f'extern "C" s32 fn_{f.addr:08X}(...);  // {self.w.nice(f.name)}'
            return f'fn_{f.addr:08X}({", ".join(self.value_of(a) for a in args)})', 's32', 10
        if t[0] != 'c':
            return self.pointer_call(t, args)
        f = self.w.function(t[1], self.mod)
        if not (f and self.w.known(f)):
            n = len(args)
            while n and args[n - 1][0] == 'w' and self.junk(args[n - 1]):
                n -= 1
            self.arity[t[1] & ~1] = max(n, self.arity.get(t[1] & ~1, 0))
            args = args[:self.arity[t[1] & ~1]] + [('c', 0)] * (self.arity[t[1] & ~1] - len(args))
        if f is None:                           # code of an overlay that isn't always there
            self.decls[f'fn_{t[1]:08X}'] = f'extern "C" s32 fn_{t[1]:08X}({", ".join(["s32"] * len(args))});'
            return f'fn_{t[1]:08X}({", ".join(self.coerce(a, "s32") if not ptr(self.kind(a)) else "(s32)" + self.text(a, 9) for a in args)})', 's32', 10
        ret = sig[1] if sig else None
        types = self.argtypes(o)
        m = self.w.known(f)
        entry = self.w.h.k['functions'].get(m) if m else None
        # 64-bit arguments take two words
        words, vals = list(args), []
        if sig:
            ts = ([ret + '*'] if self.big(ret) else []) + ([sig[0] + '*'] if sig[0] else []) + [p[1] for p in sig[2]]
            for q in ts:
                if self.is_record(q) and self.w.h.sizeof(q) > 4:
                    raise Hard(f'a {q} by value')
                n = 2 if self.w.h.sizeof(q) == 8 and not ptr(q) else 1
                if not words and not self.w.known(f):
                    break
                vals.append((q, words[:n]))
                words = words[n:]
        else:
            vals = [(None, [a]) for a in args]

        def arg(q, ws):
            if len(ws) == 2:
                return f'join({self.num(ws[0])}, {self.num(ws[1])})'
            if not ws:
                raise Hard('missing arguments')
            return self.coerce(ws[0], q or 's32')
        plain = not entry or m not in f.names or 'calls' in self.policy or (f.module, f.addr) in self.w.plain or re.search(r'[CD][0-2]E', m) or 'operator' in entry[0] or '<' in entry[0] or self.big(ret) or self.is_record(ret or '')
        plain = plain or any(self.is_record(p[1]) for p in sig[2])
        if o[6] in self.uses and ret == 'void':         # something uses what it left in r0
            name = self.fn(f)
            self.decls[name] = self.decls[name].replace('extern "C" void ', 'extern "C" s32 ')
            return f'{name}({", ".join(arg(*v) for v in vals)})', 's32', 10
        if plain:
            s = f'{self.fn(f)}({", ".join(arg("void*" if v[0] == "code*" else v[0], v[1]) for v in vals)})'
            return s, self.ctype(ret) if ret and not self.big(ret) else 'void' if self.big(ret) or ret == 'void' else 's32', 10
        q, this, _, ps, _ = entry
        texts = []
        for (ty, ws), raw in zip(vals[1:] if this else vals, ps):
            s = f'any({self.text(ws[0])})' if ty == 'void*' and 'void' not in raw[1] and '&' not in raw[1] and ws and ws[0] != ('c', 0) else arg(ty, ws)
            if '&' in raw[1]:
                s = s[1:] if s.startswith('&') else '*' + (s if re.fullmatch(r'\w+', s) else f'({s})')
            texts.append(s)
        if this:
            s = self.coerce(vals[0][1][0], this + '*')
            s = s[1:] + '.' if s.startswith('&') else (s if re.fullmatch(r'[\w>.\-]+', s) else f'({s})') + '->'
            virtual = any(mm == m and v for _, v, mm in self.w.h.k['virtuals'].get(this, ([], []))[1]) or (q.split('::')[-1], m) in [(n.split('(')[0], mm) for n, mm in self.w.h.slots(this)]
            s += (this + '::' if virtual else '') + q.split('::')[-1]
        else:
            s = q
        s += f'({", ".join(texts)})'
        rt = self.w.h.k['functions'][m][2]
        if '&' in rt:
            return '&' + s, ret, 9
        return s, 'void' if ret == 'void' else self.ctype(ret), 10

    def pointer_call(self, t, args):
        if t[0] == 'ld' and args:
            a = self.open(t[2])
            a, off = (self.open(a[1]), a[2][1]) if a[0] == '+' and a[2][0] == 'c' else (a, 0)
            if a[0] == 'ld' and self.open(a[2]) == args[0] and off < 0x400:
                ty = self.typeof(args[0])
                s, _, p = self.x(args[0])
                slots = self.w.h.slots(ty[:-1]) if ptr(ty) else []
                if off // 4 < len(slots) and '~' not in slots[off // 4][0]:
                    n, m = slots[off // 4]
                    e, sig = self.w.h.k['functions'].get(m), self.w.h.signature([m])
                    if e and not self.is_record(sig[1]) and all(not self.is_record(q) and self.w.h.sizeof(q) <= 4 for _, q in sig[2]) and len(args) > len(sig[2]):
                        texts = []
                        for v, (_, q), raw in zip(args[1:], sig[2], e[3]):
                            w = self.coerce(v, q)
                            texts.append((w[1:] if w.startswith('&') else f'*({w})') if '&' in raw[1] else w)
                        r = self.ctype(sig[1])
                        return ('&' if '&' in e[2] else '') + self.member(f'(({sig[0]}*){wrap(s, p, 9)})' if sig[0] != ty[:-1] and not s.startswith('&') else s, p, '.' + n.split('(')[0]) \
                            + f'({", ".join(texts)})', r, 10
                r = 'void' if off // 4 < len(slots) and '~' in slots[off // 4][0] else 's32'
                if not ptr(self.kind(args[0])):
                    s, p = f'(u8*){wrap(s, p, 9)}', 9
                return f'vcall<{r}>({", ".join([s, hex(off)] + [self.value_of(v) for v in args[1:]])})', r, 10
        return f'call<s32>({", ".join([self.x(t)[0]] + [self.value_of(v) for v in args])})', 's32', 10

    def value_of(self, e):
        s, t, p = self.x(e)
        return f'(s32){wrap(s, p, 9)}' if t in NARROW or self.is_enum(t) or t == 'code*' else s if t != 'void' else '0'

    # ---- conditions

    def subject(self, e):
        return self.num(e)

    def condition(self, st, c):
        if st and st[0] == 'var':
            return st[1] if c == st[2] else '!' + st[1]
        if st is None:
            raise Hard('flags from somewhere else')
        if st[0] == 'sel':
            c1, a, b = st[1:]
            if c == c1:
                return f'({self.condition(a, c1)} && {self.condition(b, c)})'
            if c == inverse(c1):
                return f'({self.condition(a, c)} || {self.condition(b, c)})'
            return f'({self.condition(a, c1)} ? {self.condition(b, c)} : {self.condition(a, c)})'
        _, _, kind, a, b = self.blocks[st[1]].out[st[2]]
        x, y = self.open(a), self.open(b)
        ops = {'eq': '==', 'ne': '!=', 'mi': '<', 'pl': '>=', 'lt': '<', 'ge': '>=', 'gt': '>', 'le': '<=', 'cs': '>=', 'cc': '<', 'hi': '>', 'ls': '<='}
        if c not in ops:
            raise Hard('condition ' + c)
        op = ops[c]
        if kind in ('tst', 'teq', 's', 'adds'):
            if c in ('cs', 'cc', 'hi', 'ls'):
                raise Hard(f'{kind} with {c}')
            e = {'tst': ('&', x, y), 'teq': ('^', x, y), 's': x, 'adds': ('+', x, y)}[kind]
            if kind == 'teq' and c in ('eq', 'ne'):
                kind = 'cmp'
            else:
                x, y = e, ('c', 0)
        elif kind == 'cmn':
            if c in ('cs', 'cc', 'hi', 'ls') and y[0] != 'c':
                raise Hard('cmn with ' + c)
            y = draft.fold(('neg', y)) if y[0] != 'c' else ('c', -y[1] & M32)
        elif kind != 'cmp':
            raise Hard(kind)
        if kind in ('cmp', 'cmn') and c in ('mi', 'pl') and y != ('c', 0):
            x, y = draft.fold(('-', x, y)), ('c', 0)
        if c in ('eq', 'ne'):
            tx, ty = self.kind(x), self.kind(y)
            if ptr(tx) and y == ('c', 0):
                return f'{self.text(x, 6)} {op} NULL'
            if ptr(tx) and tx == ty or self.is_enum(tx) and tx == ty:
                return f'{self.text(x, 6)} {op} {self.text(y, 6)}'
            if tx == 'bool' and y == ('c', 0) and re.fullmatch(r'[\w:.>\-]+(\(.*\))?', self.text(x)):
                return ('!' if c == 'eq' else '') + self.text(x, 9)
            return f'{self.num(x, None, 6)} {op} {self.num(y, None, 6)}'
        if c in ('cs', 'cc', 'hi', 'ls'):
            tx = self.kind(x)
            if tx in ('u8', 'u16', 'bool') and (y[0] == 'c' and y[1] < 1 << 31 or self.kind(y) in ('u8', 'u16')):
                return f'{self.num(x, None, 6)} {op} {self.num(y, None, 6)}'
            return f'{self.num(x, "u", 6)} {op} {self.num(y, "u", 6)}'
        return f'{self.num(x, "s", 6)} {op} {self.num(y, "s", 6)}'

    def settle(self):
        """Conditions that can't be read where they are used go through a variable, set where the flags are."""
        self.mat, self.flagvars, cache = {}, {}, {}
        for b in self.order:
            if b.term[0] != 'if':
                continue
            st = self.flag_out[b.key]
            if st is not None and self.steady(b, st):
                continue
            srcs = self.setters(b)
            if not srcs:
                raise Hard('flags from somewhere else')
            c = min(b.term[1], inverse(b.term[1]))
            key = (frozenset(srcs), c)
            if key not in cache:
                cache[key] = ('var', next(n for n in (f'flag{i or ""}' for i in range(len(cache), 99)) if n not in self.names.values() and all(n != v[1] for v in cache.values())), c)
                for s in srcs:
                    self.mat.setdefault(s, []).append(cache[key])
            self.flag_out[b.key] = cache[key]

    def setters(self, b):
        out, seen, todo = set(), set(), [(b, len(b.out))]
        while todo:
            q, i = todo.pop()
            for j in range(i - 1, -1, -1):
                if q.out[j][0] == 'fl':
                    out.add((q.key, j))
                    break
                if q.out[j][0] == 'call':
                    return None
            else:
                if q.key[0] == self.f.addr and q.key[1] == 0:
                    return None
                for p in q.preds:
                    if p.key not in seen:
                        seen.add(p.key)
                        todo.append((p, len(p.out)))
        return out

    def steady(self, b, st):
        todo, atoms = [st], []
        while todo:
            s = todo.pop()
            if s is None:
                return False
            if s[0] == 'sel':
                todo += [s[2], s[3]]
            else:
                atoms.append(s)
        for _, key, i in atoms:
            fl = self.blocks[key].out[i]
            es = [self.open(fl[3]), self.open(fl[4])]
            reads = any(True for e in es for _ in self.loads(e)) or any(True for e in es for _ in leaves(e, 'call'))
            vals, todo = set(), list(es)
            while todo:
                e = todo.pop()
                vals |= set(leaves(e))
                todo += [self.open(y) for x in leaves(e, 'call') for y in (x[1][2], *x[1][3])]
            rest = self.blocks[key].out[i + 1:]
            if key != b.key:
                for q in self.order[self.at[key] + 1:self.at[b.key] + 1]:
                    rest = rest + q.out
            for o in rest:
                if reads and (o[0] in ('st', 'raw') or o[0] == 'call' and ('call', o) not in [x for e in es for x in leaves(e, 'call')]):
                    return False
                if o[0] == 'set' and any(w in vals and w not in self.value for w, _ in o[2]) or o[0] == 'call' and o[6] in vals and o[6] not in self.value:
                    return False
        return True

    # ---- statements

    def statements(self, b):
        out, ops, drop = [], b.out, set()
        for i, o in enumerate(ops):
            if o[0] == 'call':
                for j, a in enumerate(o[3]):
                    if j >= 4 and a[0] == 'ld':
                        k = next((k for k in range(i - 1, -1, -1) if ops[k][0] == 'st' and ops[k][3] == a[2]), None)
                        if k is not None and not any(ops[q][0] == 'call' for q in range(k + 1, i)):
                            o[3][j] = ops[k][4]
                            drop.add(k)
                            ops[k][0] = 'gone'
        self.fl = None
        for i, o in enumerate(ops):
            if o[0] == 'gone' or i in drop:
                continue
            if o[0] == 'fl':
                self.fl = o
                for st in self.mat.get((b.key, i), ()):
                    self.bools.add(st[1])
                    out.append(f'{st[1]} = {self.condition(("at", b.key, i), st[2])};')
            elif o[0] == 'set':
                todo = []
                for w, e in o[2]:
                    if w in self.value:
                        continue
                    e = self.open(e)
                    if e == w or w not in self.uses:
                        continue
                    todo.append((w, e))
                for _ in todo:                      # one that another reads is set after it
                    for i2 in range(len(todo) - 1):
                        if todo[i2][0] in set(leaves(todo[i2 + 1][1])) and todo[i2 + 1][0] not in set(leaves(todo[i2][1])):
                            todo[i2:i2 + 2] = todo[i2 + 1], todo[i2]
                if len(todo) > 1 and any(w in set(leaves(e)) for i2, (w, _) in enumerate(todo) for _, e in todo[i2 + 1:]):
                    for n, (w, e) in enumerate(todo):                   # all are read before any is set
                        out.append(f'u32 t{n} = {self.num(e, "u")};') if False else None
                    raise Hard('several loads through a register they set')
                for w, e in todo:
                    n, t = self.names[w], self.vtype(w)
                    s = self.coerce(e, t)
                    m = re.match(re.escape(n) + r' ([+\-*&|^]|<<) (.*)$', s)
                    out.append(f'{n} {m.group(1)}= {m.group(2)};' if m and '(' not in m.group(2) and ' ' not in m.group(2) else f'{n} = {s};')
            elif o[0] == 'st':
                out.append(self.store(o))
            elif o[0] == 'call':
                w = o[6]
                if w in self.value:
                    continue
                s, t, _ = self.callx(o)
                if t in ('s64', 'u64') and (w in self.uses or o[7] in self.uses):
                    n = f'wide{o[1] & 0xFFFFF:X}'
                    self.wides[n] = t
                    out.append(f'{n} = {s};')
                    out += [f'{self.names[v]} = ({self.vtype(v)})({n}{" >> 32" if v == o[7] else ""});' for v in (w, o[7]) if v in self.uses]
                    continue
                if o[7] in self.uses and (o[4] or '').endswith('_div_f'):
                    u = o[4][1] == 'u'
                    out.append(f'{self.names[o[7]]} = {self.num(o[3][0], "su"[u], 8)} % {self.num(o[3][1], "su"[u], 9)};')
                    if w not in self.uses:
                        continue
                if w in self.uses:
                    if t == 'void':
                        raise Hard('the result of a function without one')
                    v = self.vtype(w)
                    s = f'{self.names[w]} = {s if v == t or v in ("s32", "u32") and (t in NARROW or t in ("s32", "u32", "fx32")) else f"({v})" + s};'
                    out.append(s)
                else:
                    out.append(s + ';')
            elif o[0] == 'raw' and o[2].startswith('copy('):
                out.append(f'copy<{o[2].split(", ")[2][:-1]}>({self.coerce(o[3][0], "void*")}, {self.coerce(o[3][1], "void*")});')
            elif o[0] == 'raw' and re.match(r'cp15|cpsr_c ', o[2]):
                m = re.match(r'cp15\((\d+), (\d+), (\d+)\)', o[2])
                out.append((f'cp15<{m.group(1)}, {m.group(2)}, {m.group(3)}>' if m else 'cpsr') + f'({self.num(o[3][0])});')
            else:
                raise Hard(o[2] if isinstance(o[2], str) else o[0])
        return out

    def store(self, o):
        size = SIZE[o[2]]
        p, t, prec = self.place(o[3], size)
        v = self.open(o[4])
        if v[0] in ('u8', 's8') and size == 1 or v[0] in ('u16', 's16') and size == 2:
            v = v[1]
        if v[0] == 'c' and size < 4 and t != 'bool':
            v = ('c', v[1] & (1 << size * 8) - 1)
            if t in SIGNED and v[1] >> size * 8 - 1:
                v = ('c', v[1] - (1 << size * 8) & M32)
        have = self.kind(v)
        m = re.fullmatch(r'field<s32>\((.*)\)', p)
        if m and ptr(have) and have != 'code*':
            p, t = f'field<{have}>({m.group(1)})', have
        if t == 'bool' and have != 'bool' and v not in (('c', 0), ('c', 1)):
            p, t = f'*(u8*)&{wrap(p, prec, 9)}', 'u8'
        if t == 'code*':
            p, t = f'*(void**)&{wrap(p, prec, 9)}', 'void*'
        if t in ('?', 'code', 'MemberFunction'):
            p, t = f'*(s32*)&{wrap(p, prec, 9)}', 's32'
        s = f'any({self.text(v)})' if t == 'void*' and v != ('c', 0) else self.coerce(v, t)
        m = re.match(re.escape(p) + r' ([+\-*&|^]|<<) (.*)$', s)
        return f'{p} {m.group(1)}= {m.group(2)};' if m and ' ' not in m.group(2) else f'{p} = {s};'

    def ret(self, b):
        e = b.term[1] if len(b.term) > 1 else None
        if e is None or self.rtype == 'void':
            return 'return;'
        if b.term[2]:
            return f'return join({self.num(e)}, {self.num(b.term[2])});'
        return f'return {self.coerce(e, self.rtype)};'

    # ---- the whole function

    def contradicts(self):
        """The signature the code has, when the header's can't be it."""
        this, ret, ps, dots = self.sig
        have, extra = self.params(), 0
        if dots:
            return None
        n = bool(this) + self.big(ret)
        full = n + sum(max(1, (self.w.h.sizeof(t) + 3) // 4) for _, t in ps)
        for b in self.order:
            for o in b.out:
                es = [e for _, e in o[2]] if o[0] == 'set' else o[3:5] if o[0] in ('st', 'fl') else o[3] if o[0] == 'raw' else [o[2]] if o[0] == 'call' else []
                if o[0] == 'call' and o[2][0] == 'c':
                    g = self.w.function(o[2][1], self.mod)
                    if g and self.w.real.get((g.module, g.addr)) and not o[5][3]:
                        es = es + o[3]
                for e in es:
                    for x in leaves(e):
                        if x[1][0] == 'in' and x[1][2] < 4 and x[1][2] >= full and x not in self.count:
                            extra = max(extra, x[1][2] + 1)
        out = [list(p) for p in ps]
        if extra:
            out += [[f'a{r - n}', '?'] for r in range(full, extra)]
        r = ret
        ends = [self.open(b.term[1]) for b in self.order if b.term[0] == 'ret' and len(b.term) > 1 and b.term[1]]
        if ends and not self.big(ret) and not re.search(r'[CD][0-2]E', self.f.name):
            if all(e == ('w', ('in', 0, 0)) and e not in self.count for e in ends):
                r = ret if ret == this + '*' else 'void'
            elif ret == 'bool':
                def word(e):
                    if e[0] == 'ld':
                        return e[1] == 'w' and self.typeof(e) != 'bool'
                    return e[0] == 'call' and self.typeof(e) != 'bool'
                if any(word(e) for e in ends):
                    r = 's32'
            elif ret in NARROW or self.is_enum(ret) and self.w.h.sizeof(ret) < 4:
                lo, hi = NARROW[ret] if ret in NARROW else (0, (1 << 8 * self.w.h.sizeof(ret)) - 1)
                got = []
                for e in ends:
                    if e[0] == 'c':
                        got.append((s32(e[1]), s32(e[1])))
                    else:
                        t = e[1] if e[0] == 'ld' and e[1] != 'w' else e[0] if e[0] in NARROW else self.typeof(e) if e[0] in ('call', 'w') else None
                        got.append(NARROW.get(t, (-1 << 31, (1 << 32) - 1)))
                if any(a < lo or b > hi for a, b in got):
                    a, b = min(g[0] for g in got), max(g[1] for g in got)
                    r = next((t for t in ('u8', 's8', 'u16', 's16') if NARROW[t][0] <= a and b <= NARROW[t][1]), 's32')
        return [this, r, out] if extra or r != ret else None

    def ready(self):
        """Everything up to the types, without writing."""
        self.uses_of = {}
        self.solve()
        self.at = {b.key: i for i, b in enumerate(self.order)}
        ends = [b for b in self.order if b.term[0] == 'ret']
        if self.sig and self.sig[1] == 'void' or not (self.sig and self.sig[1] not in (None, '?')) and any(len(b.term) < 2 or b.term[1] is None for b in ends):
            for b in ends:
                b.term = ('ret', None, None)
        self.flags()
        self.inline()
        for w, n in self.names.items():
            if n == 'self' and self.sig and self.sig[0]:
                self.names[w] = 'self_'
            if n == 'this':
                self.names[w] = 'self'
        for w, n in list(self.names.items()):
            if n in ('new', 'delete', 'class', 'default', 'register', 'template'):
                self.names[w] = n + '_'
        self.rtype = self.sig[1] if self.sig and self.sig[1] not in (None, '?') else None
        if self.rtype and (self.big(self.rtype) or re.search(r'C[12]E', self.f.name)):
            self.rtype = 'void'
        if self.rtype and self.is_record(self.rtype):
            self.rtype = 's32'
        self.hints()
        self.frame()
        self.hints()
        self.raw = set()
        if self.rtype == 'bool' and any(ptr(self.typeof(e)) for b in ends for e in b.term[1:2] if e):
            self.rtype = 's32'                              # the header's bool is what happens to be left
        if self.rtype != 'bool':
            self.raw = {b.term[1] for b in ends if b.term[1] and b.term[1][0] == 'w'}
        self.vt.clear()

    def hints(self):
        """What values must be, from the calls they are passed to and the results they become."""
        found, self.narrow = {}, {}
        for b in self.order:
            for o in b.out:
                if o[0] == 'call':
                    ts = self.argtypes(o)
                    for a, t in zip(o[3], ts):
                        a = self.open(a)
                        if a[0] == 'w' and a[1][0] == 'in' and a not in self.count and (t in NARROW or self.is_enum(t) and self.w.h.sizeof(t) < 4):
                            self.narrow.setdefault(a, set()).add(t)
                        if a[0] == 'w' and ptr(t) and t not in ('void*', 'u8*', 'code*', '?*'):
                            found.setdefault(a, set()).add(t)
            if b.term[0] == 'ret' and len(b.term) > 1 and b.term[1] and self.rtype:
                e = self.open(b.term[1])
                if e[0] == 'w':
                    if self.rtype in ('bool',):
                        self.want[e] = 'bool'
                    elif ptr(self.rtype) and self.rtype not in ('void*', 'u8*'):
                        found.setdefault(e, set()).add(self.rtype)
        for w, ts in found.items():
            if len(ts) == 1:
                self.hint[w] = next(iter(ts))
            elif all(self.is_record(t[:-1]) for t in ts):
                t = self.w.common(sorted(ts))[1]
                if t:
                    self.hint[w] = t
        self.vt.clear()

    def write(self):
        self.ready()
        if self.rtype is None:
            es = [self.open(b.term[1]) for b in self.order if b.term[0] == 'ret' and len(b.term) > 1 and b.term[1]]
            self.rtype = self.merge({self.kind(e) for e in es if e[0] != 'c'}, [s32(e[1]) for e in es if e[0] == 'c'], None) if es else 'void'
            self.rtype = 's32' if self.rtype in NARROW or self.is_enum(self.rtype) else self.rtype
        self.back = {}
        for i, b in enumerate(self.order):
            for t in self.next(b):
                if self.at.get(t, 1 << 30) <= i:
                    self.back[self.at[t]] = max(i, self.back.get(self.at[t], 0))
        self.settle()
        self.labels = set()
        for go in range(3):
            self.bools, self.decls, self.wides = set(), {}, {}
            self.body = {b.key: self.statements(b) for b in self.order}
            lines = tidy(self.region(0, len(self.order), None, None, set()))
            self.uses_of, self.globals = self.globals, {}
        if any(x is None for x in lines):
            raise Hard('a jump that leads nowhere')
        ps, params, copies, text_ = self.params(), [], [], set(re.findall(r'\w+', '\n'.join(lines)))
        byname = {self.names[w]: w for w in self.names}
        for r, (n, t) in sorted(ps.items()):
            n = {'this': 'self', 'self': 'self_' if self.sig and self.sig[0] else 'self'}.get(n, n)
            t = self.ctype(t).replace('code*', 'void*')
            w = byname.get(n)
            if r in self.split and f'{n}_' in text_ or w and w[1][0] == 'in' and w in self.vt and self.vt[w] != t:      # it changes to something else
                copies.append((n, self.vt[w] if w in self.vt else t, f'{n}_'))
                params.append(f'{t} {n}_')
            else:
                params.append(f'{t} {n}')
        text = '\n'.join(lines)
        words = set(re.findall(r'\w+', text))
        locs = {}
        for w, n in self.names.items():
            if n in words and not (w[1][0] == 'in' and w[1][2] in ps):
                if locs.get(n, self.vtype(w)) != self.vtype(w):
                    raise Hard('two types for ' + n)
                locs[n] = self.vtype(w)
        for off, t in self.slots.items():
            n = f'loc{-off:X}'
            if n in words and t != 'object':
                locs[n] = t
        for n in self.bools:
            locs[n] = 'bool'
        locs.update(self.wides)
        if self.varargs and re.search(r'\brest\b', text):
            if not self.fixed_args or len(params) < self.fixed_args:
                raise Hard('the rest of the arguments')
            params = params[:self.fixed_args] + ['...']
        head = []
        if self.varargs and params[-1:] == ['...']:
            head.append(f'__builtin_va_list ap; __builtin_va_start(ap, {params[-2].rsplit(" ", 1)[1]}); s32* rest = *(s32**)&ap;')
        for off, (t, size) in sorted(self.objects.items()):
            n = f'loc{-off:X}'
            if n in words:
                head.append(f'u32 {n}[{(size + 3) // 4}];' if not t else f'u32 {n}_[{(size + 3) // 4}]; {t}& {n} = *({t}*){n}_;' if self.is_record(t) or size < 4 else f'{t} {n};')
        for n, t, old in copies:
            head.append(f'{t} {n} = ({t}){old};')
        lines, top = self.sink(lines, locs)
        head += top
        ext = []
        for v, uses in sorted(self.uses_of.items()):
            if f'lbl_{v:08X}' in words:
                one = next(iter(uses)) if len(uses) == 1 else 'address'
                ext.append(f'extern "C" u8 lbl_{v:08X}[];' if one == 'address' else f'extern "C" {one} lbl_{v:08X};')
        ext += [d for n, d in self.decls.items() if n in words]
        name = f'auto_{self.f.addr:08X}'
        self.result = {'name': name, 'ret': self.rtype, 'params': [p.rsplit(' ', 1)[0] if p != '...' else 's32' for p in params], 'externs': ext,
                       'this': bool(self.sig and self.sig[0])}
        body = ['    ' + re.sub(r'^( +)', lambda m: m.group(1) * 2, x) for x in head + lines]
        return [f'// {self.w.nice(self.f.name)}', f'extern "C" {self.ctype(self.rtype)} {name}({", ".join(params)})', '{', *body, '}']

    def sink(self, lines, locs):
        """Declare variables where they are first set, when that is before and around every other use."""
        top = {}
        jumps = any(re.match(r'\s*(L[0-9A-F]+b?:|goto|switch|case|default)', x) for x in lines)
        for n, t in sorted(locs.items()):
            at = [i for i, x in enumerate(lines) if re.search(rf'\b{n}\b', x)]
            if not at:
                continue
            first = lines[at[0]]
            pad = len(first) - len(first.lstrip())
            if not jumps and re.match(rf'\s*{n} = ', first) and not re.search(rf'\b{n}\b', first.split(' = ', 1)[1]):
                end = next((i for i in range(at[0] + 1, len(lines)) if len(lines[i]) - len(lines[i].lstrip()) < pad), len(lines))
                if at[-1] < end:
                    lines[at[0]] = first.replace(f'{n} = ', f'{t} {n} = ', 1)
                    continue
            top.setdefault(t, []).append(n)
        return lines, [f'{t} {", ".join(("*" if False else "") + n for n in ns)};' if not ptr(t) else ' '.join(f'{t} {n};' for n in ns) for t, ns in top.items()]


# ---------------------------------------------------------------- types that no header has

def gently():
    if os.name == 'nt':                                 # below normal: whatever else the computer does comes first
        ctypes.windll.kernel32.SetPriorityClass(ctypes.windll.kernel32.GetCurrentProcess(), 0x4000)


@functools.lru_cache(2)
def facts_for(module):
    w = Facts()
    for m in w.game.modules_for(module):
        w.needs.update(draft.find_needs(w, m))
    for (m, a), g in w.fixed.items():
        w.needs[(m, a)] = bool(g[0]) + sum(max(1, (w.h.sizeof(t) + 3) // 4) if t[-1:] != '*' else 1 for _, t in g[2]) + (g[1] in w.h.k['records'] and w.h.sizeof(g[1]) > 4)
    return w


def learn(job):
    """What a module's functions say about each other's arguments and results."""
    module, tables = job
    w = facts_for(module)
    asks, rets, vts = collections.defaultdict(lambda: collections.defaultdict(collections.Counter)), {}, []
    fixes, wide = {}, set()
    for f in w.game.functions:
        if f.module != module:
            continue
        try:
            c = Cpp(w, f)
            c.ready()
        except Exception:  # noqa: BLE001
            continue
        if w.real.get((f.module, f.addr)) and (f.module, f.addr) not in w.fixed:
            try:
                x = c.contradicts()
                if x:
                    fixes[(f.module, f.addr)] = x
            except Exception:  # noqa: BLE001
                pass
        second = {}
        for b in c.order:
            for o in b.out:
                if o[0] == 'call' and o[2][0] == 'c' and not (o[4] or '').endswith('_div_f'):
                    second[o[7]] = o[2][1]
        for b in c.order:
            for o in b.out:
                es = [e for _, e in o[2]] if o[0] == 'set' else o[3:5] if o[0] in ('st', 'fl') else o[3] if o[0] == 'raw' else []
                for x in [x for e in es for x in leaves(e) if x in second and len(c.count.get(x, ())) == 1]:
                    g = w.function(second[x], module)
                    if g:
                        wide.add((g.module, g.addr))
                if o[0] == 'call' and o[2][0] == 'c':
                    g = w.function(o[2][1], module)
                    if g and not w.real.get((g.module, g.addr)):
                        for j, a in enumerate(o[3]):
                            a = c.open(a)
                            if a == ('c', 0):
                                continue
                            try:
                                t = c.kind(a)
                            except Exception:  # noqa: BLE001
                                continue
                            asks[(g.module, g.addr)][j][t] += 1
                elif o[0] == 'st' and o[2] == 'w':
                    v, a = c.open(o[4]), c.open(o[3])
                    if v[0] == 'c' and 0x02000000 <= v[1] < 0x02400000 and a[0] != 'sp':
                        t = c.typeof(a)
                        if ptr(t) and c.is_record(t[:-1]) and w.h.slots(t[:-1]):
                            vts.append((v[1], t))
        if not w.real.get((f.module, f.addr)):
            for w_, t in c.hint.items():
                if w_[1][0] == 'in' and w_ not in c.count:
                    r = w_[1][2]
                    asks[(f.module, f.addr)][r if r < 4 else r - 12][t] += 3
            for w_, t in c.narrow.items():
                if len(t) == 1:
                    r = w_[1][2]
                    asks[(f.module, f.addr)][r if r < 4 else r - 12][next(iter(t))] += 1000
            es = [c.open(b.term[1]) for b in c.order if b.term[0] == 'ret' and len(b.term) > 1 and b.term[1]]
            ends = [b for b in c.order if b.term[0] == 'ret']
            if not es:
                rets[(f.module, f.addr)] = 'void'
            elif len(es) == len(ends):
                try:
                    t = c.merge({c.kind(e) for e in es if e[0] != 'c'}, [s32(e[1]) for e in es if e[0] == 'c'], None)
                    rets[(f.module, f.addr)] = t if ptr(t) or t == 'u32' else 's32'
                except Exception:  # noqa: BLE001
                    pass
    game = w.game
    roles = {}
    for m, a, n in game.symbols:                    # tables of classes that have a name
        if n.startswith('_ZTV') and (m == module):
            cls = w.nice(n)[11:].strip()
            if w.h.slots(cls):
                vts.append((a + 8, cls + '*'))
    for v, t in set(vts):
        m = game.owner(v, module)
        for i, (n, mangled) in enumerate(w.h.slots(t[:-1])):
            s = game.sections[m] if m else None
            if not s or not s.contains(v + 4 * i, 4):
                break
            g = w.function(s.u32(v + 4 * i), module)
            if not g or g.addr != s.u32(v + 4 * i) & ~1:
                break
            if not w.real.get((g.module, g.addr)):
                roles.setdefault((g.module, g.addr), []).append((t, n, mangled))
    return dict((k, {j: dict(c) for j, c in v.items()}) for k, v in asks.items()), rets, roles, dict(w.needs), fixes, wide


def infer():
    os.makedirs(AUTO, exist_ok=True)
    if os.path.exists(TYPES):
        os.remove(TYPES)
    w = Facts()
    modules = sorted({f.module for f in w.game.functions if f.module not in ('ov127', 'ov128', 'ov129', 'ov130')},
                     key=lambda m: -sum(f.size for f in w.game.functions if f.module == m))
    fixed = {}
    facts_for('main')
    for go in range(3):
        asks, rets, roles, needs = collections.defaultdict(lambda: collections.defaultdict(collections.Counter)), {}, {}, {}
        wides = set()
        with cf.ProcessPoolExecutor(12, initializer=gently) as pool:
            for a, r, ro, ne, fx, wi in pool.map(learn, [(m, None) for m in modules]):
                for (m, x), v in fx.items():
                    fixed.setdefault(m, {})[str(x)] = v
                wides |= wi
                for k, v in a.items():
                    for j, c in v.items():
                        asks[k][j].update(c)
                rets.update(r)
                needs.update(ne)
                for k, v in ro.items():
                    roles.setdefault(k, []).extend(v)
        out = {}
        for f in w.game.functions:
            k = (f.module, f.addr)
            if k not in needs:
                continue
            real = w.signature(f)
            if k in wides and not (real and real[1] in ('s64', 'u64', 'void')) and (not real or not real[3]):
                rets[k] = 's64'
                if real:
                    old = fixed.get(f.module, {}).get(str(f.addr)) or [real[0], real[1], [list(p) for p in real[2]]]
                    fixed.setdefault(f.module, {})[str(f.addr)] = [old[0], 's64', old[2]]
            if real:
                continue
            this, ret, ps, role = '', rets.get(k), [], None
            if k in roles:
                ts = sorted({t for t, _, _ in roles[k]})
                t = w.common(ts)[0] if len(ts) > 1 else ts[0]
                names = {n for _, n, _ in roles[k]}
                if t and len(names) == 1:
                    role, mangled = roles[k][0][1:]
                    s = w.h.signature([mangled])
                    if s and '~' not in role:
                        this, ret, ps = t[:-1], s[1], [list(p) for p in s[2]]
                    elif '~' in role:
                        this, ret = t[:-1], None
            if not role:
                for j in range(needs[k]):
                    c = {t: n for t, n in asks.get(k, {}).get(j, {}).items() if ptr(t) and t not in ('void*', 'u8*', 'code*', 'u32*', '?*', 's32*')}
                    t = next((t for t, n in asks.get(k, {}).get(j, {}).items() if n >= 1000 and not ptr(t)), '?')
                    if c:
                        ts = sorted(c)
                        t = ts[0]
                        if len(ts) > 1:
                            t = '?'
                            if all(x[:-1] in w.h.k['records'] for x in ts):
                                t = w.common(ts)[0] or '?'
                    ps.append([f'a{j}', t])
            out.setdefault(f.module, {})[str(f.addr)] = [this, ret, ps, role]
        json.dump({'guess': out, 'fixed': fixed}, open(TYPES, 'w'))
        n = [g for d in out.values() for g in d.values()]
        print(f'round {go + 1}: {len(n)} functions, {sum(any(p[1] != "?" for p in g[2]) or bool(g[0]) for g in n)} with a typed argument, '
              f'{sum(bool(g[3]) for g in n)} with a role in a class; {sum(map(len, fixed.values()))} headers the code contradicts, {len(wides)} with 64 bits', flush=True)


# ---------------------------------------------------------------- compiling and checking

def compiler(args, **kw):
    return subprocess.run([CLANGXX, *FLAGS, *args], capture_output=True, text=True, encoding='utf-8', errors='replace', **kw)


def precompile():
    # The reference's fixed-point class has constants of its own type, which clang only takes outside of it.
    patched = os.path.join(AUTO, 'patched')
    if not os.path.isdir(patched):
        shutil.copytree(REFERENCE, patched)
        for d, _, names in os.walk(patched):
            for n in names:                                     # nor does it take a suffix without an underscore
                text = old = open(os.path.join(d, n), encoding='utf-8').read()
                if n == 'fixedpoint.hpp':
                    text = re.sub(r'static constexpr FixedPoint (\w+) = [^;]*;', r'static const FixedPoint \1;', text)
                text = re.sub(r'operator""(fx\w*)', r'operator""_\1', text)
                text = re.sub(r'(?<![\w.])((?:\d+\.?\d*|\.\d+))(fxs|fxl|fx)\b', lambda m: str(int(float(m.group(1)) * 4096)), text)
                text = re.sub(r'(?m)^(\s+)(static )?const (?!expr)([^()=;]*;)', r'\1\2\3', text)
                if text != old:
                    open(os.path.join(d, n), 'w', encoding='utf-8', newline='\n').write(text)
    h, pch = os.path.join(AUTO, 'auto.hpp'), os.path.join(AUTO, 'auto.pch')
    new = max(os.path.getmtime(os.path.join(STUBS, n)) for n in os.listdir(STUBS))
    if not os.path.exists(h) or open(h).read() != PRELUDE or not os.path.exists(pch) or os.path.getmtime(pch) < new:
        open(h, 'w', newline='\n').write(PRELUDE)
        if os.path.exists(pch):
            os.remove(pch)
        r = compiler(['-x', 'c++-header', h, '-o', pch])
        if r.returncode:
            sys.exit('\n'.join(re.findall(r'.*error:.*', r.stderr)))
    return pch


RANK = {'equivalent': 0, 'mocked': 1, 'partial': 2, 'untested': 3, 'WRONG': 4, 'no': 5}


def batch(job):
    """Translate, compile and check some functions of a module: again with whole words where narrow types don't work out."""
    module, addrs, number, runs = job
    w = facts_for(module)
    fs = [w.game.at[(module, a)] for a in addrs]
    out = attempt(w, module, fs, number, runs, ())
    for policy in (('calls',), ('own',), ('calls', 'own'), ('calls', 'own', 'bytes'), ('through', 'own'), ('raw', 'own', 'calls'), ('raw', 'own', 'calls', 'through')):
        left = [f for f in fs if RANK[out[f.addr][0]] > 3]
        if not left:
            break
        for a, r in attempt(w, module, left, number, runs, policy).items():
            if RANK[r[0]] < RANK[out[a][0]]:
                out[a] = (r[0], r[1] + f' [{" ".join(policy)}]', r[2])
    return out


def attempt(w, module, fs, number, runs, policy):
    out = {}
    done = []
    for f in fs:
        try:
            c = Cpp(w, f, policy)
            text = '\n'.join(c.write())
            done.append((f, c.result, text))
        except Hard as x:
            out[f.addr] = ('no', str(x), '')
        except RecursionError:
            out[f.addr] = ('no', 'too deep', '')
        except Exception as x:  # noqa: BLE001
            out[f.addr] = ('no', f'{type(x).__name__}: {x}', '')
            if '--debug' in sys.argv:
                raise
    path = os.path.join(AUTO, 'tmp', f'{module}_{number}.cpp')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    pch = os.path.join(AUTO, 'auto.pch')
    for _ in range(4):
        lines, owner = [], []
        for f, r, text in done:                     # declarations differ from function to function
            ext = [e.split('  //')[0] for e in r['externs']]
            names = [re.search(r'(\w+)(\(|\[\]|;)', e).group(1) for e in ext]
            mine = f'__{f.addr:08X}'
            for x in [re.sub(r';$', f' asm("{n}");', e) for n, e in zip(names, ext)] + text.split('\n'):
                if names:
                    x = re.sub(r'(?<!["\w.>:])(' + '|'.join(names) + r')\b(?!")', lambda m: m.group(1) + mine, x)
                lines.append(x)
                owner.append(f.addr)
        src = '\n' + '\n'.join(lines) + '\n'
        open(path, 'w', encoding='utf-8', newline='\n').write(src)
        r = compiler(['-include-pch', pch, '-x', 'c++', '-c', path, '-o', path[:-4] + '.o'])
        if not r.returncode:
            break
        bad = {}
        for m in re.finditer(r'\.cpp:(\d+):\d+: (?:fatal )?error: (.*)', r.stderr):
            i = int(m.group(1)) - 2
            if 0 <= i < len(owner):
                bad.setdefault(owner[i], m.group(2))
        if not bad:
            for f, _, text in done:
                out[f.addr] = ('no', 'the compiler: ' + r.stderr[-200:], text)
            done = []
            break
        for f, _, text in done:
            if f.addr in bad:
                out[f.addr] = ('no', 'does not compile: ' + bad[f.addr], text)
        done = [d for d in done if d[0].addr not in bad]
    if not done:
        return out
    obj = check.Obj(path[:-4] + '.o', module)
    e = check.engine()
    check.load_world(module, obj)
    enums, takes = set(w.h.k['enums']), {}
    for f in w.game.functions:
        if f.module in w.game.modules_for(module):
            s = w.signature(f)
            n = w.needs.get((f.module, f.addr))
            if n is not None:
                takes[f.addr] = bool(s[0]) + len(s[2]) if s and s[3] else n
            if s and s[1] is not None and w.real.get((f.module, f.addr)):
                k = check.KINDS.get(C_NAMES.get(s[1], ''))
                if k and 'calls' not in policy:
                    e.resultKind(f.addr, k)
    functions = obj.functions()
    for f, r, text in done:
        name = r['name']
        if name not in functions:
            out[f.addr] = ('no', 'not in the object', text)
            continue
        params = []
        for i, t in enumerate(r['params']):
            if ptr(t):
                params.append('X &' if i == 0 and (r['this'] or r['ret'] == 'void' and False) else 'X *')
            else:
                params.append(C_NAMES.get(t, t))
        ret = r['ret'] if not ptr(r['ret']) else 'u32'
        try:
            grade, note, _ = check.test(f, functions[name][0], (C_NAMES.get(ret, 'long'), params, False), enums, obj, runs=runs, name=name, takes=takes, limit=1.5)
        except Exception as x:  # noqa: BLE001
            grade, note = 'untested', f'{type(x).__name__}: {x}'
        ext = '\n'.join(r['externs'])
        out[f.addr] = (grade, note, (ext + '\n' if ext else '') + text)
    return out


def translate(modules, first=0, last=M32, runs=RUNS, jobs=12, only=None):
    precompile()
    w = facts_for('main')
    todo, results = [], {m: {} for m in modules}
    for m in modules:
        fs = [f for f in w.game.functions if f.module == m and first <= f.addr <= last and (only is None or f.addr in only[m])]
        n = 40
        todo += [(m, [f.addr for f in fs[i:i + n]], i // n, runs) for i in range(0, len(fs), n)]
    if not todo:
        return results
    with cf.ProcessPoolExecutor(min(jobs, len(todo)), initializer=gently) as pool:
        for job, r in zip(todo, pool.map(batch, todo)):
            results[job[0]].update(r)
    return results


def kept(module):
    """What an earlier run wrote for a module."""
    path = os.path.join(AUTO, module)
    if not os.path.exists(path + '.json') or not os.path.exists(path + '.cpp'):
        return {}
    text = {}
    for x in re.split(r'\n(?=// [0-9A-F]{8} \[\d+\] \w+: )', open(path + '.cpp', encoding='utf-8').read())[1:]:
        text[x[3:11]] = x.split('\n', 1)[1].rstrip('\n')
    return {int(a, 16): (g, n, text.get(a, '')) for a, (s, g, n) in json.load(open(path + '.json')).items()}


def retry(modules):
    """Again, only what didn't work out in an earlier run, or isn't in it."""
    game = check.the_game()
    modules = modules or sorted(n[:-5] for n in os.listdir(AUTO) if n.endswith('.json') and n != 'types.json')
    old = {m: kept(m) for m in modules}
    only = {m: {f.addr for f in game.functions if f.module == m and RANK[old[m].get(f.addr, ('no',))[0]] >= 3} for m in modules}
    for m, r in translate([m for m in modules if only[m]], only=only).items():
        now = {f.addr for f in game.functions if f.module == m}
        write(m, {**{a: v for a, v in old[m].items() if a in now}, **r})


def write(module, res):
    game = check.the_game()
    with open(os.path.join(AUTO, module + '.cpp'), 'w', encoding='utf-8', newline='\n') as out:
        out.write('// Translated by tools/translate.py from the game\'s code. Not for the repo.\n#include "auto.hpp"\n')
        for a, (grade, note, text) in sorted(res.items()):
            f = game.at[(module, a)]
            out.write(f'\n// {a:08X} [{f.size}] {grade}: {note}\n' + (text or f'// {f.name}') + '\n')
    json.dump({f'{a:08X}': [game.at[(module, a)].size, g, n] for a, (g, n, _) in sorted(res.items())}, open(os.path.join(AUTO, module + '.json'), 'w'), indent=0)


def summary(detail=True):
    count, size, why = collections.Counter(), collections.Counter(), collections.Counter()
    for n in sorted(os.listdir(AUTO)):
        if n.endswith('.json') and n != 'types.json':
            for a, (s, g, note) in json.load(open(os.path.join(AUTO, n))).items():
                count[g] += 1
                size[g] += s
                if g in ('no', 'WRONG', 'untested'):
                    why[(g, re.sub(r"0x[0-9a-f]+|\b[0-9A-F]{8}\b|'[^']*'|\d+", '#', note)[:90])] += 1
    total, bytes_ = sum(count.values()), sum(size.values())
    for g in ('equivalent', 'mocked', 'partial', 'untested', 'WRONG', 'no'):
        print(f'{g:<11}{count[g]:6} functions {count[g] / total:6.1%}  {size[g]:8} bytes {size[g] / bytes_:6.1%}')
    if detail:
        for (g, n), c in why.most_common(28):
            print(f'{c:6} {g}: {n}')


def show(text, count=6):
    """Examples of functions whose note contains a text."""
    left = count
    for n in sorted(os.listdir(AUTO)):
        if n.endswith('.json') and n != 'types.json':
            code = None
            for a, (s, g, note) in json.load(open(os.path.join(AUTO, n))).items():
                if left and re.search(text, f'{g}: {note}') and s < 200:
                    code = code or open(os.path.join(AUTO, n[:-5] + '.cpp'), encoding='utf-8').read().split('\n\n')
                    print(n[:-5], next((c for c in code if c.startswith(f'// {a} ')), ''), '\n')
                    left -= 1


def main():
    if '--show' in sys.argv:
        return show(*sys.argv[2:3], *map(int, sys.argv[3:4]))
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    if '--summary' in sys.argv:
        return summary()
    if a == ['infer']:
        return infer()
    if len(a) >= 2 and re.fullmatch('(0x)?[0-9A-Fa-f]{7,8}', a[1]):
        first = int(a[1], 16)
        res = translate([a[0]], first, int(a[2], 16) if len(a) > 2 else first)
        for addr, (g, n, t) in sorted(res[a[0]].items()):
            print(f'// {addr:08X} {g}: {n}\n{t}\n')
        return
    if '--retry' in sys.argv:
        retry(a)
        return summary()
    if not a:
        return print(__doc__)
    for m, r in translate(a).items():
        write(m, r)
    summary()


if __name__ == '__main__':
    main()
