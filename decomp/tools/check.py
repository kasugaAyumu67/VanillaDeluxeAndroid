"""Compile the decompiled units and check every function against the game's.

  check.py                     all units, in parallel
  check.py Math                units whose path contains the text
  check.py Math --fn lerp      only functions whose name contains the text
  check.py Math --diff lerp    also write both versions' instructions to build/diff/

The game's version and ours run on the same made-up memory (tools/engine) and everything they do is compared: what comes
back, every changed word outside the stack, the writes to hardware in order, and the calls made with their arguments.
Each function gets one grade:
  equivalent  no difference in any run, calls to other functions running the game's code
              ("calls differ" in the note: one of the two has a function inside that the other calls)
  mocked      the same, but only with the calls to other functions logged and answered with made-up results
  partial     no difference found, but the runs reached less than 3/4 of the game's instructions
  untested    can't be run (the reason follows)
  data        a table or constant with the game's bytes
  no address  a function of ours that no name in config/names has an address for: not compared at all
  WRONG       a run differed: ours is not what the game does
Worlds with values that the types in our source rule out (a bool of 7, an index behind the table) are changed until they
are possible, and count then; "impossible worlds" in the note are those where that failed.
These are strong evidence, not proof.
"""
import argparse
import concurrent.futures as cf
import ctypes
import functools
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
import time
import traceback

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone  # noqa: E402

from game import ROOT, Game  # noqa: E402

CLANG = os.environ.get('CLANG', 'C:/msys64/ucrt64/bin/clang.exe')
FLAGS = ('--target=armv5te-none-eabi -mcpu=arm946e-s -marm -mfloat-abi=soft -O2 -std=gnu++98 -ffreestanding -fno-builtin '
         '-fno-exceptions -fno-rtti -fsigned-char -fshort-wchar -fno-strict-aliasing -ffunction-sections -fdata-sections '
         '-finline-hint-functions -fno-strict-bool=nonzero -fwrapv -fwrapv-pointer -fno-delete-null-pointer-checks -fno-lifetime-dse -fcheck-new -fno-threadsafe-statics -fno-use-cxa-atexit -mllvm -no-stack-coloring -Wall -Wextra -Wno-unused-parameter '
         '-Wno-long-long -Wno-c++11-long-long').split()
# The game's compiler passes a 64-bit number in any two registers, clang only from an even one on, unless told so.
UNIT_FLAGS = {'Math/Curve.cpp': ['-mabi=apcs-gnu']}
SRC = os.path.join(ROOT, 'src')
OBJ = os.path.join(ROOT, 'build', 'obj')
OURS, OURS_SIZE = 0x02600000, 0x100000
SANE = OURS + OURS_SIZE                 # where the version with checks goes
HEAP, STUBS, STACK, STACK_SIZE = 0x10000000, 0x0C000000, 0x0E000000, 0x40000
STATUS = ['ok', 'too long', 'bad address', 'bad instruction', 'bad call', 'unset stack', 'too deep']
RUNS = int(sys.argv[sys.argv.index('--runs') + 1]) if '--runs' in sys.argv[:-1] else 160
# What clang calls its helpers, and the game's functions that do the same.
HELPERS = {'__aeabi_idiv': '_s32_div_f', '__aeabi_idivmod': '_s32_div_f', '__aeabi_uidiv': '_u32_div_f',
           '__aeabi_uidivmod': '_u32_div_f', '__aeabi_ldivmod': None, '__aeabi_uldivmod': None}


COPY = (0xE3520000, 0x012FFF1E, 0xE4D13001, 0xE2522001, 0xE4C03001, 0xEAFFFFFA)
CLEAR = (0xE3A02000, 0xE3510000, 0x012FFF1E, 0xE2511001, 0xE4C02001, 0xEAFFFFFB)
SET = (0xE1A03001, 0xE1A01002, 0xE1A02003, 0xE3510000, 0xE1A03000, 0x012FFF1E, 0xE2511001, 0xE4C32001, 0xEAFFFFFB)
# Copies that clang makes calls for, in instructions: (names, words).
MEMORY = [
    (('memcpy', 'memmove', '__aeabi_memcpy', '__aeabi_memcpy4', '__aeabi_memcpy8', '__aeabi_memmove', '__aeabi_memmove4'), COPY),
    (('__aeabi_memclr', '__aeabi_memclr4', '__aeabi_memclr8'), CLEAR),
    (('__aeabi_memset', '__aeabi_memset4', '__aeabi_memset8'), CLEAR[1:]),
    (('memset',), SET),
    (('atexit', '__cxa_atexit'), (0xE12FFF1E,)),        # bx lr: destructors of static objects never run
    (('__dso_handle',), (0,)),
]


class Result(ctypes.Structure):
    _fields_ = [(n, ctypes.c_uint32) for n in 'status badAddr badPc r0 r1 calls io writes'.split()]


@functools.lru_cache(None)
def engine():
    e = ctypes.CDLL(os.path.join(ROOT, 'build', 'engine.dll'))
    for n in ('calls', 'ios', 'writes', 'quietWrites', 'onStack', 'behindArguments'):
        getattr(e, n).restype = ctypes.POINTER(ctypes.c_uint32)
    return e


@functools.lru_cache(None)
def the_game():
    return Game()


def find_name(name):
    """(module, address) of a name; a constructor or destructor also by its other form (whole object, base)."""
    names = the_game().by_name
    if name in names or not re.search(r'[CD][12]E', name):
        return names.get(name)
    return names.get(re.sub(r'([CD])([12])E', lambda m: f'{m.group(1)}{3 - int(m.group(2))}E', name, count=1))


# ---------------------------------------------------------------- our object

class Obj:
    """A relocatable ARM object, placed at OURS with everything that has an address in the game taken from there."""
    sane = None                         # gives the same unit with checks for impossible values

    def __init__(self, path, module, base=OURS):
        self.game, self.module, self.missing, self.base = the_game(), module, set(), base
        d = self.d = open(path, 'rb').read()
        shoff, = struct.unpack_from('<I', d, 0x20)
        n, strndx = struct.unpack_from('<HH', d, 0x30)
        self.sec = [dict(zip('n type flags addr off size link info align ent'.split(),
                             struct.unpack_from('<10I', d, shoff + 40 * i))) for i in range(n)]
        self.sym, rel = [], []
        at = base
        for s in self.sec:
            if s['flags'] & 2:
                at = (at + max(s['align'], 1) - 1) & -max(s['align'], 1)
                s['addr'] = at
                at += s['size']
            if s['type'] == 2:
                strs = self.sec[s['link']]['off']
                for o in range(s['off'], s['off'] + s['size'], 16):
                    nm, val, size, info, _, shndx = struct.unpack_from('<IIIBBH', d, o)
                    self.sym.append((self.cstr(strs + nm), info, shndx, val, size))
            elif s['type'] == 9:
                rel.append(s)
        at = (at + 3) & ~3
        used = {s[0] for s in self.sym if not s[2]}
        self.memory = {}
        for names, words in MEMORY:
            if used.intersection(names):
                self.memory.update(dict.fromkeys(names, (at, words)))
                at += 4 * len(words)
        self.veneers = at
        self.veneer_at = {}
        self.image = bytearray(OURS_SIZE)
        for a, words in set(self.memory.values()):
            struct.pack_into(f'<{len(words)}I', self.image, a - base, *words)
        for s in self.sec:
            if s['flags'] & 2 and s['type'] != 8:
                self.image[s['addr'] - base:s['addr'] - base + s['size']] = d[s['off']:s['off'] + s['size']]
        for r in rel:
            t = self.sec[r['info']]
            if t['flags'] & 2:
                for o in range(r['off'], r['off'] + r['size'], 8):
                    off, info = struct.unpack_from('<II', d, o)
                    sym = self.sym[info >> 8]
                    own = re.fullmatch(r'\.text\.(.*)D0Ev', self.cstr(self.sec[strndx]['off'] + t['n']))
                    # The game's deleting destructors have the destructor inside, clang's may call it.
                    own = own and sym[2] and re.fullmatch(re.escape(own.group(1)) + 'D[12]Ev', sym[0])
                    self.relocate(t['addr'] + off, info & 0xFF, sym, own)
        self.end = self.veneers

    def cstr(self, o):
        return self.d[o:self.d.index(b'\0', o)].decode()

    def address(self, sym):
        """Where a symbol is: in the game if it has an address there, else in our object. Thumb code has bit 0 set."""
        name, info, shndx, val, _ = sym
        if info & 15 == 3 or name.startswith('.') or name.startswith('$'):
            for n, i, x, v, _ in self.sym if info & 15 == 3 and self.sec[shndx]['type'] in (1, 8) and not self.sec[shndx]['flags'] & 4 else ():
                if x == shndx and i & 15 == 1 and v == 0:       # a static table or variable: the game's, when it is known where that is
                    a = self.in_game(n, shndx)
                    if a is not None:
                        return a
            return self.sec[shndx]['addr'] + val
        a = self.in_game(HELPERS.get(name) or name, shndx)
        if a is not None:
            return a
        if name in self.memory:
            return self.memory[name][0]
        if name == '__cxa_pure_virtual':
            return 0
        if shndx and shndx < 0xFF00:
            return self.sec[shndx]['addr'] + val
        self.missing.add(name)
        return 0

    def in_game(self, name, shndx):
        """The address in the game of something our code uses. Not for a function's own table that is constant in ours when the
        game fills its own at the first call."""
        a = self.game_address(name)
        if a is not None and name.startswith('_ZZ') and 0 < shndx < 0xFF00 and self.sec[shndx]['type'] == 1:
            m = self.game.owner(a, self.module)
            if m is None or not self.game.sections[m].contains(a, 4):
                return None
        return a

    def game_address(self, name):
        m = re.fullmatch(r'(?:fn|lbl)_(?:(ov\d{3})_)?([0-9A-F]{8})', name) or re.match(r'_Z\d+(?:fn|lbl)_(?:(ov\d{3})_)?([0-9A-F]{8})', name)
        key = (m.group(1) or '', int(m.group(2), 16)) if m else find_name(name)
        if key is None:
            return None
        mod, a = key
        f = self.game.at.get((mod or self.game.owner(a, self.module), a & ~1))
        return a | 1 if f and f.thumb else a

    def relocate(self, at, kind, sym, own=False):
        o = at - self.base
        w, = struct.unpack_from('<I', self.image, o)
        s = self.sec[sym[2]]['addr'] + sym[3] if own else self.address(sym)
        if kind in (2, 38):                             # ABS32, TARGET1
            w = (w + s) & 0xFFFFFFFF
        elif kind in (3, 42):                           # REL32, PREL31
            w = (w + s - at) & 0xFFFFFFFF
        elif kind in (28, 29, 1):                       # CALL, JUMP24, PC24
            if s & 1 and kind == 29 or s & 1 and w >> 28 != 14:
                s = self.veneer(s)
            t = (s & ~1) - at - 8 + (((w & 0xFFFFFF) ^ 0x800000) - 0x800000) * 4 + 8
            if s & 1:
                w = 0xFA000000 | (t >> 1 & 1) << 24 | (t >> 2 & 0xFFFFFF)
            else:
                w = w & 0xFF000000 | (t >> 2 & 0xFFFFFF)
        elif kind != 40:                                # V4BX
            raise ValueError(f'relocation {kind} for {sym[0]}')
        struct.pack_into('<I', self.image, o, w)

    def veneer(self, target):
        if target not in self.veneer_at:
            a = self.veneer_at[target] = self.veneers
            struct.pack_into('<II', self.image, a - self.base, 0xE51FF004, target)      # ldr pc, [pc, #-4]
            self.veneers += 8
        return self.veneer_at[target]

    def functions(self, shared=True):
        return {n: (self.sec[x]['addr'] + v, size) for n, info, x, v, size in self.sym
                if info & 15 == 2 and x and info >> 4 in ((1, 2) if shared else (0,))}


