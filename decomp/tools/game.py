"""The game's ARM9 code: modules (main program, autoload blocks, overlays), functions and names.

  game.py update    find the functions again and write config/functions.tsv
  game.py import F  take names and addresses from an NSMB-Code-Reference symbols9.x into config/symbols.txt
"""
import bisect
import glob
import json
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from discover import find_code, sections_from_rom  # noqa: E402
from ndsrom import Rom  # noqa: E402

BUILD = os.path.join(ROOT, 'build')
ROM = next((p for p in (os.path.join(ROOT, 'orig', 'baserom.nds'), os.path.join(ROOT, '..', 'orig', 'baserom.nds'))
            if os.path.exists(p)), 'orig/baserom.nds')
FUNCTIONS = os.path.join(ROOT, 'config', 'functions.tsv')
SYMBOLS = os.path.join(ROOT, 'config', 'symbols.txt')      # names from the modding community's reference
NAMES = os.path.join(ROOT, 'config', 'names')              # names given here, a file for each area
MODULE = {'auto_02043380': 'arm9b'}                        # the autoload block after the main program


class Function:
    __slots__ = ('module', 'addr', 'size', 'thumb', 'names')

    def __init__(self, module, addr, size, thumb):
        self.module, self.addr, self.size, self.thumb, self.names = module, addr, size, thumb, []

    @property
    def name(self):
        if self.names:
            return self.names[0]
        return f'fn_{self.addr:08X}' if not self.module.startswith('ov') else f'fn_{self.module}_{self.addr:08X}'


