"""The pictures between the start and the map, for make.py: the Nintendo logo, the title's logo and copyright line, and the words
of the file select in Deluxe's Mario font.

Deluxe has no Nintendo logo (the Switch shows its own), so that one is drawn from the DS's: a shape of two colors whose edges
are where the DS's many shades say they are. The title's logo is cut from a large picture of it that the player has; without
one it is drawn from the DS's too.
"""
import json
import os
import re
import struct
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, '..', '..', 'decomp', 'tools'), os.path.join(HERE, '..', 'textures'), os.path.join(HERE, '..', 'models')]
import common
import bfres
import crisp
import deluxe
import ground
import ground_things as things
import ndsrom
import nintendo
import rom

S = 8                                   # new pixels to a DS pixel (make.py)
OUTLINE = 32                            # of the title's letters, in the pixels of a logo 2408 wide
LOGO, TILTED, LOGO_COLORS, LOGO_LAYOUT = ('UI_O_menu_title_logo_o_u_ncg.bin', 'd_2d_UI_O_menu_title_logo2_o_u_ncg.bin',
                                          'd_2d_UI_O_menu_title_logo_o_u_ncl.bin', 'UI_O_menu_title_logo_u.bncl')
FILES, FILES_COLORS = 'UI_O_menu_select_o_d_ncg.bin', 'd_2d_UI_O_menu_select_o_d_ncl.bin'
MODES = 'UI_O_menu_title_o_d_ncg.bin'
NEAR = 'd_2d_I_M_tikei_demo_castle_%s.bin'  # what is before the castle: its characters, map and colors
BACK, BACK_COLORS = 'd_2d_UI_O_menu_common_o_d_nce_ncg.bin', 'd_2d_UI_O_menu_common_o_d_ncl.bin'


# ---- What the ROM has ----
class Code:
    """The pictures that are among the game's code (decomp/config/assets.txt says where)."""

    def __init__(self, path):
        self.rom, self.places = ndsrom.Rom(path), {}
        for line in open(common.data('decomp', 'config', 'assets.txt')):
            if line.strip() and line[0] != '#':
                module, at, size, name = line.split()
                self.places[name] = module, int(at, 16), int(size)

    def __getitem__(self, name):
        module, at, size = self.places[name]
        if module == 'main':
            base, image = self.rom.arm9_ram, self.rom.main
        else:
            o, = (o for o in self.rom.overlays if 'ov%03d' % o.id == module)
            base, image = o.ram, o.image
        return image[at - base:at - base + size]


class Font:
    """The font the game writes its messages in (Nitro's: two bits a pixel)."""

    def __init__(self, d):
        self.map, self.widths, p = {}, {}, struct.unpack_from('<H', d, 12)[0]
        for _ in range(struct.unpack_from('<H', d, 14)[0]):
            kind, size = d[p:p + 4], struct.unpack_from('<I', d, p + 4)[0]
            if kind == b'PLGC':
                self.w, self.h, self.size = d[p + 8], d[p + 9], struct.unpack_from('<H', d, p + 10)[0]
                self.glyphs = d[p + 16:p + size]
            elif kind == b'HDWC':
                a, b = struct.unpack_from('<HH', d, p + 8)
                for i in range(b - a + 1):
                    self.widths[a + i] = struct.unpack_from('<bBb', d, p + 16 + 3 * i)
            elif kind == b'PAMC':
                a, b, how = struct.unpack_from('<HHI', d, p + 8)
                q = p + 20
                if how == 0:
                    self.map.update({a + i: struct.unpack_from('<H', d, q)[0] + i for i in range(b - a + 1)})
                elif how == 1:
                    self.map.update({a + i: struct.unpack_from('<H', d, q + 2 * i)[0] for i in range(b - a + 1)})
                else:
                    self.map.update(struct.unpack_from('<HH', d, q + 2 + 4 * i) for i in range(struct.unpack_from('<H', d, q)[0]))
            p += size
        self.map = {c: g for c, g in self.map.items() if g != 0xFFFF}

    def draw(self, text, w=256, h=32, y=8, color=13, px=None):
        """A line in the middle, as FontRenderer draws it: its shadow, 1 pixel lower, twice, and then the letters. (px: into it.)"""
        px = np.zeros((h, w), np.uint8) if px is None else px
        width = sum(self.widths[self.map[ord(c)]][2] + 1 for c in text)
        for dx, dy, light in ((0, 1, 2), (1, 1, 2), (0, 0, 3)):
            x = (w - width + 1) // 2 + dx
            for c in text:
                g = self.map[ord(c)]
                left, _, step = self.widths[g]
                bits = np.unpackbits(np.frombuffer(self.glyphs, np.uint8, self.size, g * self.size)).reshape(-1, 2)
                on = (bits[:self.w * self.h] @ [2, 1] > 0).reshape(self.h, self.w)
                for r, k in zip(*np.nonzero(on)):
                    if k < step and 0 <= x + left + k < w and y + dy + r < h:
                        px[y + dy + r, x + left + k] = color + light - 1
                x += step + 1
        return px


def lines(d, number):
    """The texts of a message file as lines, each with its color: 0 to 2 (FontString::paletteIndices). number: what the game puts
    in place of one."""
    n, size = struct.unpack_from('<HH', d, 0x28)
    texts, out = d.find(b'DAT1') + 8, []
    for i in range(n):
        at, color = texts + struct.unpack_from('<I', d, 0x30 + i * size)[0], 0
        out.append([['', 0]])
        while True:
            c, = struct.unpack_from('<H', d, at)
            if c == 0:
                break
            if c == 0x1A:                       # an escape sequence: its bytes, its group, its tag and its parameter
                length, group, tag, what = struct.unpack_from('<BBHH', d, at + 2)
                if group == 0xFF:
                    color = what
                else:
                    out[-1][-1][0] += number
                at += length
            elif c == 10:
                out[-1].append(['', color])
            else:
                if not out[-1][-1][0]:
                    out[-1][-1][1] = color
                out[-1][-1][0] += chr(c)
            at += 2 if c != 0x1A else 0
    return out


def messages(d):
    """The texts of a message file."""
    n, size = struct.unpack_from('<HH', d, 0x28)
    texts = d[d.find(b'DAT1') + 8:]
    out = []
    for i in range(n):
        at, = struct.unpack_from('<I', d, 0x30 + i * size)
        end = at
        while texts[end:end + 2] != b'\0\0':
            end += 2
        out.append(texts[at:end].decode('utf-16-le'))
    return out


