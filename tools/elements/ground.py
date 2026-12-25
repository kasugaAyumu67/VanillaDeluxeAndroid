"""New Super Mario Bros. U Deluxe's ground, stones and plants in place of the DS game's: for make.py.

The DS's levels are put together from blocks of 16x16, each four characters of its theme's tileset; Deluxe's from tiles of 60x60
pixels, which are as large as one of those blocks. A character is part of many blocks, so whole blocks are replaced (the pack's
looks): THEMES (ground_themes.py) says which tiles of Deluxe's stand for which of a tileset's blocks. A look can be several
blocks wide and high: which part of it is drawn is up to the block's place in the level, so that Deluxe's tiles go on from block
to block as they do there.

A table's line is "blocks: tiles", or "blocks = tiles" with a tile for each block, one after the other.
  blocks   the DS's numbers in its tileset, or names of the theme's NAMES for them: 100-105 316, fill
  tiles    a.00-0F      tiles 00 to 0F of sheet a, beside each other; a.10|13 the same below each other; a.05< mirrored; a.05! dark
           a.04+a.22    the second on the first; a.04%a.22 the first's upper half, the second's lower half
           /            the next row
           -            nothing to see
           NAME[x,y]    a square of a picture that ground_things.py draws; NAME[0-2,1] three beside each other
           ^            first: a ground's upper edge, of tufts of grass (a.00-02 is one of three tiles). Where a tuft has no room
           ~            the row after this is drawn
           _            the row after this, the last one, is for blocks below such an edge: what hangs into them from each tuft
           @ 8x6        the rows before this are repeated to this size, with
           1,2=a.00-02/a.03-05   things of several tiles (rows between slashes) at these places, where they have room
"""
import re

import numpy as np
from PIL import Image

import common
from deluxe import Deluxe

T = 128                                         # new pixels to a block
OWN, ROWS = 0xC0, 2                             # a tileset's characters go after the ones all have, so do its palettes
GOAL = 0x400, 0x280, 6                          # what levels end with (I_S_nohara): its first block, its first character, its row
GLITTER = 3, 64                                 # the row, and how many of its colors, that change by themselves where there is ice


def numbers(text):
    """'100-103 316' as a list."""
    out = []
    for part in text.split():
        a, _, b = part.partition('-')
        out += range(int(a, 16), int(b or a, 16) + 1)
    return out


class Tiles:
    """Deluxe's tiles in the pack's size."""

    def __init__(self, d, things=None):
        self.d, self.things, self.sheets, self.done, self.drawn, self.tones = d, things, {}, {}, {}, {}

    def tile(self, sheet, n, how=''):
        if how:
            if (sheet, n, how) not in self.done:
                a = self.tile(sheet, n)
                a = a[:, ::-1] if '<' in how else a
                self.done[sheet, n, how] = a * np.float32([.5, .5, .56, 1]) if '!' in how else a
            return self.done[sheet, n, how]
        key = sheet, n
        if key not in self.done:
            if sheet not in self.sheets:
                name = 'Pa' + sheet.replace('.', '_', 1)
                self.sheets[sheet] = np.asarray(self.d.tiles(name)[name], np.float32)
            x, y = n % 32 * 64, n // 32 * 64
            a = self.sheets[sheet][y:y + 64, x:x + 64]
            show = a[..., 3:] / 255                     # (the two pixels around a tile are its neighbors')
            parts = np.concatenate([a[..., :3] * show, a[..., 3:]], -1)
            b = np.stack([np.asarray(Image.fromarray(parts[..., c]).resize((T, T), Image.BICUBIC, box=(2, 2, 62, 62))) for c in range(4)], -1)
            b[..., :3] /= np.maximum(b[..., 3:] / 255, 1e-3)
            if sheet in self.tones:
                b[..., :3] = tone(b[..., :3], *self.tones[sheet])
            self.done[key] = np.clip(b, 0, 255)
        return self.done[key]

    def thing(self, name, x, y):
        if name not in self.drawn:
            self.drawn[name] = self.things[name](self.d)
        return self.drawn[name][y * T:(y + 1) * T, x * T:(x + 1) * T].astype(np.float32)