class Game:
    def __init__(self, functions=True):
        self.rom = Rom(ROM)
        self.sections = {MODULE.get(s.name, s.name): s for s in sections_from_rom(self.rom)}
        self.bss = {MODULE.get(f'auto_{a.ram:08X}', ''): 0 for a in self.rom.autoloads}
        self.overlays = {f'ov{o.id:03d}': o for o in self.rom.overlays}
        self.zeros = {m: [(o.ram + o.size, o.ram + o.size + o.bss)] for m, o in self.overlays.items()}
        self.zeros['main'] = [(self.rom.bss_start, self.rom.bss_end)]
        for a in self.rom.autoloads:
            self.zeros.setdefault(MODULE.get(f'auto_{a.ram:08X}', 'main'), []).append((a.ram + len(a.image), a.ram + len(a.image) + a.bss))
        self.symbols = []           # (module or '', address, name)
        for path in (*sorted(glob.glob(os.path.join(NAMES, '*.txt'))), SYMBOLS):
            if os.path.exists(path):
                for line in open(path, encoding='utf-8'):
                    p = line.split('#')[0].split()
                    if len(p) == 3:
                        self.symbols.append((p[0].replace('-', ''), int(p[1], 16), p[2]))
        self.by_name = {}
        for m, a, n in self.symbols:
            self.by_name.setdefault(n, (m, a))
        self.functions, self.at = [], {}
        if functions:
            for line in open(FUNCTIONS, encoding='utf-8'):
                m, a, size, mode = line.split()
                self.functions.append(Function(m, int(a, 16), int(size), mode == 'T'))
            self.at = {(f.module, f.addr): f for f in self.functions}
            for m, a, n in self.symbols:
                f = self.at.get((m, a & ~1))
                if f:
                    f.names.append(n)
        self.label = {}
        for m, a, n in self.symbols:
            self.label.setdefault((m, a), n)
        self._starts = {}
        for f in self.functions:
            self._starts.setdefault(f.module, []).append(f.addr)

    def owner(self, addr, module=None):
        """The module an address seen from a module's code is in: itself, what is always loaded, or ov000/ov010/ov011."""
        fixed = ['main', 'itcm', 'arm9b']
        order = ([module] if module else []) + fixed + MINIGAMES.get(module, (['ov010'] if module and module > 'ov010' else []) + ['ov000'] + (['ov011'] if module else []))
        for m in order:
            if m in self.sections and self.sections[m].contains(addr):
                return m
        return None

    def stored_by_thumb(self, f):
        """The addresses that a Thumb function stores to."""
        s, held = self.sections[f.module], {}
        code = struct.unpack_from(f'<{f.size // 2}H', s.image, f.addr - s.base)
        for i, w in enumerate(code):
            if w >> 11 == 9:                                            # ldr rd, [pc, #n]
                j = ((f.addr + 2 * i + 4 & ~3) - f.addr) // 2 + (w & 0xFF) * 2
                held[w >> 8 & 7] = code[j] | code[j + 1] << 16 if j + 1 < len(code) else None
            elif w >> 13 == 3 or w >> 12 == 8:                          # with a constant offset
                size = 2 if w >> 12 == 8 else 1 if w >> 12 & 1 else 4
                if w >> 11 & 1:
                    held.pop(w & 7, None)
                elif held.get(w >> 3 & 7):
                    yield held[w >> 3 & 7] + (w >> 6 & 31) * size
            elif w >> 13 == 1:
                held.pop(w >> 8 & 7, None)
            elif w >> 13 in (0, 2):
                held.pop(w & 7, None)
            elif w >> 11 in (0x1D, 0x1F):
                for r in range(4):
                    held.pop(r, None)

    def changed(self):
        """The words of each module's data that code stores to by their address: variables, not constants."""
        path = os.path.join(BUILD, 'variables.json')
        if os.path.exists(path):
            return json.load(open(path))
        found = {}
        for f in self.functions:
            if f.thumb:
                for a in self.stored_by_thumb(f):
                    if self.owner(a, f.module):
                        found.setdefault(self.owner(a, f.module), set()).add(a & ~3)
                continue
            s, held = self.sections[f.module], {}
            code = struct.unpack_from(f'<{f.size // 4}I', s.image, f.addr - s.base)
            for i, w in enumerate(code):
                k, rn, rd, at = w >> 25 & 7, w >> 16 & 15, w >> 12 & 15, f.addr + 4 * i
                if w >> 28 == 15:
                    continue
                if w & 0x0F7F0000 == 0x051F0000:                        # ldr rd, [pc, #n]
                    j = i + 2 + (w & 0xFFF if w >> 23 & 1 else -(w & 0xFFF)) // 4
                    held[rd] = code[j] if 0 <= j < len(code) and not w >> 22 & 1 else None
                    continue
                store = k == 2 and not w >> 20 & 1 or k == 0 and w & 0xF0 == 0xB0 and not w >> 20 & 1 and w >> 22 & 1
                if store and w >> 24 & 1 and held.get(rn):
                    n = w & 0xFFF if k == 2 else (w >> 4 & 0xF0) | w & 15
                    a = held[rn] + (n if w >> 23 & 1 else -n)
                    if self.owner(a, f.module):
                        found.setdefault(self.owner(a, f.module), set()).add(a & ~3)
                elif w & 0x0F000000 == 0x0B000000:
                    for r in (0, 1, 2, 3, 12):
                        held.pop(r, None)
                elif not store and k != 5:
                    held.pop(rd, None)
        found = {m: sorted(a) for m, a in found.items()}
        json.dump(found, open(path, 'w'))
        return found

    def zeroed(self, addr, module):
        """Whether an address is in the zeroed memory after a module that a module's code sees."""
        return any(a <= addr < b for m in self.modules_for(module) for a, b in self.zeros.get(m, ()))

    def function_at(self, module, addr):
        starts = self._starts.get(module, [])
        i = bisect.bisect_right(starts, addr) - 1
        if i >= 0:
            f = self.at[(module, starts[i])]
            if addr < f.addr + f.size:
                return f
        return None

    def name_of(self, addr, module=None):
        """A readable name for an address used by a module's code."""
        m = self.owner(addr, module)
        for key in ((m, addr), (m, addr & ~1), (module, addr), ('', addr)):
            if key in self.label:
                return self.label[key]
        if m:
            f = self.at.get((m, addr & ~1))
            if f:
                return f.name
        return None

    def code(self, f):
        s = self.sections[f.module]
        return s.image[f.addr - s.base:f.addr - s.base + f.size]

    def modules_for(self, module):
        """What is in memory while a module's code runs."""
        base = ['main', 'itcm', 'arm9b']
        if not module.startswith('ov'):
            return base
        out = base[:]
        mine = self.sections[module]
        for m in MINIGAMES.get(module, ['ov000', 'ov010', 'ov011']):         # ov011, the player's body, is there in the title and on the map too
            s = self.sections[m]
            if m != module and (module > m or module in MINIGAMES or m == 'ov011' and module != 'ov000') and (s.end <= mine.base or s.base >= mine.end):
                out.append(m)
        return out + [module]