def lists():
    """The sprites of the title's pictures: name -> [(x, y, w, h, tile, palette)]."""
    if getattr(sys, 'frozen', False):
        return json.load(open(common.data('title_sprites.json')))       # (tools/hd/nsmb_hd.spec)
    out = {}
    for name, body in re.findall(r'GXOamAttr\s+TitlePictures::(\w+)Picture\[\] = \{(.*?)\n\};', open(common.data('decomp', 'src', 'Title', 'TitlePictures.cpp')).read(), re.S):
        out[name] = [tuple(int(v, 0) for v in s) for s in
                     re.findall(r'SPRITE\((-?\d+), (-?\d+), SPRITE_(\d+)X(\d+), (\w+), (\w+)', body)]
    return out


# ---- Shapes ----
def flood(room, x, y):
    """What can be reached from a place without leaving the room (a mask): up, down and sideways."""
    out = np.zeros_like(room)
    out[y, x] = room[y, x]
    while True:
        had = np.count_nonzero(out)
        for axis in (1, 0):
            a, r = (out, room) if axis else (out.T, room.T)
            flat, inside = a.ravel(), r.ravel()
            starts = np.pad(inside, (1, 0))[:-1] < inside           # the runs of each row: one that has a place in it is whole
            starts[::r.shape[1]] = inside[::r.shape[1]]
            run = np.cumsum(starts) * inside
            hit = np.zeros(run.max() + 1, bool)
            hit[run[flat]] = True
            hit[0] = False
            a[:] = hit[run].reshape(a.shape)
        if np.count_nonzero(out) == had:
            return out


def grow(mask, r):
    """What is within r pixels of the shape, with a soft edge."""
    n = int(np.ceil(r)) + 1
    out = np.zeros_like(mask)
    wide = np.pad(mask, n)
    for dy in range(-int(r), int(r) + 1):
        w = np.sqrt(r * r - dy * dy)
        rows = wide[n + dy:n + dy + mask.shape[0]]
        best = rows
        whole, reach = int(w), 0
        while reach < whole:                                # (twice as wide each time)
            step = min(reach + 1, whole - reach)
            best = np.maximum(best, np.maximum(np.roll(best, step, 1), np.roll(best, -step, 1)))
            reach += step
        far = np.maximum(np.roll(rows, whole + 1, 1), np.roll(rows, -whole - 1, 1)) * (w - whole)
        out = np.maximum(out, np.maximum(best, far)[:, n:-n])
    return out


def corners(mask, r, straight):
    """The squares that an outline of r pixels has beyond the square corners of a shape (grow() rounds them off)."""
    out = np.zeros_like(mask)

    def run(a):
        """Where the next pixels down are all set, but for the first ones, which a soft corner may lack."""
        n = np.cumsum(np.pad(a, ((1, straight), (0, 0))), 0)
        return n[straight:-1] - n[3:-1 - straight + 3] == straight - 3
    for fy in (1, -1):
        for fx in (1, -1):
            on = (mask > .5)[::fy, ::fx]                    # (its upper left corners)
            side = run(on & ~np.pad(on, ((0, 0), (1, 0)))[:, :-1])
            top = run((on & ~np.pad(on, ((1, 0), (0, 0)))[:-1]).T).T
            here = np.zeros_like(out)
            for y, x in zip(*np.nonzero(side & top)):
                here[max(y - r, 0):y + 1, max(x - r, 0):x + 1] = 1
            out = np.maximum(out, here[::fy, ::fx])
    return out


def polygon(points, w, h, over=4):
    """Its inside, 0 to 1."""
    im = Image.new('L', (w * over, h * over))
    ImageDraw.Draw(im).polygon([(x * over, y * over) for x, y in points], fill=255)
    return np.asarray(im.resize((w, h), Image.BOX), np.float32) / 255


def cross(p, u, q, v):
    """Where two lines meet: through p along u, through q along v."""
    t = ((q[0] - p[0]) * v[1] - (q[1] - p[1]) * v[0]) / (u[0] * v[1] - u[1] * v[0])
    return p + t * u


def burst(inside):
    """The corners of a star with many points, from its picture: the straight lines along its edges, and where they meet."""
    ys, xs = np.nonzero(inside)
    c = np.array([(xs.min() + xs.max()) / 2, (ys.min() + ys.max()) / 2])
    turns = np.linspace(0, 2 * np.pi, 7200, endpoint=False)
    way = np.stack([np.cos(turns), np.sin(turns)], 1)
    r = np.zeros(len(turns))
    far = np.arange(0, max(inside.shape), .5)
    for i, u in enumerate(way):
        x, y = (np.clip((c[k] + far * u[k]).astype(int), 0, inside.shape[1 - k] - 1) for k in (0, 1))
        r[i] = far[np.argmin(inside[y, x])]
    # (its tips and its notches: the farthest and nearest around)
    n, tips = 60, []
    wrap = np.concatenate([r[-n:], r, r[:n]])
    for i in range(len(r)):
        near = wrap[i:i + 2 * n + 1]
        for sign in (1, -1):
            if sign * r[i] == (sign * near).max() and (not tips or i - tips[-1][0] > 12):
                tips.append((i, sign))
    if tips[0][0] + len(r) - tips[-1][0] < 12:              # (the same one at both ends)
        tips.pop()
    tips = [t for k, t in enumerate(tips) if t[1] != tips[k - 1][1]]
    points = [c + r[i] * way[i] for i, _ in tips]
    lines = []
    for k, (i, _) in enumerate(tips):
        j = tips[(k + 1) % len(tips)][0] + (len(r) if k + 1 == len(tips) else 0)
        some = np.arange(i + (j - i) * .2, i + (j - i) * .8).astype(int) % len(r)
        edge = c + r[some, None] * way[some]
        middle = edge.mean(0)
        u = np.linalg.svd(edge - middle)[2][0]
        lines.append((middle, u if u @ (points[(k + 1) % len(points)] - points[k]) > 0 else -u))
    return lines


def around(lines, wider=0.0):
    """The corners of the shape between the lines, each moved out by so many pixels."""
    moved = [(p + wider * np.array([u[1], -u[0]]), u) for p, u in lines]
    return [cross(*moved[k - 1], *moved[k]) for k in range(len(moved))]


