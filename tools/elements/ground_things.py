"""Pictures for ground.py that aren't tiles of New Super Mario Bros. U Deluxe's: its flowers and bushes, which are models
there, drawn and put together as the DS's blocks need them. 8 pixels to a DS pixel, a block is 128 pixels.
"""
import numpy as np
from PIL import Image

import deluxe
import dolphin
from ground_themes import PURPLE
from ground import tone

S, T = 8, 128


def resize(a, w, h):
    a = np.asarray(a, np.float32)
    show = a[..., 3:] / 255
    parts = np.concatenate([a[..., :3] * show, a[..., 3:]], -1)
    out = np.stack([np.asarray(Image.fromarray(parts[..., c]).resize((max(int(w), 1), max(int(h), 1)), Image.LANCZOS)) for c in range(4)], -1)
    out[..., :3] /= np.maximum(out[..., 3:] / 255, 1e-3)
    return np.clip(out, 0, 255)


def seen(a):
    ys, xs = np.nonzero(np.asarray(a)[..., 3] > 8)
    return a[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


def put(canvas, a, x, y):
    """a with its middle at x, its lower edge at y (DS pixels)."""
    h, w = a.shape[:2]
    x, y = int(round(x * S - w / 2)), int(round(y * S - h))
    x0, y0, x1, y1 = max(x, 0), max(y, 0), min(x + w, canvas.shape[1]), min(y + h, canvas.shape[0])
    if x0 >= x1 or y0 >= y1:
        return
    a, b = a[y0 - y:y1 - y, x0 - x:x1 - x], canvas[y0:y1, x0:x1]
    p, q = a[..., 3:] / 255, b[..., 3:] / 255
    show = p + q * (1 - p)
    b[..., :3] = (a[..., :3] * p + b[..., :3] * q * (1 - p)) / np.maximum(show, 1e-6)
    b[..., 3:] = show * 255


def canvas(w, h):
    return np.zeros((h * T, w * T, 4), np.float32)


def texture(d, file, name):
    return deluxe.picture(d.game.model(file).textures[name]).astype(np.float32)


def turned(a, degrees):
    return np.asarray(Image.fromarray(a.astype(np.uint8)).rotate(degrees, Image.BICUBIC, True), np.float32)


def flower(d, out, color, x, y, size, lean=0, white=False):
    """One of its flowers: x, y where it stands, size of the blossom."""
    own = {1: dolphin.PINK_FLOWER, 3: dolphin.BLUE_FLOWER}.get(color) if not white else None
    own = own and d.pictures.all((own, dolphin.FLOWER_STEM))
    if own:                                                 # (the Wii game's)
        stem = seen(dolphin.resized(own[1], 256, 256))
    else:
        stem = seen(texture(d, 'obj_hana_kogen', 'obj_hana_kogen_kuki'))
        stem[..., :3] = np.clip(stem[..., :3] * [.55, 1.25, .5], 0, 255)
    k = size * S / 190
    stem = resize(stem, stem.shape[1] * k, stem.shape[0] * k)
    put(out, stem, x, y)
    a = own[0] if own else texture(d, 'obj_hana_kogen', 'obj_hana_kogen0%d' % color)
    if white:
        petal = a[..., :3].min(-1, keepdims=True) * .35 + a[..., :3].max(-1, keepdims=True) * .65
        r = np.hypot(*np.mgrid[-1:1:a.shape[0] * 1j, -1:1:a.shape[1] * 1j])[..., None]
        a[..., :3] = np.where(r > .4, petal * [.93, .98, 1], a[..., :3])
    if not own:
        r = np.hypot(*np.mgrid[-1:1:a.shape[0] * 1j, -1:1:a.shape[1] * 1j])[..., None]
        a[..., :3] *= 1.04 - .22 * np.clip(r - .45, 0, 1)
    a = turned(resize(a, size * S, size * S), lean)
    put(out, a, x, y - stem.shape[0] / S + size * .62)


def grass(d, out, which, x, y, w):
    a = seen(texture(d, 'obj_kusa_daishizen', 'obj_kusa_dai0%d' % which))
    put(out, resize(a, w * S, w * S * a.shape[0] / a.shape[1]), x, y)


def flowers(color, white=False):
    def make(d):
        out = canvas(2, 2)
        grass(d, out, 2, 8, 33, 11)
        grass(d, out, 4, 24, 33, 10)
        flower(d, out, color, 20, 33, 15, -8, white)
        flower(d, out, color, 8.5, 33.5, 11, 12, white)
        return out
    return make


def small_flowers(d):
    out = canvas(2, 2)
    for x, which in ((6, 1), (16, 3), (26, 5)):
        grass(d, out, which, x, 33, 11)
    for x, size, lean in ((16.5, 9.5, 6), (5.5, 9, 14), (26.5, 9, -10)):
        flower(d, out, 1, x, 33, size, lean, True)
    return out


def bush(d, model, high, wide=99):
    a = seen(d.draw('fruits_kusa', 'fruits_kusa_' + model, (900, 900), 10, (0, 30, 0)))
    a = a.astype(np.float32)
    v = np.linspace(1.06, .72, a.shape[0])[:, None, None]
    a[..., :3] = np.clip(a[..., :3] * v * [.82, .98, .8], 0, 255)
    return resize(a, min(a.shape[1] * high * S / a.shape[0], wide * S), high * S)


def bush_low(d):
    out = canvas(2, 2)
    put(out, bush(d, 'S', 25, 31), 16, 33)
    return out


def bush_high(d):
    out = canvas(2, 2)
    put(out, bush(d, 'M', 30, 31), 16, 33)
    return out


def bush_wide(d):
    out = canvas(6, 3)
    put(out, bush(d, 'S', 25, 29), 15, 49)
    put(out, bush(d, 'S', 27, 29)[:, ::-1], 81, 49)
    put(out, bush(d, 'M', 34), 68, 49)
    put(out, bush(d, 'M', 34)[:, ::-1], 29, 49)
    put(out, bush(d, 'LL', 47.5), 48, 49)
    return out


def cell(d, sheet, n):
    """A tile of Deluxe's as it is: 60x60 pixels."""
    a = d.tiles(sheet)[sheet]
    return np.asarray(a[n // 32 * 64 + 2:n // 32 * 64 + 62, n % 32 * 64 + 2:n % 32 * 64 + 62], np.float32)


def nine(a, w, h, edge=.36):
    """A block with a frame, made w x h blocks large: only the middle and the edges are stretched."""
    a = resize(a, T, T)
    e = int(T * edge)
    out = np.zeros((h * T, w * T, 4), np.float32)
    ys, xs = (((0, e, 0, e), (e, T - e, e, n * T - e), (T - e, T, n * T - e, n * T)) for n in (h, w))  # (from, to: there, here)
    for y0, y1, v0, v1 in ys:
        for x0, x1, u0, u1 in xs:
            out[v0:v1, u0:u1] = resize(a[y0:y1, x0:x1], u1 - u0, v1 - v0)
    return out


def colored(a, color):
    """a picture of one color in another one: its light and dark stay."""
    light = a[..., :3] @ np.float32([.299, .587, .114]) / 255
    k = np.clip(light / max(np.median(light), .05), 0, 3)[..., None]
    out = a.copy()
    color = np.float32(color)
    out[..., :3] = np.clip(np.where(k < 1, color * k, color + (255 - color) * np.clip((k - 1) / 2.2, 0, 1)), 0, 255)
    return out


def frame(a, cells, wide, high, color=None):
    """A stone of 2x2 blocks as one of any size: between its corners its middle, back and forth."""
    a = np.concatenate([np.concatenate([resize(a(n), T, T) for n in r], 1) for r in cells])
    if color:
        a = colored(a, color)
    middle = np.concatenate([np.arange(T, T // 2, -1), np.arange(T // 2, T)])
    ys, xs = (np.concatenate([np.arange(T)] + [middle] * (n - 2) + [np.arange(T, 2 * T)]) for n in (high, wide))
    return a[ys][:, xs]


def rock(wide, high):
    """The desert's orange stones; one block high or wide, they are the large one's narrowed."""
    def make(d):
        a = frame(lambda n: cell(d, 'Pa1_2-1_1', n), ((0x26, 0x27), (0x28, 0x29)), max(wide, 2), max(high, 2))
        return resize(a, wide * T, high * T)
    return make


def plates(d):
    a = frame(lambda n: cell(d, 'Pa1_3-23_1', n), ((0xA7, 0xA8), (0xA9, 0xAA)), 3, 3, (140, 151, 78))
    return a


def slope(tops, ground, run, depth, squeeze=1, look=None):
    """A slope drawn from flat ground: its edge, turned, over what is below it. Up, then down: run blocks each, and the blocks below."""
    def make(d):
        flat = np.concatenate([full(d, *n) for n in tops], 1)
        below = np.tile(np.concatenate([full(d, *n) for n in ground], 1), (2, 1, 1))
        y, x = np.mgrid[0:2 * T, 0:run * T].astype(np.float32)
        c = run / (1 + run * run) ** .5
        parts = []
        for edge in T - (x + .5) / run, (x + .5) / run:
            away = (y + .5 - edge) * c * squeeze
            u, v = (x / c).astype(int) % flat.shape[1], np.clip(away, 0, T - 1).astype(int)
            top = flat[v, u]
            m = np.clip((depth * T - away) / 8 + .5, 0, 1)[..., None]
            out = np.empty((2 * T, run * T, 4), np.float32)
            out[..., :3] = top[..., :3] * m + below[y.astype(int), x.astype(int) % below.shape[1], :3] * (1 - m)
            out[..., 3] = np.where(away < T // 2, top[..., 3], 255) * np.clip(away / c + .5, 0, 1)
            parts.append(out)
        a = np.concatenate(parts, 1)
        if look:
            a[..., :3] = tone(a[..., :3], *look)
        return a
    return make


def slopes(sheet, tops, ground, run, depth, squeeze=1, look=None):
    return slope([(sheet, n) for n in tops], [(sheet, n) for n in ground], run, depth, squeeze, look)


def stairs(d):
    """The ghost house's steps: planks of one block and of one and a half, half a block high; up and down."""
    left, right = full(d, 'Pa1_4-20_1', 0x4A)[:T // 2], full(d, 'Pa1_4-20_1', 0x50)[:T // 2]
    h = T // 2
    short = np.concatenate([left[:, :h], right[:, h:]], 1)
    long = np.concatenate([left, right[:, h:]], 1)
    out = canvas(10, 1)
    for x, y, a in ((h, h, short), (T, 0, short), (2 * T, 0, short), (2 * T + h, h, short),
                    (4 * T + h, h, long), (5 * T + h, 0, long), (7 * T, 0, long), (8 * T, h, long)):
        out[y:y + h, x:x + a.shape[1]] = a
    return out


def posts(d):
    """The ghost house's post between two blocks: its head, two pieces of its shaft, its foot."""
    out = canvas(2, 4)
    for y, n in enumerate((0x52, 0x53, 0x54, 0x5B)):
        out[y * T:(y + 1) * T, T // 2:T + T // 2] = full(d, 'Pa1_4-20_1', n)
    return out


def pyramids(d):
    a = resize(cell(d, 'Pa0_jyotyu', 0x36), T, T)
    return np.concatenate([colored(a, c) for c in ((72, 60, 190), (176, 72, 184), (40, 128, 134), (160, 124, 62))], 1)


def ice(w, h):
    return lambda d: nine(cell(d, 'Pa1_4-5_1', 0x66), w, h)


def belt(d):
    """The conveyor's eight frames below each other: its left end, its middle, its right end."""
    a = np.asarray(d.tiles('Pa0_jyotyu')['belt_conveyor_anime'], np.float32)
    return np.concatenate([np.concatenate([resize(a[y * 64 + 2:y * 64 + 62, x * 64 + 2:x * 64 + 62], T, T) for x in range(3)], 1)
                           for y in range(8)])


def cones(count, long):
    """Metal spikes that point up, on the block's lower edge; Deluxe has none that stand on their own."""
    k = 4
    y, x = np.mgrid[0:T * k, 0:T * k] / (T * k)
    out = np.zeros((T * k, T * k, 4), np.float32)
    for i in range(count):
        w = .5 / count * np.clip((y - 1 + long) / long, 0, 1) ** .92
        u = (x - (i + .5) / count) / np.maximum(w, 1e-4)
        light = 128 + 125 * np.exp(-((u + .3) / .3) ** 2) - 62 * np.clip(u, 0, 1) + 45 * np.exp(-((u - .85) / .12) ** 2)
        light *= .7 + .3 * np.clip((1 - y) / long + .25, 0, 1)
        light = np.where((1 - np.abs(u)) * w < .011, 46, light)
        inside = (np.abs(u) < 1) & (y > 1 - long)
        for c, v in enumerate((.94, .98, 1.05)):
            out[..., c] = np.where(inside, np.clip(light * v, 0, 255), out[..., c])
        out[..., 3] = np.where(inside, 255, out[..., 3])
    return resize(out, T, T)


def spikes(d):
    return cones(2, .96)


def spikes_down(d):
    return cones(2, .96)[::-1]


def spikes_side(turns, stone):
    """Two spikes on two small stones at the block's side."""
    def make(d):
        a = np.rot90(cones(2, .62), turns)
        b = resize(cell(d, *stone), T * .48, T * .5)
        x = 0 if turns == 3 else T - b.shape[1]
        a[:T // 2, x:x + b.shape[1]] = b[:T // 2]
        a[T // 2:, x:x + b.shape[1]] = b[:T // 2]
        return a
    return make


def stone(d):
    """One of the castle's large stones in one block, and a darker one."""
    a = np.concatenate([np.concatenate([cell(d, 'Pa1_3-23_1', n) for n in r], 1) for r in ((0xA7, 0xA8), (0xA9, 0xAA))])
    a = resize(a, T, T)
    a[..., :3] = tone(a[..., :3], .5, .8)
    b = a.copy()
    b[..., :3] *= .74
    return np.concatenate([a, b], 1)


def face(d):
    """The stone face of the Rock-Candy Mines' tower, two blocks large, in the castle's gray."""
    a = np.concatenate([np.concatenate([cell(d, 'Pa1_6-21_1', 0xB6 + y * 8 + x) for x in range(8)], 1) for y in range(8)])
    a = resize(a, 2 * T, 2 * T)
    a[..., :3] = tone(a[..., :3], .1, .8, (.86, .93, .9))
    return a


def hue(a, order, gain=(1, 1, 1)):
    out = a.copy()
    out[..., :3] = np.clip(a[..., list(order)] * np.float32(gain), 0, 255)
    return out


def mushroom(d, small, wide, order=None):
    """A mushroom's cap: its left end, its middle, its right end; wide: blocks of each."""
    size = 16 if small else 32
    parts = [np.asarray(d.draw('obj_kinoko', 'obj_kinoko_%s%s' % ('s_' if small else '', p), (size * S, size * S), S, (0, 0, 0)), np.float32)
             for p in 'LMR']
    a = np.concatenate(parts, 1)
    if order:
        light = a[..., :3].min(-1, keepdims=True)
        a[..., :3] = np.clip(a[..., list(order)] * [.35, .8, .4] + light * .35, 0, 255) if not small else a[..., list(order)]
    return a


def stem(d):
    """A mushroom's stem: left and right half of a thick one, a thin one's two halves, one block wide; the shadow of the cap below."""
    x = np.linspace(-1, 1, 512)
    out = np.zeros((2 * T, 5 * T, 4), np.float32)
    color = np.float32([246, 226, 150])

    def tube(x0, x1, at):
        w = x1 - x0
        u = np.linspace(-1, 1, w)
        light = .62 + .42 * np.sqrt(np.clip(1 - (u + .28) ** 2 / 1.7, 0, 1)) - .12 * (np.abs(u) > .97)
        rgb = np.clip(color * light[:, None], 0, 255)
        out[:, at + x0:at + x1, :3] = rgb
        out[:, at + x0:at + x1, 3] = 255
    tube(int(2 * S), int(30 * S), 0)
    tube(int(10 * S), int(22 * S), 2 * T)
    tube(int(2.5 * S), int(13.5 * S), 4 * T)
    out[:T, :, :3] *= (.55 + .45 * np.clip(np.linspace(0, 2.2, T), 0, 1))[:, None, None]
    return out


def goal(d):
    """The castle at a level's end, six blocks wide and high: only what looks the player's way, so that its gate is open, and dark."""
    key = 'goal castle'
    if key not in d.cache:
        size, k = (6 * T, 6 * T), 6 * T / 95.4
        d.draw('goal_set', 'toride_std', (8, 8), .1, (0, 0, 0))
        whole = d.cache['model', 'goal_set', 'toride_std']
        d.cache['model', 'goal_set', 'near'] = near = []
        for name, pos, nrm, uv, tex, faces, wrap in whole:
            if name == 'toride.0':                      # (the others are shadows and snow)
                a, b, c = (pos[faces[:, i]] for i in range(3))
                tex = tex.copy()
                tex[..., 3] = 255                       # (how much it shines)
                near.append((name, pos, nrm, uv, tex, faces[np.cross(b - a, c - a)[:, 2] > 1e-6], wrap))
        a = np.asarray(d.draw('goal_set', 'near', size, k, (-.1, 95.4 / 2, 0)), np.float32)
        a = resize(a[int(6 * T * (1 - 92.5 / 95.4)):], *size)
        y, x = np.mgrid[0:6 * T, 0:6 * T] * 95.4 / (6 * T)
        gate = (np.abs(x - 47.8 + 14.5) < 14) & (y > 95.4 - 47)
        dark = np.zeros_like(a)
        dark[..., :3], dark[..., 3] = [20, 14, 14], gate * 255
        p, q = a[..., 3:] / 255, dark[..., 3:] / 255
        show = p + q * (1 - p)
        a[..., :3] = (a[..., :3] * p + dark[..., :3] * q * (1 - p)) / np.maximum(show, 1e-6)
        a[..., 3:] = show * 255
        d.cache[key] = a
    return d.cache[key]


def solid(d, file, model):
    """A model whose pictures say with their alpha how much they shine: now they don't."""
    d.draw(file, model, (8, 8), .1, (0, 0, 0))
    for part in d.cache['model', file, model]:
        if part[4] is not None:
            part[4][..., 3] = 255


def front(d, file, model, wide, high, box=None, k=8, only=None):
    """A model from the front in so many blocks: the part of it in box (left, bottom, right, top; all of it if not given)."""
    if box is None:
        p = np.concatenate([s.position for s in d.game.model(file).models[model].shapes])
        box = p[:, 0].min(), p[:, 1].min(), p[:, 0].max(), p[:, 1].max()
    w, h = (int(round((box[i + 2] - box[i]) * k)) for i in (0, 1))
    return resize(d.draw(file, model, (w, h), k, ((box[0] + box[2]) / 2, (box[1] + box[3]) / 2, 0), 0.0, 0.0, 2, 0.0, only), wide * T, high * T)


def door(file, model, wide, high, box=None, light=1.0):
    """A door that is closed, as wide and high as the DS's."""
    def make(d):
        solid(d, file, model)
        a = front(d, file, model, wide, high, box)
        a[..., :3] = tone(a[..., :3], 1, light)
        return a
    return make


def house(d):
    """The front of a ghost house: its lower twelve blocks, with the door where the DS's is; the DS's is less wide on that door's right."""
    a = np.concatenate([np.concatenate([resize(cell(d, 'Pa1_4-20_2', 0x0D + y * 14 + x), T, T) for x in range(14)], 1) for y in range(4, 16)])
    x = (np.arange(8 * T) + .5) / T
    x = np.where(x < 4.4, x + 3.92, 8.32 + (x - 4.4) * (13.5 - 8.32) / 3.6) * T - .5
    i, f = np.clip(np.floor(x).astype(int), 0, a.shape[1] - 2), (x - np.floor(x))[None, :, None]
    b = np.concatenate([a[..., :3] * a[..., 3:] / 255, a[..., 3:]], -1)
    b = b[:, i] * (1 - f) + b[:, i + 1] * f
    b[..., :3] /= np.maximum(b[..., 3:] / 255, 1e-3)
    b[..., :3] = np.clip(tone(b[..., :3], 1, .8), 0, 255)
    solid(d, 'obj_door_obake', 'obj_obake_door')        # (the one that opens: tools/models/objects.py)
    put(b, front(d, 'obj_door_obake', 'obj_obake_door', 2, 3, (-19.65, 0, 19.65, 46)), 48, 192)
    return b


def jewel(d):
    """The red block that all of Deluxe's levels have."""
    return resize(cell(d, 'Pa0_jyotyu', 0xD0), T, T)


def jewels(d):
    """Its small ones, a quarter each: every way that the DS's blocks have them (upper left 1, upper right 2, lower left 4, lower right
    8, the block's number); then the large one of four blocks, and the yellow one."""
    a, out = jewel(d), canvas(16, 3)
    small = resize(a, T // 2, T // 2)
    for n in range(16):
        for i in range(4):
            if n >> i & 1:
                out[i // 2 * T // 2:(i // 2 + 1) * T // 2, n * T + i % 2 * T // 2:n * T + (i % 2 + 1) * T // 2] = small
    out[T:3 * T, :2 * T] = nine(a, 2, 2)
    for i, order in enumerate(((255, 176, 24), (255, 226, 30), (172, 92, 230), (216, 146, 80))):
        out[T:2 * T, (2 + i) * T:(3 + i) * T] = colored(a, order)
    return out


def wood(d):
    """The wooden block, four blocks large."""
    return nine(resize(cell(d, 'Pa0_jyotyu', 0x33), T, T), 2, 2)


def tubes(d):
    """Mushrooms' other stems: pale red ones, 8 wide in the middle of a block and between two; a yellow one of 24 (20 of it here)."""
    out = canvas(5, 1)
    x = (np.arange(5 * T) + .5) / S

    def tube(x0, x1, color):
        u = (x - (x0 + x1) / 2) / ((x1 - x0) / 2)
        light = .62 + .42 * np.sqrt(np.clip(1 - (u + .28) ** 2 / 1.7, 0, 1)) - .12 * (np.abs(u) > .95)
        on = np.abs(u) <= 1
        out[:, on, :3] = np.clip(np.float32(color) * light[on, None], 0, 255)
        out[:, on, 3] = 255
    tube(3.5, 12.5, (228, 186, 190))
    tube(16 + 11.5, 16 + 20.5, (228, 186, 190))
    tube(48 + 6, 48 + 26, (246, 226, 150))
    return out


def gold(d):
    """Stones of the towers in yellow: one of two blocks, one lying on the other, single ones; bricks."""
    gild = lambda a: np.concatenate([tone(a[..., :3], 0, .9, (1.12, .92, .36)), a[..., 3:]], -1)
    a, b = (resize(cell(d, 'Pa1_6-21_1', n), T, T) for n in (0x52, 0x53))
    stone = np.concatenate([a, b], 1)
    out = canvas(7, 1)
    out[:, :2 * T] = stone
    one = np.concatenate([a[:, :T // 2], b[:, T // 2:]], 1)
    out[:, 2 * T:3 * T] = np.concatenate([one[:T // 2], one[T // 4:T * 3 // 4]])
    out[:, 3 * T:4 * T] = np.concatenate([one[T // 4:T * 3 // 4], one[T // 2:]])
    out[:, 4 * T:5 * T] = one
    half = resize(stone, T, T // 2)
    out[:T // 2, 5 * T:7 * T] = np.concatenate([half, half], 1)
    out[T // 2:, 5 * T:7 * T] = np.roll(np.concatenate([half, half], 1), T // 2, 1)
    return gild(out)


def rope(d):
    """A rope along the lower half of a block's height."""
    import flats
    a, out = flats.rope(d), canvas(1, 1)
    small = resize(a, T // 2, T // 2)
    out[T // 2:, :T // 2], out[T // 2:, T // 2:] = small, small
    return out


def girder(d):
    """Bowser's bridge, and its two ends."""
    model = next(n for n in d.game.model('lift_han_rotate_light').models if n.endswith('_M'))
    solid(d, 'lift_han_rotate_light', model)
    return front(d, 'lift_han_rotate_light', model, 1, 1)


# ---- Lines that things run along, traced from the DS's: they are one pixel wide there ----
def chain(points):
    """The pixels of a line one after the other."""
    left, near = set(points), lambda p, q: max(abs(p[0] - q[0]), abs(p[1] - q[1])) == 1
    first = min(left, key=lambda p: (sum(near(p, q) for q in left), p))
    out = [first]
    left.remove(first)
    while left:
        to = [q for q in left if near(out[-1], q)]
        if not to:
            break
        q = min(to, key=lambda q: abs(q[0] - out[-1][0]) + abs(q[1] - out[-1][1]))
        out.append(q)
        left.remove(q)
    return out, left


def line(px):
    """A block (16 x 16, colors and whether there is something) with a line and a red ball at its end, as a new picture."""
    seen, out = px[..., 3] > 0, canvas(1, 1)
    red = seen & (px[..., 0] > px[..., 1] * 1.5 + 20)
    y, x = (np.mgrid[0:T, 0:T] + .5) / S
    left, far = {(int(b), int(a)) for a, b in zip(*np.nonzero(seen & ~red))}, np.full((T, T), 99.0)
    light = px[seen & ~red][:, :3].mean() > 128 if left else False
    while left:
        points, left = chain(left)
        p = np.float32(points) + .5
        if len(p) > 1:
            n = np.arange(-8, 9)
            ends = np.concatenate([2 * p[:1] - p[1:9][::-1], p, 2 * p[-1:] - p[-9:-1][::-1]]) if len(p) > 8 else p
            if len(p) > 8:
                w = np.exp(-(n / 2.6) ** 2 / 2)
                w /= w.sum()
                p = np.stack([np.convolve(ends[:, c], w, 'valid') for c in (0, 1)], 1)
            for i, j in ((0, min(3, len(p) - 1)), (-1, -min(4, len(p)))):        # (to the block's edge)
                way = p[i] - p[j]
                q = p[i] + way / max(np.hypot(*way), 1e-6) * 1.5
                p = np.concatenate([[q], p]) if i == 0 else np.concatenate([p, [q]])
        else:
            p = np.concatenate([p, p + .01])
        for a, b in zip(p, p[1:]):
            v = b - a
            t = np.clip(((x - a[0]) * v[0] + (y - a[1]) * v[1]) / max(v @ v, 1e-6), 0, 1)
            far = np.minimum(far, np.hypot(x - a[0] - t * v[0], y - a[1] - t * v[1]))
    edge, core = ((92, 104, 128), (250, 252, 255)) if light else ((26, 30, 44), (124, 138, 164))
    inner = np.clip((.62 - far) * S + .5, 0, 1)[..., None]
    out[..., :3] = np.float32(edge) * (1 - inner) + np.float32(core) * inner
    out[..., 3] = np.clip((1.25 - far) * S + .5, 0, 1) * 255
    if red.any():
        best = None
        cy, cx = np.mgrid[0:16, 0:16] + .5
        for r in np.arange(2.5, 6.1, .5):
            for v in np.arange(-3, 19.1, .5):
                for u in np.arange(-3, 19.1, .5):
                    on = np.hypot(cx - u, cy - v) <= r
                    score = (on & red).sum() / max((on | red).sum(), 1)
                    if best is None or score > best[0] + 1e-9:
                        best = score, u, v, r
        _, u, v, r = best
        a, b = (x - u) / r, (y - v) / r
        d2 = np.hypot(a, b)
        z = np.sqrt(np.clip(1 - d2 ** 2, 0, 1))
        lit = np.clip(-.45 * a - .6 * b + .66 * z, 0, 1)[..., None]
        ball = np.float32([232, 26, 30]) * (.34 + .78 * lit) + 255 * np.clip(lit - .9, 0, 1) * 5
        ball *= np.where(d2 > .86, .55, 1)[..., None]
        show = np.clip((1 - d2) * r * S + .5, 0, 1)[..., None]
        out[..., :3] = out[..., :3] * (1 - show) + np.clip(ball, 0, 255) * show
        out[..., 3:] = np.maximum(out[..., 3:], show * 255)
    return out


def full(d, sheet, n):
    return resize(cell(d, sheet, n), T, T)


def onto(under, a, show):
    out = under.copy()
    out[..., :3] = under[..., :3] * (1 - show) + a[..., :3] * show
    return out


def blue_grass(d):
    """The grass of pieces that Deluxe only has on yellow ground, on the blue cliffs: below a slope up, down; left, right tips."""
    ground = full(d, 'Pa1_1-3_1', 0)
    out = []
    for sheet, n in (('Pa2_1-3_1', 0x7E), ('Pa2_1-3_1', 0x7C), ('Pa1_1-1_1', 0xF7), ('Pa1_1-1_1', 0xFF)):
        a = full(d, sheet, n)
        r, g, b = a[..., 0], a[..., 1], a[..., 2]
        green = np.clip((g - np.maximum(r, b) * 1.12) / 22, 0, 1)[..., None]
        shade = np.asarray(Image.fromarray(green[..., 0]).resize((T, T)), np.float32)
        shade = np.maximum.reduce([np.roll(shade, k, 0) * (1 - k / 14) for k in range(0, 14)])[..., None]
        under = ground.copy()
        under[..., :3] *= 1 - .38 * shade * np.float32([1, .72, .55])
        out.append(onto(under, a, green))
    return np.concatenate(out, 1)


def blue_edges(d):
    """The blue cliff's lower edge, made of its sides': bottom, lower left, lower right."""
    left, right = full(d, 'Pa2_1-3_1', 0x8E), full(d, 'Pa2_1-3_1', 0x9C)
    bottom = np.rot90(left, 1).copy()
    show = np.clip((np.mgrid[0:T, 0:T][0] - T * .5) / (T * .2), 0, 1)[..., None]
    bottom[..., :3] = full(d, 'Pa1_1-3_1', 0)[..., :3] * (1 - show) + bottom[..., :3] * show
    out = [bottom]
    y, x = np.mgrid[0:T, 0:T] / T
    for side, u in ((left, x), (right, 1 - x)):
        a = side.copy()
        mix = np.clip((y - u) * 6 + .5, 0, 1)[..., None]
        a[..., :3] = side[..., :3] * (1 - mix) + bottom[..., :3] * mix
        a[..., 3] = np.minimum(side[..., 3], bottom[..., 3]) * np.clip((T * .62 - np.hypot(np.maximum(.72 - u, 0), np.maximum(y - .28, 0)) * T) / 2, 0, 1)
        out.append(a)
    return np.concatenate(out, 1)


def snow_sides(d):
    """Ground with deep snow beside it, whose edge is that of the snow on top: snow at its right; above and right; in the upper
    right corner; the same three for its left; only snow."""
    ground, edge = full(d, 'Pa1_4-4_1', 0x86), full(d, 'Pa1_4-4_1', 0x46)
    r, g, b = edge[..., 0], edge[..., 1], edge[..., 2]
    light = np.clip((np.minimum(r, g) - 150) / 40, 0, 1)
    top = np.minimum.accumulate(np.maximum(light, (np.mgrid[0:T, 0:T][0] < T * .2) * 1.), 0)
    color = np.stack([244 - 40 * (1 - top), 250 - 22 * (1 - top), np.full((T, T), 255.)], -1)
    side = np.rot90(top, -1)
    out = []
    for snow in (side, np.maximum(top, side), np.minimum(top, side)):
        snow = np.clip(snow, 0, 1)
        shade = np.maximum.reduce([np.roll(np.roll(snow, k, 0), -k // 2, 1) * (1 - k / 12) for k in range(12)])[..., None]
        under = ground.copy()
        under[..., :3] *= 1 - .3 * shade
        near = np.asarray(Image.fromarray(snow.astype(np.float32)).resize((16, 16), Image.BOX).resize((T, T), Image.BICUBIC))
        tint = np.clip(near, 0, 1)[..., None]
        out.append(onto(under, np.concatenate([np.float32([150, 200, 245]) * (1 - tint) + np.float32([246, 251, 255]) * tint, np.full((T, T, 1), 255.)], -1), snow[..., None]))
    out += [a[:, ::-1] for a in out]
    white = np.full((T, T, 4), 255, np.float32)
    white[..., :3] = [246, 251, 255]
    return np.concatenate(out + [white], 1).astype(np.float32)


def coral(d):
    """A coral of two blocks."""
    out = canvas(2, 2)
    a = seen(full(d, 'Pa1_3-2_2', 0x55))
    put(out, resize(a, 31 * S, 31 * S * a.shape[0] / a.shape[1]), 16, 32)
    return out


def palm(d):
    """A palm: its crown, four blocks wide and three high, and a trunk that goes on below it."""
    k = S * 62 / 74.6
    a = np.asarray(d.draw('obj_yashi', 'obj_yashi', (4 * T, 6 * T), k, (-3.1, 68.9 - 3 * T / k + 1, 0)), np.float32)
    out = a.copy()
    middles = [np.nonzero(r)[0].mean() for r in a[3 * T - 2:5 * T, :, 3] > 128]     # the trunk leans: straight below the crown
    for y in range(T):
        out[3 * T + y] = np.roll(a[3 * T + T // 2 + y], int(round(middles[0] - middles[T // 2 + y + 2])), 0)
    return out[:4 * T]



THINGS = dict(rock3=rock(3, 3), rock2=rock(2, 2), rock_wide=rock(2, 1), rock_tall=rock(1, 2), rock1=rock(1, 1), plates=plates, posts=posts, stairs=stairs,
              sand=slopes('Pa1_2-1_1', (0x15, 0x16, 0x17, 0x18), (5, 6), 2, .5, 1.25), sand_steep=slopes('Pa1_2-1_1', (0x15, 0x16), (5,), 1, .56),
              lava_steep=slopes('Pa1_8-1_1', (4,), (0,), 1, .56), lava_purple=slopes('Pa1_8-1_1', (4,), (0,), 1, .56, 1, PURPLE),
              cave_steep=slopes('Pa1_1-2_2', (0x76,), (0x64,), 1, .6),
              blue_grass=blue_grass, blue_edges=blue_edges, snow=snow_sides, coral=coral, palm=palm, stone=stone, face=face, cap=lambda d: mushroom(d, False, 2), cap_green=lambda d: mushroom(d, False, 2, (1, 0, 2)),
              cap_low=lambda d: mushroom(d, True, 1), cap_low_green=lambda d: mushroom(d, True, 1, (1, 0, 2)), stem=stem, pink=flowers(1), blue=flowers(3), white=small_flowers, bush_low=bush_low, bush_high=bush_high, bush_wide=bush_wide,
              pyramid=pyramids, ice2=ice(2, 2), ice_tall=ice(1, 2), ice_wide=ice(2, 1), ice1=ice(1, 1), ice_floor=ice(3, 1), belt=belt, goal=goal,
              door=door('obj_door', 'obj_doorA', 2, 3), gate=door('obj_door_torideboss', 'obj_door_torideboss', 3, 3, (-36, 0, 36, 68), .9),
              last_gate=door('obj_door_torideboss', 'obj_door_torideboss', 3, 4, (-36, 0, 36, 68), .9), house=house, jewels=jewels, wood=wood, tubes=tubes, gold=gold, rope=rope,
              girder=girder,
              spikes=spikes, spikes_down=spikes_down,
              tower_right=spikes_side(3, ('Pa1_6-21_1', 0x73)), tower_left=spikes_side(1, ('Pa1_6-21_1', 0x73)),
              castle_right=spikes_side(3, ('Pa2_4-23_1', 0xF7)), castle_left=spikes_side(1, ('Pa2_4-23_1', 0xF7)))