# The minigames run without the stage's code (ov000, ov010): ov130 is their library, ov127 what the DS ones share.
MINIGAMES = {'ov126': ['ov130'], 'ov127': ['ov130'], 'ov128': ['ov127', 'ov130'], 'ov129': ['ov127', 'ov130'], 'ov130': ['ov127']}


def is_data(name):
    """Whether a C++ name is a variable's or a table's."""
    if name.startswith(('_ZTV', '_ZTI', '_ZTS')):
        return True
    if not name.startswith('_ZN'):
        return False
    i = 3
    while m := re.match(r'\d+', name[i:]):
        i += m.end() + int(m.group())
    return name[i:] == 'E'


def leaves(s, a, end):
    """Whether ARM code at an address gets to a return before an end, and is all instructions until there."""
    if s.u32(a) >> 24 == 0xEA or s.u32(a) & 0xFFFF0000 == 0xE8BD0000:
        return False
    for x in range(a, end, 4):
        w = s.u32(x)
        if w >> 28 == 15 and w >> 25 & 7 != 5 or w == 0 or is_address(w):
            return False
        if w == 0xE12FFF1E or w & 0xFE108000 == 0xE8108000 or w >> 24 == 0xEA:
            return True
    return False


def is_address(w):
    return 0x02000000 <= w < 0x02400000 or 0x01FF8000 <= w < 0x02000000


def body(s, a, end):
    """The end of the ARM function at an address: after its last return and its constants."""
    far = pool = x = a
    while x < end:
        w = s.u32(x)
        if w >> 25 & 7 == 5 and not w >> 24 & 1:
            t = x + 8 + (((w & 0xFFFFFF) ^ 0x800000) - 0x800000) * 4
            far = max(far, t if a <= t < end else a)
        if w & 0x0F7F0000 == 0x051F0000:
            pool = max(pool, x + 8 + (w & 0xFFF if w >> 23 & 1 else 0) + 4)
        leaves = w >> 24 == 0xEA or w & 0xFFFFFFF0 == 0xE12FFF10 or w & 0xFE108000 == 0xE8108000 or w & 0xFFFFF000 == 0xE49DF000
        x += 4
        if leaves and far < x:
            break
    return min(max(x, pool), end)


def n_is_function(name):
    return name.startswith('_Z') and not name.startswith(('_ZTV', '_ZTI', '_ZGV', '_ZZ')) and not is_data(name)


def middle(s, a):
    """Whether the ARM code at an address can't be a function's beginning: it relies on what the code before it did."""
    from armir import decode

    def reads(o):
        k = o[0]
        todo = [e for _, e in o[1]] if k == 'set' else [o[2], o[3]] if k in ('st', 'fl') else [o[1]] if k in ('call', 'jump') else list(o[2]) if k == 'raw' else []
        while todo:
            e = todo.pop()
            if e[0] == 'r':
                yield e[1]
            todo += [x for x in e[1:] if isinstance(x, tuple)]

    def word(x):
        return s.u32(x) if s.contains(x, 4) else None
    have, flags = set(), False
    for x in range(a, min(a + 0x100, s.end - 3), 4):
        cond, ops = decode(word(x), x, word)
        if cond != 'al' and not flags:
            return True
        for o in ops:
            if o[0] == 'sp':
                if o[1] < 0:
                    have |= set(o[2])
                elif o[2] and not have:
                    return True                     # takes registers off the stack that it didn't put there
                continue
            if any(4 <= r <= 11 and r not in have for r in reads(o)):
                return True
            if o[0] == 'set':
                have |= {r for r, _ in o[1]}
            flags |= o[0] == 'fl'
            if o[0] in ('jump', 'ret') and cond == 'al':
                return False
    return False


