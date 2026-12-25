"""What the DS game draws as flat pictures in its 3D scene, from New Super Mario Bros. U Deluxe: for make.py.

Liquids, ropes, vines, spikes, mushroom platforms and their stems, lifts, the castles' moving stones, the bridge, piles and the castle
at a level's end. The DS stretches one small texture over each (decomp/src/Graphics, decomp/src/Actors); its new picture shows the same thing at the
same place, drawn from Deluxe's model of it (a unit is a DS pixel) or put together from its textures and tiles.

A liquid's picture is only its colors: the program moves them (TextureHd in pc/render/gl3d_shaders.h). The upper half is the surface,
32 DS pixels wide and 16 high, the lower one what drifts in it, with a margin of 1/32 above and below that repeats the other end.
"""
import random
import struct

import numpy as np

import common
import deluxe
import effects
import ground_things as things
import nsbmd
from ground import tone

T = 256
LIQUID = 5                                      # the item's loop: pc/render/hdtex.cpp


def pictures(d):
    """Every texture of a file: {name: (parameters, its data, a compressed one's second part, its colors)}. A file has a palette for
    each of its textures, in the same order, or one for all."""
    if d[:4] == b'LZ77':
        d = nsbmd.unpack(d[4:])
    at = d.find(b'TEX0')
    short, long_ = (lambda o: struct.unpack_from('<H', d, o)[0]), (lambda o: struct.unpack_from('<I', d, o)[0])
    names, palettes = nsbmd.dictionary(d, at + short(at + 0x0E)), nsbmd.dictionary(d, at + long_(at + 0x34))
    all_colors = np.frombuffer(d, '<u2', short(at + 0x30) * 4, at + long_(at + 0x38))
    out = {}
    for i, (name, e) in enumerate(names):
        param, = struct.unpack_from('<I', d, e)
        format_, first = param >> 26 & 7, (param & 0xFFFF) * 8
        size = (8 << (param >> 20 & 7)) * (8 << (param >> 23 & 7)) * (0, 8, 2, 4, 8, 2, 8, 16)[format_] // 8
        colors = all_colors[short(palettes[i if len(palettes) == len(names) else 0][1]) * 8 // 2:]
        if format_ == 5:
            a, b = at + long_(at + 0x24) + first, at + long_(at + 0x28) + first // 2
            out[name] = param, d[a:a + size], d[b:b + size // 2], colors
        else:
            a = at + long_(at + 0x14) + first
            out[name] = param, d[a:a + size], b'', colors
    return out


# ---- Drawing ----
def front(d, file, model, box=None, k=16, turn=0.0, tip=0.0, only=None):
    """A model from the front: the part of it in box (left, bottom, right, top; all of it if not given), k pixels a unit."""
    if box is None:
        p = np.concatenate([s.position for s in d.game.model(file).models[model].shapes])
        box = p[:, 0].min(), p[:, 1].min(), p[:, 0].max(), p[:, 1].max()
    w, h = max(int(round((box[2] - box[0]) * k)), 1), max(int(round((box[3] - box[1]) * k)), 1)
    return d.draw(file, model, (w, h), k, ((box[0] + box[2]) / 2, (box[1] + box[3]) / 2, 0), turn, tip, 2, 0.0, only).astype(np.float32)


def sheet(size, parts, pixels=T):
    """A texture's new picture: parts are (picture, left, top, right, bottom in its texels), later ones over earlier ones."""
    out = np.zeros((pixels, pixels, 4), np.float32)
    kx, ky = pixels / size[0], pixels / size[1]
    for a, x0, y0, x1, y1 in parts:
        x0, x1, y0, y1 = (int(round(v)) for v in (x0 * kx, x1 * kx, y0 * ky, y1 * ky))
        a = things.resize(a, x1 - x0, y1 - y0)
        u0, v0, u1, v1 = max(x0, 0), max(y0, 0), min(x1, pixels), min(y1, pixels)
        a = a[v0 - y0:v1 - y0, u0 - x0:u1 - x0]
        b = out[v0:v1, u0:u1]
        p, q = a[..., 3:] / 255, b[..., 3:] / 255
        show = p + q * (1 - p)
        b[..., :3] = (a[..., :3] * p + b[..., :3] * q * (1 - p)) / np.maximum(show, 1e-6)
        b[..., 3:] = show * 255
    return out


def side(*parts):
    return np.concatenate(parts, 1)


def painted(a, order=(0, 1, 2), gain=(1, 1, 1), gray=0.0, extra=None):
    """Its color channels in another order, brighter or darker, grayer; extra: (to, from, how much of it) of one more."""
    out = a.copy()
    c = a[..., list(order)] * np.float32(gain)
    if extra:
        c[..., extra[0]] += a[..., extra[1]] * extra[2]
    light = c @ np.float32([.3, .59, .11])
    out[..., :3] = np.clip(c * (1 - gray) + light[..., None] * gray, 0, 255)
    return out


# ---- Liquids ----
def waves(x, *parts):
    """A line that repeats after 32: (waves in it, height, where it starts) each."""
    return sum(h * np.sin(2 * np.pi * (n * x / 32 + at)) for n, h, at in parts)


def mixed(stops, y):
    """Colors by depth: ((depth, (r, g, b, a)), ...)."""
    at = [s[0] for s in stops]
    return np.stack([np.interp(y, at, [s[1][c] for s in stops]) for c in range(4)], -1).astype(np.float32)


def liquid(surface, drift):
    """surface(x, y): its color at DS pixels; drift: 32 x 16 DS pixels of what is in it."""
    n = 512
    y, x = np.mgrid[0:n // 2, 0:n] / 16 + 1 / 32
    out = np.empty((n, n, 4), np.float32)
    out[:n // 2] = surface(x, y)
    margin = n // 32
    a = things.resize(np.concatenate([drift] * 3), n, 3 * (n // 2 - 2 * margin))
    out[n // 2:] = a[a.shape[0] // 3 - margin:a.shape[0] // 3 * 2 + margin]
    return out


def band(y, edge, soft):
    return np.clip((y - edge) / soft + .5, 0, 1)[..., None]


def twice(a):
    """A texture of 16 x 16 units beside itself, moved up by a part of it so that it doesn't show."""
    return np.concatenate([a, np.roll(a, a.shape[0] * 3 // 7, 0)], 1)


def lava(d):
    def surface(x, y):
        # wmy_objmagma01: white, a yellow line in waves, orange, red
        stops = [(0, (255, 152, 8, 255)), (3, (255, 122, 0, 255)), (6, (255, 78, 0, 255)), (9, (255, 36, 0, 255)), (12, (255, 12, 0, 255)), (16, (255, 6, 0, 255))]
        c = mixed(stops, y)
        top = 1 + waves(x, (2, .35, .1), (3, .3, .45))
        white = top + 1.5 + waves(x, (3, .5, .2), (5, .3, .7))
        yellow = white + 1.3 + waves(x, (4, .55, .55), (7, .25, .1))
        for edge, color in ((yellow, (255, 214, 24)), (white, (255, 250, 224))):
            m = 1 - band(y, edge, .3)
            c[..., :3] = c[..., :3] * (1 - m) + np.float32(color) * m
        c[..., 3] *= band(y, top, .25)[..., 0]
        return c
    a = twice(things.texture(d, 'obj_magma', 'wmy_objmagma02'))
    m = a[..., :1] / 255
    out = np.empty_like(a)
    out[..., :3] = np.float32([255, 70, 0]) * (1 - m) + np.float32([255, 170, 26]) * m
    out[..., 3:] = np.clip(m * 1.35 - .42, 0, 1) * 150
    return liquid(surface, out)


def poison(d):
    def surface(x, y):
        # wmy_objpoison01: white, pink, violet
        a = things.texture(d, 'obj_poisonwater', 'wmy_objpoison01')
        a = things.resize(np.concatenate([a, a], 1), 512, 256)
        a[..., 3] = 232
        top = 1 + waves(x, (2, .3, .3), (3, .25, .8))
        m = 1 - band(y, top + 1.2 + waves(x, (4, .35, .2), (5, .2, .6)), .5)
        a[..., :3] = a[..., :3] * (1 - m) + np.float32([255, 240, 255]) * m
        a[..., 3:] = a[..., 3:] * (1 - m) + 255 * m
        a[..., 3] *= band(y, top, .25)[..., 0]
        return a
    a = twice(things.texture(d, 'obj_poisonwater', 'wmy_objpoison03'))
    m = a[..., :1] / 255
    a[..., :3] = [206, 122, 255]
    a[..., 3:] = m * 130
    return liquid(surface, a)


def water(d):
    def surface(x, y):
        stops = [(0, (190, 236, 252, 236)), (2, (118, 208, 246, 205)), (4.5, (66, 178, 240, 168)), (8, (42, 160, 236, 134)), (12, (32, 152, 234, 104)), (16, (26, 148, 232, 88))]
        c = mixed(stops, y)
        top = 1 + waves(x, (2, .3, .6), (3, .25, .2))
        m = 1 - band(y, top + 1.25 + waves(x, (3, .35, .9), (5, .25, .35)), .5)
        c = c * (1 - m) + np.float32([250, 255, 255, 244]) * m
        c[..., 3] *= band(y, top, .25)[..., 0]
        return c
    a = things.texture(d, 'obj_waterhalf', 'WaterHalf01')
    a = twice(a)
    m = np.clip(a[..., :1] / 255 * 1.5, 0, 1)
    a[..., :3] = [196, 240, 255]
    a[..., 3:] = m * 120
    return liquid(surface, a)


def still_water(d):
    """The surface of the water that hangs in the air."""
    y = (np.mgrid[0:T, 0:T][0] + .5) / 16
    return mixed([(0, (246, 255, 255, 255)), (1.2, (214, 252, 255, 255)), (2.2, (124, 238, 255, 255)), (4.5, (56, 214, 255, 255)), (7.5, (41, 189, 255, 255)), (16, (41, 189, 255, 255))], y)


# ---- Ropes, vines, spikes ----
def rope(d):
    """obj_tsuru, one of its turns; the DS's is 8 x 8 and goes on along x."""
    p = d.game.model('obj_tsuru').models['obj_tsuru'].shapes[0].position
    a = front(d, 'obj_tsuru', 'obj_tsuru', (-420, -50, -220, 50), 3)
    line = a[..., :3].sum(-1) * (a[..., 3] > 128)
    n = line.shape[1]
    cost = [np.abs(line[:, 8:8 + n // 2 - 8] - line[:, 8 + s:8 + s + n // 2 - 8]).mean() for s in range(60, n // 2)]
    turn = 60 + int(np.argmin(cost))
    piece = a[:, 8:8 + turn]
    ys = np.nonzero((piece[..., 3] > 128).any(1))[0]
    piece = piece[ys[0]:ys[-1] + 1]
    piece[..., :3] = tone(piece[..., :3], .5, .62, (1.02, .95, .82))
    count = max(1, round(piece.shape[0] / piece.shape[1]))
    return sheet((8, 8), [(np.concatenate([piece] * count, 1), 0, .25, 8, 7.75)])


def spikes(turns):
    return lambda d: things.resize(np.rot90(things.cones(2, .96), turns), T, T)


def leaf(d, angle, long, wide):
    a = things.resize(things.seen(np.where(np.arange(128)[:, None, None] >= 0, things.texture(d, 'obj_sea_wakame', 'obj_wakame_tex'), 0)), wide * 16, long * 16)
    v, u = np.mgrid[-1:1:a.shape[0] * 1j, -1:1:a.shape[1] * 1j]
    a[..., 3] = 255 * np.clip((np.clip(1 - np.abs(v) ** 1.7, 0, 1) ** .7 - np.abs(u)) * a.shape[1] / 3, 0, 1)
    a[..., :3] = a[..., 1:2] * np.float32((.42, 1.12, .2))
    return things.turned(np.clip(a, 0, 255), angle)


def vine(end):
    """The climbing vine goes along x. Its strands are obj_tsuru's; its lowest piece has leaves."""
    def make(d):
        a = rope(d)[8:-8]
        gray = a[..., :3].mean(-1, keepdims=True)
        a = a.copy()
        a[..., :3] = np.clip(gray / 190 * np.float32((62, 178, 26)) - np.clip(120 - gray, 0, 60) * .35, 0, 255)
        if end == 'top':
            v, u = np.mgrid[-1:1:a.shape[0] * 1j, 0:32:a.shape[1] * 1j]
            a[..., 3] *= np.clip((28 - 9 * v ** 2 - u) * 2, 0, 1)
        middle = 32 if end == 'bottom' else 16
        parts = [(a, 0, middle - 9.5, 32, middle + 9.5)]
        if end == 'bottom':
            for angle, x, y, w, h in ((24, 9, 12, 13, 26), (-14, 22, 10, 13, 25), (200, 17, 53, 13, 25), (150, 6, 48, 11, 20)):
                b = leaf(d, angle, h, w)
                parts.insert(0, (b, x - b.shape[1] / 32, y - b.shape[0] / 32, x + b.shape[1] / 32, y + b.shape[0] / 32))
        return sheet((32, 64 if end == 'bottom' else 32), parts, 512)
    return make


def cloud(part):
    """lift_han_sky's small one, again and again: it goes on along x."""
    def make(d):
        a = things.seen(front(d, 'lift_han_sky', 'lift_han_sky_S'))
        a[..., :3] = np.clip(a[..., :3] * 1.06 + [4, 8, 12], 0, 255)
        far = a.copy()
        far[..., :3] *= [.8, .9, .97]
        if part == 'middle':
            floor = np.full((64, 256, 4), 255, np.float32)
            floor[..., 3] *= np.clip(np.linspace(3, 0, 64), 0, 1)[:, None]
            return sheet((32, 32), [(far, -2, 5, 34, 30)] + [(a, x - 18, .5, x + 18, 23) for x in (0, 32)] + [(floor, 0, .5, 32, 10)], 512)
        x = 16 if part == 'left' else 0
        return sheet((16, 32), [(a, x - 15, .5, x + 15, 25)], 512)
    return make


def snow(part):
    """Snow that lies on something: an even strip, and its rounded ends."""
    def make(d):
        w, h = (64, 16) if part == 'middle' else (16, 32)
        y, x = np.mgrid[0:512, 0:512] * np.float32((h / 512, w / 512))[:, None, None]
        if part == 'middle':
            depth = y - .6
        else:
            x = 16 - x if part == 'left' else x         # (how far out)
            upper, lower = 11 - np.hypot(np.maximum(x - 2, 0), (y - 9.5) * 1.12), 10 - np.hypot(np.maximum(x - 1, 0), y - 21.5)
            depth = np.log(np.exp(upper * 1.5) + np.exp(lower * 1.5)) / 1.5
        shade = np.clip(depth / 2.6, 0, 1)[..., None]
        rgb = np.float32((168, 196, 250)) * (1 - shade) + np.float32((250, 253, 255)) * shade
        return np.concatenate([rgb, 255 * np.clip(depth * 512 / max(w, h) + .5, 0, 1)[..., None]], -1)
    return make


def quicksand(frame, top):
    """The desert's ground, going down."""
    def make(d):
        soft = things.resize(things.cell(d, 'Pa1_2-1_1', 5), T, T // 2)
        for axis in (0, 1):
            ramp = np.clip(np.abs(np.linspace(-1, 1, soft.shape[axis])) * 2 - 1, 0, 1)
            ramp = ramp.reshape((-1, 1, 1) if axis == 0 else (1, -1, 1)) * .5
            soft = soft * (1 - ramp) + np.flip(soft, axis) * ramp
        soft = np.roll(np.concatenate([soft, soft]), frame * T // 8, 0)     # (it goes two of the DS's pixels a picture)
        soft[..., :3] = np.clip(soft[..., :3] * np.float32((1.2, 1.28, 1.35)), 0, 255)
        if top:
            v = (np.arange(T) / T)[:, None, None]
            soft[..., :3] = np.clip(soft[..., :3] * (1 + .32 * np.clip(1 - v / .16, 0, 1)), 0, 255)
        return soft
    return make


# ---- The net ----
def net(part):
    """lift_zen_kanaami's: its colors come from what is around it, which isn't drawn here."""
    def make(d):
        a = front(d, 'lift_zen_kanaami', 'lift_zen_kanaami_' + part, (-8, -8, 8, 8))
        frame = np.clip((a[..., 0] - 40) / 40, 0, 1)
        solid = [frame if n else a[..., 3] / 255 for n in (0, 1)]
        light = []
        for m in solid:
            m = np.pad(m, 16, 'edge')
            for _ in range(2):
                m = (np.roll(m, 3, 0) + np.roll(m, -3, 0) + m) / 3
                m = (np.roll(m, 3, 1) + np.roll(m, -3, 1) + m) / 3
            light.append((np.roll(m, -5, 0) - np.roll(m, 5, 0))[16:-16, 16:-16])
        wire, steel = 122 + 96 * light[0], 176 + 92 * light[1]
        gray = wire * (1 - frame) + steel * frame
        a[..., :3] = np.clip(gray[..., None] * [.97, .99, 1.05], 0, 255)
        return a
    return make


def flip_net(d):
    """The part of it that turns, 192 x 64, on an axle."""
    parts = []
    tiles = {n: net(n)(d) for n in (a + b for a in 'LMR' for b in '123')}
    for y in range(4):
        for x in range(12):
            n = 'LMR'[(x > 0) + (x == 11)] + '123'[(y > 0) + (y == 3)]
            parts.append((tiles[n], x * 16, y * 16, x * 16 + 16, y * 16 + 16))
    bar = tube(64, 512, (205, 210, 222))
    head = things.seen(front(d, 'bolt', 'bolt', (-17, -1, 17, 17)))
    parts.append((bar, 93, 0, 99, 64))
    parts += [(head, 89, y - 3, 103, y + 4) for y in (20, 44)]
    return sheet((256, 64), parts, 1024)


def small_net(d):
    """The one that turns with the player, 24 x 24, on its axle."""
    parts = [(net(n)(d), 4 + 12 * x, 4 + 12 * y, 16 + 12 * x, 16 + 12 * y) for n, x, y in (('L1', 0, 0), ('R1', 1, 0), ('L3', 0, 1), ('R3', 1, 1))]
    bar = tube(64, 512, (205, 210, 222))
    head = front(d, 'bolt', 'bolt', (-17, -17, 17, 17), tip=90)
    return sheet((32, 32), parts + [(bar, 14, 0, 18, 32), (bar, 12, 0, 20, 3), (bar, 12, 29, 20, 32), (head, 10, 10, 22, 22)], 512)


def ring(d):
    y, x = np.abs(np.mgrid[-16:16:512j, -16:16:512j])
    out = np.maximum(x, y)
    a = np.zeros((512, 512, 4), np.float32)
    a[..., :3] = (176 + 60 * np.clip(1 - np.abs(out - 15) / 1.1, 0, 1))[..., None] * np.float32((.97, .99, 1.05))
    a[..., 3] = 255 * (out > 14)
    return np.clip(a, 0, 255)


# ---- Things that stand or hang ----
def bumped(part):
    """mario_brothers_yuka, 8 pixels high."""
    return fitted((16, 16), piece('mario_brothers_yuka', 'mario_brothers_yuka', {'L': (-24, .5, -8, 15.5), 'M': (-8, .5, 8, 15.5), 'R': (8, .5, 24, 15.5)}[part]),
                  {'L': (3, 0, 16, 9), 'M': (0, 0, 16, 9), 'R': (0, 0, 13, 9)}[part])


def bricks(d):
    """Four rows of six, and what their other sides look like."""
    a = d.tiles('Pa0_jyotyu')['block_anime_L']
    a = a[:a.shape[1]].astype(np.float32)
    side_ = np.full((8, 8, 4), 255, np.float32)
    side_[..., :3] = (92, 36, 14)
    return sheet((128, 64), [(a, x * 16, y * 16, x * 16 + 16, y * 16 + 16) for x in range(6) for y in range(4)] + [(side_, 96, 0, 128, 64)], 1024)


def jungle(d):
    """The plants before the poison: 256 x 64, going on along x."""
    out = things.canvas(16, 4)
    def all_(f, x, *more):
        for at in (x - 256, x, x + 256):
            if -40 < at < 296:
                f(d, out, *more[:1], at, *more[1:])
    for i in range(16):
        all_(things.grass, 16 * i + 5, 1 + i * 2 % 5, 66, 33 + i * 7 % 5)
    out[..., :3] *= [.42, .62, .5]
    for x, color, size, lean in ((30, 2, 24, -8), (58, 3, 17, 10), (122, 1, 19, 6), (160, 2, 26, 8), (206, 3, 18, -12), (240, 1, 16, 4)):
        all_(things.flower, x, color, 66, size, lean, color == 1)
    for i in range(20):
        all_(things.grass, 12.8 * i + 3, 1 + i * 3 % 5, 67, 21 + i * 5 % 6)
    return sheet((256, 64), [(out, 0, 0, 256, 64)], 1024)


# ---- Mushrooms ----
def cap(file, models, box, *look):
    """Pieces of a mushroom's cap beside each other, the parts in box of each (bottom, top)."""
    def make(d):
        parts = []
        for m in models:
            p = np.concatenate([s.position for s in d.game.model(file).models[m].shapes])
            x0, x1 = (round(v / 8) * 8 for v in (p[:, 0].min(), p[:, 0].max()))
            parts.append(front(d, file, m, (x0, box[0], x1, box[1])))
        return painted(side(*parts), *look)
    return make


def tube(w, h, color, light=.28, turned=False):
    """A stem: lit from its left (or its top) side."""
    a = np.empty((h, w, 4), np.float32)
    u = np.linspace(-1, 1, h if turned else w)
    shade = .56 + .5 * np.sqrt(np.clip(1 - (u + light) ** 2 / 1.7, 0, 1)) - .16 * np.clip((np.abs(u) - .9) / .1, 0, 1)
    shade = shade[:, None, None] if turned else shade[None, :, None]
    a[..., :3] = np.clip(np.float32(color) * shade, 0, 255)
    a[..., 3] = 255
    return a


def stem(size, across, color, shadow, flat=False, start=0, collar=None, pixels=T, stripes=None):
    """A stem in a texture of size (w, h): from across[0] to across[1] of its width, shaded by the cap over its first texels; flat: it
    lies, its cap at the left. collar: (color, from, to) of what holds the cap."""
    def make(d):
        w, h = (size[1], size[0]) if flat else size
        k = pixels // max(size)
        n, m = (across[1] - across[0]) * k, h * k
        a = tube(n, m, color)
        y = (np.mgrid[0:m, 0:n][0] + .5) / k
        x = (np.mgrid[0:m, 0:n][1] + .5) / k
        if stripes:
            turn, other = stripes
            on = np.clip(np.sin(2 * np.pi * (y / turn + x / turn * .5)) * 6 + .5, 0, 1)[..., None]
            b = tube(n, m, other)
            a = a * (1 - on) + b * on
        u = np.abs(np.linspace(-1, 1, n))
        edge = shadow - 1.6 * u ** 2
        a[..., :3] *= (.6 + .4 * np.clip((y - edge) / 1.2 + .5, 0, 1))[..., None]
        out = np.zeros((h * k, w * k, 4), np.float32)
        out[:, across[0] * k:across[0] * k + n] = a
        if collar:
            c, y0, y1, wide = collar
            x0, x1 = int((across[0] - wide) * k), int((across[1] + wide) * k)
            b = tube(x1 - x0, int((y1 - y0) * k), c)
            out[int(y0 * k):int(y0 * k) + b.shape[0], x0:x1] = b
        if flat:
            out = np.rot90(out, 1)[::-1]
        return sheet(size, [(out, 0, 0, *size)], pixels)
    return make


CREAM, PINK, BLUE = (250, 232, 158), (236, 190, 208), (150, 200, 250)


# ---- Lifts ----
def piece(file, model, box, look=None):
    def make(d):
        a = front(d, file, model, box)
        return look(a) if look else a
    return make


def fitted(size, make, rect, pixels=T):
    return lambda d: sheet(size, [(make(d), *rect)], pixels)


def arrow_lift(way=None, lit=False):
    """The lift that goes where the arrow on it points."""
    def make(d):
        a = front(d, 'lift_han_wood', 'lift_han_wood_M', (-8, -8, 8, 8))
        parts = [(a, 0, 0, 16, 16)]
        if way:
            p = front(d, 'block_arrow', 'block_arrow', (-10.5, -10.5, 10.5, 10.5), 24)
            r, g, b = p[..., 0], p[..., 1], p[..., 2]
            show = np.clip((np.minimum(r, g) - b * .9 - 12) / 26, 0, 1)
            light = np.clip(p[..., :3] @ np.float32([.3, .59, .11]) / 118, .35, 1.25)[..., None]
            p[..., :3] = np.clip(np.float32((255, 255, 255) if lit else (214, 18, 18)) * light, 0, 255)
            p[..., 3] = show * 255
            p = np.rot90(p, {'R': 0, 'U': 1, 'L': 2, 'D': 3}[way])
            dark = p.copy()
            dark[..., :3] = [96, 52, 12]
            for dx, dy in ((-.5, 0), (.5, 0), (0, -.5), (0, .5), (.35, .35), (-.35, .35), (.35, -.35), (-.35, -.35)):
                parts.append((dark, 2 + dx, 2.4 + dy, 14 + dx, 14.4 + dy))
            parts.append((p, 2, 2.4, 14, 14.4))
        return sheet((16, 16), parts)
    return make


def brown(a):
    return painted(a, (0, 1, 2), (.9, .72, .95), .12)


def wheel_lift(part):
    def make(d):
        a = front(d, 'boss_koopaJr_move_asiba', 'boss_koopaJr_move_asiba', (-16, -8, 16, 8))
        n = a.shape[1]
        a = {'L': a[:, :n // 2], 'R': a[:, n // 2:], 'M': a[:, n * 13 // 32:n * 19 // 32]}[part]
        a = a.copy()
        a[..., :3] = np.clip(tone(a[..., :3], 1.05, .62, (1.05, .98, .85)), 0, 255)
        return sheet((16, 16), [(a, 0, 0, 16, 16)])
    return make


def metal(d, part, r):
    """lift_zen_toride_iron: its light comes from a picture of what is around it, which isn't drawn here."""
    d.draw('lift_zen_toride_iron', 'lift_zen_toride_' + part, (8, 8), .1, (0, 0, 0))
    for p in d.cache['model', 'lift_zen_toride_iron', 'lift_zen_toride_' + part]:
        p[4][..., 3] = 255
    a = front(d, 'lift_zen_toride_iron', 'lift_zen_toride_' + part, (-r, -r, r, r), 17)
    a[..., :3] = tone(a[..., :3], .6, .42)
    return a


def bridge(part):
    """The bridge that folds up: its bolted end, its planks, its other end."""
    def make(d):
        if part == 'L':
            a = metal(d, 'L1', 8.5)
            return sheet((16, 16), [(a, 0, 0, 16, 16)])
        a = front(d, 'lift_han_hikousen', 'lift_han_hikousen_M', (-8, -8, 8, 0))
        a[..., :3] = tone(a[..., :3], 1, .62, (1, .95, .5))
        light = np.interp(np.arange(a.shape[0]) / a.shape[0], [0, .06, .14, .3, .75, 1], [.8, 1.1, 1.45, 1.15, .85, .5])
        a[..., :3] = np.clip(a[..., :3] * light[:, None, None], 0, 255)
        parts = [(a, 0, 0, 16, 16)]
        for x in (0, 8):
            line = tube(8, 64, (92, 58, 10))
            parts.append((line, x - .35, 0, x + .35, 16))
        if part == 'R':
            b = metal(d, 'R2', 8)
            parts.append((b, 8, 0, 16, 16))
        return sheet((16, 16), parts)
    return make


def pole(d):
    """noboribou_obake: its slanted stripes, yellow and white; 14 of 16 pixels wide."""
    y, x = np.mgrid[0:T, 0:T] / 16 + 1 / 32
    w = tube(T * 14 // 16, T, (255, 255, 255))
    x, y = x[:, :w.shape[1]], y[:, :w.shape[1]]
    u = x - 7
    bend = np.arcsin(np.clip(u / 7, -1, 1)) / np.pi * 8
    on = np.clip(np.sin(2 * np.pi * (y + bend) / 16) * 14 + .5, 0, 1)[..., None]
    c = np.float32([255, 214, 20]) * on + np.float32([250, 250, 246]) * (1 - on)
    w[..., :3] = np.clip(w[..., :3] / 255 * c * 1.06, 0, 255)
    return sheet((16, 16), [(w, 1, 0, 15, 16)])


def pile(d):
    """lift_maruta, upright, in the DS's red; its texture is 16 x 64 and its upper end the broken one."""
    a = np.rot90(front(d, 'lift_maruta', 'lift_maruta', (-153.1, -34.6, 153.4, 34.6), 4), -1)
    a = a[:int(a.shape[0] * .9)]
    a[..., :3] = np.clip(tone(a[..., :3], .9, 1.05, (1.1, .74, .82)), 0, 255)
    return sheet((16, 64), [(a, 0, 0, 16, 64)], 1024)


# ---- Stones ----
def castle(part):
    """The castles' moving stones: Deluxe's castle in the color its tiles have here; the DS shows half of the upper and lower ones."""
    def make(d):
        a = np.concatenate([np.concatenate([things.cell(d, 'Pa1_3-23_1', n) for n in r], 1) for r in ((0xA7, 0xA8), (0xA9, 0xAA))])
        a[..., :3] = tone(a[..., :3], .5, .72)             # (as CASTLE in ground_themes.py)
        n = a.shape[0]
        half, mid = n // 2, slice(n // 2 - n // 8, n // 2 + n // 8)
        q = n // 4
        cut = {'A': a[:q, :half], 'B': a[:q, mid], 'C': a[:q, half:], 'D': a[mid, :half], 'E': a[mid, mid], 'F': a[mid, half:],
               'G': a[-q:, :half], 'H': a[-q:, mid], 'I': a[-q:, half:]}[part]
        return sheet((16, 16), [(cut, 0, 8 if part in 'ABC' else 0, 16, 8 if part in 'GHI' else 16)])
    return make


def sand(top):
    """The desert's ground that swells."""
    def make(d):
        return things.resize(things.cell(d, 'Pa1_2-1_1', 0x15 if top else 5), T, T)
    return make


def goal_part(x, y):
    n = things.T
    return lambda d: things.resize(things.goal(d)[y * n:y * n + n, x * n:x * n + n], T, T)


# ---- Flames, bubbles, flowers, and what is on the world map ----
def effect(d, name):
    if 'effects' not in d.cache:
        d.cache['effects'] = effects.Effects(d)
    return d.cache['effects'](name)


def fireball(step):
    """A step of its turning, a quarter each."""
    return lambda d: sheet((16, 16), [(np.rot90(effect(d, 'rp_fireballcore00'), -step), -.4, .8, 14.8, 16)])


def flame(d, old):
    a = effect(d, 'rp_blurtex01')
    hot = a[..., 0] / 255
    for axis in (0, 1) * 5:                             # (hottest where it is thickest)
        hot = np.pad(hot, 1)[1:-1, 1:-1] * .5 + np.pad(hot, ((2, 0), (0, 0)) if axis == 0 else ((0, 0), (2, 0)))[:hot.shape[0], :hot.shape[1]] * .25 + \
            np.pad(hot, ((0, 2), (0, 0)) if axis == 0 else ((0, 0), (0, 2)))[-hot.shape[0]:, -hot.shape[1]:] * .25
    hot = np.clip(hot * 1.15, 0, 1)
    stops = [0, .3, .55, .8, 1]
    for c, colors in enumerate(((236, 255, 255, 255, 255), (20, 60, 140, 232, 255), (0, 0, 10, 70, 190))):
        a[..., c] = np.interp(hot, stops, colors)
    a[..., 3] = np.clip(a[..., 3] * 2, 0, 255)
    return effects.put(a, old)


def drop(d, old):
    return effects.put(effect(d, 'rp_waterdrop_ia00'), old)


def splash(d, old):
    """Three jets of water: the DS's shape, with the white rim and the soft light of Deluxe's splashes."""
    y, x = (np.mgrid[0:512, 0:512] + .5) / 8
    top = np.full(512, 99.0)
    for cx, high, wide, tall in ((11.6, 9.6, 11.4, 15), (32.5, 2.4, 15.6, 17), (55.4, 16.8, 8.7, 11)):
        u = (x[0] - cx) / wide
        top = np.where(np.abs(u) < 1, np.minimum(top, high + tall * (1 - np.sqrt(np.clip(1 - u * u, 0, 1)))), top)
    deep = y - np.minimum(top, 40)
    streak = 1.6 * np.sin(x * 1.9 + np.sin(x * .7) * 2) + .9 * np.sin(x * 4.3 + 1)
    out = np.stack([np.interp(deep + streak * np.clip(deep / 9, 0, 1), (0, 3.2, 7, 14, 24, 34), c) for c in
                    ((255, 255, 214, 142, 84, 52), (255, 255, 243, 218, 192, 170), (255, 255, 250, 236, 220, 206))] + [np.zeros((512, 512))], -1)
    solid = np.where((np.arange(64) > 24)[:, None] | (old[..., 3] > 200), old[..., 3], old[..., 3].max(0))
    for _ in range(6):                                  # (it shows less further down, in steps like its colors)
        solid = np.pad(solid, ((1, 1), (0, 0)), 'edge')
        solid = solid[:-2] * .25 + solid[1:-1] * .5 + solid[2:] * .25
    low = things.resize(np.dstack([np.repeat(solid[..., None], 3, -1), np.full((64, 64), 255.0)]), 512, 512)[..., 0]
    out[..., 3] = np.clip(deep * 8 / 1.5, 0, 1) * low
    return out


def flowers(color):
    return lambda d: things.resize(things.flowers(color)(d), T, T)


def point(dark, middle, bright, arrow=False):
    """A level on the map: a ball in a yellow ring."""
    def make(d):
        y, x = (np.mgrid[0:T, 0:T] + .5) / 4 - 32
        r = np.hypot(x, y)
        ball = np.clip(1.05 - np.hypot(x + 7, y + 10) / 32, 0, 1)
        color = np.stack([np.interp(ball, (0, .45, 1), v) for v in zip(dark, middle, bright)], -1)
        side = np.clip(.5 - (x * .35 + y * .9) / 31 * .5, 0, 1)
        bend = np.sin(np.clip((r - 23.6) / 7.4, 0, 1) * np.pi)
        ring = np.stack([np.interp(side * .55 + bend * .45, (0, .5, 1), v) for v in ((132, 226, 255), (128, 226, 255), (0, 0, 96))], -1)
        on = np.clip((r - 23.6) * 4 + .5, 0, 1)[..., None]
        color = color * (1 - on) + ring * on
        color *= 1 - .45 * np.clip(1 - np.abs(r - 23.6) / 1.1, 0, 1)[..., None]
        if arrow:
            body = np.minimum(np.minimum(x + 15, 6 - x), 6.5 - np.abs(y - .3 * 0))
            head = np.minimum(x - 5, (18.5 - x) * .72 - np.abs(y) * .72)
            inside = np.maximum(body, head)
            red = np.stack([np.interp(x + y * .6, (-16, 14), v) for v in ((255, 226), (150, 40), (120, 10))], -1)
            rim = np.clip((inside + 1.4) * 4 + .5, 0, 1)[..., None]
            show = np.clip(inside * 4 + .5, 0, 1)[..., None]
            color = color * (1 - rim) + np.float32([92, 14, 8]) * rim
            color = color * (1 - show) + red * show
        return np.concatenate([np.clip(color, 0, 255), np.clip((31 - r) * 4 + .5, 0, 1)[..., None] * 255], -1).astype(np.float32)
    return make


def planks(w, h, color, rows):
    """Wood: boards on top of each other with their grain."""
    chance = random.Random(3)                           # (numpy's isn't in the maker that players get)
    grain = np.zeros((h, w), np.float32)
    for wide, high, much in ((w // 2, 5, 1.), (w // 4, 2, .7), (w // 7, 1, .4)):
        a = np.float32([[chance.random() for _ in range(w // wide + 3)] for _ in range(h // high + 3)]) * 255
        a = np.dstack([a] * 3 + [np.full_like(a, 255)])
        grain += (things.resize(a, w + 2 * wide, h + 2 * high)[high:high + h, wide:wide + w, 0] / 255 - .5) * much
    y = np.mgrid[0:h, 0:w][0] * rows / h % 1
    light = 1 + grain * .34 - .4 * np.clip(1 - np.minimum(y, 1 - y) * h / rows / 3, 0, 1) + .12 * np.clip(1 - np.abs(y - .1) * 12, 0, 1)
    return np.concatenate([np.clip(np.float32(color) * light[..., None], 0, 255), np.full((h, w, 1), 255)], -1).astype(np.float32)


def letters(d, text, high, top, low, edge, wide=0):
    """Mario's letters: top and low its colors, edge that of the line around them."""
    font, parts = d.font('MarioFontSolid_86'), []
    for c in text:
        show = font.glyph(c)[1]
        a = np.repeat(np.pad(show, 8)[..., None] * 255, 4, -1)
        parts.append(a)
    tall = max(p.shape[0] for p in parts)
    a = np.concatenate([np.pad(p, ((tall - p.shape[0], 0), (0, 0), (0, 0))) for p in parts], 1)
    a = things.resize(a, a.shape[1] * high / tall, high)[..., 3] / 255
    around = a.copy()
    for r in (.5, 1.):
        for i in range(16):
            around = np.maximum(around, np.roll(a, (int(round(r * high * .055 * np.sin(i * np.pi / 8))), int(round(r * high * .055 * np.cos(i * np.pi / 8)))), (0, 1)))
    v = np.linspace(0, 1, a.shape[0])[:, None, None]
    color = np.float32(edge) * (1 - a[..., None]) + (np.float32(top) * (1 - v) + np.float32(low) * v) * a[..., None]
    return np.concatenate([color, around[..., None] * 255], -1).astype(np.float32)


def shadow(a):
    return np.concatenate([a[..., :3] * 0, a[..., 3:] * .55], -1)


def price(d):
    """What a way on the map costs: five star coins."""
    coin = things.seen(d.draw('star_coin', 'star_coinA', (512, 512), 14, (0, 0, 0)).astype(np.float32))
    five = things.seen(letters(d, '5', 160, (255, 246, 90), (236, 176, 10), (110, 60, 0)))
    parts = [(planks(512, 512, (150, 92, 22), 3), 0, 0, 64, 32)]
    for a, box in ((coin, (3, 2, 31, 30)), (five, (36, 4, 52, 28))):
        parts += [(shadow(a), box[0] + 1.2, box[1] + 1.4, box[2] + 1.2, box[3] + 1.4), (a, *box)]
    return sheet((64, 32), parts, 512)


def signpost(*worlds):
    """Where the cannons at Peach's side shoot to: "W3" and an arrow, "W4" and one."""
    def make(d):
        parts = [(planks(512, 512, (158, 126, 88), 4), 0, 0, 64, 64)]
        y, x = (np.mgrid[0:120, 0:140] + .5) / 10
        inside = np.maximum(np.minimum(np.minimum(x - .6, 7.4 - x), 3 - np.abs(y - 6)), np.minimum(x - 6.2, (13.4 - x) * .7 - np.abs(y - 6) * .7))
        arrow = np.concatenate([np.full((120, 140, 3), 255), np.clip(inside * 10 + .5, 0, 1)[..., None] * 255], -1).astype(np.float32)
        for i, n in enumerate(worlds):
            top = 3.5 + 32 * i
            word = things.seen(letters(d, 'W%d' % n, 200, (255, 40, 44), (214, 12, 20), (255, 255, 255)))
            for a, box in ((word, (3.5, top, 49, top + 25)), (arrow, (51, top + 6.5, 63, top + 17.5))):
                parts += [(shadow(a), box[0] + 1, box[1] + 1.2, box[2] + 1, box[3] + 1.2), (a, *box)]
        return sheet((64, 64), parts, 512)
    return make


# ---- The table: {file: {texture: its new picture}} ----
def table():
    out = {
        'yogan_texanim1': {None: lava}, 'suimen_texanim1': {None: water}, 'doku_texanim1': {None: poison},
        'ef_water': {None: splash},
        'I_mizu': {'I_mizu_suimen': still_water, 'I_mizu_ue': still_water},
        'rope': {None: rope},
        'W_tuta': {'tutaA_04': vine('bottom'), 'tutaB_04': vine('middle'), 'tutaC_04': vine('top')},
        'I_kumo': {'I_kumo': cloud('middle'), 'I_kumo_hidari': cloud('left'), 'I_kumo_migi': cloud('right')},
        'I_yuki_yuka': {'I_yuki_yuka': snow('middle'), 'I_yuki_yuka_l': snow('left'), 'I_yuki_yuka_r': snow('right')},
        **{'I_ryusa_%d' % (i + 1): {None: quicksand(i, False)} for i in range(4)},
        **{'I_ryusa_ue%d' % (i + 1): {None: quicksand(i, True)} for i in range(4)},
        **{'wire_netting%d' % (i + 1): {None: net(n)} for i, n in enumerate(('M2', 'L1', 'M1', 'M1', 'M1', 'R1', 'L2', 'R2', 'L2', 'R2', 'L2', 'R2', 'L3', 'M3', 'M3', 'M3', 'R3'))},
        'I_kaiten_ami': {None: flip_net}, 'rope_end': {'rope_end_b': lambda d: things.resize(things.seen(front(d, 'bolt', 'bolt', (-17, -17, 17, 17), tip=90)), T, T)}, 'I_waku_s': {None: small_net}, 'I_kurowaku': {None: ring},
        'I_m_yuka': {None: bumped('M')}, 'I_m_yuka_hidari': {None: bumped('L')}, 'I_m_yuka_migi': {None: bumped('R')},
        'puyo_lift': {None: bricks},
        'obj_lift_block': {None: fitted((16, 16), piece('lift_zen_kaitenita', 'lift_zen_kaitenita_D', None), (0, 0, 16, 16))},
        'W_junglekusa': {None: jungle},
        'I_TEST_toge_l': {None: spikes(1)}, 'I_TEST_toge_r': {None: spikes(3)}, 'I_TEST_togeshita': {None: spikes(2)}, 'I_TEST_togeue': {None: spikes(0)},
        'z_lift': {'z_lift_' + p: castle(p) for p in 'ABCDEFGHI'},
        'I_suna': {'I_suna': sand(False), 'I_suna2': sand(True)},
        'n_lift': {'s_n_lift_L': fitted((16, 16), piece('lift_han_wood', 'lift_han_wood_L', (-9, -8, 8, 8)), (0, 0, 16, 16)),
                   's_n_lift_M': fitted((16, 16), piece('lift_han_wood', 'lift_han_wood_M', (-8, -8, 8, 8)), (0, 0, 16, 16)),
                   's_n_lift_R': fitted((16, 16), piece('lift_han_wood', 'lift_han_wood_R', (-8, -8, 9, 8)), (0, 0, 16, 16))},
        'kuruma_lift': {'kuruma_lift_L': fitted((16, 16), piece('lift_han_wood', 'lift_han_wood_L', (-9, -8, 8, 8), brown), (0, 0, 16, 16)),
                        'kuruma_lift_M': fitted((16, 16), piece('lift_han_wood', 'lift_han_wood_M', (-8, -8, 8, 8), brown), (0, 0, 16, 16)),
                        'kuruma_lift_R': fitted((16, 16), piece('lift_han_wood', 'lift_han_wood_R', (-8, -8, 9, 8), brown), (0, 0, 16, 16))},
        'wheel_lift': {'wheel_lift_' + p: wheel_lift(p) for p in 'LMR'},
        'd_bridge': {'d_bridge_' + p: bridge(p) for p in 'LMR'},
        'b_lift': {'b_lift': arrow_lift(), **{'b_lift_%s_%s' % (w, s): arrow_lift(w, s == 'on') for w in 'DLRU' for s in ('on', 'off')}},
        'W_bou': {'bouA_02': pole, 'bouB_02': pole},
        'w_pile': {None: pile},
        'firebar1': {'m2i_firebar1.%d' % (i + 1): fireball(i) for i in range(4)},
        'keronpa_body': {None: flame}, 'bubble': {None: drop},
        's_hana1': {None: flowers(3)}, 's_hana2': {None: flowers(1)},
        'map_point': {'point_c5.1': point((4, 40, 104), (10, 104, 190), (150, 216, 255)), 'point_c5.2': point((92, 0, 0), (204, 24, 12), (255, 150, 90)),
                      'point_c5.3': point((8, 8, 8), (44, 44, 44), (150, 150, 150)), 'point_c5.4': point((8, 8, 8), (44, 44, 44), (150, 150, 150), True),
                      'point_c5.5': point((118, 0, 0), (218, 34, 14), (255, 170, 96)), 'point_c5.6': point((140, 0, 0), (232, 52, 26), (255, 186, 110)),
                      'point_c5.7': point((160, 0, 0), (246, 70, 40), (255, 206, 126))},
        'map_dragon': {None: price}, 'w3_sign': {None: signpost(3, 4)}, 'w6_sign': {None: signpost(6, 7)},
        # Mushrooms: 24 pixels high, or 16
        'I_kinoko_ashiba': {None: fitted((64, 32), cap('obj_kinoko', ('obj_kinoko_L', 'obj_kinoko_M'), (-16, 16)), (0, 0, 64, 24), 1024)},
        'I_kinoko_ashiba2': {None: fitted((64, 32), cap('obj_kinoko', ('obj_kinoko_L', 'obj_kinoko_M'), (-16, 16), (1, 0, 2), (.62, .92, .5)), (0, 0, 64, 24), 1024)},
        'I_kinoko_ashib_s': {None: fitted((64, 32), cap('obj_kinoko', ('obj_kinoko_L', 'obj_kinoko_M'), (-16, 16), (2, 1, 0), (.9, .95, 1), 0.0, (0, 0, .56)), (0, 0, 64, 24), 1024)},
        'I_kinoko_ashib_t': {None: fitted((128, 32), cap('lift_kinoko_sora', ('lift_kinoko_sora_A_L',) + ('lift_kinoko_sora_A_M',) * 2 + ('lift_kinoko_sora_A_R',), (-8, 8)), (0, 0, 96, 24), 1024)},
        'I_kinoko_ashib_u': {None: fitted((32, 32), cap('obj_kinoko', ('obj_kinoko_s_L', 'obj_kinoko_s_M'), (-8, 8), (0, 1, 2), (1.15, .62, .5)), (0, 0, 32, 24), 512)},
        'I_kinoko_ashib2u': {None: fitted((32, 32), cap('obj_kinoko', ('obj_kinoko_s_L', 'obj_kinoko_s_M'), (-8, 8), (0, 1, 2), (1.12, 1.12, .8)), (0, 0, 32, 24), 512)},
        'I_kinoko_ashib3u': {None: fitted((32, 32), cap('obj_kinoko', ('obj_kinoko_s_L', 'obj_kinoko_s_M'), (-8, 8), (2, 0, 2), (1, .95, .7)), (0, 0, 32, 24), 512)},
        'I_kinoko_ashib_y': {None: fitted((32, 16), cap('lift_kinoko_shiso', ('lift_kinoko_shiso_L', 'lift_kinoko_shiso_M'), (-8, 8), (2, 1, 0), (.6, .95, 1.05)), (0, 0, 32, 16), 512)},
        # and their stems
        'I_kinoko_kuki': {None: stem((32, 32), (2, 22), CREAM, 15)},
        'I_kinoko_kuki_l': {None: stem((32, 32), (6, 26), CREAM, 15, True)},
        'I_kinoko_kuki_s': {None: stem((32, 32), (2, 22), CREAM, 14)},
        'I_kinoko_kuki_sl': {None: stem((32, 32), (6, 26), CREAM, 14, True)},
        'I_kinoko_kuki_t': {None: stem((16, 64), (3, 13), PINK, 10, stripes=(16, (250, 238, 214)), pixels=1024)},
        'I_kinoko_kuki_tl': {None: stem((64, 16), (3, 13), PINK, 10, True, stripes=(16, (250, 238, 214)), pixels=1024)},
        'I_kinoko_kuki_u': {None: stem((16, 32), (3, 13), CREAM, 10, collar=((226, 190, 92), 21.5, 27, 1.8), pixels=512)},
        'I_kinoko_kuki_y': {None: stem((16, 32), (2, 14), CREAM, 9, pixels=512)},
        'I_kinoko_kuki_yl': {None: stem((32, 16), (2, 14), CREAM, 9, True, pixels=512)},
    }
    # the castle at a level's end, what of it is before the player who goes in: above the gate, and right of it
    for i in range(12):
        out['I_toride2_%d' % (i + 1)] = {None: goal_part(1 + i % 4, i // 4)}
    for i in range(9):
        out['I_toride%d' % (i + 1)] = {None: goal_part(3 + i % 3, 3 + i // 3)}
    return out


def make(files, romfs, textures=None):
    """[(name, the DS's texture's parameters, its data, a compressed one's second part, its colors, its new picture, loop)]."""
    d, out = deluxe.Deluxe(romfs, textures), []
    for file, new in table().items():
        have = pictures(files.get(file + '.nsbtx') or files[file + '.nsbmd'])
        assert None in new or set(new) <= set(have), (file, set(new) - set(have))
        drawn = {}
        for name, texture in have.items():
            how = new.get(name, new.get(None))
            if how is None:
                continue
            if how.__code__.co_argcount == 2:           # (this one goes by the DS's)
                a = how(d, common.Texture(*texture).rgba().astype(np.float32))
                out.append((name, *texture, np.clip(a + .5, 0, 255).astype(np.uint8), 0))
                continue
            if how not in drawn:
                drawn[how] = np.clip(how(d) + .5, 0, 255).astype(np.uint8)
            a = drawn[how]
            assert a.shape[0] == a.shape[1] and a.shape[0] in (256, 512, 1024, 2048), (file, name, a.shape)
            out.append((name, *texture, a, LIQUID if how in (lava, poison, water) else 0))
    return out + effects.make(files, d)


if __name__ == '__main__':                      # flats.py ROM ROMFS OUT.png [file ...]: the DS's and the new ones beside each other
    import os
    import sys
    from PIL import Image
    files = {os.path.basename(n): nsbmd.unpack(v) for n, v in nsbmd.files(sys.argv[1]) if n.endswith(('.nsbtx', '.nsbmd', '.spa'))}
    keep = table()
    if sys.argv[4:]:
        table = lambda: {k: v for k, v in keep.items() if any(k.startswith(a) for a in sys.argv[4:])}
    cells = []
    for name, param, a, b, colors, new, loop in make(files, sys.argv[2]):
        t = common.Texture(param, a, b, colors)
        k = min(240 / t.w, 240 / t.h)
        size = int(t.w * k), int(t.h * k)
        cell = Image.new('RGBA', (size[0] * 2 + 6, size[1]), (96, 104, 150, 255))
        for i, p in enumerate((Image.fromarray(t.rgba()).resize(size, 0), Image.fromarray(new).resize(size, Image.LANCZOS))):
            cell.paste(p, (i * (size[0] + 6), 0), p)
        cells.append(cell)
    rows, x, y, high = [], 0, 0, 0
    for c in cells:
        if x + c.width > 2400:
            x, y, high = 0, y + high + 8, 0
        rows.append((c, x, y))
        x, high = x + c.width + 14, max(high, c.height)
    out = Image.new('RGB', (2400, y + high), (30, 30, 40))
    for c, x, y in rows:
        out.paste(c, (x, y))
    out.save(sys.argv[3])
    print(len(cells), out.size)