# ---------------------------------------------------------------- what clang knows

def signatures(path):
    """{mangled name: (return type, [parameter types], has this)} of every function defined or declared."""
    r = subprocess.run([CLANG, *FLAGS, '-w', '-I', os.path.join(ROOT, 'include'), '-fsyntax-only', '-Xclang', '-ast-dump=json', path],
                       capture_output=True, text=True, encoding='utf-8')
    out, enums, typedefs, records = {}, {('related',): set()}, {}, {}

    def walk(n, scope=''):
        k = n.get('kind', '')
        if k == 'CXXRecordDecl' and n.get('completeDefinition') and n.get('name'):
            records[scope + n['name']] = n.get('definitionData', {}).get('canPassInRegisters', False)
            for b in n.get('bases', []):
                enums[('related',)] |= {n['name'], b['type']['qualType'].split('::')[-1]}
        if k in ('CXXRecordDecl', 'NamespaceDecl') and n.get('name'):
            scope += n['name'] + '::'
        if k == 'TypedefDecl':
            typedefs[n['name']] = n['type'].get('desugaredQualType') or n['type']['qualType']
        if k == 'EnumDecl':
            last, values = -1, set()
            for c in n.get('inner', []):
                if c.get('kind') == 'EnumConstantDecl':
                    v = next((e['value'] for e in c.get('inner', []) if 'value' in e), None)
                    last = last + 1 if v is None else int(v)
                    values.add(last & 0xFFFFFFFF)
            enums[n.get('name')] = sorted(values)
        if k in ('FunctionDecl', 'CXXMethodDecl', 'CXXConstructorDecl', 'CXXDestructorDecl') and 'mangledName' in n:
            q = n['type'].get('desugaredQualType') or n['type']['qualType']
            ps = [p['type'].get('desugaredQualType') or p['type']['qualType'] for p in n.get('inner', []) if p.get('kind') == 'ParmVarDecl']
            this = k != 'FunctionDecl' and n.get('storageClass') != 'static'
            ret = 'this' if k in ('CXXConstructorDecl', 'CXXDestructorDecl') else q[:q.index('(')].strip()
            names = [n['mangledName']]
            if k == 'CXXConstructorDecl':
                names += [re.sub(r'C[12]E', c, n['mangledName'], count=1) for c in ('C1E', 'C2E')]
            if k == 'CXXDestructorDecl':
                names += [re.sub(r'D[012]E', c, n['mangledName'], count=1) for c in ('D0E', 'D1E', 'D2E')]
            for name in names:
                this = this and out.get(name, (0, 0, True))[2]          # the definition of a static one doesn't say so
                out[name] = (ret if not (name.endswith('D0Ev')) else 'void', ps, this)
        for c in n.get('inner', []):
            if isinstance(c, dict):
                walk(c, scope)
    walk(json.loads(r.stdout))

    def real(t):
        while plain(t) in typedefs and typedefs[plain(t)] != t:
            t = typedefs[plain(t)]
        return t

    values = {}                                                 # objects passed by value: how many words

    def passed(t):                                              # what has a destructor of its own is passed by its address
        t = real(t)
        if plain(t) not in records:                             # a class inside another, without its scope
            full = [r for r in records if r.endswith('::' + plain(t))]
            t = full[0] if len(full) == 1 else t
        if plain(t).endswith('__va_list'):
            return ByValue(plain(t), 1)
        if plain(t) not in records:
            return t
        if not records[plain(t)]:
            return 'const ' + t + ' &'
        values[plain(t)] = 0
        return ByValue(plain(t))
    out = {n: (real(ret), [passed(p) for p in ps], this) for n, (ret, ps, this) in out.items()}
    if values:
        probe = os.path.join(OBJ, re.sub(r'\W', '_', os.path.relpath(path, SRC)) + f'.{os.getpid()}.size.cpp')
        os.makedirs(OBJ, exist_ok=True)
        with open(probe, 'w', encoding='utf-8') as f:
            f.write(f'#include "{path}"\n'.replace('\\', '/'))
            f.writelines(f'template <int N> struct SizeOf; int probe{i}() {{ return sizeof(SizeOf<sizeof({t})>); }}\n' for i, t in enumerate(values))
        r = subprocess.run([CLANG, *FLAGS, '-w', '-ferror-limit=0', '-I', os.path.join(ROOT, 'include'), '-fsyntax-only', probe], capture_output=True, text=True, encoding='utf-8')
        os.remove(probe)
        sizes = re.findall(r"error: .*incomplete type 'SizeOf<sizeof\((.*?)\)>' \(aka 'SizeOf<(\d+)>'\)|error: .*incomplete type 'SizeOf<(\d+)>'", r.stderr)
        for t, s in zip(values, sizes):
            values[t] = (int(s[1] or s[2]) + 3) // 4
        out = {n: (ret, [ByValue(p, values[p]) if p in values else p for p in ps], this) for n, (ret, ps, this) in out.items()}
    return out, enums


class ByValue(str):
    """The type of a parameter that is an object passed by value, and its size."""

    def __new__(cls, name, words=0):
        t = str.__new__(cls, name)
        t.words = words
        return t


SCALAR = {'bool': (1, 0), 'char': (1, 1), 'signed char': (1, 1), 'unsigned char': (1, 0), 'short': (2, 1),
          'unsigned short': (2, 0), 'int': (4, 1), 'unsigned int': (4, 0), 'long': (4, 1), 'unsigned long': (4, 0),
          'long long': (8, 1), 'unsigned long long': (8, 0)}


def plain(t):
    return re.sub(r'\b(const|volatile|struct|class|union|enum)\b', '', t).strip()


def mix(a, b):
    h = (a * 0x9E3779B97F4A7C15 ^ b * 0xC2B2AE3D27D4EB4F) & (1 << 64) - 1
    h ^= h >> 29
    h = h * 0xBF58476D1CE4E5B9 & (1 << 64) - 1
    return (h ^ h >> 32) & 0xFFFFFFFF


def by_memory(ret, enums):
    """Whether a function returns an object, written where a hidden first argument says."""
    t = plain(ret)
    return not (t in SCALAR or t in ('void', 'this') or t[-1] in '*&' or '(*)' in t or t in enums or t.split('::')[-1] in enums)


EDGES = [0, 0, 1, 1, -1, 2, 3, 4, 5, 7, 8, 16, 31, 100, 0x800, 0x1000, -0x1000, 0x2000, 0x1800, 0x7FFF, -0x8000, 0x10000,
         0x100000, -0x100000, 0x7FFFFFFF, -0x80000000]


@functools.lru_cache(None)
def explained():
    """{function: (which differences are meant, in which worlds, why)}."""
    with open(os.path.join(ROOT, 'config', 'explained.tsv'), encoding='utf-8') as f:
        rows = [line.rstrip('\n').split('\t') for line in f if '\t' in line]
    return {name: (re.compile(what), when and compile(when, name, 'eval'), why) for name, what, when, why in rows}


def explained_line(name):
    with open(os.path.join(ROOT, 'config', 'explained.tsv'), encoding='utf-8') as f:
        return next(line for line in f if line.startswith(name + '\t'))


def is_explained(name, diff, e, did, args):
    """Whether a difference is one of the function's explained ones. did: the game's run."""
    if name not in explained():
        return False
    what, when, _ = explained()[name]
    return bool(what.match(diff)) and (not when or bool(eval(when, {
        'this': args[0] if args else 0, 'args': args, 'u32': lambda a: did.writes[a][1] if a in did.writes else e.peek(a) & 0xFFFFFFFF})))


# Pointers to anything.
RAW = {'void', 'char', 'signed char', 'unsigned char', 'u8', 's8'}


def pointee(t):
    """What a pointer or reference leads to, without the scopes."""
    return plain(re.sub(r'\bconst\b', '', t).strip(' *&')).split('::')[-1]