# ---- Fitting a large picture to the DS's ----
def place(a, m, w, h):
    """The part of a picture (premultiplied, 0 to 1) that lands in w by h; m takes a place in it to one in the picture."""
    s = max(np.hypot(m[0, 0], m[1, 0]), 1e-6)
    src, k = a, 1
    while s / k > 2:                                        # (halved until a step is a pixel or so)
        src = src[:src.shape[0] // 2 * 2, :src.shape[1] // 2 * 2]
        src = (src[::2, ::2] + src[1::2, ::2] + src[::2, 1::2] + src[1::2, 1::2]) / 4
        k *= 2
    y, x = np.mgrid[:h, :w] + .5
    u, v = ((m[i, 0] * x + m[i, 1] * y + m[i, 2]) / k - .5 for i in (0, 1))
    x0, y0 = np.floor(u).astype(int), np.floor(v).astype(int)
    fx, fy = (u - x0)[..., None], (v - y0)[..., None]

    def at(yy, xx):
        inside = (xx >= 0) & (yy >= 0) & (xx < src.shape[1]) & (yy < src.shape[0])
        return src[np.clip(yy, 0, src.shape[0] - 1), np.clip(xx, 0, src.shape[1] - 1)] * inside[..., None]
    return ((at(y0, x0) * (1 - fx) + at(y0, x0 + 1) * fx) * (1 - fy) + (at(y0 + 1, x0) * (1 - fx) + at(y0 + 1, x0 + 1) * fx) * fy)


def matrix(p):
    """p: scale across and down (picture pixels to a DS pixel), turn, and where the DS's 0, 0 is in the picture."""
    c, s = np.cos(p[2]), np.sin(p[2])
    return np.array([[p[0] * c, p[0] * s, p[3]], [-p[1] * s, p[1] * c, p[4]]])


def fit(a, want, weight, p, steps, over=2):
    """The place (matrix's five numbers) where the picture looks most like the DS's, from near it."""
    def error(p):
        m = matrix(p) @ np.diag([1 / over, 1 / over, 1])
        got = place(a, m, want.shape[1] * over, want.shape[0] * over)
        got = got.reshape(want.shape[0], over, want.shape[1], over, -1).mean((1, 3))
        return float((((got - want) ** 2).sum(-1) * weight).sum())
    p, steps = np.array(p, float), np.array(steps, float)
    k = 1                                                   # (halved once for all: place() would do it every time)
    while p[0] / over / k > 2:
        a = a[:a.shape[0] // 2 * 2, :a.shape[1] // 2 * 2]
        a = (a[::2, ::2] + a[1::2, ::2] + a[::2, 1::2] + a[1::2, 1::2]) / 4
        k *= 2
    scale = np.array([1 / k, 1 / k, 1, 1 / k, 1 / k])
    p, steps = p * scale, steps * scale
    best = error(p)
    for _ in range(60):
        moved = False
        for i in range(5):
            for sign in (1, -1):
                q = p.copy()
                q[i] += sign * steps[i]
                e = error(q)
                if e < best:
                    p, best, moved = q, e, True
                    break
        if not moved:
            steps /= 2
            if steps[3] < p[0] * .02:
                break
    return p / scale, best


def drawn(ds, new_at):
    """A large picture of the title's logo from the DS's small ones (name -> RGBA), for who has none: its letters with sharp edges,
    their outline and what is behind them, and "New" with straight edges. new_at: where that is in the whole one (y, x)."""
    def letters(a, k):
        a = a[..., :3].min(-1) * (a[..., 3] > 0)
        return crisp.channel(np.where(a < 90, 0, a), k, .8) / 255          # (the DS's outline has some lighter colors)

    whole = ds['logo'].astype(np.float32)
    light = whole[..., :3].min(-1) * (whole[..., 3] > 0) / 255
    show = whole[..., 3] / 255
    # Where the two lines are in the whole one; how wide the outline is, and how far it goes to the lower right.
    at, lines = {}, {}
    for name in ('super', 'marioBros'):
        a = ds[name].astype(np.float32)
        ys, xs = np.nonzero(a[..., :3].min(-1) * (a[..., 3] > 0) > 128)
        a = lines[name] = np.pad(a[ys.min():ys.max() + 1, xs.min():xs.max() + 1], ((1, 1), (1, 1), (0, 0)))
        want = a[..., :3].min(-1) / 255
        h, w = want.shape
        at[name] = min(((y, x) for y in range(light.shape[0] - h + 1) for x in range(light.shape[1] - w + 1)),
                       key=lambda p: float(((light[p[0]:p[0] + h, p[1]:p[1] + w] - want) ** 2).sum()))
    k = 3
    small = np.zeros((show.shape[0] * k, show.shape[1] * k), np.float32)
    for name, a in lines.items():
        part = letters(a, k)
        y, x = (v * k for v in at[name])
        small[y:y + part.shape[0], x:x + part.shape[1]] = np.maximum(small[y:y + part.shape[0], x:x + part.shape[1]], part)
    known = np.ones(show.shape, bool)                       # (not "New", nor the TM)
    known[:at['marioBros'][0] + 6, :at['super'][1] - 3] = known[:, at['marioBros'][1] + lines['marioBros'].shape[1] + 12:] = False
    best = None
    for wide in np.arange(2, 4.1, 1 / 3):
        edge = grow(small, wide * k) > .5
        behind = edge.copy()
        for far in range(1, 14 * k):
            behind[far:, far:] |= edge[:-far, :-far]
            e = float((((behind.reshape(show.shape[0], k, -1, k).mean((1, 3)) - show) ** 2) * known).sum())
            if best is None or e < best[0]:
                best = e, wide, far / k
    print('the drawn logo: an outline of %.1f pixels, %.1f to the lower right, off by %.4f' % (best[1], best[2], best[0] / known.sum()))

    k = 12
    h, w = (v * k for v in show.shape)
    white = np.zeros((h, w), np.float32)
    for name, a in lines.items():
        part = letters(a, k)
        y, x = (v * k for v in at[name])
        white[y:y + part.shape[0], x:x + part.shape[1]] = np.maximum(white[y:y + part.shape[0], x:x + part.shape[1]], part)
    r = best[1] * k
    edge = np.maximum(grow(white, r), corners(white, round(r), round(r)))
    black = edge.copy()
    step, far = 1, round(best[2] * k)                       # (twice as far each time)
    done = 0
    while done < far:
        step = min(done + 1, far - done)
        black[step:, step:] = np.maximum(black[step:, step:], black[:-step, :-step].copy())
        done += step
    full = np.pad(black, 1) > .5                            # (nothing shows through between the two lines)
    black = np.where((full | flood(~full, 0, 0))[1:-1, 1:-1], black, 1).astype(np.float32)
    color = np.repeat(white[..., None], 3, -1)

    # "New": the star's edges are straight lines; its white rim is as wide as the DS's.
    a = ds['new'].astype(np.float32)
    big = crisp.enlarge(a, k)
    solid = (big[..., 3] > 128) & (big[..., 0] > 128)       # (yellow or white, without the letters)
    star = burst(~flood(~solid, 0, 0))
    n, m = a.shape[0] * k, a.shape[1] * k
    outline, rim, yellow = (polygon(around(star, v * k), m, n) for v in (1.5, 0, -1.6))
    text = 1 - np.clip(crisp.channel(np.where(a[..., 3] > 0, a[..., 0], 255), k, .8) / 255 * 1.4 - .2, 0, 1)
    fill = a[(a[..., 0] > 200) & (a[..., 2] < 60) & (a[..., 3] > 0)]
    values, counts = np.unique(fill[:, :3], axis=0, return_counts=True)
    fill = values[np.argmax(counts)] / 255
    new = np.repeat(rim[..., None], 3, -1) * (1 - yellow[..., None]) + fill * yellow[..., None]
    new *= 1 - (text * (yellow > .5))[..., None]
    y, x = new_at
    room = max(-y, 0) * k, max(-x, 0) * k
    color, black = np.pad(color, ((room[0], 0), (room[1], 0), (0, 0))), np.pad(black, ((room[0], 0), (room[1], 0)))
    y, x = y * k + room[0], x * k + room[1]
    part = slice(y, y + n), slice(x, x + m)
    color[part] = color[part] * (1 - outline[..., None]) + new
    black[part] = np.maximum(black[part], outline)
    out = np.dstack([color, black]) * 255
    ys, xs = np.nonzero(black > .5)
    return np.clip(out[ys.min():ys.max() + 1, xs.min():xs.max() + 1], 0, 255)


class Title:
    """m: make.Maker."""

    def __init__(self, m, rom_path, logos=()):
        self.m, self.d, self.logos = m, m.d, logos
        self.code, self.lists = Code(rom_path), lists()

    # -- the DS's pictures of several sprites --
    def canvas(self, name, file, step):
        """The DS's picture as RGBA, and where its middle is in it."""
        parts = self.lists[name]
        x0, y0 = min(p[0] for p in parts), min(p[1] for p in parts)
        w, h = max(p[0] + p[2] for p in parts) - x0, max(p[1] + p[3] for p in parts) - y0
        out = np.zeros((h, w, 4), np.uint8)
        for x, y, pw, ph, tile, row in reversed(parts):
            px = self.m.sprite_px(file, tile * step, pw, ph, True)
            color = common.rgb(self.m.palette(LOGO_COLORS if step == 4 else FILES_COLORS, row, 16)[px])
            part = out[y - y0:y - y0 + ph, x - x0:x - x0 + pw]
            part[px > 0] = np.dstack([color, np.full(px.shape, 255)])[px > 0]
        return out, (x0, y0)

    def put(self, name, file, step, whole, colors):
        """whole, a new picture as large as the DS's, in place of its sprites."""
        parts = self.lists[name]
        x0, y0 = min(p[0] for p in parts), min(p[1] for p in parts)
        for x, y, w, h, tile, row in parts:
            px = self.m.sprite_px(file, tile * step, w, h, True)
            if not px.any():
                continue
            at = (y - y0) * S, (x - x0) * S
            self.m.sprite((file, tile * step), (w, h), ((colors, row),), lambda box: [whole[at[0]:at[0] + h * S, at[1]:at[1] + w * S]])

    # -- text in Deluxe's fonts --
    def line(self, text, font, fill, edge_color, height, low=None):
        return line(self.d.font(font), text, fill, edge_color, height, low)

    # -- the start --
    def boot(self):
        """The Nintendo logo: a background of 16 colors, whose characters are made one by one."""
        px = np.frombuffer(rom.unpack(self.code['_ZN9BootScene9logoTilesE']), np.uint8)
        px = np.stack([px & 15, px >> 4], -1).reshape(-1, 8, 8)
        colors = np.frombuffer(self.code['_ZN9BootScene11logoPaletteE'], '<u2') & 0x7FFF
        screen = np.frombuffer(rom.unpack(self.code['_ZN9BootScene10logoScreenE']), '<u2').reshape(-1, 32)[:24]
        whole = np.vstack([np.hstack([px[e & 1023] for e in row]) for row in screen])
        row = int(screen[12, 16] >> 12)
        shades = common.rgb(colors[row * 16:row * 16 + 16]).astype(np.float32)
        red, white = shades[1:][np.argmin(shades[1:, 1])], np.array([255, 255, 255], np.float32)
        cover = np.where(whole > 0, (white[1] - shades[whole][..., 1]) / (white[1] - red[1]), 0)
        ys, xs = np.nonzero(cover > .02)
        x0, y0 = xs.min() - 2, ys.min() - 2
        logo, off = nintendo.draw(cover[y0:y0 + 44, x0:x0 + 162].astype(np.float32), S)
        print('the Nintendo logo: off by %.4f a pixel' % (off / logo.size * S * S))
        new = np.zeros((192 * S, 256 * S), np.float32)
        new[y0 * S:(y0 + 44) * S, x0 * S:(x0 + 162) * S] = logo
        new = np.dstack([red * new[..., None] + white * (1 - new[..., None]), np.full(new.shape, 255)]).astype(np.float32)
        for r, k in np.ndindex(24, 32):
            part = px[screen[r, k] & 1023]
            if (part != part[0, 0]).any():
                self.m.add(int(common.char_keys(part[None])[0]), 1, 8, 8, part, colors[row * 16:row * 16 + 16],
                           [new[r * 64:r * 64 + 64, k * 64:k * 64 + 64]])
        self.m.shown.append((common.rgb(colors[row * 16 + whole[y0:y0 + 44, x0:x0 + 162]]), whole[y0:y0 + 44, x0:x0 + 162] > 0,
                             new[y0 * S:(y0 + 44) * S, x0 * S:(x0 + 162) * S], 'Nintendo'))

    # -- the title --
    def copyright(self):
        ds, _ = self.canvas('copyright', LOGO, 4)
        ys, xs = np.nonzero(ds[..., 3])
        box = xs.min(), ys.min(), xs.max() + 1 - xs.min(), ys.max() + 1 - ys.min()
        line = self.line('\u00a92006 Nintendo', 'MessageFontOutline_42', (0, 0, 0), (250, 250, 250), 97 * 2)
        self.put('copyright', LOGO, 4, self.m.fit(line, ds.shape[1::-1], box, fill=True), LOGO_COLORS)

    def places(self):
        """Where the DS's title has its pictures on the screen, one after the other."""
        return np.frombuffer(self.m.files[LOGO_LAYOUT], '<u2')[4:].reshape(-1, 4)[:, :2] & 0xFFF

    def drawn_logo(self):
        ds = {name: self.canvas(name, LOGO, 4) for name in ('logo', 'new', 'super', 'marioBros')}
        x, y = (self.places()[2] + np.array(ds['new'][1])) - (self.places()[5] + np.array(ds['logo'][1]))
        return Image.fromarray(drawn({name: a for name, (a, _) in ds.items()}, (int(y), int(x))).astype(np.uint8))

    def title_logo(self):
        """From the first of the player's pictures that is the same logo; else from the DS's own."""
        for logo in self.logos:
            try:
                return self.one_logo(logo)
            except (IndexError, ValueError, OSError) as e:
                print('logo: a picture is not used: %s' % e)
        self.one_logo(None)

    def one_logo(self, logo):
        Image.MAX_IMAGE_PIXELS = None
        a = Image.open(logo).convert('RGBA') if logo else self.drawn_logo()
        a = np.asarray(a.resize((2408, round(a.height * 2408 / a.width)), Image.BOX), np.float32) / 255
        h, w = a.shape[:2]
        # Its parts. "New" is what isn't black or white, with the white line around it; the letters are the rest of the white.
        yellow = (a[..., 0] - a[..., 2] > .3) & (a[..., 3] > .5)
        white = a[..., :3].min(-1) * a[..., 3]
        ys, xs = np.nonzero(yellow)
        star = ~flood(~flood((white > .5) | yellow, xs[0], ys[0]), 0, 0)         # (with the letters in it)
        new, spread = self.star(a, star)
        wider = np.pad(star, 4)
        wider = np.max([np.roll(wider, (y, x), (0, 1)) for y in (-4, 0, 4) for x in (-4, 0, 4)], 0)[4:-4, 4:-4]
        letters = np.where(wider, 0, white).astype(np.float32)
        rows = np.nonzero(~(letters[:, w // 2:] > .5).any(1))[0]                # (between the two lines)
        middle = int(np.median(rows[(rows > h * .35) & (rows < h * .6)]))
        upper, lower = letters.copy(), letters.copy()
        upper[middle:] = 0
        lower[:middle] = 0
        lower = self.whole_a(lower)
        a[..., :3] *= a[..., 3:]

        # The whole logo as the DS's has it: where, how large. (The TM is not in the picture; and the sprites leave out the upper
        # part of "New", which the title has as a picture of its own right behind.)
        ds, corner = self.canvas('logo', LOGO, 4)
        want = ds.astype(np.float32) / 255
        want[..., :3] *= want[..., 3:]
        weight = np.ones(ds.shape[:2])
        weight[:, self.lists['logo'][0][0] - corner[0] + 10:] = 0
        ys, xs = np.nonzero(want[..., 3] * weight)
        k = w / (xs.max() + 1 - xs.min())
        weight[:ds.shape[0] * 2 // 5, :ds.shape[1] * 2 // 5] = 0
        p, e = fit(a, want, weight, (k, k, 0, -xs.min() * k, h - (ys.max() + 1) * k), (k * .02, k * .02, .002, k, k))
        print('logo: %.2f x %.2f pixels to one of the DS\'s, turned %.2f degrees, off by %.4f' % (p[0], p[1], np.degrees(p[2]), e / weight.sum()))
        if logo and e > .06 * weight.sum():
            raise ValueError('it is another logo')
        fine = np.diag([1 / S, 1 / S, 1])
        whole = straight(place(a, matrix(p) @ fine, ds.shape[1] * S, ds.shape[0] * S))
        self.trademark(whole, ds)
        self.put('logo', LOGO, 4, whole, LOGO_COLORS)
        spots = self.places()
        at = spots[5] + np.array(corner) + (3, 0)                               # (of the DS's picture on the screen)

        # "New" where the whole logo has it, so that nothing shifts when that takes its place.
        ds, corner = self.canvas('new', LOGO, 4)
        here = spots[2] + np.array(corner) + (3, 0)
        q = matrix(p) @ np.array([[1 / S, 0, here[0] - at[0]], [0, 1 / S, here[1] - at[1]], [0, 0, 1]])
        q[:, 2] += spread
        self.put('new', LOGO, 4, straight(place(new, q, ds.shape[1] * S, ds.shape[0] * S)), LOGO_COLORS)

        # The two lines, upright and tilted, each with an outline as wide as the whole logo's.
        cut = {}
        for line, mask in (('super', upper), ('marioBros', lower)):
            ys, xs = np.nonzero(mask > .1)
            room = OUTLINE + 4
            x0, y0 = xs.min(), ys.min()
            part = np.pad(mask[y0:ys.max() + 1, x0:xs.max() + 1], room)
            cut[line] = part, np.maximum(grow(part, OUTLINE), corners(part, OUTLINE, OUTLINE))
        for name, file in (('super', LOGO), ('marioBros', LOGO), ('superTilted', TILTED), ('marioBrosTilted', TILTED)):
            mask, dark = cut[name.replace('Tilted', '')]
            ds, corner = self.canvas(name, file, 4)
            want = (ds[..., :3].min(-1) * (ds[..., 3] > 0)).astype(np.float32)[..., None] / 255
            ys, xs = np.nonzero(want[..., 0] > .5)
            sy, sx = np.nonzero(mask > .5)
            turn = 0.0
            if 'Tilted' in name:                                                # (how the line's feet climb)
                feet = [(x, ys[xs == x].max()) for x in np.unique(xs)]
                turn = float(np.arctan(np.polyfit(*zip(*feet), 1)[0]))
            m = matrix((p[0], p[1], turn, 0, 0))
            t = np.array([sx.mean(), sy.mean()]) + .5 - m[:, :2] @ (np.array([xs.mean(), ys.mean()]) + .5)
            r, e = fit(mask[..., None].copy(), want, np.ones(ds.shape[:2]), (p[0], p[1], turn, *t), (p[0] * .01, p[1] * .01, .01, p[0], p[1]))
            print('%s: %.2f x %.2f, turned %.2f degrees, off by %.4f' % (name, r[0], r[1], np.degrees(r[2]), e / ds[..., 0].size))
            self.put(name, file, 4, straight(place(np.dstack([mask, mask, mask, dark]), matrix(r) @ fine, ds.shape[1] * S, ds.shape[0] * S)), LOGO_COLORS)

    @staticmethod
    def whole_a(lower):
        """The A of MARIO, into which "New" reaches: a letter that is the same on both sides."""
        ys, _ = np.nonzero(lower > .5)
        row = lower[ys.max() - 60] > .5                                         # (near the feet: M has three, A two)
        edges = np.nonzero(np.diff(row.astype(int)))[0] + 1
        part = lower[:, edges[6]:edges[9]]
        lower = lower.copy()
        lower[:, edges[6]:edges[9]] = np.maximum(part, part[:, ::-1])
        return lower

    @staticmethod
    def star(a, inside):
        """"New" alone, the black line all around it: in a picture that much larger on each side."""
        lines, room = burst(inside), 60
        h, w = inside.shape
        # How wide the line is: where there is nothing behind it.
        ys, xs = np.nonzero(inside)
        part = slice(0, (ys.min() + ys.max()) // 2), slice(0, (xs.min() + xs.max()) // 2)
        wide = min(np.arange(8, 40, .5), key=lambda v: float(((polygon(around(lines, v), w, h, 1) - a[..., 3])[part] ** 2).sum()))
        print('"New": %d corners, a line of %.1f pixels around it' % (len(lines), wide))
        move = lambda points: [p + room for p in points]
        dark = polygon(move(around(lines, wide)), w + 2 * room, h + 2 * room)
        light = polygon(move(around(lines)), w + 2 * room, h + 2 * room)[..., None]
        color = np.pad(np.where(inside[..., None], a[..., :3], 1), ((room, room), (room, room), (0, 0)), constant_values=1)
        return np.dstack([color * light, dark]), room

    def trademark(self, whole, ds):
        """The TM beside the logo."""
        x0 = self.lists['logo'][0][0] - min(p[0] for p in self.lists['logo']) + 8
        ys, xs = np.nonzero(ds[:, x0:, 3] * (ds[:, x0:, :3].max(-1) > 128))
        box = x0 + xs.min(), ys.min(), xs.max() + 1 - xs.min(), ys.max() + 1 - ys.min()
        whole[:, (box[0] - 1) * S:] = 0
        a = self.line('TM', 'MessageFontOutline_42', (0, 0, 0), (255, 255, 255), 97 * 2)
        a = self.m.fit(a, ds.shape[1::-1], box, fill=True)
        whole[:, (box[0] - 1) * S:] = a[:, (box[0] - 1) * S:]

    # -- the windows with texts over a level and the map: the pause menus, the questions --
    def dialogs(self):
        """The game writes them into sprites (TextBox): 224 by 96 pixels for a text, 64 by 16 for each answer."""
        window = [(0, 0, 64, 64), (64, 0, 64, 64), (128, 0, 64, 64), (192, 0, 32, 64),
                  (0, 64, 64, 32), (64, 64, 64, 32), (128, 64, 64, 32), (192, 64, 32, 32)]
        answer = [(0, 0, 32, 16), (32, 0, 32, 16)]
        fonts = [f for _, f in rom.narc('', self.code['_ZN2FS7Archive19messageCommonBinaryE'])]
        font, done = Font(rom.unpack(fonts[3][4:])), set()
        palette = self.m.palette('UI_O_1P_game_in_o_ud_ncl.bin', 0, 16)     # (the map's has the same for texts)
        f = self.d.font('MarioFontOutline_86')
        for file, number in (('course.bmg', '5'), ('game.bmg', '20')):
            for i, text in enumerate(lines(self.m.files[file], number)):
                w, h, parts = (64, 16, answer) if i < 2 else (224, 96, window)
                if str((text, w)) in done or i in (2, 3, 4) or (file, i) == ('course.bmg', 5):      # (the menus' lines, one by one)
                    continue
                done.add(str((text, w)))
                px = np.zeros((h, w), np.uint8)
                for k, (t, color) in enumerate(text):
                    font.draw(t, w, h, k * 19, 11 if color == 2 else 13, px)
                inside = np.zeros((h * S, w * S), bool)         # the sprites that the DS's text is in: there are no others to draw in
                for x, y, pw, ph in parts:
                    inside[y * S:(y + ph) * S, x * S:(x + pw) * S] = px[y:y + ph, x:x + pw].any()
                high = min(15.5, (w - 14) * f.h / max(sum(f.widths[f.map[ord(c)]][2] for c in t) for t, _ in text))
                while True:
                    whole = np.zeros((h * S, w * S, 4), np.float32)
                    for k, (t, color) in enumerate(text):
                        fill = common.rgb(palette[(13 if color == 2 else 15):][:1])[0]
                        a = self.line(t, 'MarioFontOutline_86', fill, (24, 24, 24), high * S)
                        xs = np.nonzero((a[..., 3] > 8).any(0))[0]
                        y, x = round((k * 19 + 8) * S - a.shape[0] / 2), (w * S - (xs.max() + 1 - xs.min())) // 2
                        a = a[max(-y, 0):, xs.min():xs.max() + 1][:h * S - max(y, 0)]
                        y = max(y, 0)
                        to = whole[y:y + a.shape[0], x:x + a.shape[1]]
                        to[:] = np.where(a[..., 3:] >= to[..., 3:], a, to)
                    if not (whole[..., 3] > 8)[~inside].any():
                        break
                    high -= 0.25
                for x, y, pw, ph in parts:
                    part = px[y:y + ph, x:x + pw]
                    if part.any():
                        self.m.add(common.sprite_key(part), 2, pw, ph, part, palette, [whole[y * S:(y + ph) * S, x * S:(x + pw) * S]])
                self.m.shown.append((common.rgb(palette[px]), px > 0, whole, '%s %d' % (file, i)))

    # -- the file select --
    def back(self):
        """The file select's button to the title: Deluxe's arrow for going back on the DS's plate, in the DS's colors (the second
        ones are for the moment it is pressed). The DS has it as three sprites: the arrow, the plate and its shadow."""
        n, over = 32 * S, 4                             # (drawn this much larger, for smooth edges)
        big = n * over
        y, x = np.mgrid[:big, :big].astype(np.float32) / (S * over) + .5 / (S * over)

        def smaller(a):
            return a.reshape((n, over, n, over) + a.shape[2:]).mean((1, 3))

        def plate(x0, y0, x1, y1, r):
            dx, dy = np.abs(x - (x0 + x1) / 2) - (x1 - x0) / 2 + r, np.abs(y - (y0 + y1) / 2) - (y1 - y0) / 2 + r
            return np.hypot(np.maximum(dx, 0), np.maximum(dy, 0)) + np.minimum(np.maximum(dx, dy), 0) <= r

        shape = self.m.d.icon('PaReturnBtn', 'ReturnArrow_00')[..., 3].astype(np.uint8)
        ys, xs = np.nonzero(shape > 127)
        shape = shape[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
        h = 17.4                                        # (the arrow's height without its edge)
        w = h * shape.shape[1] / shape.shape[0]
        size = tuple(int(round(v * S * over)) for v in (w, h))
        arrow = np.zeros((big, big), bool)
        left, top = (int(round((16 - v / 2) * S * over)) for v in (w, h))
        arrow[top:top + size[1], left:left + size[0]] = np.asarray(Image.fromarray(shape).resize(size, Image.LANCZOS)) > 127
        edge = grow(arrow.astype(np.float32), 1.15 * S * over) > .5
        low = int(.8 * S * over)                        # (thicker to the lower right, as the DS's)
        edge[low:, low:] |= edge[:-low, :-low]
        whole, inner = plate(2, 2, 30, 30, 2.2), plate(3, 3, 29, 29, 1.6)
        light = x + y < 32                              # which of the bevel's two sides
        rivets = [(px, py) for px in (6, 26) for py in (6, 26)]
        knob = np.any([np.hypot(x - px, y - py) <= 1.15 for px, py in rivets], 0)
        under = np.any([np.hypot(x - px - .75, y - py - .75) <= 1.2 for px, py in rivets], 0)

        for row in (0, 1):
            colors = common.rgb(self.m.palette(BACK_COLORS, row, 16)).astype(np.float32)

            def painted(parts):
                a, show = np.zeros((big, big, 3), np.float32), np.zeros((big, big), np.float32)
                for mask, color in parts:
                    a[mask], show[mask] = colors[color], 1
                a, show = smaller(a), smaller(show)
                return np.concatenate([a / np.maximum(show, 1e-3)[..., None], show[..., None] * 255], -1)
            for cell, parts in ((0, [(edge, 11), (arrow, 12)]),
                                (16, [(whole & ~light, 13), (whole & light, 15), (inner, 14), (under, 13), (knob, 15)]),
                                (32, [(whole, 1)])):
                self.m.sprite((BACK, cell), (32, 32), ((BACK_COLORS, row),), lambda box: [painted(parts)])

    def near(self):
        """The ground, bushes and fences before the castle: the same as in a level of the first world, but looked up by the character."""
        m, d = self.m, self.m.d
        chars = m.cells(NEAR % 'ncg', False)
        cells = np.frombuffer(m.files[NEAR % 'nsc'], '<u2').reshape(64, 64)
        first = 50                                          # the row that the tallest bush begins in, 6 above the ground's edge
        a = np.zeros((14 * 8 * S, 64 * 8 * S, 4), np.float32)
        tiles = ground.Tiles(d)
        for y in range(4):                                  # (the map's rows are the same four blocks, moved; the last two share characters with the first two)
            for x in range(32):
                n = (x + (0, 0, 3, 2)[y]) % 4
                a[384 + y * 128:512 + y * 128, x * 128:x * 128 + 128] = tiles.tile('1.1-1_1', 0xF3 + n if y == 0 else 0xE2 + n % 2)
        rail = fence(d)
        for x in (*range(29, 37, 4), *range(45, 57, 4)):
            a[3 * 64:6 * 64, x * 64:x * 64 + 256] = rail
        for model, high, wide, x, flip in (('M', 26, 33, 343, False), ('S', 29, 34, 477, True), ('S', 20, 26, 498, False), ('M', 34, 40, 516, False),
                                           ('M', 31, 40, 566, True), ('LL', 46, 72, 540, False)):
            b = things.bush(d, model, high, wide)
            b = b[:, ::-1] if flip else b
            for turn in (0, 512):                           # (the map goes on at its other end)
                things.put(a, b, x - turn, 48)
        for y in range(14):
            for x in range(64):
                e = int(cells[first + y, x])
                px = chars[(e & 0x3FF) - 0xC0]
                if (px == px[0, 0]).all():
                    continue
                part = a[y * 64:y * 64 + 64, x * 64:x * 64 + 64]
                m.add(int(common.char_keys(px[None])[0]), 1, 8, 8, px, m.palette(NEAR % 'ncl', ((e >> 12) - 2) * 16, 256), [part])

    def files(self, message_file):
        # The words, each of one sprite or two (the pictures have every sprite twice, the second for a shadow).
        words = [('World', ((135, 32, 16), (143, 16, 16))), ('New', ((119, 32, 16), (127, 32, 16))), ('File', ((95, 32, 16), (103, 32, 16))),
                 ('Yes', ((147, 32, 16), (155, 16, 16))), ('No', ((170, 32, 16), (178, 16, 16))), ('Copy', ((186, 32, 16), (194, 32, 16))),
                 ('Erase', ((202, 32, 16), (210, 32, 16)))]
        for i in range(8):
            words.append((str(i + 1), tuple(s[4:5] + s[2:4] for s in self.lists['world%d' % (i + 1)][:1])))
        for i in range(3):
            words.append((str(i + 1), tuple(s[4:5] + s[2:4] for s in self.lists['file%d' % (i + 1)] if s[4] not in (95, 103))[:1]))
        for text, parts in words:
            px = np.hstack([self.m.sprite_px(FILES, *part, True) for part in parts])
            ys, xs = np.nonzero(px)
            box = xs.min(), ys.min(), xs.max() + 1 - xs.min(), ys.max() + 1 - ys.min()
            if text == 'World':
                box = 0, box[1], 45, box[3]                         # (its number follows at 48)
            for row in range(13):
                colors = common.rgb(self.m.palette(FILES_COLORS, row, 16)).astype(int)
                edge, fill = colors[1], colors[2]
                low = (255, 176, 0) if fill[2] < 60 else fill * .86
                if text.isdigit():
                    a, room = self.line(text, 'MarioNumberFont', fill, edge, 104 * 2, low), (0, box[1], px.shape[1], box[3])
                else:
                    a, room = self.line(text, 'MarioFontOutline_86', fill, edge, 104 * 2, low), box
                shown = np.nonzero(a[..., 3] > 8)
                ah, aw = (int(v.max() - v.min()) + 1 for v in shown)
                least = min(room[2] / aw, room[3] / ah)
                most = min(px.shape[1] / aw, px.shape[0] / ah)          # (all of it has to stay on the sprites)
                if text.isdigit():                                      # (all as high, as the DS's: narrower where the sprite is)
                    w = min(room[2], room[3] * aw / ah)
                    whole = self.m.fit(a, px.shape[::-1], ((room[2] - w) / 2, room[1], w, room[3]), fill=True)
                else:
                    whole = self.m.fit(a, px.shape[::-1], room, min(1.0 if text in ('File', 'World') else 1.12, most / least))
                x = 0
                for tile, w, h in parts:
                    self.m.sprite((FILES, tile), (w, h), ((FILES_COLORS, row),), lambda box: [whole[:, x * S:(x + w) * S]])
                    x += w
                if row == 0:
                    del self.m.shown[-len(parts):]
                    self.m.shown.append((common.rgb(self.m.palette(FILES_COLORS, 0, 16)[px]), px > 0, whole, text))
                else:
                    del self.m.shown[-len(parts):]
        self.modes()
        # The messages on the bar above: the game writes them, 256 pixels wide, into four sprites.
        fonts = [f for _, f in rom.narc('', self.code['_ZN2FS7Archive19messageCommonBinaryE'])]
        font = Font(rom.unpack(fonts[3][4:]))
        palette = self.m.palette(FILES_COLORS, 0, 16)
        for text in messages(message_file):
            px = font.draw(text)
            a = self.line(text, 'MarioFontOutline_86', (255, 255, 255), (24, 24, 24), 19.5 * S)
            shown = np.nonzero(a[..., 3].any(0))[0]
            a = a[:, shown.min():shown.max() + 1]
            if a.shape[1] > 250 * S:
                a = self.line(text, 'MarioFontOutline_86', (255, 255, 255), (24, 24, 24), 19.5 * S * 250 * S / a.shape[1])
                shown = np.nonzero(a[..., 3].any(0))[0]
                a = a[:, shown.min():shown.max() + 1]
            whole = np.zeros((32 * S, 256 * S, 4), np.float32)
            x, y = (256 * S - a.shape[1]) // 2, int(16 * S - a.shape[0] * .5)
            whole[y:y + a.shape[0], x:x + a.shape[1]] = a
            for i in range(4):
                part = px[:, i * 64:i * 64 + 64]
                if part.any():
                    self.m.add(common.sprite_key(part), 2, 64, 32, part, palette, [whole[:, i * 64 * S:(i + 1) * 64 * S]])
            self.m.shown.append((common.rgb(palette[px]), px > 0, whole, text))


    def modes(self):
        """The two rows below the files: words of the DS's menu before it (its tiles are in rows of 32)."""
        cells = self.m.cells(MODES, True)
        for text, parts in (('Minigames', ((128, 32), (132, 32), (136, 32))), ('Mario Vs. Luigi', ((78, 32), (82, 32), (86, 32), (90, 32), (94, 16)))):
            px = np.hstack([np.vstack([np.hstack(cells[tile + 32 * y:tile + 32 * y + w // 8]) for y in (0, 1)]) for tile, w in parts])
            ys, xs = np.nonzero(px)
            box = xs.min(), ys.min(), xs.max() + 1 - xs.min(), ys.max() + 1 - ys.min()
            for row in range(3):
                palette = self.m.palette(FILES_COLORS, row, 16)
                colors = common.rgb(palette).astype(int)
                edge, fill = colors[1], colors[2]
                a = self.line(text, 'MarioFontOutline_86', fill, edge, 104 * 2, (255, 176, 0) if fill[2] < 60 else fill * .86)
                whole = self.m.fit(a, px.shape[::-1], box)
                x = 0
                for _, w in parts:
                    part = px[:, x:x + w]
                    self.m.add(common.sprite_key(part), 2, w, 16, part, palette, [whole[:, x * S:(x + w) * S]])
                    x += w
                if row == 0:
                    self.m.shown.append((common.rgb(palette[px]), px > 0, whole, text))


def line(f, text, fill, edge_color, height, low=None, gap=0.0, even=False):
    """A line of text: height pixels from one line to the next; as wide as it gets. low: its color at the bottom (even: of the line, as
    Deluxe has it, not of the letters); gap: more room between two letters, in widths of the font's largest."""
    x, parts = f.w // 2, []
    for c in text:
        left, _, step = f.widths[f.map[ord(c)]]
        parts.append((x + left, c))
        x += step + round(gap * f.w)
    light, show = np.zeros((f.h, x + f.w), np.float32), np.zeros((f.h, x + f.w), np.float32)
    for x, c in parts:
        if c != ' ':
            a = f.cell(c)
            for whole, part in zip((light, show), a):
                at = whole[:, x:x + f.w]
                np.maximum(at, part, out=at)
    k = height / f.h
    size = max(round(light.shape[1] * k), 1), max(round(height), 1)
    light, show = (np.asarray(Image.fromarray(a).resize(size, Image.LANCZOS)) for a in (light, show))
    sharp = max(k * 1.6, 1.2)
    light, show = (np.clip((a - .5) * sharp + .5, 0, 1) for a in (light, show))
    fill = np.array(fill, np.float32)
    if low is not None:
        ys = np.nonzero((light > .5).any(1))[0]
        v = np.clip((np.arange(size[1]) - ys.min()) / (ys.max() - ys.min()), 0, 1)[:, None, None] ** 1.3
        if even:
            v = np.linspace(0, 1, size[1])[:, None, None]
        fill = fill * (1 - v) + np.array(low, np.float32) * v
    light = light[..., None]
    return np.dstack([fill * light + np.array(edge_color, np.float32) * (1 - light), show * 255]).astype(np.float32)


def straight(a):
    """From colors weighed by how much shows, 0 to 1, to colors as they are, 0 to 255."""
    out = a.copy()
    out[..., :3] /= np.maximum(out[..., 3:], 1e-3)
    return np.clip(out * 255, 0, 255).astype(np.float32)


def fence(d):
    """Four planks and a rail, 32 x 24 DS pixels, that go on at both ends; of the wood of the doors in Deluxe's castle."""
    k = 4                                                   # (drawn larger, for smooth edges)
    w, h = 32 * S * k, 24 * S * k
    castle = bfres.File(bfres.sarc(bfres.sarc(bfres.yaz0(d.read('Demo/Opening.szs')))['CastleOutside.sarc'])['output.bfres'])
    wood = deluxe.picture(castle.textures['woodPlane_alb'])[..., :3].astype(np.float32)
    wood = np.clip((wood - wood.mean((0, 1))) * 1.5 + np.float32([226, 164, 124]), 0, 255)
    out = np.zeros((h, w, 4), np.float32)
    y, x = np.mgrid[0:h, 0:w].astype(np.float32) / (S * k)

    def plank(left, top, right, bottom, turned, part, light, corner):
        """A board with its corners cut and its edges lit from the upper left."""
        px, py = x, y
        if left < 0:
            px = (x + 4) % 32 - 4
        ends = np.minimum(px - left, right - px), np.minimum(py - top, bottom - py)
        inside = np.minimum(np.minimum(*ends), (ends[0] + py - top) / 1.414 - corner)
        along, across = ((px - left) / 32, (py - top) / 16 + part) if turned else (py / 32 + part, (px - left) / 16 + part)
        a = wood[(along * wood.shape[0]).astype(int) % wood.shape[0], (across * wood.shape[1]).astype(int) % wood.shape[1]]
        lit = np.where(inside < .9, np.where((px - left < right - px) | (py - top < 1.4), 1.22, .62), 1.0)
        near = np.clip(inside / .9, 0, 1)[..., None]
        a = a * light * (lit[..., None] * (1 - near ** 2) + near ** 2)
        a = a * np.clip(.55 + inside / .6, 0, 1)[..., None]
        show = np.clip(inside * S * k / 2, 0, 1)[..., None]
        out[..., :3] = a * show + out[..., :3] * (1 - show)
        out[..., 3:] = show * 255 + out[..., 3:] * (1 - show)
    plank(-9, 9.5, 99, 13.5, True, .1, .72, -9)
    # (the lower thirds of the second and the third are the same character)
    for left, top, right, part, light in ((1.2, 2.2, 8.6, .05, 1.0), (9.4, 1.6, 16.4, .3, .94), (17.4, 2.6, 24.4, .3, .94), (25.2, 4.2, 30.6, .75, .97)):
        plank(left, top, right, 30, False, part, light, 1.5)
    return things.resize(np.clip(out, 0, 255), 32 * S, 24 * S)


def add(m, rom_path, logos=()):
    """m: make.Maker; logos: large pictures that may be the title's logo, transparent around it."""
    t = Title(m, rom_path, logos)
    t.boot()
    t.copyright()
    t.title_logo()
    t.dialogs()
    t.back()
    t.files(m.files['data.bmg'])
    t.near()
