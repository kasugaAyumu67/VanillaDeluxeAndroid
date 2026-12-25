"""The DS game's particles (particle/*.spa: smoke, sparks, splinters, flames) with the pictures that New Super Mario Bros. U Deluxe has
for its own, for flats.py.

The DS moves, turns and tints them, so a new picture shows the same thing at the same place and in the DS's colors: Deluxe's are gray, and
take the DS picture's colors by how light each pixel is. Those that have only a half or a quarter are mirrored by the DS.
"""
import os
import struct

import numpy as np

import bfres
import common
import crisp
import dolphin
import ground_things as things

T = 256
bfres.FORMATS.setdefault(7, 'R5G6B5')                       # (one that isn't used here)
bfres.BLOCK.setdefault('R5G6B5', (1, 2))


def particles(d):
    """A .spa file's pictures: (parameters, data, colors) as the 3D hardware has them."""
    count, at, out = struct.unpack_from('<H', d, 10)[0], d.find(b' TPS'), []
    for _ in range(count):
        what, size, colors_at, colors, _, _, whole = struct.unpack_from('<7I', d, at + 4)
        param = (what & 15) << 26 | (what >> 4 & 15) << 20 | (what >> 8 & 15) << 23 | (what >> 16 & 1) << 29
        out.append((param, d[at + 32:at + 32 + size], np.frombuffer(d, '<u2', colors // 2, at + colors_at) if colors else np.zeros(1, '<u2')))
        at += whole
    return out


class Effects:
    """Deluxe's, by name: gray in RGB, how much it shows in A."""

    def __init__(self, d):
        self.d = d
        pack = next(iter(bfres.sarc(bfres.yaz0(d.read('Effect/Static.Nin_NX_NVN.szs'))).values()))
        self.all = bfres.bntx(pack[pack.find(b'BNTX\0\0\0\0'):])

    def __call__(self, name, box=None):
        import deluxe
        t = self.all[name]
        a = np.array(deluxe.picture(t), np.float32)
        if t.format in ('R8', 'BC4'):
            a[..., 3] = a[..., 0]
        if box:                                             # (parts of its width and height)
            h, w = a.shape[:2]
            a = a[int(box[1] * h):int(box[3] * h), int(box[0] * w):int(box[2] * w)]
        return a


# ---- Putting one in the other's place ----
def box_of(a, least=24):
    ys, xs = np.nonzero(a[..., 3] > least)
    return xs.min(), ys.min(), xs.max() + 1, ys.max() + 1


def put(new, old, size=T):
    """The new picture's visible part where the DS's is."""
    x0, y0, x1, y1 = box_of(new)
    new = new[y0:y1, x0:x1]
    h, w = old.shape[:2]
    a, b, c, e = (int(round(v * size / n)) for v, n in zip(box_of(old), (w, h, w, h)))
    out = np.zeros((size, size, 4), np.float32)
    out[b:e, a:c] = things.resize(new, c - a, e - b)
    return out


def tinted(a, old, by=None):
    """In the DS picture's colors: its darkest where the new one is darkest, and so on; by: what says how light it is."""
    seen = old[old[..., 3] > 60].astype(np.float32)
    seen = seen[np.argsort(seen[:, :3] @ np.float32([.3, .59, .11]))]
    light = a[..., :3].mean(-1) if by is None else by
    mine = np.sort(light[a[..., 3] > 60])
    at = np.linspace(0, 1, 9)
    stops, colors = mine[(at * (len(mine) - 1)).astype(int)], seen[(at * (len(seen) - 1)).astype(int), :3]
    stops = stops + np.arange(9) * 1e-3
    out = a.copy()
    for c in range(3):
        out[..., c] = np.interp(light, stops, colors[:, c])
    out[..., 3] = a[..., 3] * old[..., 3].max() / 255
    return out


# ---- What is drawn ----
def spots(a):
    """The parts of a small picture that hang together: masks."""
    left, out = a[..., 3] > 100, []
    while left.any():
        y, x = np.argwhere(left)[0]
        part = np.zeros_like(left)
        part[y, x] = True
        while True:
            more = part.copy()
            more[1:] |= part[:-1]
            more[:-1] |= part[1:]
            more[:, 1:] |= part[:, :-1]
            more[:, :-1] |= part[:, 1:]
            more &= left
            if (more == part).all():
                break
            part = more
        out.append(part)
        left = left & ~part
    return out


def sparkles(old):
    """Stars of four points, each where the DS has one."""
    h, w = old.shape[:2]
    y, x = (np.mgrid[0:T, 0:T] + .5) * w / T
    show, light = np.zeros((T, T)), np.zeros((T, T))
    for part in spots(old):
        ys, xs = np.nonzero(part)
        cx, cy, r = (xs.min() + xs.max() + 1) / 2, (ys.min() + ys.max() + 1) / 2, (xs.max() + 1 - xs.min()) / 2 + .7
        u, v = np.abs(x - cx) / r, np.abs(y - cy) / r
        far = np.sqrt(np.maximum(u, 0)) + np.sqrt(np.maximum(v, 0))         # (a star with sides that curve inward)
        show = np.maximum(show, np.clip((1.02 - far) * 5, 0, 1))
        glow = np.clip(1 - np.hypot(u, v) / .75, 0, 1) ** 2 * .45
        show = np.maximum(show, glow)
        light = np.maximum(light, np.clip((.86 - far) * 6, 0, 1))
    seen = old[old[..., 3] > 100][:, :3].astype(np.float32)
    seen = seen[np.argsort(seen.sum(1))]
    rim = seen[:max(len(seen) // 2, 1)].mean(0)
    color = rim * (1 - light[..., None]) + np.float32([255, 255, 255]) * light[..., None]
    return np.concatenate([color, show[..., None] * 255], -1).astype(np.float32)


# (the DS's smoke goes in six steps from one cloud to four specks: the balls in it, x, y, radius in its 32 pixels)
RING = [(np.sin(np.pi * i / 3), -np.cos(np.pi * i / 3)) for i in range(6)]
SMOKE = [[(16 + 5.2 * x, 16 + 5.2 * y, 6) for x, y in RING] + [(16, 15, 8.5)], [(16 + 6.6 * x, 16 + 6.6 * y, 4.8) for x, y in RING]]


def smoke(ds):
    """A step of the smoke, out of balls that are lit from above. Each ball is where the DS's is."""
    def make(old):
        h, w = old.shape[:2]
        balls = SMOKE[ds] if ds < 2 else []
        for part in spots(old) if ds >= 2 else []:
            ys, xs = np.nonzero(part)
            wide, high = xs.max() + 1 - xs.min(), ys.max() + 1 - ys.min()
            if max(wide, high) < 13:
                balls.append(((xs.min() + xs.max() + 1) / 2, (ys.min() + ys.max() + 1) / 2, (wide + high) / 4 + .3))
        if ds >= 2 and len(balls) < 3:                          # (they touch)
            balls = [(16 + 8.2 * x, 16 + 8.2 * y, 4.1) for x, y in RING]
        y, x = (np.mgrid[0:T, 0:T] + .5) * w / T
        show, light, near = np.zeros((T, T)), np.zeros((T, T)), np.full((T, T), -1e9)
        for cx, cy, r in balls:
            u, v = (x - cx) / r, (y - cy) / r
            d2 = u * u + v * v
            z = np.sqrt(np.clip(1 - d2, 0, 1))
            on = (d2 < 1) & (z * r > near)
            near = np.where(on, z * r, near)
            lit = np.clip(.2 + .8 * (z * .62 - v * .5 - u * .28 + .12), 0, 1)
            light = np.where(on, lit, light)
            show = np.maximum(show, np.clip((1 - np.sqrt(d2)) * r * T / w / 3, 0, 1))
        seen = old[old[..., 3] > 60][:, :3].astype(np.float32)
        order = seen @ np.float32([.3, .59, .11])
        dark, bright = seen[order <= np.quantile(order, .12)].mean(0), seen[order >= np.quantile(order, .7)].mean(0)
        t = np.clip(light * 1.6 - .12, 0, 1)[..., None]
        color = dark * (1 - t) + bright * t
        color = color + (255 - color) * np.clip(light * 1.9 - 1.25, 0, .6)[..., None]
        return np.concatenate([color, show[..., None] * old[..., 3].max()], -1).astype(np.float32)
    return make


def shown(name, box=None, how=None, own=False):
    """One of Deluxe's; how: what is done to it first; own: in its own colors."""
    def make(old, e):
        a = e(name, box)
        a = how(a) if how else a
        a = put(a, old)
        return a if own else tinted(a, old)
    return make


def redrawn(old):
    """The DS's own shape with sharp edges, where Deluxe has none like it."""
    k = 8 if max(old.shape) <= 32 else 4
    return things.resize(crisp.enlarge(old, k, .8), T, T)


def round_(cx, cy):
    """A ball or a drop, or a half or a quarter of one, around this point (parts of its width and height): how it goes from the middle to
    the rim is the DS's."""
    def make(old):
        h, w = old.shape[:2]
        y, x = np.mgrid[0:h, 0:w] + .5
        far, show = np.hypot(x - cx * w, y - cy * h).ravel(), old[..., 3].ravel() / 255
        at = np.arange(0, far.max() + 1, .5)
        near = np.exp(-((at[:, None] - far) / .45) ** 2) + 1e-9
        rim = near @ show / near.sum(1)
        light = (near * show) @ old[..., :3].reshape(-1, 3) / np.maximum((near * show).sum(1), 1e-6)[:, None]
        light[rim < .02] = light[max(np.nonzero(rim >= .02)[0].max(), 0)]
        y, x = (np.mgrid[0:T, 0:T] + .5) / T
        r = np.hypot((x - cx) * w, (y - cy) * h)
        return np.stack([np.interp(r, at, v) for v in (*light.T, rim * 255)], -1).astype(np.float32)
    return make


def dots(old):
    """Round ones, where the DS has single pixels."""
    h, w = old.shape[:2]
    y, x = (np.mgrid[0:T, 0:T] + .5) * w / T
    out = np.zeros((T, T, 4), np.float32)
    for py, px in np.argwhere(old[..., 3] > 0):
        show = np.clip((.62 - np.hypot(x - px - .5, y - py - .5)) * T / w, 0, 1) * old[py, px, 3]
        out[show > out[..., 3], :3] = old[py, px, :3]
        out[..., 3] = np.maximum(out[..., 3], show)
    return out


upside_down = lambda a: a[::-1]
QUARTER, HALF = (0, 0, .5, .5), (0, 0, .5, 1)
SPLINTER = (.5, 0, 1, 1)


def table():
    """{file: {number of a picture: how it is made}}; those that aren't here look the same in every size."""
    main = {2: shown('temp_yoganrock', HALF), 9: shown('rp_rocksmall_ia00', HALF), 10: shown('rp_waterdrop_ia00'), 12: shown('rp_feather_ia00', how=upside_down),
            27: shown('rp_hitmark_ia00', QUARTER), 72: shown('rp_hitmark_q_ia02'), 91: shown('rp_starplane_h_ia01'),
            96: shown('rp_hitmarkhalf10', HALF), 70: shown('rp_petal_h_ia'), 71: shown('rp_spinring_q00')}
    main.update({first + i: smoke(i) for first in (14, 64, 74, 80) for i in range(6)})
    main.update({i: sparkles for i in range(28, 60)})
    whole, half, quarter = round_(.5, .5), round_(1, .5), round_(1, 1)
    main.update({8: quarter, 20: quarter, 21: quarter, 86: half, 87: whole, 3: dots, 22: dots, 90: dots})
    main.update({i: redrawn for i in (0, 1, 4, 5, 6, 7, 11, 23, 24, 25, 26, 60, 61, 63, 73, 88, 92, 93, 94, 97)})
    return {
        'spl': main,
        'mgvs_spl': {3: whole, 4: half, 6: dots, 1: redrawn, 0: shown('rp_hitmark_ia00', QUARTER), 2: shown('rp_smokemild_ia00', QUARTER), 5: shown('rp_starplane_h_ia01')},
        'spl_b01_kpa': {2: quarter, 1: shown('rp_fireballchip00')},
        'spl_b02_snw': {3: shown('rp_ring_q_00'), 7: shown('temp_rp_sandbasic_ia00'), 20: redrawn},
        'spl_b06_tnk': {2: shown('rp_hitmark_ia00', QUARTER)},
        'spl_b07_tjg': {5: shown('rp_hitmark_ia00', QUARTER), 8: redrawn, 9: redrawn, 10: shown('rps_hitmark_ia00', HALF)},
        'spl_b08_lkp': {9: quarter, 13: quarter, 1: shown('rp_gabonballb'), 2: shown('rp_rocksmall_ia00', SPLINTER), 3: shown('rp_gabonballa'), 4: shown('rp_smokemild_ia00', QUARTER),
                        7: shown('rp_fireballchip00'), 25: shown('rp_hitmark_q_ia02')},
        'spl_coursesel': {10: quarter, 7: shown('rp_ring_q_00'), 42: shown('rp_spinring_q00')},
        'spl_demo': {3: shown('rps_hitmark_ia00', HALF)},
    }


def from_wii(p):
    """The same table, of what a pack for Dolphin (dolphin.Pack) has: the Wii game's, which are gray too."""
    out = {}

    def put_in(name, at, box=(0, 0, 1, 1)):
        a = p.get(name)
        if a is not None:
            h, w = a.shape[:2]
            a = a[int(box[1] * h):int(box[3] * h), int(box[0] * w):int(box[2] * w)]
            for file, number in at:
                out.setdefault(file, {})[number] = lambda old: tinted(put(a, old), old)
    clouds = p.all(dolphin.SMOKE)
    if clouds:                                              # (its own has eight steps, each as large in its picture as the DS's)
        for i, k in enumerate((0, 2, 4, 5, 6, 7)):
            how = whole(clouds[k])
            out.setdefault('spl', {}).update({first + i: how for first in (14, 64, 74, 80)})
    put_in(dolphin.HIT, (('spl', 1), ('spl', 27), ('mgvs_spl', 0)), QUARTER)
    put_in(dolphin.RING, (('spl_b02_snw', 3), ('spl_coursesel', 7)))
    put_in(dolphin.CHIP, (('spl_b01_kpa', 1), ('spl_b08_lkp', 7)))
    a = p.get(dolphin.SPARKLES)
    if a is not None:                                       # (the large one of its three: its left half, twice)
        ys, xs = np.nonzero(a[..., 3] > 24)
        x, y, left, low = int(xs[ys == ys.max()].mean()), int(ys[xs == xs.min()].mean()), xs.min(), ys.max() + 1
        half = a[max(2 * y - low, 0):low, left:x]
        star = np.concatenate([half, half[:, ::-1]], 1)
        out.setdefault('spl', {}).update({i: sparkles_of(star) for i in range(28, 60)})
    return out


def whole(a):
    """All of a picture, in the DS's colors."""
    a = things.resize(a, T, T)
    return lambda old: tinted(a, old)


def sparkles_of(star):
    """This one wherever the DS has one."""
    def make(old):
        k, out = T / old.shape[1], np.zeros((T, T, 4), np.float32)
        for part in spots(old):
            ys, xs = np.nonzero(part)
            r = (xs.max() + 1 - xs.min()) / 2 + .7
            x0, y0 = (int(round(((v.min() + v.max() + 1) / 2 - r) * k)) for v in (xs, ys))
            n = int(round(2 * r * k))
            a = things.resize(star, n, n)
            cut = [slice(max(v, 0), min(v + n, T)) for v in (y0, x0)]
            a = a[cut[0].start - y0:cut[0].stop - y0, cut[1].start - x0:cut[1].stop - x0]
            out[cut[0], cut[1]] = np.where(a[..., 3:] > out[cut[0], cut[1], 3:], a, out[cut[0], cut[1]])
        return tinted(out, old)
    return make


def make(files, d):
    """As flats.make: every file has its own copies of what it shares with others, which are taken once."""
    e, known, out = Effects(d), {}, []
    new_ones = table()
    for name, own in from_wii(d.pictures).items():
        new_ones[name].update(own)
    lists = {name[:-4]: particles(data) for name, data in files.items() if name.endswith('.spa')}
    for name, new in new_ones.items():
        for i, how in new.items():
            if i < len(lists[name]):
                param, data, colors = lists[name][i]
                known.setdefault((param, data, colors.tobytes()), ('%s_%d' % (name, i), how))
    done = set()
    for name, list_ in lists.items():
        for param, data, colors in list_:
            key = param, data, colors.tobytes()
            if key in known and key not in done:
                done.add(key)
                title, how = known[key]
                old = common.Texture(param, data, b'', colors).rgba().astype(np.float32)
                a = how(old, e) if how.__code__.co_argcount == 2 else how(old)
                out.append((title, param, data, b'', colors, np.clip(a + .5, 0, 255).astype(np.uint8), 0))
    return out


if __name__ == '__main__':                      # effects.py ROM ROMFS OUT.png [FOLDER]: the DS's and the new ones beside each other
    import sys
    from PIL import Image
    import deluxe
    import nsbmd
    files = {os.path.basename(n): v for n, v in nsbmd.files(sys.argv[1]) if n.endswith('.spa')}
    made = make(files, deluxe.Deluxe(*sys.argv[2:3], *sys.argv[4:]))
    out = Image.new('RGB', (10 * 230, -(-len(made) // 10) * 116), (70, 76, 110))
    for i, (name, param, a, b, colors, new, loop) in enumerate(made):
        t = common.Texture(param, a, b, colors)
        for k, p in enumerate((Image.fromarray(t.rgba()).resize((108, 108), 0), Image.fromarray(new).resize((108, 108), Image.LANCZOS))):
            out.paste(p, (i % 10 * 230 + k * 110, i // 10 * 116), p)
    out.save(sys.argv[3])
    print(len(made), out.size)