def arguments(sig, enums, seed, name=''):
    """Argument words for one run."""
    ret, params, this = sig
    out, pointers = [], []
    owner = re.match(r'_ZNK?((?:\d+\w+?)+?)(?=\d*[CD][0-3]E|E)', name) if this else None
    if owner:
        rest, parts = name[len('_ZNK' if name.startswith('_ZNK') else '_ZN'):], []
        while m := re.match(r'\d+', rest):
            parts.append(rest[len(m[0]):len(m[0]) + int(m[0])])
            rest = rest[len(m[0]) + int(m[0]):]
        owner = parts[-1] if re.match(r'[CD]\d', rest) else parts[-2] if len(parts) > 1 else None

    def pointer(i, null, kind):
        h = mix(i, seed)
        if null and h % 12 == 0:
            return 0
        same = [p for p, k in pointers if k == kind or {k, kind} & RAW or {k, kind} <= enums.get(('related',), set())]
        if same and h % 12 == 1:                        # two names for one object
            return same[h >> 8 & 0xFF if (h >> 8 & 0xFF) < len(same) else 0]
        p = HEAP + (mix(i + 50, seed) & 0x00FFFFF0)
        pointers.append((p, kind))
        return p
    if by_memory(ret, enums):                           # on the caller's stack: nothing else knows it
        out.append(HEAP + (mix(149, seed) & 0x00FFFFF0) + 8)
    if this:
        out.append(pointer(0, False, owner))
    for i, t in enumerate(params, 1):
        if isinstance(t, ByValue):
            out += [mix(i + 400 + k, seed) >> (mix(i + 500 + k, seed) & 31) for k in range(t.words)]
            continue
        t = plain(t)
        if t.endswith('&'):
            out.append(pointer(i, False, pointee(t)))
        elif '::*)' in t:                               # a member function: a virtual one or not
            h = mix(i + 100, seed)
            out += [h % 20 * 4 + 4, 1] if h & 0x100 else [STUBS + (h >> 12 << 2 & 0xFFC), 0]
        elif t.endswith('*') or '(*)' in t:
            out.append(pointer(i, True, pointee(t)))
        elif t in SCALAR or t in enums or t.split('::')[-1] in enums:
            size, signed = SCALAR.get(t, (4, 0))
            h, v = mix(i + 100, seed), mix(i + 200, seed)
            if t == 'bool':
                out.append(h & 1)
                continue
            if t not in SCALAR:
                values = enums.get(t) or enums.get(t.split('::')[-1]) or [0]
                x = values[v % len(values)] if h & 0x300 else h % 8
                if h & 0xC00 == 0 and values[-1] > 8:                   # flags
                    x |= values[(v >> 8) % len(values)] | values[(v >> 16) % len(values)]
                out.append(x)
                continue
            x = EDGES[v % len(EDGES)] if h % 4 < 2 else (v >> (h >> 4 & 31)) * (-1 if h >> 9 & 1 else 1)
            if h % 16 == 3 and i > 1 and out:
                x = out[-1]                             # equal to its neighbor
            if size == 8:
                x = x * (mix(i + 300, seed) >> 8) if h & 0x800 else x
                out += [x & 0xFFFFFFFF, x >> 32 & 0xFFFFFFFF]
                continue
            x &= (1 << size * 8) - 1
            if signed and x >> (size * 8 - 1):
                x -= 1 << size * 8
            out.append(x & 0xFFFFFFFF)
        else:
            raise ValueError(f'parameter type {t}')
    return out


# ---------------------------------------------------------------- which registers a function reads


def jumps(image, base, addr, size):
    """The addresses that ARM code calls or jumps to outside of itself."""
    out = set()
    for i, w in enumerate(struct.unpack_from(f'<{size // 4}I', image, addr - base)):
        if w >> 25 & 7 == 5:
            t = addr + 4 * i + 8 + (((w & 0xFFFFFF) ^ 0x800000) - 0x800000) * 4 & 0xFFFFFFFF
            if not addr <= t < addr + size:
                out.add(t + (w >> 23 & 2 if w >> 28 == 15 else 0))
        elif w & ~1 in starts():                        # a constant: a function that is passed on
            out.add(w & ~1)
    return out


@functools.lru_cache(None)
def starts():
    return frozenset(f.addr for f in the_game().functions)


@functools.lru_cache(None)
def guards(module, addr):
    """[(first, end, word)] of the code that fills a function's own static tables at the first call."""
    game = the_game()
    f, s = game.at.get((module, addr)), game.sections[module]
    if not f or f.thumb:
        return ()
    held, tested, out = {}, None, []
    code = list(struct.unpack_from(f'<{f.size // 4}I', s.image, f.addr - s.base))
    for i, w in enumerate(code):
        rn, rd = w >> 16 & 15, w >> 12 & 15
        if w & 0xFF7F0000 == 0xE51F0000:                                    # ldr rd, [pc, #n]
            j = i + 2 + (w & 0xFFF if w >> 23 & 1 else -(w & 0xFFF)) // 4
            held[rd] = ('at', code[j]) if 0 <= j < len(code) else None
        elif w & 0xFFF00000 == 0xE5900000:                                  # ldr rd, [rn, #n]
            held[rd] = ('of', held[rn][1] + (w & 0xFFF)) if held.get(rn) and held[rn][0] == 'at' else None
        elif w & 0xFFE00FFF in (0xE2000001, 0xE3100001) or w & 0xFFF00FFF == 0xE3100001:    # ands, tst: #1
            tested = held.get(rn)
            if w >> 21 & 15 == 0:
                held[rd] = None
        elif w >> 24 == 0x1A and tested and tested[0] == 'of':              # bne
            to = i + 2 + (((w & 0xFFFFFF) ^ 0x800000) - 0x800000)
            block = code[i + 1:to]
            if any(x & 0xFFF00FFF == 0xE3800001 for x in block) and any(x & 0xFFF00000 == 0xE5800000 for x in block):
                out.append((f.addr + 4 * (i + 1), f.addr + 4 * to, tested[1]))
            tested = None
        elif w >> 25 & 7 == 5:
            tested = None
        elif w >> 26 & 3 == 0 and w >> 23 & 3 != 2:
            held[rd] = None
    return tuple(out)


@functools.lru_cache(None)
def called(module, addr):
    """The addresses a function of the game calls or jumps to outside of itself."""
    game = the_game()
    f, s = game.at.get((module, addr)), game.sections[module]
    return () if not f or f.thumb else tuple(sorted(jumps(s.image, s.base, f.addr, f.size)))


def called_by_ours(obj, entry):
    """The same for ours: what our own copies of inline functions call counts too."""
    size = {a: n for a, n in obj.functions().values()}
    todo, seen, out = [entry], set(), set()
    while todo:
        a = todo.pop()
        if a in seen:
            continue
        seen.add(a)
        if a in obj.veneer_at.values():
            out.add(next(t for t, v in obj.veneer_at.items() if v == a) & ~1)
            continue
        for t in jumps(obj.image, OURS, a, size[a]) if a in size else ():
            if OURS <= t < obj.veneers:
                todo.append(t)
            else:
                out.add(t)
    return out


MD_ARM = capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_ARM)
MD_THUMB = capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_THUMB)
MD_ARM.detail = MD_THUMB.detail = True
REGS = {getattr(capstone.arm, f'ARM_REG_R{i}'): i for i in range(4)}


@functools.lru_cache(None)
def used_args(module, addr, depth=3):
    """How many of r0-r3 a function of the game reads before setting them."""
    game = the_game()
    f = game.at.get((module, addr & ~1))
    if not f:
        return None
    s = game.sections[module]
    seen, work, live = {}, [(f.addr, 0)], 0
    when, held, pool = None, 0, {}                      # set under a condition that still holds; constants
    md = MD_THUMB if f.thumb else MD_ARM
    while work:
        a, done = work.pop()
        while f.addr <= a < f.addr + f.size:
            if a in seen and seen[a] & done == seen[a]:
                break
            seen[a] = done & seen.get(a, 15)
            ins = next(md.disasm(s.image[a - s.base:a - s.base + 4], a, 1), None)
            if ins is None:
                break
            rd, wr = ins.regs_access()
            always = ins.cc in (capstone.arm.ARM_CC_AL, capstone.arm.ARM_CC_INVALID)
            text = ins.mnemonic + ' ' + ins.op_str
            reads = 0
            for r in rd:
                if r in REGS:
                    reads |= 1 << REGS[r]
            saves = re.match(r'(push|stmdb sp!)', text)
            if ins.cc != when:
                when, held = ins.cc, 0
            if not (saves and reads != 15):
                live |= reads & ~done & ~held
            lit = re.match(r'ldr (\w+), \[pc, #(0x[0-9a-f]+|\d+)\]', text) or re.match(r'ldr (\w+), \[pc\]()', text)
            if lit:
                at = (a + (4 if f.thumb else 8) & ~3) + int(lit.group(2) or '0', 0)
                pool[lit.group(1)] = s.u32(at) if s.contains(at, 4) else 0
            tail = re.match(r'bx (\w+)', text)
            if tail and tail.group(1) in pool and depth:
                mod = game.owner(pool[tail.group(1)] & ~1, module)
                live |= ((1 << (mod and used_args(mod, pool[tail.group(1)], depth - 1) or 0)) - 1) & ~done
            m = re.match(r'(blx?|b)(\w\w)? #(0x[0-9a-f]+)', text)
            target = int(m.group(3), 16) if m else None
            if m and (m.group(1) != 'b' or not f.addr <= target < f.addr + f.size):
                mod = game.owner(target, module)
                n = used_args(mod, target, depth - 1) if mod and depth else 0
                live |= ((1 << (n or 0)) - 1) & ~done
                if m.group(1) == 'b':
                    if always:
                        break
                else:
                    done = 15
            elif m:
                work.append((target, done))
                if always:
                    break
            elif always and re.match(r'(bx |pop.*pc|ldm.*pc|ldr pc|mov pc|add pc)', text) or (f.thumb and re.match(r'(bx|pop.*pc)', text)):
                break
            elif text.startswith('blx'):
                done = 15
            for r in wr:
                if r in REGS:
                    held |= 1 << REGS[r]
                    if always:
                        done |= 1 << REGS[r]
            if re.match(r'(cmp|cmn|tst|teq|bl)', text) or ins.update_flags:
                when = None
            a += ins.size
    return live.bit_length()