def runs_on(s, a):
    """Whether the code before an address goes on into it."""
    if s.code.get(a - 4, 1):                            # not ARM code
        return False
    w = s.u32(a - 4)
    if w < 0x03000000:                                  # a small number or an address: data
        return False
    ends = w >> 25 & 7 == 5 and not w >> 24 & 1 or w & 0x0FFFFFF0 == 0x012FFF10 or w & 0x0E108000 == 0x08108000 or \
        w & 0x0C10F000 == 0x0410F000 or w & 0x0C00F000 == 0x0000F000 and w >> 23 & 3 != 2
    return not (ends and w >> 28 == 14) and (w & 0x0F000000 != 0x0B000000 or not entry_like(s, a))


def entry_like(s, a):
    """Whether a function that needs a stack frame could begin here: it makes one before anything else."""
    return s.u32(a) & 0xFFFF0000 in (0xE92D0000, 0xE52D0000) or s.u32(a) & 0xFFFFF000 == 0xE24DD000


def branches(s):
    """Every branch in a module's ARM code: (address, target, whether it is a call, whether it has a condition)."""
    for x, thumb in s.code.items():
        if not thumb and s.contains(x, 4):
            w = s.u32(x)
            if w >> 25 & 7 == 5:
                t = x + 8 + ((w & 0xFFFFFF) - ((w & 0x800000) << 1)) * 4
                if w >> 28 == 15:
                    yield x, t + (w >> 23 & 2), True, False
                else:
                    yield x, t, bool(w >> 24 & 1), w >> 28 != 14


def real_starts(s, order, called, named):
    """The starts of functions among the candidates: pieces of a function go back to it."""
    order = sorted(order)
    sure = {a for a in order if (a in called or a in named and not (s.code.get(a) == 0 and runs_on(s, a))) and (s.code.get(a) or s.u32(a) >> 28 >= 14)}
    order = [a for a in order if a in sure or s.code.get(a) or not (middle(s, a) or runs_on(s, a))]
    jumps = [(x, t, c) for x, t, call, c in branches(s) if not call and s.contains(t, 4)]
    while True:
        drop, have = set(), set(order)
        for x, t, cond in jumps:
            i, j = bisect.bisect_right(order, x) - 1, bisect.bisect_right(order, t) - 1
            if i < 0 or j < 0 or i == j:
                continue
            if t not in have or cond and t not in sure:         # into the middle: one function
                between = order[min(i, j) + 1:max(i, j) + 1]
                if not any(b in sure for b in between):
                    drop |= set(between)
        if not drop:
            return order
        order = [a for a in order if a not in drop]


