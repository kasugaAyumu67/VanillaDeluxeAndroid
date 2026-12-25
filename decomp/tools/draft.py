"""Pseudo-C of the game's functions, to write units from: structured, with the known names, signatures and class fields.

  draft.py MODULE FIRST [LAST]    prints the drafts of a stretch (keep it out of the repo: it is made from the game's code)
  draft.py MODULE                 writes build/draft/MODULE.txt

Reading: p->_1C is the word at 0x1C, p->u8_10 a byte; <u and >>u are unsigned; s14 is a stack slot; aN is an argument.
Only a reading aid: check.py decides.
"""
import concurrent.futures as cf
import json
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from armir import CONDS, M32, decode, decode_thumb  # noqa: E402
from game import ROOT, Game  # noqa: E402
from headers import CLANGXX, Headers  # noqa: E402

DRAFT = os.path.join(ROOT, 'build', 'draft')
SIZE = {'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'w': 4}
JUNK = (1, 2, 3, 12, 14)


def inverse(c):
    return CONDS[CONDS.index(c) ^ 1]


def s32(v):
    return v - (1 << 32) if v >> 31 else v


def fold(e):
    """The same expression, simpler."""
    k = e[0]
    if k in ('r', 'c', 'sp', 'w'):
        return e
    if k in ('+', '-') and e[2][0] == 'c':
        a, v = e[1], e[2][1] if k == '+' else -e[2][1] & M32
        if v == 0:
            return a
        if a[0] == 'c':
            return ('c', a[1] + v & M32)
        if a[0] == 'sp':
            return ('sp', a[1] + s32(v))
        if a[0] == '+' and a[2][0] == 'c':
            return fold(('+', a[1], ('c', a[2][1] + v & M32)))
        return ('+', a, ('c', v))
    if k == '+' and (e[1][0] == 'hi' or e[2][0] == 'hi' or e[1][0] == e[2][0] == '+' or '*' in (e[1][0], e[2][0])):
        x = product(e)
        if x:
            return x
    if k == '+' and e[1][0] in 'c' and e[2][0] != 'c':
        return fold(('+', e[2], e[1]))
    if k == '-' and e[1] == ('c', 0):
        return ('neg', e[2])
    if k in ('+', '-') and e[2][0] == '<<' and e[2][2][0] == 'c' and e[2][1] == e[1]:
        return ('*', e[1], ('c', (1 if k == '+' else 1) + (1 << e[2][2][1])) if k == '+' else ('c', 1 - (1 << e[2][2][1]) & M32))
    if k == '-' and e[1][0] == '<<' and e[1][2][0] == 'c' and e[1][1] == e[2]:
        return ('*', e[2], ('c', (1 << e[1][2][1]) - 1))
    if k == '*' and e[1][0] == 'c' and e[2][0] != 'c':
        return ('*', e[2], e[1])
    if k == '<<' and e[2][0] == 'c' and e[1][0] == 'c':
        return ('c', e[1][1] << e[2][1] & M32)
    if k == '<<' and e[2][0] == 'c' and e[1][0] == '*' and e[1][2][0] == 'c':
        return ('*', e[1][1], ('c', e[1][2][1] << e[2][1] & M32))
    if k in ('>>', '>>u') and e[2][0] == 'c' and e[1][0] == '<<' and e[1][2][0] == 'c':
        up, down = e[1][2][1], e[2][1]
        if up in (16, 24) and down >= up:
            t = ('s' if k == '>>' else 'u') + str(32 - up)
            return (t, e[1][1]) if down == up else (k, (t, e[1][1]), ('c', down - up))
        if up == down:
            return ('bits', e[1][1], ('c', 0), ('c', 32 - up), k)
        if down > up:
            return ('bits', e[1][1], ('c', down - up), ('c', 32 - down), k)
    if k == '&' and e[2] == ('c', 255):
        return e[1] if e[1][0] == 'ld' and e[1][1] == 'u8' else ('u8', e[1])
    if k == 'not' and e[1][0] == 'c':
        return ('c', ~e[1][1] & M32)
    if k in ('&', '|', '^') and e[1][0] == 'c' and e[2][0] == 'c':
        return ('c', eval(f'{e[1][1]}{k}{e[2][1]}') & M32)
    if k in ('u16', 's16', 'u8', 's8') and e[1][0] == 'ld' and e[1][1] == k:
        return e[1]
    if k == '|':                                # (lo + 0x800) >> 12 | hi << 20 of a long product
        for a, b in ((e[1], e[2]), (e[2], e[1])):
            if a[0] == '>>u' and b[0] == '<<' and a[2] == ('c', 12) and b[2] == ('c', 20):
                x, y = a[1], b[1]
                if x[0] == '+' and x[2] == ('c', 0x800) and x[1][0] == 'lo' and y[0] == 'adc' and y[1][0] == 'hi' and {*y[1][2:]} == {*x[1][2:]}:
                    return ('FX_Mul', x[1][2], x[1][3])
                if x[0] == 'lo' and y[0] == 'hi':
                    return ('FX_MulT', x[2], x[3])
            if a[0] == '>>u' and b[0] == '<<' and a[2][0] == 'c' and b[2][0] == 'c' and a[2][1] + b[2][1] == 32:
                return ('shr64', a[1], b[1], a[2])
    return e


def product(e):
    """The high half of a signed long product that is put together from unsigned ones."""
    terms, todo = [], [e]
    while todo:
        x = todo.pop()
        if x[0] == '+' and len(terms) < 8:
            todo += [x[1], x[2]]
        else:
            terms.append(x)
    hi = next((t for t in terms if t[0] == 'hi' and not t[1]), None)
    if not hi or len(terms) < 2 or len(terms) > 3:
        return None
    a, b = hi[2], hi[3]
    plus = lambda x: x[0] == 'c' and not x[1] >> 31 or x[0] == 'ld' and x[1] in ('u8', 'u16') or x[0] in ('u8', 'u16', '>>u')
    if len(terms) == 2 and not plus(a) and not plus(b):         # half of it so far
        return None
    sign = lambda x: ('>>', x, ('c', 31))
    want = [{a, sign(b)}, {b, sign(a)}]
    for t in terms:
        if t is hi:
            continue
        if t[0] == 'c' or t[0] != '*' or {t[1], t[2]} not in want:
            return None
    return ('hi', 1, a, b)


def rebuild(e, f):
    """e with f applied to its parts, folded."""
    k = e[0]
    if k in ('r', 'c', 'sp', 'w', 'psr', 'cy'):
        return f(e)
    if k == 'ld':
        return ('ld', e[1], rebuild(e[2], f))
    if k in ('lo', 'hi'):
        return (k, e[1], rebuild(e[2], f), rebuild(e[3], f))
    return fold(tuple(rebuild(x, f) if isinstance(x, tuple) else x for x in e))


def leaves(e, kind='w'):
    if e[0] == kind:
        yield e
    for x in e[1:]:
        if isinstance(x, tuple):
            yield from leaves(x, kind)


def weight(e):
    return 1 + sum(weight(x) for x in e[1:] if isinstance(x, tuple))


class Block:
    __slots__ = ('key', 'ops', 'term', 'preds', 'sp', 'flags', 'out', 'ins')

    def __init__(self, key):
        self.key, self.ops, self.term, self.preds, self.sp, self.flags = key, [], None, [], None, None


class World:
    """What drafts need to know about everything around a function."""

    def __init__(self, game=None, headers=None):
        self.game, self.h = game or Game(), headers or Headers()
        syms = [n for _, _, n in self.game.symbols if n.startswith('_Z')]
        out = subprocess.run([os.path.join(os.path.dirname(CLANGXX), 'llvm-cxxfilt.exe')], input='\n'.join(syms), capture_output=True, text=True).stdout.splitlines()
        self.pretty = dict(zip(syms, out))
        self.byname = {}
        for m, s in self.h.k['functions'].items():
            self.byname.setdefault(s[0], []).append(m)
        self.needs, self.dotted, self.byaddress = {}, set(), set()
        self.sigs = {}
        self.vars = {}

    def nice(self, name):
        p = self.pretty.get(name, name)
        depth, out = 0, ''
        for i, c in enumerate(p):
            if c == '(' and depth == 0 and i and not p[:i].endswith('operator') and not p.startswith('(anon', i):
                return out.split(' ')[-1] if '<' not in out else re.sub(r'^\S+ (?=\S*<)', '', out)
            depth += (c == '<') - (c == '>' and p[i - 1] != '-')
            out += c
        return out

    def signature(self, f):
        """(this's class, return type, [(name, type)]) of a function of the game, or None."""
        key = (f.module, f.addr)
        if key not in self.sigs:
            s = self.h.signature(f.names)
            for n in f.names if not s else ():
                p = self.pretty.get(n)
                if not p or n.startswith('_ZT'):
                    continue
                full = p[p.find('(', len(self.nice(n)) - 1):]
                args = re.sub(r'\([^()]*\)|<[^<>]*>', '', full[1:full.rfind(')')])
                count = 0 if args.strip() in ('', 'void') else args.count(',') + 1
                got = [m for m in self.byname.get(self.nice(n), []) if len(self.h.k['functions'][m][3]) == count]
                if got:
                    s = self.h.signature(got[:1])
                    break
            if s and s[0] and re.search(r'C[12]E', f.name):
                s = (s[0], s[0] + '*', *s[2:])
            if s and any(t in self.h.k['records'] and self.h.slots(t) for _, t in s[2]):     # it can't be copied like plain words
                self.byaddress.add(key)
                s = (*s[:2], [(n, t + '*' if t in self.h.k['records'] and self.h.slots(t) else t) for n, t in s[2]], s[3])
            self.sigs[key] = s
        return self.sigs[key]

    def dots(self, f):
        """Whether a function begins the way ones with ... do."""
        return (f.module, f.addr) in self.dotted

    def function(self, addr, module):
        m = self.game.owner(addr, module)
        return self.game.at.get((m, addr & ~1)) if m else None

    def data(self, addr, module, size=0):
        """(name, type) of the variable an address is in, with the path into it."""
        m = self.game.owner(addr, module)
        for back in range(0, 0x400, 1 if size == 1 else 1):
            for mod in (m, module, ''):
                n = self.game.label.get((mod, addr - back))
                if n and (mod, addr - back) not in self.game.at:
                    t = self.h.variable(n)
                    name = self.nice(n)
                    if n.startswith('_ZTV'):
                        return (f'vtable({name[11:]})' + ('' if back == 8 else f'+{back - 8:#x}'), None) if back < 0x200 else None
                    if back == 0 and (not size or not t or self.h.sizeof(t) == size):
                        return name, t
                    if t and back < max(self.h.sizeof(t), 1):
                        p = self.h.path(t, back, size)
                        if p:
                            return name + p[0], p[1]
                        return f'{name}+{back:#x}' if back else name, None
                    return (name, None) if back == 0 else None
        return None


class Function:
    def __init__(self, world, f):
        self.w, self.f, self.mod = world, f, f.module
        self.sig = world.signature(f)
        s = world.game.sections[f.module]
        self.word = lambda a: s.u32(a) if s.contains(a, 4) else None
        half = lambda a: s.image[a - s.base] | s.image[a - s.base + 1] << 8 if s.contains(a, 2) else 0
        self.read = (lambda a: decode_thumb(half(a), half(a + 2), a, self.word)) if f.thumb else (lambda a: (*decode(self.word(a), a, self.word), 4))
        self.varargs = self.saved = self.bare = False
        self.scan()

    # ---- blocks

    def scan(self):
        f, code, todo, self.starts, switches = self.f, {}, [self.f.addr], {self.f.addr}, {}
        after, follows = {}, set()              # where the next instruction is, which ones come after another
        end = f.addr + f.size
        while todo:
            a = todo.pop()
            while f.addr <= a < end and a not in code:
                cond, ops, size = self.read(a)
                code[a] = (cond, ops)
                after[a] = a + size
                follows.add(a + size)
                last = ops[-1] if ops else ('',)
                if last[0] == 'jump':
                    t = last[1]
                    if t[0] == 'c' and f.addr <= t[1] < end:
                        self.starts.add(t[1])
                        todo.append(t[1])
                    elif cond == 'ls' and t[0] == '+' and t[1] == ('c', a + 8) and t[2][0] == '<<':
                        n = next((o[3][1] for b in range(a - 4, a - 24, -4) if b in code for o in code[b][1] if o[0] == 'fl' and o[3][0] == 'c'), None)
                        if n is not None:
                            ts = []
                            for i in range(n + 1):
                                _, o = decode(self.word(a + 8 + 4 * i), a + 8 + 4 * i, self.word)
                                x = a + 8 + 4 * i
                                if len(o) == 1 and o[0][0] == 'jump' and o[0][1][0] == 'c' and f.addr <= o[0][1][1] < end:
                                    x = o[0][1][1]
                                ts.append(x)
                            switches[a] = (t[2][1], ts)
                            for x in ts:
                                self.starts.add(x)
                                todo.append(x)
                if cond == 'al' and last[0] in ('jump', 'ret'):
                    break
                a += size
        if not f.thumb:
            self.copies(code)
        self.blocks, order = {}, sorted(code)
        cur, run = None, 'al'

        def new(key):
            b = self.blocks[key] = Block(key)
            return b
        for i, a in enumerate(order):
            cond, ops = code[a]
            if cur is None or a in self.starts or a not in follows:
                if cur is not None and cur.term is None:
                    cur.term = ('go', (a, 0))
                cur, run = new((a, 0)), 'al'
            nxt = (after[a], 0)
            only = len(ops) == 1 and ops[0][0] == 'jump' and a not in switches
            if cond != run or (cond != 'al' and only):
                if run != 'al':                                     # the end of a conditional run
                    if cur.term is None:
                        cur.term = ('go', (a, 0))
                    if (a, 0) not in self.blocks:
                        cur = new((a, 0))
                    else:
                        cur = self.blocks[(a, 0)]
                run = 'al'
                if cond != 'al' and not only and a not in switches:
                    e = i
                    while e + 1 < len(order) and order[e + 1] == after[order[e]] and code[order[e + 1]][0] == cond and order[e + 1] not in self.starts \
                            and not any(o[0] in ('fl', 'call') for o in code[order[e]][1]) \
                            and not (len(code[order[e + 1]][1]) == 1 and code[order[e + 1]][1][0][0] == 'jump'):
                        e += 1
                    cur.term = ('if', cond, (a, 1), (after[order[e]], 0))
                    self.starts.add(after[order[e]])
                    cur, run = new((a, 1)), cond
            if a in switches:
                cur.term = ('switch', switches[a][0], [(t, 0) for t in switches[a][1]], nxt)
                cur, run = None, 'al'
                continue
            for o in ops:
                if o[0] == 'jump':
                    t = o[1]
                    if t[0] == 'c' and (t[1], 0)[0] in self.starts and f.addr <= t[1] < end:
                        cur.term = ('if', cond, (t[1], 0), nxt) if cond != 'al' and run == 'al' else ('go', (t[1], 0))
                    elif cond != 'al' and run == 'al':
                        cur.term = ('if', cond, (a, 1), nxt)
                        cur = new((a, 1))
                        cur.ops.append((a, ('call', t)))
                        cur.term = ('ret',)
                    else:
                        cur.ops.append((a, ('call', t)))
                        cur.term = ('ret',)
                elif o[0] == 'ret':
                    cur.term = ('ret',)
                else:
                    cur.ops.append((a, o))
            if cur.term is not None:
                cur, run = None, 'al'
        if cur is not None and cur.term is None:
            cur.term = ('ret',)
        for b in list(self.blocks.values()):
            for t in self.next(b):
                if t not in self.blocks:
                    self.blocks[t] = x = Block(t)
                    x.term = ('ret',)
        for b in self.blocks.values():
            for t in self.next(b):
                self.blocks[t].preds.append(b)
        self.order = [self.blocks[k] for k in sorted(self.blocks)]
        used, addresses = set(), set()
        todo = [(self.blocks[(f.addr, 0)], 0, {})]
        while todo:                                                  # the stack pointer everywhere
            b, sp, copies = todo.pop()
            if b.sp is not None:
                continue
            b.sp, copies = sp, dict(copies)
            for i, (a, o) in enumerate(b.ops):
                put = lambda y: ('sp', sp) if y == ('r', 13) else copies.get(y[1], y) if y[0] == 'r' else y

                def walk(e, top=False):
                    if e[0] == 'sp':
                        if not top:
                            addresses.add(e[1])
                    elif e[0] == 'ld' and e[2][0] == 'sp':
                        used.add(e[2][1])
                    else:
                        for y in e[1:]:
                            if isinstance(y, tuple):
                                walk(y)
                if o[0] == 'st':
                    walk(('ld', o[1], rebuild(o[2], put)))
                    walk(rebuild(o[3], put))
                elif o[0] == 'fl' or o[0] == 'raw' and not o[1].startswith('sp = '):
                    for e in self.exprs(o):
                        walk(rebuild(e, put))
                elif o[0] == 'call':
                    walk(rebuild(o[1], put))
                    n = self.callee(o[1])[2] if o[1][0] == 'c' else None
                    for r in range(4 if not isinstance(n, int) else min(4, n)):
                        if r in copies:
                            walk(copies[r])
                    for r in (0, 1, 2, 3, 12, 14):
                        copies.pop(r, None)
                if o[0] == 'set':
                    vs = [(r, rebuild(e, put)) for r, e in o[1]]
                    for _, v in vs:
                        walk(v, True)
                    for r, v in vs:
                        copies.pop(r, None)
                        if v[0] == 'sp':
                            copies[r] = v
                elif o[0] == 'raw' and o[1].startswith('sp = '):
                    v = rebuild(o[2][0], put)
                    if v[0] == 'sp':
                        o = ('sp', v[1] - sp, [])
                        b.ops[i] = (a, o)
                if o[0] == 'sp':
                    sp += o[1]
                    if o[1] == -16 and o[2] == [0, 1, 2, 3] and a == f.addr:
                        self.varargs = True
            for t in self.next(b):
                todo.append((self.blocks[t], sp, copies))
        self.order = [b for b in self.order if b.sp is not None]
        for b in self.order:
            b.preds = [p for p in b.preds if p.sp is not None]
        if self.varargs and not any(x >= -16 for x in addresses):       # not a function with ...: an argument of several words
            self.varargs, self.saved = False, True
        elif not self.varargs and any(x >= 0 for x in addresses) and (not self.sig or self.sig[3]):
            self.varargs = self.bare = True                             # ... after four arguments
        self.stack_args = 0 if self.varargs else max([x // 4 + 1 for x in used if 0 <= x < 48], default=0)
        self.saved_args = 4 if self.bare else max([(x + 16) // 4 + 1 for x in used if -16 <= x < 0], default=0) if self.saved or self.varargs else 0

    def copies(self, code):
        """Several words loaded and stored at once: one copy."""
        for a in list(code):
            x = self.word(a)
            regs, src, n = x & 0xFFFF, x >> 16 & 15, 4 * bin(x & 0xFFFF).count('1')
            if x >> 25 & 7 != 4 or not x >> 20 & 1 or x >> 23 & 3 != 1 or n < 12 or x & 0xA000 or x >> src & 1 or src == 13 and x >> 21 & 1:
                continue
            busy = {i for i in range(15) if regs >> i & 1} | {src}
            for b in range(a + 4, a + 20, 4):
                if b not in code or b in self.starts or code[b][0] != code[a][0]:
                    break
                y, ops = self.word(b), code[b][1]
                dst = y >> 16 & 15
                if y >> 25 & 7 == 4 and not y >> 20 & 1 and y >> 23 & 3 == 1 and y & 0xFFFF == regs and dst not in busy and not (dst == 13 and y >> 21 & 1):
                    at = ('+', ('r', src), ('c', -n & M32)) if x >> 21 & 1 else ('r', src)
                    code[b] = (code[b][0], [('raw', f'copy({{0}}, {{1}}, {n})', [('r', dst), at], [])]
                               + ([('set', [(dst, ('+', ('r', dst), ('c', n)))])] if y >> 21 & 1 else []))
                    break
                if any(o[0] != 'set' or any(r in busy or any(q[1] in busy for q in leaves(e, 'r')) for r, e in o[1]) for o in ops):
                    break

    @staticmethod
    def next(b):
        t = b.term
        return {'go': lambda: [t[1]], 'if': lambda: [t[2], t[3]], 'switch': lambda: t[2] + [t[3]], 'ret': list}[t[0]]()

    @staticmethod
    def exprs(o):
        k = o[0]
        return [e for _, e in o[1]] if k == 'set' else [o[2], o[3]] if k in ('st', 'fl') else [o[1]] if k == 'call' else o[2] if k == 'raw' else []

    def loads(self, e):
        if e[0] == 'ld':
            yield e[2]
        for x in e[1:]:
            if isinstance(x, tuple):
                yield from self.loads(x)

    # ---- arguments that callees take

    def events(self):
        """For needs(): per block, what it reads and sets of r0-r3, in order."""
        out = {}
        for b in self.order:
            ev, known = [], {}
            for a, o in b.ops:
                if o[0] == 'call' and o[1][0] == 'r' and o[1][1] in known:
                    o = ('call', known[o[1][1]])
                if o[0] == 'set':
                    for r, e in o[1]:
                        known.pop(r, None)
                        if e[0] == 'c':
                            known[r] = e
                use = sum(1 << r for r in {x[1] for e in self.exprs(o) for x in leaves(e, 'r')} if r < 4)
                if use:
                    ev.append(('u', use))
                if o[0] == 'set':
                    ev.append(('d', sum(1 << r for r in {r for r, _ in o[1]} if r < 4)))
                elif o[0] == 'call':
                    if o[1][0] == 'c':
                        ev.append(('c', o[1][1]))
                    ev.append(('d', 15))
            out[b.key] = (ev, self.next(b))
        return out

    # ---- values

    def callee(self, target):
        """(name, signature, number of arguments) of a call's target."""
        if target[0] == 'c':
            f = self.w.function(target[1], self.mod)
            if f is None:
                return f'fn_{target[1]:08X}', None, None
            s = self.w.signature(f)
            n = None
            if s:
                n = bool(s[0]) + sum(2 if self.w.h.sizeof(t) == 8 and t[-1] != '*' else max(1, (self.w.h.sizeof(t) + 3) // 4) if t[-1] != '*' else 1 for _, t in s[2])
                n += self.big(s[1])
                if s[3]:
                    n = None if n >= 4 else ('...', n)
            elif (f.module, f.addr) in self.w.needs:
                n = self.w.needs[(f.module, f.addr)]
                if self.w.dots(f):
                    n = ('...', max(1, min(n, 4)))
            return self.w.nice(f.name), s, n
        return None, None, None

    def big(self, t):
        return t in self.w.h.k['records'] and self.w.h.sizeof(t) > 4

    def solve(self):
        defs, self.parent = {}, {}
        gen = {}
        for b in self.order:
            g = {}
            for i, (a, o) in enumerate(b.ops):
                rs = [r for r, _ in o[1]] if o[0] == 'set' else [0, *JUNK] if o[0] == 'call' else o[3] if o[0] == 'raw' else []
                for r in rs:
                    g[r] = (b.key, i, r)
                    defs[(b.key, i, r)] = o
            gen[b.key] = g
        entry = {r: frozenset([('in', 0, r)]) for r in range(15)}
        ins = {b.key: {} for b in self.order}
        ins[self.order[0].key] = {r: set(s) for r, s in entry.items()}
        todo = list(self.order)
        while todo:
            b = todo.pop(0)
            out = {r: {d} for r, d in gen[b.key].items()}
            for r, s in ins[b.key].items():
                out.setdefault(r, s)
            for t in self.next(b):
                x, grew = ins[t], False
                for r, s in out.items():
                    if not s <= x.setdefault(r, set()):
                        x[r] = x[r] | s
                        grew = True
                if grew and self.blocks[t] not in todo:
                    todo.append(self.blocks[t])
        self.parent = {}
        given = [r for r in self.params() if r < 4]

        def find(d):
            while self.parent.get(d, d) != d:
                d = self.parent[d]
            return d
        self.find = find
        self.defs = defs
        for go in (0, 1):
            for b in self.order:
                cur = {r: set(s) for r, s in ins[b.key].items()}
                sp, new, lastcall, far = b.sp, [], None, set()

                def use(e):
                    if e[0] != 'r':
                        return e
                    if e[1] == 13:
                        return ('sp', sp)
                    ds = sorted(cur.get(e[1]) or {('in', 0, e[1])}, key=str)
                    if not go:
                        for d in ds[1:]:
                            x, y = find(ds[0]), find(d)
                            if x != y:
                                self.parent[max(x, y, key=str)] = min(x, y, key=str)
                    return ('w', find(ds[0]))

                def real(r):
                    ds = cur.get(r) or {('in', 0, r)}
                    if ds == {('in', 0, r)} and r not in given or ds <= far:
                        return False
                    return not any(defs.get(d, ('',))[0] == 'call' and (d[2] != 0) for d in ds)
                for i, (a, o) in enumerate(b.ops):
                    k = o[0]
                    if k == 'sp':
                        if go and o[1] == -16 and self.varargs and a == self.f.addr:
                            pass
                        sp += o[1]
                    elif k == 'set':
                        es = [(r, rebuild(e, use)) for r, e in o[1]]
                        new.append(['set', a, [(('w', find((b.key, i, r))), e) for r, e in es]])
                        for r, _ in es:
                            cur[r] = {(b.key, i, r)}
                    elif k == 'st':
                        new.append(['st', a, o[1], rebuild(o[2], use), rebuild(o[3], use)])
                    elif k == 'fl':
                        new.append(['fl', a, o[1], rebuild(o[2], use), rebuild(o[3], use)])
                    elif k == 'raw':
                        new.append(['raw', a, o[1], [rebuild(e, use) for e in o[2]], [('w', find((b.key, i, r))) for r in o[3]]])
                        for r in o[3]:
                            cur[r] = {(b.key, i, r)}
                    elif k == 'call':
                        t = o[1]
                        if t[0] == 'r':                     # a jump through a register that holds a known address
                            vs = {dict(defs[d][1]).get(d[2]) if d in defs and defs[d][0] == 'set' else None for d in cur.get(t[1], ())}
                            v = vs.pop() if len(vs) == 1 else None
                            if v and v[0] == 'c':
                                t = v
                        far = set(cur.get(t[1], ())) if t[0] == 'r' else set()
                        t = rebuild(t, use)
                        name, sig, n = self.callee(t)
                        dots = isinstance(n, tuple)
                        if dots or n is None:
                            least = n[1] if dots else 0
                            n = 0
                            while n < 4 and (n < least or (real(n) and not (cur.get(n, {('in',)}) <= {('in', 0, n)} and lastcall is not None and n))):
                                n += 1
                            if not dots and t[0] == 'c' and name and name.startswith('_'):
                                n = min(n, 2)
                            while dots and 4 <= n < 16 and any(q[0] == 'st' and q[3] == ('sp', sp + 4 * (n - 4)) for q in new[::-1][:next((j for j, q in enumerate(new[::-1]) if q[0] == 'call'), 99)]):
                                n += 1
                        args = [use(('r', r)) for r in range(min(n, 4))] + [('ld', 'w', ('sp', sp + 4 * j)) for j in range(n - 4)]
                        new.append(['call', a, t, args, name, sig, ('w', find((b.key, i, 0))), ('w', find((b.key, i, 1)))])
                        for r in (0, *JUNK):
                            cur[r] = {(b.key, i, r)}
                        lastcall = a
                if go:
                    b.out = new
                if b.term[0] == 'switch':
                    e = rebuild(b.term[1], use)
                    if go:
                        b.term = ('switch', e, *b.term[2:])
                if b.term[0] == 'ret':
                    ds = cur.get(0) or {('in', 0, 0)}
                    t = self.sig[1] if self.sig else None
                    keep = t != 'void' and not (self.sig and self.big(t)) and ds != {('in', 0, 0)} and not (t is None and any(
                        d in defs and defs[d][0] == 'call' and d[2] == 0 and self.is_void(defs[d]) for d in ds))
                    if t is not None and t != 'void' and not self.big(t):
                        keep = True
                    e = use(('r', 0)) if keep else None
                    e2 = use(('r', 1)) if keep and t in ('s64', 'u64') else None
                    if go:
                        b.term = ('ret', e, e2)

    def is_void(self, o):
        _, sig, _ = self.callee(o[1])
        return bool(sig and sig[1] == 'void')

    def flags(self):
        """Which comparison each block's condition refers to."""
        out = {}
        for _ in range(3):
            for b in self.order:
                have = [out.get(p.key) for p in b.preds]
                st = have[0] if have and all(h == have[0] for h in have) else None
                if st is None and len(b.preds) == 2:
                    p, q = b.preds
                    for x, y in ((p, q), (q, p)):
                        if x.term[0] == 'if' and x.term[2] == y.key and x.term[3] == b.key and out.get(x.key) and out.get(y.key):
                            st = ('sel', x.term[1], out[x.key], out[y.key])
                b.flags = st
                for i, o in enumerate(b.out):
                    if o[0] == 'fl':
                        st = ('at', b.key, i)
                    elif o[0] == 'call':
                        st = None
                out[b.key] = st
        self.flag_out = out

    # ---- which values are written where they are used

    def inline(self):
        single, uses, where = {}, {}, {}
        count = {}
        pos, serial, self.effects = 0, {}, []
        for b in self.order:
            for i, o in enumerate(b.out):
                pos += 1
                serial[(b.key, i)] = pos
                ds = [w for w, _ in o[2]] if o[0] == 'set' else [o[6], o[7]] if o[0] == 'call' else o[4] if o[0] == 'raw' else []
                for w in ds:
                    count.setdefault(w, []).append((pos, b.key, i))
                es = [e for _, e in o[2]] if o[0] == 'set' else o[3:5] if o[0] in ('st', 'fl') else [o[2], *o[3]] if o[0] == 'call' else o[3]
                for e in es:
                    for x in leaves(e):
                        uses.setdefault(x, []).append((pos, b.key))
                if o[0] in ('call', 'raw') or (o[0] == 'st' and o[3][0] != 'sp'):
                    self.effects.append(pos)
            pos += 1
            t = b.term
            for e in [t[1]] if t[0] == 'switch' else [x for x in t[1:] if x] if t[0] == 'ret' else []:
                for x in leaves(e):
                    uses.setdefault(x, []).append((pos, b.key))
        self.uses, self.count = uses, count
        flaguse = {}
        for b in self.order:                    # conditions read again what their comparison read
            if b.term[0] == 'if':
                st = self.flag_out[b.key]
                stack = [st]
                while stack:
                    s = stack.pop()
                    if s and s[0] == 'sel':
                        stack += [s[2], s[3]]
                    elif s:
                        flaguse[s] = flaguse.get(s, 0) + 1
        again, todo = set(), []
        for b in self.order:
            for i, o in enumerate(b.out):
                if o[0] == 'fl' and flaguse.get(('at', b.key, i), 0) != 1:
                    todo += [x for e in o[3:5] for x in leaves(e)]
        while todo:
            w = todo.pop()
            if w not in again:
                again.add(w)
                for _, bk, i in count.get(w, []):
                    o = self.blocks[bk].out[i]
                    todo += [x for v, e in o[2] if v == w for x in leaves(e)] if o[0] == 'set' else []
        self.value, self.effect_free = {}, {}

        def roots(es):
            """The named values that expressions come down to once others are written in place."""
            out, todo = set(), list(es)
            while todo:
                for x in leaves(todo.pop()):
                    if x not in out:
                        out.add(x)
                        v = self.value.get(x)
                        if v is not None:
                            todo += [v[1][2], *v[1][3]] if v[0] == 'call' else [v]
            return out
        for b in self.order:
            for i, o in enumerate(b.out):
                p = serial[(b.key, i)]
                if o[0] == 'set':
                    for w, e in o[2]:
                        us = uses.get(w, [])
                        inputs = roots([e])
                        dirty = any(True for _ in self.loads(e)) or any(self.effect_free.get(x) is False for x in inputs) or e[0] in ('swp', 'cp15')
                        if len(count[w]) != 1 or w[1][0] == 'in' or any(True for _ in leaves(e, 'cy')):
                            continue
                        steady = all(len(count.get(x, [])) + (x[1][0] == 'in') <= 1 for x in inputs)
                        if not us:
                            self.value[w] = e
                            continue
                        near = all(k == b.key for _, k in us)
                        last = max(q for q, _ in us)
                        calm = not any(p < q < last for q in self.effects)
                        kept = all(not any(p < q <= last for q, _, _ in count.get(x, [])) for x in inputs)
                        if dirty:
                            ok = len(us) == 1 and near and calm and kept
                        else:
                            ok = (steady or (near and kept)) and (len(us) == 1 or weight(e) <= 3 or e[0] in ('sp', 'lo', 'hi', 'adc') or (e[0] == '+' and (e[1][0] in ('lo', 'hi') or e[1][0] == 'w' and e[2] == ('c', 0x800))))
                        if ok:
                            self.value[w] = e
                            self.effect_free[w] = not dirty
                elif o[0] == 'call':
                    w = o[6]
                    us = uses.get(w, [])
                    if w not in again and len(count[w]) == 1 and len(us) == 1 and us[0][1] == b.key and \
                            not any(p < q <= us[0][0] for x in roots([o[2], *o[3]]) for q, _, _ in count.get(x, [])) and not any(p < q < us[0][0] for q in self.effects) and o[7] not in uses:
                        self.value[w] = ('call', o)
                        self.effect_free[w] = False
        self.names, taken = {}, {}
        ps = self.params()
        for w in sorted(set(count) | set(uses), key=lambda w: (w[1][0] != 'in', str(w[1]))):
            if w in self.value:
                continue
            _, _, r = w[1]
            if w[1][0] == 'in' and r in ps:
                self.names[w] = ps[r][0]
                continue
            base = 'r%d' % r if w[1][0] != 'in' else 'in_r%d' % r
            taken[base] = taken.get(base, 0) + 1
            self.names[w] = base + ('' if taken[base] == 1 else '_%d' % taken[base])
        self.types = {}

    def params(self):
        """Register or stack slot (from 16 up) -> (name, type) of the arguments."""
        out, r = {}, 0
        if self.sig:
            this, ret, ps, _ = self.sig
            if self.big(ret):
                out[r] = ('ret', ret + '*')
                r += 1
            if this:
                out[r] = ('this', this + '*')
                r += 1
            for n, t in ps:
                out[r if r < 4 else 12 + r] = (n, t)
                r += max(1, (self.w.h.sizeof(t) + 3) // 4)
        else:
            n = self.w.needs.get((self.f.module, self.f.addr), 4)
            for i in range(max(n, 4) if n > 4 else n):
                t = None
                if i == 0:
                    c = '::'.join(self.w.nice(self.f.name).split('::')[:-1])
                    if c in self.w.h.k['records'] and self.w.h.k['virtuals'].get(c):
                        t = c + '*'
                out[i if i < 4 else 12 + i] = ('this' if t else f'a{i}', t)
        return out

    # ---- text

    def typeof(self, e, deep=0):
        k, h = e[0], self.w.h
        if deep > 12:
            return None
        if k == 'w':
            if e in self.types:
                return self.types[e]
            self.types[e] = None
            t = None
            if e[1][0] == 'in':
                t = self.params().get(e[1][2], (0, None))[1]
            else:
                for _, bk, i in self.count.get(e, []):
                    o = self.blocks[bk].out[i]
                    if o[0] == 'set':
                        t = next((self.typeof(x, deep + 1) for w, x in o[2] if w == e), None)
                    elif o[0] == 'call' and o[6] == e:
                        s = o[5] or self.virtual(o[2])[1]
                        t = s[1] if s else None
                    if t and t != 'void*':
                        break
            self.types[e] = t
            return t
        if k == 'call':
            s = e[1][5] or self.virtual(e[1][2])[1]
            return s[1] if s else None
        if k == 'ld':
            p = self.place(e[2], SIZE[e[1]])
            return p[1] if p and p[1] else {'w': None}.get(e[1], e[1])
        if k == 'c':
            if e[1] >= 0x01FF8000:
                d = self.w.data(e[1], self.mod)
                if d and d[1]:
                    t = d[1]
                    return re.sub(r'\[\d*\]', '', t, count=1) + '*'
            return None
        if k == '+':
            t = self.typeof(e[1], deep + 1)
            if t and t.endswith('*'):
                if e[2][0] == 'c':
                    p = h.path(t[:-1], e[2][1])
                    return p[1] + '*' if p else None
                n = h.sizeof(t[:-1])
                if (e[2][0] == '<<' and e[2][2] == ('c', n.bit_length() - 1)) or (e[2][0] == '*' and e[2][2] == ('c', n)):
                    return t
            return None
        if k in ('u8', 's8', 'u16', 's16'):
            return k
        return None

    def index(self, e, n):
        """i when an offset is i * n."""
        if n == 1 and e[0] != 'c':
            return e
        if e[0] == '<<' and e[2][0] == 'c' and 1 << e[2][1] == n:
            return e[1]
        if e[0] == '*' and e[2] == ('c', n):
            return e[1]
        return None

    def place(self, a, size):
        """(text, type) of what is at an address."""
        a = self.open(a)
        h = self.w.h
        if a[0] == 'sp':
            if a[1] >= 0 and not self.varargs:
                p = self.params().get(16 + a[1] // 4)
                if p:
                    return p
                return f'a{4 + a[1] // 4}', None
            p = self.params().get((a[1] + 16) // 4) if self.saved and -16 <= a[1] < 0 else None
            if p:
                return (p[0], p[1]) if size == 4 else (f'{p[0]}.{a[1] % 4}', None)
            return f's{-a[1]:x}' if a[1] < 0 else f'va{a[1]:x}', None
        if a[0] == 'c':
            d = self.w.data(a[1], self.mod, size)
            if d:
                return d
            if a[1] >> 24 == 4:
                return f'IO_{a[1]:08X}', {1: 'u8', 2: 'u16'}.get(size)
            return f'lbl_{a[1]:08X}' if a[1] >= 0x01FF8000 else f'*{a[1]:#x}', None
        base, off = (a[1], a[2][1]) if a[0] == '+' and a[2][0] == 'c' else (a, 0)
        if off >= 0x01FF8000 and off < 0x03000000 and base[0] != 'w':       # a table in memory
            base, off = ('+', ('c', off), base), 0
        kind = {1: 'u8', 2: 'u16', 4: ''}[size]
        t = self.typeof(base)
        b = self.text(base, 9)
        if base[0] == '+' and base[2][0] != 'c':            # an element of an array
            x, i = self.open(base[1]), self.open(base[2])
            arr = off
            if x[0] == '+' and x[2][0] == 'c':
                x, arr = x[1], arr + x[2][1]
            if x[0] == 'c':
                x, arr = ('c', x[1] + arr & M32), 0
            xt = self.typeof(x)
            for n in (size, self.stride(i)):
                k = self.index(i, n) if n else None
                if k is None:
                    continue
                if x[0] == 'c':
                    d = self.w.data(x[1], self.mod)
                    if d and d[1] and '[' in d[1]:
                        el = re.sub(r'\[\d*\]', '', d[1], count=1)
                        if h.sizeof(el) == n:
                            p = ('', el) if n == size and el not in h.k['records'] else h.path(el, 0, size)
                            if p:
                                return f'{d[0]}[{self.text(k)}]{p[0]}', p[1]
                    if n == size:
                        return f'{kind or "w"}({self.text(x)})[{self.text(k)}]', kind or None
                elif xt and xt.endswith('*'):
                    p = h.path(xt[:-1], arr - arr % n) if arr or h.sizeof(xt[:-1]) != n else ('', xt[:-1])
                    if p and h.sizeof(p[1]) == n:
                        q = ('', p[1]) if n == size and p[1] not in h.k['records'] else h.path(p[1], arr % n, size)
                        if q:
                            pt = re.sub(r'\[0\]$', '', p[0])
                            return f'{self.text(x, 9)}{"->" + pt[1:] if pt else ""}[{self.text(k)}]{q[0]}', q[1]
        if t and t.endswith('*') and t not in ('void*', 'code*') and off < 0x80000000:
            if off == 0 and h.sizeof(t[:-1]) == size and t[:-1] not in h.k['records']:
                return '*' + b, t[:-1]
            p = h.path(t[:-1], off, size)
            if p and p[0]:
                return b + ('->' + p[0][1:] if p[0][0] == '.' else p[0]), p[1]
        so = s32(off)
        return f'{b}->{kind}_{so:X}' if so >= 0 else f'{b}->{kind}_m{-so:X}', None

    @staticmethod
    def stride(i):
        return 1 << i[2][1] if i[0] == '<<' and i[2][0] == 'c' and i[2][1] < 16 else i[2][1] if i[0] == '*' and i[2][0] == 'c' else 0

    def open(self, e):
        """e with values that are written in place put in."""
        def sub(x):
            v = self.value.get(x) if x[0] == 'w' else None
            return x if v is None else v if v[0] == 'call' else rebuild(v, sub)
        return rebuild(e, sub) if e[0] != 'call' else e

    def number(self, v):
        if v >= 0x01FF8000 and v < 0x03000000:
            f = self.w.function(v, self.mod)
            if f and (f.addr == v & ~1) and f.addr != 0:
                return '&' + self.w.nice(f.name)
            d = self.w.data(v, self.mod)
            if d:
                return '&' + d[0]
            if self.w.game.owner(v, self.mod) or v & 0xFFF:
                return f'&lbl_{v:08X}'
        if v >> 24 == 4 and v & 0xFFFFFF < 0x2000:
            return f'&IO_{v:08X}'
        s = s32(v)
        return str(s) if -10 < s < 10 else hex(s) if s > -0x100000 else hex(v)

    def virtual(self, t):
        """(name, signature) when a call's target is read from an object's table."""
        t = self.open(t)
        if t[0] != 'ld':
            return None, None
        a = self.open(t[2])
        a, off = (a[1], a[2][1]) if a[0] == '+' and a[2][0] == 'c' else (a, 0)
        a = self.open(a)
        if a[0] != 'ld' or off & 3 or off > 0x400:
            return None, None
        o = self.open(a[2])
        ty = self.typeof(o)
        if ty and ty.endswith('*') and ty[:-1] in self.w.h.k['records']:
            slots = self.w.h.slots(ty[:-1])
            if off // 4 < len(slots):
                n, m = slots[off // 4]
                return n.split('(')[0], self.w.h.signature([m])
        return f'v{off:02X}', None

    def callof(self, o):
        _, _, t, args, name, sig, _, _ = o
        args = [self.open(a) for a in args]
        if name is None:
            v, sig = self.virtual(t)
            if v and not sig and args:
                a = self.open(self.open(t)[2])
                a = self.open(a[1] if a[0] == '+' and a[2][0] == 'c' else a)
                v = v if a[0] == 'ld' and self.open(a[2]) == args[0] else None
            if v and (sig or args):
                if sig:
                    args = args[:1 + len(sig[2])]
                return f'{self.text(args[0], 9) if args else "?"}->{v}!({", ".join(self.text(a) for a in args[1:])})'
            return f'(*{self.text(self.open(t), 9)})({", ".join(self.text(a) for a in args)})'
        if name in ('_s32_div_f', '_u32_div_f') and len(args) == 2:
            return f'({self.text(args[0], 8)} /{"u" if name[1] == "u" else ""} {self.text(args[1], 9)})'
        return f'{name}({", ".join(self.text(a) for a in args)})'

    PREC = {'*': 8, '+': 7, '-': 7, '<<': 6, '>>': 6, '>>u': 6, '&': 4, '^': 3, '|': 2}

    def text(self, e, need=0):
        k = e[0]
        if k == 'w':
            v = self.value.get(e)
            return self.names.get(e, '?') if v is None else self.text(self.open(v) if v[0] != 'call' else v, need)
        if k == 'c':
            return self.number(e[1])
        if k == 'sp':
            return '&' + self.place(e, 4)[0]
        if k == 'ld':
            t = self.place(e[2], SIZE[e[1]])
            s = t[0]
            if e[1][0] == 's' and (t[1] or 'u')[0] == 'u' or (e[1][0] == 'u' and t[1] and t[1] in ('s8', 's16', 'fx16')):
                s = f'({e[1]}){s}' if '->' not in s or t[1] else s.replace('->u', '->s')
            return s
        if k == 'call':
            return self.callof(e[1])
        if k == '+' and e[2][0] == 'c' and s32(e[2][1]) < 0:
            s, p = f'{self.text(e[1], 7)} - {self.number(-e[2][1] & M32)}', 7
        elif k == '+' and e[2][0] == 'c' and (self.typeof(self.open(e[1])) or '?')[-1] == '*':
            t = self.typeof(self.open(e[1]))
            p = self.w.h.path(t[:-1], e[2][1])
            if p and p[0]:
                return f'&{self.text(e[1], 9)}->{p[0][1:]}' if p[0][0] == '.' else f'&{self.text(e[1], 9)}{p[0]}'
            s, p = f'{self.text(e[1], 7)} + {self.number(e[2][1])}', 7
        elif k == '+' and e[2][0] == 'c' and 0x01FF8000 <= e[2][1] < 0x03000000:
            s, p = f'{self.number(e[2][1])} + {self.text(e[1], 8)}', 7
        elif k in self.PREC:
            p = self.PREC[k]
            s = f'{self.text(e[1], p)} {k} {self.text(e[2], p + 1)}'
        elif k == 'neg':
            s, p = '-' + self.text(e[1], 9), 9
        elif k == 'not':
            s, p = '~' + self.text(e[1], 9), 9
        elif k in ('u8', 's8', 'u16', 's16'):
            s, p = f'({k}){self.text(e[1], 9)}', 9
        elif k == 'bits':
            return f'{self.text(e[1], 9)}.{"s" if e[4] == ">>" else ""}bits({e[2][1]},{e[3][1]})'
        elif k in ('lo', 'hi'):
            return f'{k}64({self.text(e[2], 8)} * {self.text(e[3], 9)}{"" if e[1] else " u"})'
        else:
            return f'{k}({", ".join(self.text(x) if isinstance(x, tuple) else str(x) for x in e[1:])})'
        return f'({s})' if p < need else s

    def condition(self, st, c):
        if st is None:
            return f'flags.{c}'
        if st[0] == 'sel':
            c1, a, b = st[1:]
            if c == c1:
                return f'({self.condition(a, c1)} && {self.condition(b, c)})'
            if c == inverse(c1):
                return f'({self.condition(a, c)} || {self.condition(b, c)})'
            return f'({self.condition(a, c1)} ? {self.condition(b, c)} : {self.condition(a, c)})'
        _, _, kind, a, b = self.blocks[st[1]].out[st[2]]
        x, y = self.open(a), self.open(b)
        A, B = self.text(x, 5), self.text(y, 5)
        if kind in ('tst', 'teq', 's', 'adds'):
            v = {'tst': f'({self.text(x, 4)} & {self.text(y, 5)})', 'teq': f'({A} ^ {B})', 's': self.text(x, 5), 'adds': f'({A} + {B})'}[kind]
            if c in ('eq', 'ne') and kind == 'teq':
                return f'{A} {"==" if c == "eq" else "!="} {B}'
            if c in ('eq', 'ne', 'mi', 'pl', 'lt', 'ge', 'gt', 'le'):
                return f'{v} {({"eq": "==", "ne": "!=", "mi": "<", "pl": ">=", "lt": "<", "ge": ">=", "gt": ">", "le": "<="})[c]} 0'
            return f'{c}({v})'
        if kind == 'cmn':
            B = self.text(fold(('neg', y)) if y[0] != 'c' else ('c', -y[1] & M32), 5)
        if kind in ('cmp', 'cmn'):
            if c in ('mi', 'pl') and y != ('c', 0):
                return f'{A} - {B} {"<" if c == "mi" else ">="} 0'
            if c in ('mi', 'pl'):
                return f'{A} {"<" if c == "mi" else ">="} {B}'
            op = {'eq': '==', 'ne': '!=', 'cs': '>=u', 'cc': '<u', 'hi': '>u', 'ls': '<=u', 'ge': '>=', 'lt': '<', 'gt': '>', 'le': '<='}.get(c)
            if op:
                return f'{A} {op} {B}'
        return f'{kind}.{c}({A}, {B})'

    def statements(self, b):
        out = []
        ops = b.out
        drop = set()
        for i, o in enumerate(ops):                 # arguments on the stack, right before their call
            if o[0] == 'call':
                for j, a in enumerate(o[3]):
                    if j >= 4 and a[0] == 'ld':
                        k = next((k for k in range(i - 1, -1, -1) if ops[k][0] == 'st' and ops[k][3] == a[2]), None)
                        if k is not None and not any(ops[q][0] == 'call' for q in range(k + 1, i)):
                            o[3][j] = ops[k][4]
                            drop.add(k)
        for i, o in enumerate(ops):
            if i in drop:
                continue
            if o[0] == 'set':
                for w, e in o[2]:
                    if w in self.value:
                        continue
                    e = self.open(e)
                    if e == w or (w not in self.uses):
                        continue
                    n = self.names[w]
                    s = self.text(e)
                    m = re.match(re.escape(n) + r' ([+\-*&|^]|<<|>>) (.*)$', s)
                    out.append(f'{n} {m.group(1)}= {m.group(2)};' if m and '(' not in m.group(2) else f'{n} = {s};')
            elif o[0] == 'st':
                p, v = self.place(o[3], SIZE[o[2]])[0], self.open(o[4])
                if v[0] in ('u8', 's8') and SIZE[o[2]] == 1 or v[0] in ('u16', 's16') and SIZE[o[2]] == 2:
                    v = v[1]
                s = self.text(v)
                m = re.match(re.escape(p) + r' ([+\-*&|^]|<<) (.*)$', s)
                out.append(f'{p} {m.group(1)}= {m.group(2)};' if m and ' ' not in m.group(2) else f'{p} = {s};')
            elif o[0] == 'call':
                w = o[6]
                if w in self.value:
                    continue
                s = self.callof(o)
                if w in self.uses:
                    s = f'{self.names[w]} = {s}'
                if o[7] in self.uses:
                    s = (f'{self.names[o[7]]} = {self.text(self.open(o[3][0]), 8)} % {self.text(self.open(o[3][1]), 9)}; ' if (o[4] or '').endswith('_div_f') else f'{self.names[o[7]]}:') + s
                out.append(s + ';')
            elif o[0] == 'raw':
                out.append(re.sub(r'\{(\d+)\}', lambda m: self.text(self.open(o[3][int(m.group(1))])), o[2]) + ';')
        return out

    # ---- structure

    def write(self):
        self.solve()
        self.flags()
        self.inline()
        self.at = {b.key: i for i, b in enumerate(self.order)}
        self.back = {}
        for i, b in enumerate(self.order):
            for t in self.next(b):
                if self.at.get(t, 1 << 30) <= i:
                    self.back[self.at[t]] = max(i, self.back.get(self.at[t], 0))
        self.body = {}
        for b in self.order:
            self.body[b.key] = self.statements(b)
        self.labels = set()
        for _ in range(2):
            lines = tidy(self.region(0, len(self.order), None, None, set()))
        ps = self.params()
        ret = self.sig[1] if self.sig else ''
        extra = [f'{t or ""} {n}'.strip() for _, (n, t) in sorted(ps.items())]
        if not self.sig and self.stack_args:
            extra += [f'a{4 + i}' for i in range(self.stack_args) if 16 + i not in self.params()]
        head = f'== {self.f.addr:08X} {ret + " " if ret else ""}{self.w.nice(self.f.name)}({", ".join(extra)})  [{self.f.size}]'
        return [head] + lines

    def name(self, key):
        self.labels.add(key)
        return f'L{key[0] & 0xFFFFF:05X}' + ('b' if key[1] else '')

    def goto(self, t, follow, loop):
        if t == follow:
            return None
        if loop and t == loop[0]:
            return 'continue;'
        if loop and t == loop[1]:
            return 'break;'
        b = self.blocks[t]
        if b.term[0] == 'ret' and not self.body[t]:
            return self.ret(b)
        return f'goto {self.name(t)};'

    def ret(self, b):
        e = b.term[1] if len(b.term) > 1 else None
        if e is None:
            return 'return;'
        s = self.text(self.open(e))
        if b.term[2]:
            s = f'{self.text(self.open(b.term[2]))}:{s}'
        if self.sig and self.sig[1] == 'bool' and s in '01':
            s = ['false', 'true'][int(s)]
        return f'return {s};'

    def cases(self, i, end, t, follow):
        """(end, [(first block, values)]) when the cases of a switch are the blocks that follow it."""
        at = {}
        for v, x in enumerate(t[2]):
            at.setdefault(self.at[x], []).append(v)
        d = self.at[t[3]]
        first = min(at)
        if first <= i or any(k > end for k in at):
            return None
        far = max([k for k in at if k < end] or [first])
        outs = [self.at[x] for b in self.order[first:far + 1] for x in self.next(b) if self.at[x] > far]
        m = min(max(outs + [d] if d > far else outs), end) if outs or d > far else end
        if any(k > m for k in at) or d <= i:
            return None
        for v in at.pop(m, []) if m not in (None,) else []:
            pass                                    # cases that do nothing
        if d < m:
            at.setdefault(d, []).append(None)
        if not at or min(at) != i + 1:
            return None
        for a in range(i + 1, m):                   # nothing jumps into the middle from outside
            for q in self.order[a].preds:
                if not i <= self.at[q.key] < m:
                    return None
        return m, sorted(at.items())

    def subject(self, e):
        return self.text(self.open(e))

    def region(self, i, end, follow, loop, inside, body=False):
        out = []
        pre = lambda ls: ['  ' + x for x in ls]

        def block(head, ls):
            if len(ls) == 1 and not ls[0].startswith(('if', ' ', 'L', 'do', 'switch')) and len(head) + len(ls[0]) < 150:
                out.append(f'{head} {ls[0]}')
            else:
                out.append(head + ' {')
                out.extend(pre(ls))
                out.append('}')
        while i < end:
            b = self.order[i]
            if b.key in self.labels and i not in inside:
                out.append(self.name(b.key) + ':')
            if i in self.back and i not in inside and self.back[i] < end:
                j = self.back[i]
                after = self.order[j + 1].key if j + 1 < len(self.order) else None
                x = self.region(i, j + 1, None, (b.key, after, j), inside | {i}, True)
                cond = x.pop() if x and x[-1].startswith('while (') else 'while (1);'
                if cond != 'while (1);' and any(re.search(r'\bcontinue;', y) for y in x):   # continue would test the condition
                    x.append(f'if ({flip(cond[7:-2])}) break;')
                    cond = 'while (1);'
                out.append('do {')
                out.extend(pre(x))
                out.append('} ' + cond)
                i = j + 1
                continue
            out += self.body[b.key]
            t = b.term
            nxt = self.order[i + 1].key if i + 1 < len(self.order) else None
            last = i == end - 1
            if t[0] == 'ret':
                s = self.ret(b)
                if not (last and follow is None and loop is None and s == 'return;' and i == len(self.order) - 1):
                    out.append(s)
            elif t[0] == 'go':
                if loop and i == loop[2] and t[1] == loop[0]:
                    if body:
                        out.append('while (1);')
                elif t[1] != nxt or (last and follow is not None and t[1] != follow):
                    s = self.goto(t[1], follow if last else None, loop)
                    if s:
                        out.append(s)
            elif t[0] == 'switch' and self.cases(i, end, t, follow if last else None):
                m, groups = self.cases(i, end, t, follow)
                out.append(f'switch ({self.subject(t[1])}) {{')
                stop = self.order[m].key if m < len(self.order) and (m < end or follow is None) else follow
                for k, (at, vs) in enumerate(groups):
                    nx = groups[k + 1][0] if k + 1 < len(groups) else m
                    x = self.region(at, nx, stop, (loop[0] if loop else None, stop, -1), inside)
                    out.append(' '.join('default:' if v is None else f'case {v}:' for v in vs))
                    out.extend(pre(x))
                    end_ = self.order[nx - 1].term
                    if not (x and re.match(r'(return|goto|break|continue)\b', x[-1])) and not (end_[0] == 'go' and nx < m and end_[1] == self.order[nx].key):
                        out.append('  break;')
                out.append('}')
                i = m
                continue
            elif t[0] == 'switch':
                groups = {}
                for v, x in enumerate(t[2]):
                    groups.setdefault(x, []).append(str(v))
                out.append(f'switch ({self.subject(t[1])}) {{ ' + ' '.join(' '.join(f'case {y}:' for y in v) + f' {self.goto(x, None, None)}' for x, v in groups.items() if x != t[3]) + ' }')
                if t[3] != nxt:
                    out.append(self.goto(t[3], None, loop))
            elif t[0] == 'if':
                _, c, yes, no = t
                st = self.flag_out[b.key]
                if yes == nxt:                                  # run what follows when it holds
                    c, target = c, no
                else:
                    c, target = inverse(c), yes
                    if no != nxt:
                        out.append(f'if ({self.condition(st, inverse(c))}) {self.goto(yes, None, loop)} else {self.goto(no, None, loop)}')
                        i += 1
                        continue
                m = self.at[target]
                if last and follow is not None and nxt != follow:           # what comes next in memory isn't what comes next here
                    a, z = self.goto(yes, follow, loop), self.goto(no, follow, loop)
                    if a:
                        out.append(f'if ({self.condition(st, inverse(c) if yes != nxt else c)}) {a}')
                        if z:
                            out.append(z)
                    elif z:
                        out.append(f'if ({self.condition(st, c if yes != nxt else inverse(c))}) {z}')
                    i += 1
                    continue
                if loop and i == loop[2] and target == loop[0]:
                    if body:
                        out.append(f'while ({self.condition(st, inverse(c))});')
                    else:
                        out.append(f'if ({self.condition(st, c)}) {self.goto(nxt, None, loop)}')
                elif i < m <= end and not (loop and m == end and target == loop[1] and m > loop[2]) and (m < end or follow in (None, target)) or (target == follow and m > i):
                    m = min(m, end)
                    stop, other = m, None
                    q = self.order[m - 1]
                    if q.term[0] == 'go' and m < end and m - 1 > i:
                        u = self.at.get(q.term[1], -1)
                        leaves_ = loop and q.term[1] == loop[1] and end > loop[2]       # the end of what is written here is the loop's
                        if (m < u <= end and not (u == end and leaves_)) or q.term[1] == follow:
                            other = min(u, end) if u > m else end
                    if other:
                        block(f'if ({self.condition(st, c)})', self.region(i + 1, m, q.term[1], loop, inside))
                        block('else', self.region(m, other, q.term[1] if other < end or q.term[1] == follow else follow, loop, inside))
                        i = other
                        continue
                    ls = self.region(i + 1, m, target, loop, inside)
                    n = self.order[m] if m < end else None
                    if ls:
                        block(f'if ({self.condition(st, c)})', ls)
                    if ls and n and not self.body[n.key] and n.key not in self.labels and n.term[0] == 'if' and n.term[1] == inverse(c) and m + 1 < len(self.order) and n.term[2] == self.order[m + 1].key and self.flag_out[n.key] == st:
                        m2 = self.at[n.term[3]]
                        if m < m2 <= end:
                            block('else', self.region(m + 1, m2, n.term[3], loop, inside))
                            m = m2
                    i = m
                    continue
                else:
                    out.append(f'if ({self.condition(st, inverse(c))}) {self.goto(target, None, loop) or "continue;"}')
            i += 1
        return out


def tidy(ls):
    """Shorter: conditions that go through a variable, and loops whose first test is written apart."""
    out, i = [], 0
    while i < len(ls):
        m = re.match(r'( *)if \((.*)\) (\w+) = (0|1|false|true);$', ls[i])
        n = re.match(r'( *)else (\w+) = (0|1|false|true);$', ls[i + 1]) if m and i + 1 < len(ls) else None
        if n and n.group(1) == m.group(1) and n.group(2) == m.group(3) and n.group(3) != m.group(4):
            c, v = m.group(2) if m.group(4) in ('1', 'true') else flip(m.group(2)), m.group(3)
            i += 2
            q = re.match(r'( *)if \(' + v + r' (==|!=) 0\)(.*)$', ls[i]) if i < len(ls) else None
            if q and not any(re.search(rf'\b{v}\b', x) for x in (q.group(3), *ls[i + 1:])):
                ls[i] = f'{q.group(1)}if ({c if q.group(2) == "!=" else flip(c)}){q.group(3)}'
            elif i < len(ls) and ls[i].strip() == f'return {v};':
                ls[i] = f'{m.group(1)}return {c};'
            else:
                out.append(f'{m.group(1)}{v} = {c};')
            continue
        out.append(ls[i])
        i += 1
    ls, i = out, 0
    while i < len(ls):
        m = re.match(r'( *)if \((.*)\) \{$', ls[i])
        if m and i + 1 < len(ls) and ls[i + 1] == m.group(1) + '  do {':
            pad = m.group(1)
            e = next((k for k in range(i + 2, len(ls)) if ls[k].startswith(pad + '  }')), None)
            if e and ls[e] == f'{pad}  }} while ({m.group(2)});' and ls[e + 1] == pad + '}':
                ls[i:e + 2] = [f'{pad}while ({m.group(2)}) {{'] + [x[2:] for x in ls[i + 2:e]] + [pad + '}']
        i += 1
    return ls


def flip(c):
    m = re.fullmatch(r'([^&|?]*?) (==|!=|<|>|<=|>=|<u|>u|<=u|>=u) ([^&|?]*)', c)
    if not m:
        return f'!({c})'
    o = {'==': '!=', '!=': '==', '<': '>=', '>': '<=', '<=': '>', '>=': '<', '<u': '>=u', '>u': '<=u', '<=u': '>u', '>=u': '<u'}[m.group(2)]
    return f'{m.group(1)} {o} {m.group(3)}'


def live(events, needs, resolve):
    """How many of r0-r3 a function reads that its caller set."""
    ins = {k: 0 for k in events}
    change = True
    while change:
        change = False
        for k in sorted(events, reverse=True):
            ev, nxt = events[k]
            v = 0
            for t in nxt:
                v |= ins.get(t, 0)
            for kind, m in reversed(ev):
                if kind == 'u':
                    v |= m
                elif kind == 'd':
                    v &= ~m
                else:
                    v |= (1 << min(4, needs.get(resolve(m), 0))) - 1
            if v != ins[k]:
                ins[k], change = v, True
    return ins[min(events)].bit_length()


def find_needs(world, module):
    """The number of arguments of every function of a module (what is always loaded goes together: it calls each other)."""
    group = ('main', 'itcm', 'arm9b') if module in ('main', 'itcm', 'arm9b') else (module,)
    path = os.path.join(DRAFT, 'needs', group[0] + '.json')
    if os.path.exists(path) and os.path.getmtime(path) > max(os.path.getmtime(os.path.join(ROOT, 'config', 'functions.tsv')), os.path.getmtime(os.path.join(ROOT, 'tools', 'draft.py'))):
        got = json.load(open(path))
        world.dotted |= {(m, a) for m, a in got.pop('...')}
        return {(m, int(a)): n for m, d in got.items() for a, n in d.items()}
    ev, stack, saved, needs = {}, {}, {}, world.needs
    for f in world.game.functions:
        if f.module in group:
            s = world.signature(f)
            fn = Function(world, f)
            ev[(f.module, f.addr)] = fn.events()
            stack[(f.module, f.addr)] = fn.stack_args
            saved[(f.module, f.addr)] = fn.saved_args
            if fn.varargs:
                world.dotted.add((f.module, f.addr))
            if s:
                fn2 = fn.callee(('c', f.addr))[2]
                needs[(f.module, f.addr)] = fn2 if isinstance(fn2, int) else 4
                del ev[(f.module, f.addr)]
    owner = {}

    def resolve(a):
        if a not in owner:
            g = world.function(a, module)
            owner[a] = (g.module, g.addr) if g else None
        return owner[a]
    for _ in range(16):
        n = 0
        for k, e in ev.items():
            v = max(live(e, needs, resolve), saved[k])
            if stack[k]:
                v = 4 + stack[k]
            if v != needs.get(k):
                needs[k] = v
                n += 1
        if not n:
            break
    os.makedirs(os.path.dirname(path), exist_ok=True)
    out = {}
    for (m, a), n in needs.items():
        if m in group:
            out.setdefault(m, {})[a] = n
    with open(f'{path}.{os.getpid()}', 'w') as g:
        json.dump({**out, '...': [k for k in world.dotted if k[0] in group]}, g)
    try:
        os.replace(f'{path}.{os.getpid()}', path)
    except PermissionError:                     # another process has it open: it wrote the same
        os.remove(f'{path}.{os.getpid()}')
    return needs


def world_for(module):
    w = World()
    for m in w.game.modules_for(module):
        w.needs.update(find_needs(w, m))
    return w


def draft(world, module, first, last):
    for f in world.game.functions:
        if f.module == module and first <= f.addr <= last:
            try:
                yield '\n'.join(Function(world, f).write())
            except Exception as x:  # noqa: BLE001
                if '--debug' in sys.argv:
                    raise
                yield f'== {f.addr:08X} {world.nice(f.name)} [{f.size}] no draft: {type(x).__name__} {x}'


def whole(module):
    w = world_for(module)
    text = list(draft(w, module, 0, M32))
    with open(os.path.join(DRAFT, module + '.txt'), 'w', encoding='utf-8', newline='\n') as out:
        out.write('\n'.join(text) + '\n')
    return module, len(text), sum('no draft' in t for t in text)


def main():
    a = [x for x in sys.argv[1:] if x != '--debug']
    if len(a) >= 2 and re.fullmatch('(0x)?[0-9A-Fa-f]{7,8}', a[1]):
        first = int(a[1], 16)
        for t in draft(world_for(a[0]), a[0], first, int(a[2], 16) if len(a) > 2 else first):
            print(t)
    elif a:
        with cf.ProcessPoolExecutor(min(8, len(a))) as pool:
            for r in pool.map(whole, a):
                print(*r)
    else:
        print(__doc__)


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    main()