# ---------------------------------------------------------------- comparing

def word(v):
    return 'stack' if STACK <= v < STACK + STACK_SIZE else v


class Did:
    """Everything a run did."""

    def __init__(self, e, r):
        self.status, self.bad, self.pc, self.r0, self.r1 = r.status, r.badAddr, r.badPc, r.r0, r.r1
        c, i, w = e.calls(), e.ios(), e.writes()
        self.calls = [tuple(c[k * 6 + j] for j in range(6)) for k in range(r.calls)]
        s = e.onStack() if r.calls else None
        self.stack = [s[k * 8:k * 8 + 8] for k in range(r.calls)]
        b = e.behindArguments() if r.calls else None
        self.behind = [b[k * 40:k * 40 + 40] for k in range(r.calls)]
        self.io = [tuple(i[k * 3 + j] for j in range(3)) for k in range(r.io)]
        self.writes = {w[k * 3]: (w[k * 3 + 1], w[k * 3 + 2]) for k in range(r.writes)}
        n = e.quietCount()
        q = e.quietWrites() if n else None
        self.quiet = {q[k * 3]: q[k * 3 + 1] for k in range(n)}


def argument_words(sig, enums):
    """How many words of arguments a function takes, or None when that isn't clear."""
    ret, params, this = sig
    n = this + by_memory(ret, enums)
    for t in params:
        if isinstance(t, ByValue):
            n += t.words
            continue
        t = plain(t)
        if t[-1:] in ('*', '&') or '(*)' in t or t in enums or t.split('::')[-1] in enums:
            n += 1
        elif '::*)' in t:
            n += 2
        elif t in SCALAR:
            n += 2 if SCALAR[t][0] == 8 else 1
        else:
            return None
    return n


def small_on_stack(sig, enums):
    """The bits that count of the arguments on the stack that are smaller than a word: the function that is called leaves out the others."""
    ret, params, this = sig
    n, out = this + by_memory(ret, enums) - 4, {}
    for t in params:
        if n >= 0 and not isinstance(t, ByValue) and SCALAR.get(plain(t), (4,))[0] < 4:
            out[n] = (1 << 8 * SCALAR[plain(t)][0]) - 1
        words = argument_words(('void', [t], False), enums)
        if words is None:
            break
        n += words
    return out


# What counts of a small object: the vectors start with their table of virtual functions.
BEHIND = {'Vec2': range(4, 12), 'Vec3': range(4, 16), 'Vec3s': range(4, 10), 'VecFx32': 12, 'VecFx16': 6, 'fx32': 4, 's32': 4, 'u32': 4, 'fx16': 2, 's16': 2, 'u16': 2, 's8': 1, 'u8': 1}


def behind(sig, enums, written=False):
    """{argument: which bytes} of the parameters that are pointers or references to something small that the function only reads,
    or to what it writes."""
    ret, params, this = sig
    n, out = this + by_memory(ret, enums), {}
    for t in params:
        m = None if isinstance(t, ByValue) else re.fullmatch(r'([^*&]*?) ?[*&]' if written else r'const (.*?) ?[*&]', t)
        m = m if m and written != m[0].startswith('const ') else None
        size = m and (BEHIND.get(plain(m[1])) or SCALAR.get(plain(m[1]), (0,))[0])
        if size and n < 8:
            out[n] = range(size) if isinstance(size, int) else size
        words = argument_words(('void', [t], False), enums)
        if words is None:
            break
        n += words
    return out


def only_read(name, sig, enums):
    """The arguments that point to something that the function doesn't change."""
    ret, params, this = sig
    n = by_memory(ret, enums)
    out = [n] if this and name.startswith('_ZNK') else []
    n += this
    for t in params:
        if not isinstance(t, ByValue) and re.fullmatch(r'const [^*&]*? ?[*&]', t):
            out.append(n)
        words = argument_words(('void', [t], False), enums)
        if words is None:
            break
        n += words
    return [j for j in out if j < 8]


KINDS = {'long long': 6, 'unsigned long long': 6, 'bool': 1, 'unsigned char': 2, 'signed char': 3, 'char': 3, 'unsigned short': 4, 'short': 5}


def unset(v):
    """Whether the game's value is what a register held that nothing set (see the engine): made-up data led where the game never goes."""
    return 0x5AFE0004 <= v < 0x5AFE000D


class Returned(str):
    """A difference in what the function returns."""


class Calls(str):
    """A difference in which functions get called: it may only mean that one of the two has a function inside."""
    theirs = ours = None

    def of(self, theirs, ours):
        self.theirs, self.ours = theirs and theirs & ~1, ours and ours & ~1
        return self


class Odd(str):
    """A difference that comes from a bool in memory that is neither 0 nor 1, which the game never has: ours stores 1 for it."""


def odd_bool(a, b):
    """Whether two words differ only in bytes that are true in both, and 1 in ours."""
    return all(x == y or y == 1 and x for x, y in zip(struct.pack('<I', a), struct.pack('<I', b)))


def same_text(game, module, a, b, obj):
    """Whether two addresses, in the game and in ours, hold the same string (or b is a copy of the game's constant)."""
    if obj is None or not OURS <= b < obj.veneers:
        return False
    m = game.owner(a, module)
    end = obj.image.find(b'\0', b - OURS)
    if not m or end < 0:
        return False
    s, n = game.sections[m], end + 1 - (b - OURS)
    return n > 1 and s.contains(a, n) and bytes(s.image[a - s.base:a - s.base + n]) == bytes(obj.image[b - OURS:end + 1])


def compare(game, module, ret, a, b, name='', takes={}, lo=0, hi=0, obj=None, first=0):
    """The first difference between the game's run and ours, or None."""
    if b.status:
        return f'ours stopped: {STATUS[b.status]} {b.bad:#x} at {b.pc:#x}'
    for k, (x, y) in enumerate(zip(a.calls, b.calls)):
        if x[0] & ~1 != y[0] & ~1:
            return Calls(f'call {k}: the game calls {game.name_of(x[0] & ~1, module) or hex(x[0])}, ours {game.name_of(y[0] & ~1, module) or hex(y[0])}').of(x[0], y[0])
        mod = game.owner(x[0] & ~1, module)
        n = takes.get(x[0] & ~1)
        if n is None:
            n = used_args(mod, x[0] & ~1) if mod else None
        n = n if n is None else min(n, 4)
        for j in range((x[1] != x[0] and x[1] != x[0] & ~1) if n is None else n):       # r0 may still hold the address
            if word(x[1 + j]) != word(y[1 + j]) and not x[5] >> j & 1 and not unset(x[1 + j]) and not same_text(game, module, x[1 + j], y[1 + j], obj):    # nobody set that register: not an argument
                return f'call {k} ({game.name_of(x[0] & ~1, module) or hex(x[0])}): argument {j} is {x[1 + j]:#x} in the game, {y[1 + j]:#x} in ours'
        small = takes.get(('stack', x[0] & ~1), {})
        for j, (v, w) in enumerate(zip(a.stack[k], b.stack[k])):
            if word(v) != word(w) and (v ^ w) & small.get(j, 0xFFFFFFFF) and not unset(v) and not same_text(game, module, v, w, obj):
                return f'call {k} ({game.name_of(x[0] & ~1, module) or hex(x[0])}): argument {4 + j} is {v:#x} in the game, {w:#x} in ours'
        for j, size in takes.get(('behind', x[0] & ~1), {}).items():
            v, w = (x[1 + j], y[1 + j]) if j < 4 else (a.stack[k][j - 4], b.stack[k][j - 4])
            if word(v) == word(w) == 'stack':               # what it points to: each has its own copy
                p, q = a.behind[k][j * 5:j * 5 + 5], b.behind[k][j * 5:j * 5 + 5]
                p, both, q = struct.pack('<4I', *p[:4]), p[4] & q[4], struct.pack('<4I', *q[:4])
                d = next((i for i in size if both >> i & 1 and p[i] != q[i]), None)
                if d is not None and not unset(int.from_bytes(p[d & ~3:][:4], 'little')):
                    d &= ~3
                    return f'call {k} ({game.name_of(x[0] & ~1, module) or hex(x[0])}): argument {j} points to {p[d:d + 4].hex()} at +{d:#x} in the game, {q[d:d + 4].hex()} in ours'
    if len(a.calls) != len(b.calls):
        n = min(len(a.calls), len(b.calls))
        return Calls(f'the game makes {len(a.calls)} calls, ours {len(b.calls)}').of(*(c[n][0] if len(c) > n else None for c in (a.calls, b.calls)))
    k = next((k for k, (x, y) in enumerate(zip(a.io, b.io)) if x[:2] != y[:2] or word(x[2]) != word(y[2])), min(len(a.io), len(b.io)))
    if k < max(len(a.io), len(b.io)):
        return f'hardware write {k}: {[tuple(map(hex, x)) for x in a.io[k:k + 1]]} in the game, {[tuple(map(hex, x)) for x in b.io[k:k + 1]]} in ours'
    for addr in sorted(set(a.writes) | set(b.writes)):
        if addr == game.by_name['__global_destructor_chain'][1]:
            continue                # atexit does nothing in ours
        if addr not in a.writes and (a.quiet.get(addr) == b.writes[addr][0] or OURS <= addr < OURS + OURS_SIZE):
            continue                # ours fills a table at the first call too
        x = a.writes.get(addr) or (b.writes[addr][1],) * 2
        y = b.writes.get(addr) or (a.writes[addr][1],) * 2
        if word(x[0]) != word(y[0]) and not unset(x[0]):
            if lo <= x[0] < hi and OURS <= y[0] < OURS + 0x200000:
                continue            # a return address that a callee keeps
            if re.search(r'D[012]Ev$', name) and (game.name_of(x[0] - 8, module) or '').startswith('_ZTV'):
                continue            # an empty destructor: clang doesn't set the table of an object that ends
            if same_text(game, module, x[0], y[0], obj):
                continue
            return (Odd if odd_bool(x[0], y[0]) else str)(f'memory at {addr:#x}: {x[0]:#x} in the game, {y[0]:#x} in ours')
    if ret == 'void':
        return None
    t = plain(ret)
    size, _ = SCALAR.get(t, (4, 0))
    mask = 0xFFFFFFFF
    if t == 'bool' and bool(a.r0 & 0xFF) == bool(b.r0 & 0xFF):
        return None                 # ours makes any set byte 1
    if a.r0 == first and t[-1] not in '*&' and HEAP <= first < HEAP + 0x1000000:
        return None                 # the game reaches the end without a return: r0 is still the first argument, a pointer
    if word(a.r0 & mask) != word(b.r0 & mask) and not unset(a.r0) and not same_text(game, module, a.r0, b.r0, obj) or (size == 8 and a.r1 != b.r1):
        return Returned(f'returns {a.r0:#x} in the game, {b.r0:#x} in ours')
    return None