def update():
    g = Game(functions=False)
    data = {}                       # where a module's data starts at the latest
    code = {(m, a) for m, a, n in g.symbols if n[0] == '_' and not is_data(n)}
    for m, a, n in g.symbols:
        if is_data(n) and (m, a) not in code and m != 'itcm' and not (m in g.overlays and a < g.overlays[m].ram):
            data[m] = min(data.get(m, a), a)
    secs = {MODULE.get(s.name, s.name): s for s in find_code(g.rom)}
    called = {}                     # what the code that can see a module calls in it
    for m, s in secs.items():
        for x, t, call, _ in branches(s):
            if call:
                called.setdefault(g.owner(t, m), set()).add(t & ~1)
    n = 0
    with open(FUNCTIONS, 'w', encoding='utf-8', newline='\n') as out:
        for m, s in secs.items():
            given = set()
            starts = {a: t for a, t in s.entries if a in s.code and not (t and m in g.overlays)}      # overlays have no Thumb code
            for sm, a, nm in g.symbols:
                if sm == m and (a & ~1) in s.code and (a & ~1) not in starts:
                    starts[a & ~1] = s.code[a & ~1]
                elif sm == m and a & 3 == 0 and a not in starts and n_is_function(nm) and s.contains(a, 4) and s.u32(a) >> 28 == 14:
                    starts[a] = 0
                    given.add(a)                # only a pointer leads there: no code was found that does
            used = sorted(set(s.code) | set(s.data))
            first, late = data.get(m, 1 << 32), {}
            if m in g.overlays:             # static initializers are after the constants
                a, b = g.overlays[m].sinit
                late = {s.u32(x): 0 for x in range(a, b, 4) if s.contains(x, 4) and s.u32(x)}
                more = [a for a in late if a >= first]
                while more:
                    a = more.pop()
                    end = min([x for x in starts if x > a] + [s.end])
                    for x in range(a, end, 4):
                        w = s.u32(x)
                        t = x + 8 + ((w & 0xFFFFFF) - ((w & 0x800000) << 1)) * 4
                        if w >> 24 == 0xEB and t >= first and t in starts and t not in late:
                            late[t] = 0
                            more.append(t)
                for a in late:
                    starts.setdefault(a, 0)
            order = sorted(a for a in starts if a < first or a in late)
            if m == 'main':                         # before the entry point: filler, and what the code calls there
                order = [a for a in order if a >= 0x02000800 or a in called.get(m, ())]
            order = [a for a in order if not (a - 4 in starts and s.u32(a - 4) == 0xE92D000F)]    # push {r0-r3}: one with ... or objects
            named = {a & ~1 for sm, a, n in g.symbols if sm == m and not is_data(n)}
            tables = [a for sm, a, n in g.symbols if sm == m and is_data(n)]
            order = real_starts(s, order, called.get(m, set()) | set(late), named)
            for i, a in enumerate(order):
                end = order[i + 1] if i + 1 < len(order) else s.end
                if a < first:
                    end = min(end, first)
                elif i + 1 == len(order):       # the last one ends with its constants
                    x = a
                    while s.u32(x) & 0x0FFF8000 != 0x08BD8000 and s.u32(x) != 0xE12FFF1E and x < end - 4:
                        x += 4
                    pool = [y + 8 + (s.u32(y) & 0xFFF) for y in range(a, x, 4) if s.u32(y) & 0x0F7F0000 == 0x051F0000]
                    end = max([x] + pool) + 4
                end = min([end] + [x for x in tables if a < x < end])
                filled = end
                while filled > a and s.u32(filled - 4) == 0:
                    filled -= 4
                if filled == a:
                    continue
                if end - filled >= 64:                              # filler after the last one
                    end = filled
                if a in given:
                    out.write(f'{m}\t{a:08X}\t{body(s, a, end) - a}\tA\n')
                    n += 1
                    continue
                if a in late and not starts[a]:     # a static initializer: constants may follow it
                    end = min(end, body(s, a, end))
                last = used[bisect.bisect_left(used, end) - 1]
                size = last - a + (4 if last in s.data or not s.code[last] else 2)
                out.write(f'{m}\t{a:08X}\t{min(size, end - a)}\t{"T" if starts[a] else "A"}\n')
                n += 1
    print(f'{n} functions')