def tone(rgb, color, light, tint=(1, 1, 1)):
    """rgb with that much of its color left, lightened by the exponent light and then tinted."""
    gray = rgb @ np.float32([.299, .587, .114])
    a = np.clip(gray[..., None] + (rgb - gray[..., None]) * color, 0, 255) / 255
    return a ** light * 255 * np.float32(tint)


def on(under, a):
    show, below = a[..., 3:] / 255, under[..., 3:] / 255
    whole = show + below * (1 - show)
    return np.concatenate([(a[..., :3] * show + under[..., :3] * below * (1 - show)) / np.maximum(whole, 1e-6), whole * 255], -1)


def run(tiles, sheets, word):
    """(the pictures of a word, whether they are below each other)."""
    out, down = None, False
    for sign, part in re.findall(r'([+%]?)([^+%]+)', word):
        m = re.fullmatch(r'(\w+)\[(\d+)(?:-(\d+))?,(\d+)\]', part)
        if m:
            cells = [tiles.thing(m[1], x, int(m[4])) for x in range(int(m[2]), int(m[3] or m[2]) + 1)]
        else:
            m = re.fullmatch(r'(\w)\.([0-9A-F]{2})(?:([-|])([0-9A-F]{2}))?([<!]*)', part)
            assert m, word
            a, b = int(m[2], 16), int(m[4] or m[2], 16)
            cells = [tiles.tile(sheets[m[1]], n, m[5]) for n in (range(a, b + 1) if b >= a else range(a, b - 1, -1))]
            down = down or m[3] == '|'
        if out is None:
            out = cells
        elif sign == '+':
            out = [on(c, cells[i % len(cells)]) for i, c in enumerate(out)]
        else:
            out = [np.concatenate([c[:T // 2], cells[i % len(cells)][T // 2:]]) for i, c in enumerate(out)]
    return out, down


class Look:
    """What blocks of the DS's are drawn as: main[y][x] by their place in the level; where the thing that things[y][x] is a part of
    has no room, other[y][x]; under[x] below an upper edge."""

    def __init__(self, tiles, sheets, text):
        text, _, more = text.partition('@')
        more, _, below = more.partition('_')
        text += ' _ ' + below if below else ''
        rows, marks = [[]], ['']
        for word in text.split():
            if word == '^':
                marks[-1] = '^'
            elif word in '/~_':
                rows.append([])
                marks.append(word)
            elif word == '-':
                rows[-1].append([None])
            else:
                cells, down = run(tiles, sheets, word)
                if down:
                    rows[-1].append(cells[:1])
                    rows += [[[c]] for c in cells[1:]]
                    marks += ['/'] * (len(cells) - 1)
                else:
                    rows[-1].append(cells)
        self.top = marks[0] == '^'
        base = [sum(r, []) for r, m in zip(rows, marks) if m in ('', '^', '/')]
        other = [sum(r, []) for r, m in zip(rows, marks) if m == '~'] or base
        under = [sum(r, []) for r, m in zip(rows, marks) if m == '_']
        wide, high = max(len(r) for r in base + other + under), len(base)
        if more:
            size, *places = more.split()
            wide, high = map(int, size.split('x'))
        assert wide <= 16 and high <= 16 and all(wide % len(r) == 0 for r in base + other + under) and high % len(base) == 0, text
        self.wide, self.high = wide, high
        self.main, self.other = ([[g[y % len(g)][x % len(g[y % len(g)])] for x in range(wide)] for y in range(high)] for g in (base, other))
        self.under = [under[0][x % len(under[0])] for x in range(wide)] if under else None
        self.things = [[0] * wide for _ in range(high)]
        if self.top:
            i = x = 0
            while x < wide:
                for r in rows[0]:
                    i += 1
                    for _ in r:
                        self.things[0][x] = i
                        x += 1
        if more:
            for i, place in enumerate(places):
                at, _, what = place.partition('=')
                x, y = map(int, at.split(','))
                for v, words in enumerate(what.split('/')):
                    for u, c in enumerate(run(tiles, sheets, words)[0]):
                        assert not self.things[y + v][x + u], text
                        self.main[y + v][x + u], self.things[y + v][x + u] = c, i + 1

    def part(self, x, y, look):
        """The picture at a place of the level; look(x, y): what the block there is drawn as."""
        if self.under and look(x, y - 1) and look(x, y - 1).top and look(x, y - 1).room(x, y - 1, look):
            return self.under[x % self.wide]
        return (self.main if self.room(x, y, look) else self.other)[y % self.high][x % self.wide]

    def room(self, x, y, look):
        i = self.things[y % self.high][x % self.wide]
        if not i:
            return True
        x0, y0 = x - x % self.wide, y - y % self.high
        for v in range(self.high):
            for u in range(self.wide):
                if self.things[v][u] == i:
                    if look(x0 + u, y0 + v) is not self:
                        return False
                    if self.under and look(x0 + u, y0 + v - 1) and look(x0 + u, y0 + v - 1).top:
                        return False
        return True


def theme(tiles, table):
    """{block: Look} of a theme: one of ground_themes.py's."""
    sheets = dict(s.split('=') for s in table['sheets'].split())
    tiles.done, tiles.tones = {}, {sheets[k]: v for k, v in table.get('tones', {}).items()}
    names, out = table.get('names', {}), {}
    for line in table['blocks'].strip().splitlines():
        line = line.split('#')[0].strip()
        if not line:
            continue
        left, sign, right = re.fullmatch(r'([^:=]*)([:=])(.*)', line).groups()
        which = [n for word in left.split() for n in
                 numbers(word if re.fullmatch(r'[0-9A-F]{3}(-[0-9A-F]{3})?', word) else names[word])]
        if sign == '=':
            words = [w for w in right.split() if w != '/']
            cells = [c for w in words for c in ([w] if w == '-' else singles(w))]
            assert len(cells) == len(which), (line, len(cells), len(which))
            out.update((n, Look(tiles, sheets, c)) for n, c in zip(which, cells) if c != '-')
        else:
            look = Look(tiles, sheets, right)
            out.update((n, look) for n in which)
    return out


def singles(word):
    """The words for each single tile of a word: a.00-02 is a.00, a.01 and a.02."""
    parts = []
    for sign, part in re.findall(r'([+%]?)([^+%]+)', word):
        m = re.fullmatch(r'(\w+)\[(\d+)-(\d+),(\d+)\]', part)
        n = re.fullmatch(r'(\w)\.([0-9A-F]{2})[-|]([0-9A-F]{2})([<!]*)', part)
        if m:
            parts.append([sign + '%s[%d,%s]' % (m[1], x, m[4]) for x in range(int(m[2]), int(m[3]) + 1)])
        elif n:
            a, b = int(n[2], 16), int(n[3], 16)
            parts.append([sign + '%s.%02X%s' % (n[1], i, n[4]) for i in (range(a, b + 1) if b >= a else range(a, b - 1, -1))])
        else:
            parts.append([sign + part])
    return [''.join(p[i % len(p)] for p in parts) for i in range(len(parts[0]))]


# ---- The pack's part ----
def files():
    """What the DS's tilesets are in: {tileset: (panels, characters, colors, conveyors' characters or None)}."""
    import ground_themes
    out = {}
    for name in ground_themes.THEMES:
        own = 'd_2d_%s_tikei_%s' % (name[:3], name[4:]) if name != 'I_M_chika' else 'd_2d_I_M_tikei_chika'
        out[name] = ('d_2d_PA_%s.bin' % name, own + '_ncg.bin', own.replace('_chika', '_cika') + '_ncl.bin' if name == 'I_M_chika' else own + '_ncl.bin',
                     {'I_M_yakata': 'd_2d_TEN_I_yakata_ncg.bin', 'I_M_toride': 'd_2d_TEN_I_toride_ncg.bin'}.get(name))
    return out


def characters(data):
    return np.frombuffer(data[:len(data) // 64 * 64], np.uint8).reshape(-1, 8, 8)


class Out:
    """Looks and pictures of one tileset, numbered from 0."""

    def __init__(self):
        self.pictures, self.looks, self.items, self.known, self.seen, self.keep = [], [], [], {}, {}, []

    def picture(self, a):
        if a is None:
            return -1
        if id(a) not in self.known:
            self.keep.append(a)                                 # (an id is one picture's only as long as it is there)
            b = bleed(a)
            assert b.shape == (T, T, 4)
            raw = b.tobytes()
            if raw not in self.seen:
                self.seen[raw] = len(self.pictures)
                self.pictures.append(b.reshape(2, 64, 2, 64, 4).transpose(0, 2, 1, 3, 4).reshape(-1, 64, 4))
            self.known[id(a)] = self.seen[raw]
        return self.known[id(a)]

    def look(self, k):
        grid = lambda g: [self.picture(a) for r in g for a in r]
        self.looks.append((k.top, k.wide, k.high, grid(k.main), grid(k.other), grid([k.under]) if k.under else [], sum(k.things, [])))
        return len(self.looks) - 1

    def one(self, a):
        """A look of one picture everywhere."""
        n = self.picture(a)
        self.looks.append((False, 1, 1, [n], [n], [], [0]))
        return len(self.looks) - 1

    def block(self, number, entries, chars, palette, look, still):
        """still(row, color numbers): which of a palette's colors stay as they are."""
        numbers, colors = [], []
        for q, e in enumerate(entries):
            e = int(e)
            px = chars[e & 0x3FF]
            if (px == px[0, 0]).all():
                continue
            v = np.unique(px)
            v = v[(v > 0) & still(e >> 12, v)]
            numbers.append(q * 256 + v.astype(np.uint16))
            colors.append(palette[e >> 12, v])
        if not any(chars[int(e) & 0x3FF].any() for e in entries):
            return
        flat = lambda parts: np.concatenate(parts).astype('<u2').tobytes() if parts else b''
        self.items.append((common.block_key(number, entries, chars), flat(numbers), flat(colors), look))


def bleed(a):
    import make
    return make.bleed(a)


def belts(moving):
    """The characters of a conveyor's belt in each of its 8 pictures, {their number: cells of the ones that move}: as
    StageLayout::animateConveyors copies them. The first four are for the slow ones, the others for the fast ones."""
    frames = []
    for f in range(8):
        back, at = 7 - f, {}
        for add, wheels in ((0, 0), (2, 8)):
            for c in (0x115, 0x116, 0x1EC, 0x1ED):
                at[c + add] = f + 0x18
            for c in (0x135, 0x136, 0x1CC, 0x1CD):
                at[c + add] = f + 0x20
            for to, turn in ((0x244, f), (0x248, back)):
                for i, first in enumerate((0x60, 0x70, 0x80, 0x90)):
                    c = to + (i // 2) * 2 + (i % 2) * 0x20 + wheels
                    at[c], at[c + 1] = first + turn * 2, first + turn * 2 + 1
        frames.append({c: moving[v] for c, v in at.items()})
    return frames


def conveyors(out, tiles, panels, chars, palette, moving):
    """The blocks of conveyors, for each picture that the game shows of them. Deluxe's have as many, which go on one by one as well:
    which way and from which one is where they are the most like the game's, for all blocks that turn the same way."""
    frames, blocks = belts(moving), []
    small = lambda a: np.asarray(Image.fromarray(a[..., :3] @ np.float32([.3, .59, .11]) * a[..., 3] / 255).resize((16, 16), Image.BOX))
    new = [[tiles.thing('belt', x, f) for f in range(8)] for x in range(3)]
    light = np.stack([[small(a) for a in r] for r in new])                                  # part, picture, y, x
    for i, entries in enumerate(panels):
        if not all((int(e) & 0x3FF) in frames[0] for e in entries):
            continue
        shown, own = [], []
        for f in frames:
            now = chars.copy()
            for c, px in f.items():
                now[c] = px
            quarters = [flipped(common.rgb(palette[int(e) >> 12][now[int(e) & 0x3FF]]) @ np.float32([.3, .59, .11]) * (now[int(e) & 0x3FF] > 0), int(e))
                        for e in entries]
            shown.append(now)
            own.append(np.concatenate([np.concatenate(quarters[r:r + 2], 1) for r in (0, 2)]))
        far = np.abs(light[:, None] - np.stack(own)[None, :, None]).sum((-1, -2))           # part, the game's picture, the new one
        far = np.stack([[far[:, np.arange(8), (way * np.arange(8) + first) % 8].sum(1) for first in range(8)] for way in (1, -1)])
        way, _, part = np.unravel_index(far.argmin(), far.shape)
        blocks.append((i, entries, shown, way, part, far[way, :, part]))
    looks = {}
    for i, entries, shown, way, part, _ in blocks:
        first = int(sum(b[5] for b in blocks if b[3] == way).argmin())
        for f, now in enumerate(shown):
            which = part, ((1, -1)[way] * f + first) % 8
            if which not in looks:
                looks[which] = out.one(new[which[0]][which[1]])
            out.block(0x100 + i, entries, now, palette, looks[which], lambda row, v: v > 0)
    return blocks


def flipped(px, e):
    px = px[:, ::-1] if e & 0x400 else px
    return px[::-1] if e & 0x800 else px


HERE = {}                                       # what this process has read and drawn already, for its next tileset


def make(job):
    """One tileset's: (pictures, looks, items). job: Deluxe's files, a pack for Dolphin or None, the tileset's name, what is in its own
    (files()), the characters that all tilesets have."""
    import ground_themes
    import ground_things
    romfs, textures, name, (panels, own, colors, moving), common_chars = job
    tiles, out = Tiles(HERE.setdefault('deluxe', None) or Deluxe(romfs, textures), ground_things.THINGS), Out()
    HERE['deluxe'], tiles.drawn = tiles.d, HERE.setdefault('drawn', {})
    panels = np.frombuffer(panels, '<u2').reshape(-1, 4)
    chars = np.zeros((1024, 8, 8), np.uint8)
    chars[:OWN] = characters(common_chars)[:OWN]
    own = characters(own)[:1024 - OWN]
    first, at, row = GOAL if name == 'I_S_nohara' else (0x100, OWN, ROWS)
    chars[at:at + len(own)] = own[:1024 - at]
    palette = np.zeros((16, 256), np.uint16)
    colors = np.frombuffer(colors, '<u2') & 0x7FFF
    colors = colors[:len(colors) // 256 * 256].reshape(-1, 256)
    palette[row:row + len(colors)] = colors
    ice = name in ('I_M_chika', 'I_M_chika3', 'I_M_setsugen', 'I_M_setsugen2')
    still = lambda row, v: v >= GLITTER[1] if ice and row == GLITTER[0] else v > 0
    looks = {}
    for number, look in theme(tiles, ground_themes.THEMES[name]).items():
        if number - first >= len(panels):
            continue
        if id(look) not in looks:
            looks[id(look)] = out.look(look), look
        out.block(number, panels[number - first], chars, palette, looks[id(look)][0], still)
    for number in numbers(ground_themes.LINES.get(name, '')):
        entries = panels[number - first]
        quarters = [flipped(np.concatenate([common.rgb(palette[int(e) >> 12][px]), px[..., None] > 0], -1).astype(np.float32), int(e))
                    for e in entries for px in [chars[int(e) & 0x3FF]]]
        own = np.concatenate([np.concatenate(quarters[r:r + 2], 1) for r in (0, 2)])
        out.block(number, entries, chars, palette, out.one(ground_things.line(own)), still)
    if moving:
        conveyors(out, tiles, panels, chars, palette, characters(moving))
    return name, out.pictures, out.looks, out.items