def load_world(module, obj, sigs=None, enums=()):
    """Puts a module, what it runs with and our code in memory; returns how many words the known functions take."""
    e, game = engine(), the_game()
    e.clearImage()
    World.count += 1
    starts = [f.addr for m in game.modules_for(module) for f in game.functions if f.module == m]
    e.functionStarts((ctypes.c_uint32 * len(starts))(*starts), len(starts))
    changed = [a for m in game.modules_for(module) for a in game.changed().get(m, ())]
    if 'main' in game.modules_for(module):
        changed.append(game.by_name['_ZN3App6regionE'][1])         # other versions of the game have another one
    e.writable((ctypes.c_uint32 * len(changed))(*changed), len(changed))
    e.variables(1)
    e.divisions(game.by_name['_s32_div_f'][1], game.by_name['_u32_div_f'][1])
    e.resultKind(0, 0)
    e.argumentWords(0, 0)
    e.outputBytes(0, 0, 0, 0)
    takes = {}
    for name, sig in (sigs or {}).items():
        f = target_of(name, module)
        there = game.owner(f.addr, module) if f else None
        if f and (f.module == there or there is None and f.module not in game.modules_for(module)):
            takes[f.addr] = argument_words(sig, enums)
            takes[('stack', f.addr)] = small_on_stack(sig, enums)
            takes[('behind', f.addr)] = behind(sig, enums)
            if re.match(r'_ZNK?4Vec2', name):           # takes other vectors, but only x and y of them
                takes[('behind', f.addr)] = {j: range(which.start, min(which.stop, which.start + 8)) for j, which in takes[('behind', f.addr)].items()}
            for j, which in behind(sig, enums, True).items():
                e.outputBytes(f.addr, j, which.start, which.stop)
            for j in only_read(name, sig, enums):
                e.outputBytes(f.addr, j, 255, 0)
            if takes[f.addr] is not None:
                e.argumentWords(f.addr, takes[f.addr])
            if plain(sig[0]) in KINDS:
                e.resultKind(f.addr, KINDS[plain(sig[0])])
    for m in game.modules_for(module):
        s = game.sections[m]
        e.load(s.base, bytes(s.image), len(s.image))
    these = [a & ~1 for m, a, n in game.symbols if re.search(r'[CD][12]E', n)]
    e.alwaysRun(0, 0)
    e.endsAt(game.by_name['OS_Terminate'][1])
    for n in ('__cxa_vec_ctor', '__cxa_vec_dtor', '__cxa_vec_cleanup', '__cxa_vec_new', '__cxa_vec_delete'):
        f = game.at[game.by_name[n]]
        e.alwaysRun(f.addr, f.addr + f.size)
    for f in (game.at.get((m, a & ~1)) for m, a, n in game.symbols if re.search(r'[CD][12]E', n)):
        if f and f.size <= 40 and not called(f.module, f.addr):     # small ones that call nothing may be inside in ours
            e.alwaysRun(f.addr, f.addr + f.size)
    e.returnsThis((ctypes.c_uint32 * len(these))(*these), len(these))
    size = (obj.veneers - OURS + 0x7F) & ~0x7F
    e.load(OURS, bytes(obj.image[:size]), size)
    for m in game.modules_for(module):
        for a, v in function_tables(m).items():
            e.load(a, struct.pack('<I', v), 4)
    return takes