def unused():
    """Functions that nothing calls: code after the reachable end of another. They are cut off from it."""
    import draft
    w, extra = draft.World(), {}
    for f in w.game.functions:
        s = w.game.sections[f.module]
        if f.thumb or f.size < 12:
            continue
        at = f.addr
        while at < f.addr + f.size - 4:
            g = Function(f.module, at, f.addr + f.size - at, False)
            try:
                blocks = draft.Function(w, g).order
            except Exception:  # noqa: BLE001
                break
            last = max([b.key[0] for b in blocks] + [a for b in blocks for a, _ in b.ops])
            while s.u32(last) & 0x0FFF8000 != 0x08BD8000 and s.u32(last) & 0x0FFFFFFF != 0x012FFF1E and last < f.addr + f.size - 4 and \
                    s.u32(last) >> 24 != 0xEA and last - 4 >= at and s.u32(last + 4) & 0x0FFFFFF0 in (0x08BD8000, 0x012FFF10):
                last += 4
            pool = [a + 8 + (s.u32(a) & 0xFFF) for a in range(at, last + 4, 4) if s.u32(a) & 0x0FFF0000 == 0x059F0000]
            end = max([last] + [p for p in pool if p < f.addr + f.size]) + 4
            rest = [s.u32(a) for a in range(end, f.addr + f.size - 3, 4)]
            extra.setdefault((f.module, at), end - at)
            if not any(x == 0xE12FFF1E or x & 0xFFFF8000 == 0xE8BD8000 for x in rest) or rest[0] >> 28 != 14 or middle(s, end):
                if at == f.addr:
                    extra.pop((f.module, at))
                break
            at = end
    rows = [[f.module, f.addr, extra.pop((f.module, f.addr), f.size), 'T' if f.thumb else 'A'] for f in w.game.functions]
    rows += [[m, a, n, 'A'] for (m, a), n in extra.items()]
    for m in dict.fromkeys(r[0] for r in rows):                 # code between two functions that only a pointer leads to
        s, mine = w.game.sections[m], sorted(r for r in rows if r[0] == m)
        for r, after in zip(mine, mine[1:]):
            a, end = r[1] + r[2] + 3 & ~3, after[1]
            while r[3] == 'A' and a < end:
                if s.u32(a) >> 28 != 14 or a + 4 < end and middle(s, a) or not leaves(s, a, end):
                    a += 4
                    continue
                to = body(s, a, end)
                rows.append([m, a, to - a, 'A'])
                extra[(m, a)] = to - a
                a = to
    order = {m: i for i, m in enumerate(dict.fromkeys(r[0] for r in rows))}
    with open(FUNCTIONS, 'w', encoding='utf-8', newline='\n') as out:
        for m, a, n, mode in sorted(rows, key=lambda r: (order[r[0]], r[1])):
            out.write(f'{m}\t{a:08X}\t{n}\t{mode}\n')
    print(f'{len(extra)} more that nothing calls')


def take(path):
    g = Game(functions=False)
    section, values, out = 'arm9', {}, {}
    for line in open(path, encoding='utf-8'):
        m = re.match(r'/\* (arm9\w*) \*/', line)
        if m:
            section = m.group(1)
        m = re.match(r'\s*([\w$.]+)\s*=\s*([\w$.]+)\s*(?:\+\s*(\d+))?\s*;', line)
        if not m:
            continue
        name, v = m.group(1), m.group(2)
        addr = int(v, 16) if v.lower().startswith('0x') else values.get(v)
        if addr is None:
            continue
        addr += int(m.group(3) or 0)
        values[name] = addr
        ov = re.match(r'arm9_ov(\d+)', section)
        mod = f'ov{int(ov.group(1)):03d}' if ov else ''
        if mod and not (g.overlays[mod].ram <= addr < g.overlays[mod].ram + g.overlays[mod].size + g.overlays[mod].bss):
            mod = ''
        if not mod:
            mod = g.owner(addr) or ''
            if mod.startswith('ov'):
                mod = mod if section == f'arm9_ov{int(mod[2:])}' else ''
        out.setdefault((mod or '-', addr, name))
    with open(SYMBOLS, 'w', encoding='utf-8', newline='\n') as f:
        f.write('# Names and addresses from the NSMB modding community: github.com/MammaMiaTeam/NSMB-Code-Reference\n')
        for mod, addr, name in sorted(out, key=lambda t: (t[0], t[1])):
            f.write(f'{mod} {addr:08X} {name}\n')
    print(f'{len(out)} names')


if __name__ == '__main__':
    if sys.argv[1:2] == ['update']:
        update()
        unused()
    elif sys.argv[1:2] == ['import']:
        take(sys.argv[2])
    else:
        print(__doc__)