def test_at_power_on(f, entry, obj, name, mock):
    """The program's first functions, with the program as it is when the console starts it. The list of the parts that go
    elsewhere lies where one of them goes, so made-up memory never has one. mock: calls are only logged."""
    e, rom = engine(), the_game().rom
    e.load(rom.arm9_ram, bytes(rom.main), len(rom.main))
    cover, r, did = (ctypes.c_uint8 * (f.size // 2 + 1))(), Result(), []
    for start in (f.addr, entry):
        e.run(start, (ctypes.c_uint32 * 1)(), 0, 1, mock, 0, f.addr, f.addr + f.size, OURS, obj.veneers, 100000000, cover, ctypes.byref(r))
        # The game's INITi_DoAutoload doesn't keep r4 to r7; _start would go back to the BIOS.
        ends = {(4, 4): start == f.addr and name == 'INITi_DoAutoload', (2, 0xFFFF0000): name == '_start'}
        if r.status and not ends.get((r.status, r.badAddr)):
            return ('untested' if start == f.addr else 'WRONG'), f'{STATUS[r.status]} {r.badAddr:#x} at {r.badPc:#x}', 0
        did.append(Did(e, r))
        did[-1].status = 0
        for a in [a for a in did[-1].writes if name == '_start' and 0x027E3940 <= a < 0x027E3980]:
            del did[-1].writes[a]                       # the stack that it has just set up
    diff = compare(the_game(), f.module, 'void', *did, name, {})
    if diff:
        return 'WRONG', diff, 0
    return 'equivalent', f'with the program as it starts: {len(did[0].writes) * 4} bytes written, {len(did[0].io)} hardware writes, {len(did[0].calls)} calls', 1


def test(f, entry, sig, enums, obj, runs=RUNS, name='', takes={}, limit=0):
    """(grade, note, coverage) of one function."""
    if name in ('_start', 'INITi_DoAutoload'):
        return test_at_power_on(f, entry, obj, name, name == '_start')
    # What a call through a pointer returns is made up. When the code reads it as a bool or another narrow type,
    # only values of that type tell anything: those are tried when full words don't give the same result.
    first = None
    for kind, what in enumerate(('', 'bool', 'u8', 's8', 'u16', 's16')):
        engine().stubKind(kind)
        grade, note, reached = test_with(f, entry, sig, enums, obj, runs, name, takes, limit)
        if grade == 'untested' and runs < 4000:         # few worlds are possible, or it takes long
            grade, note, reached = test_with(f, entry, sig, enums, obj, 4000, name, takes, limit)
            if grade == 'untested':
                grade, note, reached = test_with(f, entry, sig, enums, obj, runs // 4, name, takes, limit, 100)
        if grade == 'partial' and runs < 4000:          # much of it wasn't reached
            grade, note, reached = test_with(f, entry, sig, enums, obj, runs * 100, name, takes, limit or 30)
            if grade == 'partial' and 'without an end' in note:     # it goes through more than a run is allowed to
                for tries, longer in ((runs, 12), (24, 150)):
                    more = test_with(f, entry, sig, enums, obj, tries, name, takes, 60, longer)
                    if more[0] != 'untested' and (more[0] != 'partial' or more[2] > reached):
                        grade, note, reached = more
                    if grade != 'partial':
                        break
        if grade != 'WRONG':
            return grade, note + (f', calls through pointers return {what}' if kind else ''), reached
        first = first or (grade, note, reached)
        if not engine().stubCalled():
            break
    engine().stubKind(0)
    return first


@functools.lru_cache(None)
def strides(module, addr):
    """How far apart the items of the lists may be that a function goes through."""
    f = the_game().at[(module, addr)]
    if f.thumb:
        return []
    s = the_game().sections[module]
    found, code, multiplies = {}, struct.unpack_from(f'<{f.size // 4}I', s.image, addr - s.base), False
    for w in code:
        multiplies |= w & 0x0FC000F0 == 0x00000090
    for w in code:
        what, value = w >> 21 & 0x7F, w & 0xFF
        value = (value >> (w >> 7 & 30) | value << 32 - (w >> 7 & 30)) & 0xFFFFFFFF
        if w >> 28 == 15:
            continue
        if what == 0x14 and w >> 16 & 15 == w >> 12 & 15 and w >> 16 & 15 != 13 or what == 0x1D and multiplies:
            size = value                                # add r, r, #n; mov r, #n
        elif w & 0x0E000070 in (0, 0x06000000) and w >> 7 & 31:
            size = 1 << (w >> 7 & 31)                   # an index that is shifted
        else:
            continue
        if 0 < size <= 0x800:
            size = max(size, 4)
            found[size] = found.get(size, 0) + 1
    return sorted(found, key=lambda n: (n % 4 != 0, -n))[:8]


def test_with(f, entry, sig, enums, obj, runs, name, takes, limit, longer=1):
    e, game = engine(), the_game()
    start = f.addr | f.thumb
    for t in called(f.module, f.addr):
        mod = game.owner(t, f.module) if takes.get(t) is None else None
        n = used_args(mod, t) if mod else None
        if n is not None:
            e.argumentWords(t, n)
    theirs, ours = set(called(f.module, f.addr)), called_by_ours(obj, entry)
    e.guarded(0, 0, 0)
    for block in guards(f.module, f.addr):
        e.guarded(*block)
    impossible = []                     # differences in worlds that the types in our source rule out, or that are explained
    rare = 0                            # how many of them are explained

    def ruled_out(words, count, seed, mock):
        """Whether ours, with checks for bools, enums and indices built in, finds a value that can't be."""
        sane = obj.sane and obj.sane()
        at = sane and sane.functions().get(name)
        if not at:
            return False
        r = Result()
        e.run(at[0], words, count, seed, mock, 0, f.addr, f.addr + f.size, SANE, sane.veneers, 80000 * longer, None, ctypes.byref(r))
        return r.status == 3 and r.badAddr & 0xFFF000F0 == 0xE7F000F0      # what a check that fails runs into

    def repaired(words, count, seed, mock):
        """What such a world shows when the values that can't be are changed to possible ones: (Did, difference, doubtful),
        or None if that doesn't work."""
        sane, r = obj.sane(), Result()
        at = sane.functions()[name][0]
        for salt in range(60):
            how = e.repair(at, words, count, seed, mock, SANE, sane.veneers, 80000 * longer, salt)
            if not how:
                return None
            e.run(start, words, count, seed, mock, 2, f.addr, f.addr + f.size, OURS, end, 20000 * longer, None, ctypes.byref(r))
            if r.status:
                return None
            if how == 2:
                a, unset_read, unset_result, odd = Did(e, r), e.sawUnset(), e.sawUnsetResult(), e.sawOdd()
                e.run(entry, words, count, seed, mock, 0, f.addr, f.addr + f.size, OURS, end, 80000 * longer, None, ctypes.byref(r))
                diff = compare(game, f.module, ret, a, Did(e, r), name, takes, f.addr, f.addr + f.size, obj, words[0] if count else 0)
                return a, diff, bool(diff) and bool(unset_read or odd or unset_result and isinstance(diff, Returned))
        return None

    def inside(diff):
        """Whether calls differ because one of the two has a function inside that the other calls."""
        return isinstance(diff, Calls) and (diff.theirs in theirs - ours or diff.ours in ours - theirs)
    changed = 0                         # worlds that were made possible
    doubt = []                          # differences in worlds that the game never has: they prove nothing
    cover = (ctypes.c_uint8 * (f.size // 2 + 1))()
    good = {0: 0, 1: 0}
    ret = 'void' if by_memory(sig[0], enums) else sig[0]
    why, forever, inlined, reached_real = {}, 0, None, 0
    end = obj.veneers
    e.function(f.addr, f.addr + f.size)
    code = [a for a in range(0, f.size, 2 if f.thumb else 4) if not is_pool(f, f.addr + a)]
    first = int(sig[2]) + by_memory(sig[0], enums)
    objects = (1 << first) - 1
    at = first
    for i in range(16):
        e.argumentKind(i, 0)
    for t in sig[1]:
        n = argument_words(('void', [t], False), enums)
        if n is None or at + n > 16:
            break
        if plain(t).endswith('&'):
            objects |= 1 << at
        elif plain(t) in KINDS:
            e.argumentKind(at, KINDS[plain(t)])
        elif '::*)' in t:
            objects |= 3 << 16 + at                     # half of a member function's address would make no sense
        at += n
    for mock in (0, 1):
        if mock:
            reached_real = sum(1 for a in code if cover[a // 2]) / max(len(code), 1)
        bad, until = 0, time.monotonic() + limit
        if mock and good[0] >= runs // 2 and re.search(r'D[012]Ev$', name):
            break                       # clang leaves out calls to empty destructors
        for n in range(runs * 4):
            if n >= runs + len(impossible):
                break
            if limit and time.monotonic() > until:
                break                               # fewer runs: the note says how many
            seed = n * 2 + mock + 1
            args = arguments(sig, enums, seed, name)
            words = (ctypes.c_uint32 * max(len(args), 1))(*args)
            r = Result()
            e.run(start, words, len(args), seed, mock, 1, f.addr, f.addr + f.size, OURS, end, 20000 * longer, cover, ctypes.byref(r))
            # It may be meant to go on forever: what it calls tells. (One that gets a pointer each time runs out of corrections.)
            if mock and (r.status == 1 or r.status == 2 and r.calls >= 64):
                a = Did(e, r)
                e.run(entry, words, len(args), seed, mock, 0, f.addr, f.addr + f.size, OURS, end, 20000 * longer, None, ctypes.byref(r))
                b = Did(e, r)
                n = min(len(a.calls), len(b.calls))
                if b.status == a.status and n >= 8:
                    m = min(len(a.io), len(b.io))
                    a.calls, b.calls, a.io, b.io, a.writes, b.writes, b.status = a.calls[:n], b.calls[:n], a.io[:m], b.io[:m], {}, {}, 0
                    diff = compare(game, f.module, 'void', a, b, name, takes, obj=obj)
                    if diff and ruled_out(words, len(args), seed, mock):
                        impossible.append(diff)
                        continue
                    if diff:
                        return 'WRONG', f'mocked run {seed} ({", ".join(hex(x) for x in args)}): {diff}', 0
                    forever += 1
                    good[mock] += 1
                    continue
                r.status = 1
            if r.status:
                why[STATUS[r.status]] = why.get(STATUS[r.status], 0) + 1
                bad += 1
                if bad >= max(24, runs // 4) and not good[mock]:
                    break                   # it never gets anywhere in this mode
                continue
            a, unset_read, unset_result, odd = Did(e, r), e.sawUnset(), e.sawUnsetResult(), e.sawOdd()
            e.run(entry, words, len(args), seed, mock, 0, f.addr, f.addr + f.size, OURS, end, 80000 * longer, None, ctypes.byref(r))
            diff = compare(game, f.module, ret, a, Did(e, r), name, takes, f.addr, f.addr + f.size, obj, args[0] if args else 0)
            if diff and (unset_read or unset_result and isinstance(diff, Returned)):
                doubt.append(diff)
                continue
            if diff and (odd or ruled_out(words, len(args), seed, mock)):
                better = None if odd or changed >= 4 * runs else repaired(words, len(args), seed, mock)
                if better is None or better[2]:
                    impossible.append(diff)
                    continue
                a, diff, _ = better
                changed += 1
            if inside(diff) and mock and good[0] >= runs // 2:
                inlined = inlined or diff
                break
            if diff and is_explained(name, diff, e, a, args) and (explained()[name][1] or rare < runs // 16):
                impossible.append(diff)
                rare += 1
                continue
            if diff:
                return 'WRONG', f'{"mocked " if mock else ""}run {seed} ({", ".join(hex(x) for x in args)}): {diff}', 0
            good[mock] += 1
    until = time.monotonic() + (limit or 4 * max(1, min(runs / 160, 10)))
    left = ctypes.c_uint32(3000 * max(1, runs // 160))
    # Worlds made for the branches that chance didn't reach, some of them with lists whose items are all alike.
    stop = 0
    ways = [(k, None) for k in range(16)] + [(k, n) for n in strides(f.module, f.addr) + [0] for k in range(4)]
    for turn, (k, n) in enumerate(ways if not f.thumb else ()):
        wide = n is not None
        if wide:
            if sum(1 for a in code if cover[a // 2]) >= 0.9 * len(code):
                break
            now = time.monotonic()
            stop = stop or now + (25 if runs > RUNS else 8)
            if now > stop:
                break
            left, until = ctypes.c_uint32(3000 * max(1, runs // 1600)), min(now + 3, stop)
        e.stride(n or 0, wide)
        mock, n = 1 - k % 2, k // 2
        if inlined and mock:
            continue
        if not good[mock] and longer == 1 or mock and re.search(r'D[012]Ev$', name):
            continue
        seed = n * 2 + mock + 1
        args = arguments(sig, enums, seed, name)
        words = (ctypes.c_uint32 * max(len(args), 1))(*args)
        e.steerBegin(turn == bool(inlined) or wide and k == 0, objects)
        r = Result()
        while time.monotonic() < until and e.steer(start, words, len(args), seed, mock, f.addr, f.addr + f.size, OURS, end, 20000 * longer, cover,
                                                   ctypes.byref(left), ctypes.byref(r)):
            a, unset_read, unset_result, odd = Did(e, r), e.sawUnset(), e.sawUnsetResult(), e.sawOdd()
            e.run(entry, words, len(args), seed, mock, 0, f.addr, f.addr + f.size, OURS, end, 80000 * longer, None, ctypes.byref(r))
            diff = compare(game, f.module, ret, a, Did(e, r), name, takes, f.addr, f.addr + f.size, obj, args[0] if args else 0)
            if diff and (unset_read or unset_result and isinstance(diff, Returned)):
                doubt.append(diff)
                continue
            if diff and (odd or ruled_out(words, len(args), seed, mock)):
                better = None if odd or changed >= 4 * runs else repaired(words, len(args), seed, mock)
                if better is None or better[2]:
                    impossible.append(diff)
                    continue
                a, diff, _ = better
                changed += 1
            if inside(diff) and mock and good[0] >= runs // 2:
                inlined = inlined or diff
                break
            if diff and is_explained(name, diff, e, a, args) and (explained()[name][1] or rare < runs // 16):
                impossible.append(diff)
                rare += 1
                continue
            if diff:
                return 'WRONG', f'steered {"mocked " if mock else ""}run {seed} ({", ".join(hex(x) for x in args)}): {diff}', 0
            good[mock] += 1
    e.stride(0, 0)
    reached = sum(1 for a in code if cover[a // 2]) / max(len(code), 1)
    if inlined:                                         # what only the runs with logged calls reached doesn't count
        good[1], reached = 0, reached_real
    if len(doubt) > sum(good.values()) and good[0] + good[1] < runs // 16:
        return 'WRONG', f'{len(doubt)} runs, all in worlds that the game never has: {doubt[0]}', 0
    if not sum(good.values()):
        return 'untested', f'the game never finished: {why}' if not impossible else f'all worlds impossible: {impossible[0]}', reached
    if name in explained() and sum(good.values()) < runs // 8:
        return 'WRONG', f'{len(impossible)} runs differ and only {sum(good.values())} agree, too many for "{explained()[name][2]}": {impossible[0]}', 0
    note = f'{good[0]}+{good[1]} runs, {reached:.0%} reached' + (f', {len(doubt)} not counted (unset stack, odd bools)' if doubt else '') + (f', {changed} worlds made possible' if changed else '') + (f', {len(impossible)} impossible worlds' if impossible else '') + (f' ({explained()[name][2]})' if name in explained() else '') + (f', {forever} without an end' if forever else '') + (f', calls differ ({inlined})' if inlined else '')
    if reached < 0.75 or len(doubt) > sum(good.values()):
        return 'partial', note, reached
    return ('equivalent' if good[0] >= min(runs, RUNS) // 8 else 'mocked'), note, reached


@functools.lru_cache(None)
def pools(module, addr):
    from brief import words
    game = the_game()
    return {a for a, text, _ in words(game, game.at[(module, addr)]) if text.startswith('.word')}


def is_pool(f, a):
    """Whether an address isn't an instruction: a constant, or the second half of a Thumb call."""
    if (a & ~3) in pools(f.module, f.addr):
        return True
    s = the_game().sections[f.module]
    return f.thumb and a > f.addr and s.u16(a) >> 11 in (0x1D, 0x1F) and s.u16(a - 2) >> 11 == 0x1E


SANITIZE = ['-fsanitize=bool,enum,bounds', '-fsanitize-trap=bool,enum,bounds']


def compile_unit(path, opaque=False, sane=False):
    """Compiles a unit. opaque: as if every function and table with an address of its own were in another file. The game's
    compiler doesn't look into them either; clang drops arguments and calls that it can see don't matter."""
    obj = os.path.join(OBJ, os.path.relpath(path, SRC))[:-4] + ('.sane' if sane else '') + ('.opaque.o' if opaque else '.o')
    os.makedirs(os.path.dirname(obj), exist_ok=True)
    extra = UNIT_FLAGS.get(os.path.relpath(path, SRC).replace('\\', '/'), [])
    args = [CLANG, *FLAGS, *extra, *(SANITIZE if sane else []), '-I', os.path.join(ROOT, 'include'), path]
    if not opaque:
        r = subprocess.run([*args, '-c', '-o', obj], capture_output=True, text=True, encoding='utf-8')
        return obj, r.returncode, r.stderr
    r = subprocess.run([*args, '-w', '-S', '-emit-llvm', '-Xclang', '-disable-llvm-passes', '-o', '-'], capture_output=True, text=True, encoding='utf-8')
    if r.returncode:
        return obj, r.returncode, r.stderr
    known = the_game().by_name

    def function(m):
        return f'define weak dso_local {m[3]}' if m[1] != 'internal ' or m[4] in known else m[0]
    text = re.sub(r'^define (internal |)(dso_local |)((?!linkonce|weak|available|private)[^@\n]*@"?([\w$.]+))', function, r.stdout, flags=re.M)
    text = re.sub(r'^(@(?!_ZTV)[\w$.]+ = )(?:dso_local |internal )(?:local_unnamed_addr |unnamed_addr )?constant (?=[\[{%<])', r'\1weak dso_local constant ', text, flags=re.M)
    # Those that go inside others, like the constructors of an array's elements, stay as a copy when the game has one.
    kept = [n for n in re.findall(r'^define linkonce_odr [^@\n]*@([\w$.]+)\(', text, flags=re.M) if find_name(n)]
    if kept and '@llvm.used' not in text:
        text += f'\n@llvm.used = appending global [{len(kept)} x ptr] [{", ".join(f"ptr @{n}" for n in kept)}], section "llvm.metadata"\n'
    r = subprocess.run([CLANG, *FLAGS, *extra, '-w', '-x', 'ir', '-', '-c', '-o', obj], input=text, capture_output=True, text=True, encoding='utf-8')
    return obj, r.returncode, r.stderr


def sane_version(path, module, opaque=True):
    """Gives the version of a unit with checks, made and loaded when it is asked for."""
    made = []

    def get():
        if not made:
            obj, code, _ = compile_unit(path, opaque, True)
            made.append(None if code else Obj(obj, module, SANE))
        o = made[0]
        if o and World.count != getattr(o, 'world', None):
            o.world = World.count
            engine().load(SANE, bytes(o.image[:(o.veneers - SANE + 0x7F) & ~0x7F]), (o.veneers - SANE + 0x7F) & ~0x7F)
        return o
    return get


class World:
    count = 0                           # goes up when the engine's memory is set up anew


GRADES = ['equivalent', 'mocked', 'partial', 'untested', 'WRONG']


def target_of(name, module):
    """The game's function a function of ours stands for."""
    game = the_game()
    m = re.match(r'(?:_Z\d+)?fn_(?:(ov\d{3})_)?([0-9A-F]{8})', name)
    key = (m.group(1) or '', int(m.group(2), 16)) if m else game.by_name.get(name)
    if key is None and re.search(r'[CD]2E', name):      # clang makes one function of both
        key = game.by_name.get(re.sub(r'([CD])2E', r'\g<1>1E', name, count=1))
    if key is None:
        return None
    mod = key[0] or game.owner(key[1], module)
    return game.at.get((mod, key[1] & ~1))


FRESH = '--fresh' in sys.argv


# A new value makes every kept result old: change it when this file or the engine judges differently.
RULES = bytes.fromhex('8743d7d9c14406d684b18fbb276f9e5f85266168b53a9ba458cb5617236ced8a')


@functools.lru_cache(None)
def constructors(module):
    game = the_game()
    return repr([a for m in game.modules_for(module or 'main') for m2, a, n in game.symbols if m2 == m and re.search(r'[CD][12]E', n)]
                + [f.addr for m in game.modules_for(module or 'main') for f in game.functions if f.module == m])


def in_order(x):
    """Like repr, but a dictionary or a set always gives the same words."""
    if isinstance(x, dict):
        return '{' + ', '.join(sorted(f'{in_order(k)}: {in_order(v)}' for k, v in x.items())) + '}'
    if isinstance(x, (set, frozenset)):
        return '{' + ', '.join(sorted(map(in_order, x))) + '}'
    if isinstance(x, (list, tuple)):
        return '(' + ', '.join(map(in_order, x)) + ')'
    return repr(x)


def kept_result(o, hidden, module, sigs, enums):
    """The file for a unit's result: named after everything that the result comes from, so what didn't change isn't run again."""
    h = hashlib.sha256(RULES + (b'' if RUNS == 160 else str(RUNS).encode()))
    for x in (o, hidden):
        h.update(bytes(x.image[:x.veneers - OURS]))
        h.update(repr([(s, x.game_address(s[0]) if s[1] >> 4 else None) for s in x.sym]).encode())
        h.update(repr([(n, f and (f.module, f.addr, f.size)) for n in x.functions() for f in [target_of(n, module)]]).encode())
    h.update(in_order((module, sigs, enums)).encode())
    for n in x.functions():
        f = target_of(n, module)
        if f:
            h.update(constructors(f.module).encode())
            break
    h.update(''.join(f'{n} {explained_line(n)}' for n in sorted(x.functions()) if n in explained()).encode())
    return os.path.join(ROOT, 'build', 'kept', h.hexdigest()[:40] + '.json')


def unit(path, only=None, diff=None):
    """[(name, function or None, grade, note)] of one unit."""
    try:
        obj, code, err = compile_unit(path)
        if code:
            return [(os.path.basename(path), None, 'WRONG', 'does not compile:\n' + err)]
        game = the_game()
        module = None
        for line in open(path, encoding='utf-8'):
            m = re.match(r'// (ov\d{3})\b', line)
            if m:
                module = m.group(1)
                break
        o = Obj(obj, module)
        sigs, enums = signatures(path)
        out = [('warning', None, '', err)] if err.strip() else []
        if not only:
            strong = {n for n, info, x, _, _ in o.sym if info == 0x12 and x}
            out += [(n, None, 'no address', 'add it to config/names') for n in sorted(strong) if target_of(n, module) is None and not find_name(n)]
            out += [(n, None, 'no address', 'data: add it to config/names') for n in sorted(
                n for n, info, x, _, size in o.sym if info == 0x11 and 0 < x < 0xFF00 and size) if o.game_address(n) is None]
        hidden, code, err = compile_unit(path, True)
        if code:
            return out + [(os.path.basename(path), None, 'WRONG', 'the opaque version does not compile:\n' + err)]
        best = {}
        hidden = Obj(hidden, module)
        kept = None if only or diff else kept_result(o, hidden, module, sigs, enums)
        if kept and os.path.exists(kept) and not FRESH:
            with open(kept, encoding='utf-8') as file:
                return out + [(n, the_game().at.get((m, a)), grade, note) for n, m, a, grade, note in json.load(file)]
        before = len(out)
        for o2 in (hidden, o):
            o2.sane = sane_version(path, module, o2 is hidden)
            loaded = None
            for name, (entry, size) in o2.functions().items():
                f = target_of(name, module)
                if f is None or (only and only not in name) or name in best and best[name][1] == 'equivalent':
                    continue
                if loaded != f.module:
                    loaded, takes = f.module, load_world(f.module, o2, sigs, enums)
                if name not in sigs:
                    grade, note = 'untested', 'no signature'
                else:
                    try:
                        if o2.image[entry - OURS:entry - OURS + 4] == b'\xfe\xde\xff\xe7':
                            raise ValueError('the deleting destructor of an abstract class, which clang leaves out')
                        grade, note, _ = test(f, entry, sigs[name], enums, o2, name=name, takes=takes)
                    except ValueError as x:
                        grade, note = 'untested', str(x)
                if name not in best or GRADES.index(grade) < GRADES.index(best[name][1]):
                    best[name] = f, grade, note
                if diff and diff in name and o2 is not o:
                    write_diff(name, f, o2, entry, size)
        out += [(name, *b) for name, b in best.items()]
        if not only:
            out += check_data(o, module) + check_start(o, module, sigs, enums)
        if o.missing:
            out.append((os.path.basename(path), None, 'WRONG', 'no such name: ' + ', '.join(sorted(o.missing))))
        if kept:
            os.makedirs(os.path.dirname(kept), exist_ok=True)
            with open(f'{kept}.{os.getpid()}', 'w', encoding='utf-8') as file:
                json.dump([(n, f and f.module, f and f.addr, grade, note) for n, f, grade, note in out[before:]], file)
            os.replace(f'{kept}.{os.getpid()}', kept)
        return out
    except Exception:
        return [(os.path.basename(path), None, 'WRONG', traceback.format_exc())]


def write_diff(name, f, o, entry, size):
    from brief import words
    d = os.path.join(ROOT, 'build', 'diff')
    os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, name[:120] + '.txt'), 'w', encoding='utf-8') as out:
        out.write('THE GAME\n')
        out.writelines(f'{a:08X}  {t:<38} {n}\n' for a, t, n in words(the_game(), f))
        out.write('\nOURS\n')
        for i in MD_ARM.disasm(bytes(o.image[entry - OURS:entry - OURS + size]), entry):
            out.write(f'{i.address:08X}  {i.mnemonic} {i.op_str}\n')


def same_destructor(a, b, module, obj):
    """Whether two table entries are the two forms (whole object, base) of one destructor: clang uses one for both."""
    game = the_game()
    at, to = (int.from_bytes(x, 'little') for x in (a, b))
    a, b = (game.name_of(x, module) or '' for x in (at, to))
    if re.search('D[12]Ev$', a) and a[:-3] == b[:-3] and re.search('D[12]Ev$', b):
        return True
    f = game.at.get((game.owner(to, module), to))
    if not f or not re.search('D[12]Ev$', a) or not re.search('D[12]Ev$', b) or not game.at.get((game.owner(at, module), at)):
        return False
    if f.size <= 48 and at in called(f.module, f.addr):                                     # an empty one that only calls its base's
        return True
    load_world(f.module, obj)                                                               # one with its base's inside: the two do the same
    return test(f, at, ('this', [], True), {}, obj, runs=60, name=b)[0] == 'equivalent'


@functools.lru_cache(None)
def initializers(module):
    """The functions of a module that set up its global objects before anything else runs."""
    game = the_game()
    s = game.sections[module]
    if module in game.overlays:
        a, b = game.overlays[module].sinit
        return [w for w in struct.unpack_from(f'<{(b - a) // 4}I', s.image, a - s.base) if w]
    names = {f.addr for f in game.functions if f.module == module}
    words, best = struct.unpack_from(f'<{len(s.image) // 4}I', s.image), []
    i = 0
    while i < len(words):                               # the longest list of functions that are one after the other
        j = i
        while j < len(words) and words[j] in names and (j == i or words[j] > words[j - 1]):
            j += 1
        if j - i > len(best):
            best = list(words[i:j])
        i = max(j, i + 1)
    return best if len(best) >= 8 else []


def run_quietly(e, entry, lo, hi, end):
    """What a function without parameters writes: {address: word}."""
    r = Result()
    e.guarded(0, 0, 0)
    e.skip(the_game().by_name['__register_global_object'][1])
    e.run(entry, (ctypes.c_uint32 * 1)(), 0, 1, 0, 0, lo, hi, OURS, end, 200000, None, ctypes.byref(r))
    did = Did(e, r)
    e.skip(0)
    return {} if r.status else {a: v for a, (v, _) in did.writes.items()}


@functools.lru_cache(None)
def at_start(module):
    """The zeroed memory of a module after its global objects are set up: {address: word}. Needs load_world() before."""
    game, out = the_game(), {}
    for a in initializers(module):
        f = game.at.get((module, a & ~1))
        if f:
            out.update(run_quietly(engine(), a, f.addr, f.addr + f.size, OURS))
    return out


@functools.lru_cache(None)
def function_tables(module):
    """The functions, with what is added to `this`, in tables that a module fills at the start: like constants from then on."""
    game, words = the_game(), at_start(module)
    starts = {f.addr | f.thumb for m in game.modules_for(module) for f in game.functions if f.module == m}
    out = {}
    for a, v in words.items():
        if v in starts:
            out[a] = v
            if words.get(a + 4) in (None, 0):
                out[a + 4] = 0
    return out


def check_start(o, module, sigs, enums):
    """Global objects and tables that the game sets up at the start: ours, constant or set up too, must be the same."""
    game, out, loaded, ours = the_game(), [], None, {}
    for name, info, x, val, size in sorted(o.sym, key=lambda s: str(game.by_name.get(s[0]))):
        if info & 15 != 1 or not size or not 0 < x < 0xFF00 or name not in game.by_name:
            continue
        mod, addr = game.by_name[name]
        m = mod or game.owner(addr, module) or next((k for k, v in game.zeros.items() if any(a <= addr < b for a, b in v) and
                                                     k in game.modules_for(module or 'main')), None)
        if not m or m not in game.sections or game.sections[m].contains(addr, 1) or name.startswith(('_ZZ', '_ZGV')):
            continue
        if loaded != m:
            loaded = m
            load_world(m, o, sigs, enums)
            theirs, ours = at_start(m), {}
            for n, (entry, _) in o.functions(False).items():
                if n.startswith('_GLOBAL__sub_I'):
                    ours.update(run_quietly(engine(), entry, OURS, o.veneers, o.veneers))
        at = o.sec[x]['addr'] + val - OURS
        words = range(addr & ~3, addr + size, 4)
        if not any(theirs.get(a) for a in words) and (o.sec[x]['type'] == 8 or not any(o.image[at:at + size])):
            continue
        a = b''.join(struct.pack('<I', theirs.get(a, 0)) for a in words)[addr & 3:][:size]
        b = bytearray(o.image[at:at + size]) if o.sec[x]['type'] != 8 else bytearray(size)
        for w in words:
            if w in ours:
                for k in range(4):
                    if 0 <= w + k - addr < size:
                        b[w + k - addr] = ours[w] >> 8 * k & 0xFF
        b = bytes(b)
        k = next((k for k in range(0, size, 4) if a[k:k + 4] != b[k:k + 4] and not same_destructor(b[k:k + 4], a[k:k + 4], m, o) and
                  not same_text(game, m, *(int.from_bytes(t[k:k + 4], 'little') for t in (a, b)), o)), None)
        out.append((name, None, 'data' if k is None else 'WRONG',
                    f'{size} bytes the same, set at the start' if k is None else
                    f'set at the start: {a[k:k + 4].hex()} in the game, {b[k:k + 4].hex()} in ours at +{k:#x}'))
    return out


def check_data(o, module):
    """Tables and constants of ours that have an address in the game: the bytes must be the game's."""
    game, out = the_game(), []
    for name, info, x, val, size in o.sym:
        if info & 15 != 1 or not size or not 0 < x < 0xFF00 or o.sec[x]['type'] == 8 or name not in game.by_name:
            continue
        addr = game.by_name[name][1]
        m = game.owner(addr, module)
        if not m or not game.sections[m].contains(addr, size):
            continue
        at = o.sec[x]['addr'] + val - OURS
        theirs = game.sections[m].image[addr - game.sections[m].base:][:size]
        ours = bytes(o.image[at:at + size])
        k = next((k for k in range(0, size, 4) if ours[k:k + 4] != theirs[k:k + 4] and
                  any(theirs[k:k + 4]) and not same_destructor(ours[k:k + 4], theirs[k:k + 4], module, o) and
                  not same_text(game, module, *(int.from_bytes(t[k:k + 4], 'little') for t in (theirs, ours)), o)), None)
        out.append((name, None, 'data' if k is None else 'WRONG',
                    f'{size} bytes the same' if k is None else f'differs from the game at +{k:#x}'))
    return out


def units(text=''):
    out = []
    for d, _, names in os.walk(SRC):
        out += [os.path.join(d, n) for n in names if n.endswith('.cpp')]
    return sorted(p for p in out if text.lower() in os.path.relpath(p, SRC).replace('\\', '/').lower())


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('unit', nargs='?', default='')
    p.add_argument('--fn')
    p.add_argument('--diff')
    p.add_argument('--jobs', type=int, default=8)
    p.add_argument('--quiet', action='store_true', help='only what is wrong, and the totals')
    p.add_argument('--runs', type=int, default=160, help='runs of each function: more find rarer mistakes, and take longer')
    p.add_argument('--fresh', action='store_true', help='run everything, also what is the same as at an earlier check')
    a = p.parse_args()
    sys.stdout.reconfigure(encoding='utf-8')
    if os.name == 'nt':                                 # below everything else that runs on the computer
        ctypes.windll.kernel32.SetPriorityClass(ctypes.c_void_p(-1), 0x4000)
    paths = units(a.unit)
    grades, sizes, rows = {}, {}, []
    with cf.ProcessPoolExecutor(min(a.jobs, max(len(paths), 1))) as pool:
        for path, res in zip(paths, pool.map(unit, paths, [a.fn or a.diff] * len(paths), [a.diff] * len(paths))):
            print(os.path.relpath(path, SRC).replace('\\', '/'))
            for name, f, grade, note in res:
                if name == 'warning':
                    print(note)
                    continue
                if f:
                    rows.append((f.module, f.addr, f.size, grade))
                grades[grade] = grades.get(grade, 0) + 1
                sizes[grade] = sizes.get(grade, 0) + (f.size if f else 0)
                if not a.quiet or grade in ('WRONG', 'untested', 'no address'):
                    print(f'  {grade:<11}{name:<60} {note}')
    print(', '.join(f'{n} {g} ({sizes[g]} bytes)' for g, n in sorted(grades.items())))
    if not (a.unit or a.fn or a.diff):
        with open(os.path.join(ROOT, 'config', 'progress.tsv'), 'w', encoding='utf-8', newline='\n') as out:
            for m, addr, size, g in sorted(set(rows)):
                out.write(f'{m}\t{addr:08X}\t{size}\t{g}\n')
    return 1 if grades.get('WRONG') else 0


if __name__ == '__main__':
    sys.exit(main())
