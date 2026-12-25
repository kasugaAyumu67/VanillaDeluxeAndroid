"""A character's own flag, in place of Mario's on the castles and at the checkpoints, and as a picture for the HUD's strip: cloth of the
character's color with its face on a white disc."""
import colorsys
import struct

import numpy as np
from PIL import Image, ImageFilter

import figure
import make_pack
import nsbmd

FILE = 'enemy/s_flag.nsbmd'
IS_FLAG = 4                                             # (beside figure.IS_FACE: the picture)
# The cloth in the DS's model: x from the pole to its end, y; and how high the pole is.
LEFT, RIGHT, LOW, HIGH, TOP = -1.2, -26.5, 20.6, 38.2, 42
ACROSS, DOWN = 24, 10


def color(fig):
    """What color it is: the one that most of the clear colors that are seen of it have, RGB 0 to 1."""
    amounts, sums = np.zeros(24), np.zeros((24, 3))
    for number, _, faces in fig.shapes:
        p = fig.position[faces]
        area = np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1)
        c = fig.color[faces].mean(1)
        if number >= 0:
            sheet = fig.pictures[number]
            at = np.floor(fig.uv[faces].mean(1) * [sheet.shape[1], sheet.shape[0]]).astype(int) % [sheet.shape[1], sheet.shape[0]]
            c = c * sheet[at[:, 1], at[:, 0], :3] / 255
        c = np.clip(c, 0, 1)
        most, least = c.max(1), c.min(1)
        clear = np.where(most > .2, (most - least) / np.maximum(most, 1e-6), 0)
        # (skin and leather count for less than what it wears)
        hue = np.array([colorsys.rgb_to_hsv(*x)[0] for x in c]) * 24
        much = area * clear ** 2 * np.where((hue > .8) & (hue < 3) & (clear < .7), .25, 1)
        for i in range(24):
            near = np.clip(1.5 - np.abs((hue - i + 12) % 24 - 12), 0, 1) * much
            amounts[i] += near.sum()
            sums[i] += near @ c
    i = amounts.argmax()
    if amounts[i] <= 0:
        return np.array([.9, .1, .1])
    h, s, _ = colorsys.rgb_to_hsv(*(sums[i] / amounts[i]))
    return np.array(colorsys.hsv_to_rgb(h, max(s, .8), .85))


def cloth(face, tint, wide, high):
    """The cloth as a picture, RGBA; face: figure.face's."""
    y, x = np.mgrid[0:high, 0:wide] + .5
    out = np.ones((high, wide, 3)) * tint
    edge = np.minimum(np.minimum(y, high - y), np.minimum(x, wide - x)) / high
    out *= np.where(edge < .045, .72, 1)[..., None]
    r = np.hypot(x - wide / 2, y - high / 2) / high
    disc = np.clip((.41 - r) * high / 1.5 + .5, 0, 1)[..., None]
    out = out * (1 - disc) + disc
    size = int(round(high * .74))
    f = np.asarray(Image.fromarray(face).resize((size, size), Image.LANCZOS), float) / 255     # (times how opaque it is)
    top, left = (high - size) // 2, (wide - size) // 2
    part = out[top:top + size, left:left + size]
    out[top:top + size, left:left + size] = np.clip(part * (1 - f[..., 3:]) + f[..., :3], 0, 1)
    return out


def rgba(a, show=None):
    return np.round(np.dstack([a, np.ones(a.shape[:2]) if show is None else show]) * 255).astype(np.uint8)


def picture(face, tint, across=256):
    """For the HUD, waving at the right of its pole, which is not in it; the colors times how opaque it is."""
    finer = 4
    n = across * finer
    wide, high, left = int(n * .9), int(n * .64), n // 24
    a, out, show = cloth(face, tint, wide, high), np.zeros((n, n, 3)), np.zeros((n, n), bool)
    line, top = max(n // 48, 2), int(n * .17)
    for x in range(wide):
        lift = int(round(np.sin(x / wide * 5.2) * n * .035 * min(x / wide * 3, 1)))
        shade = 1 + .1 * np.cos(x / wide * 5.2 + .5)
        out[top + lift:top + lift + high, x + left] = np.clip(a[:, x] * shade, 0, 1)
        show[top + lift:top + lift + high, x + left] = True
    around = np.array(Image.fromarray(show).convert('L').filter(ImageFilter.MaxFilter(line * 2 + 1))) > 0
    out[around & ~show] = .06, .06, .09
    small = lambda v: v.reshape(across, finer, across, finer, -1).mean((1, 3))
    return rgba(small(out * around[..., None]), small(around.astype(float))[..., 0])


def add(pack, files, face, tint):
    """Both, to a make_pack.Pack."""
    pack.bindings.append((IS_FLAG, 0, pack.texture(None, make_pack.texture('', picture(face, tint)))))
    ds, = nsbmd.read(files[FILE])
    a = Image.fromarray(rgba(cloth(face, tint, 720, 504))).resize((512, 512), Image.LANCZOS)
    sheet = pack.texture(None, make_pack.texture('', np.asarray(a)))
    white = pack.texture(None, make_pack.texture('', np.full((4, 4, 4), 255, np.uint8)))
    light = pack.texture(None, make_pack.texture('', figure.daylight()))
    kind = np.dtype([('p', '<f4', 3), ('n', '<f4', 3), ('uv', '<f4', 2), ('j', 'u1', 4), ('w', 'u1', 4), ('c', 'u1', 4)])
    names = [j.name for j in ds.joints]
    root, pole, near, far = (names.index(n) for n in ('all_loot', 'pole', 'flag1', 'flag2'))
    corners, index, ranges = [], [], []

    def put(position, normal, uv, joints, weights, tone, faces, material):
        v = np.zeros(len(position), kind)
        v['p'], v['n'], v['uv'], v['j'] = position, normal, uv, joints
        w = np.round(np.asarray(weights) * 255).astype(int)
        w[np.arange(len(w)), w.argmax(1)] += 255 - w.sum(1)
        v['w'], v['c'] = w, [*tone, 255]
        ranges.append((material, sum(len(i) for i in index), faces.size))
        index.append((faces + sum(len(c) for c in corners)).astype('<u4').ravel())
        corners.append(v)

    def around(rings, tone, sides=20):
        """A round thing on the pole's line: rings of (height, radius, the normal's own height)."""
        a = np.arange(sides + 1) / sides * 2 * np.pi
        ring = np.stack([np.cos(a), np.zeros(sides + 1), np.sin(a)], 1)
        p = np.concatenate([ring * r + [0, y, 0] for y, r, _ in rings])
        n = np.concatenate([ring * np.sqrt(1 - t * t) + [0, t, 0] for _, _, t in rings])
        grid = np.arange(len(p)).reshape(len(rings), -1)
        f = np.stack([grid[:-1, :-1], grid[:-1, 1:], grid[1:, 1:], grid[:-1, :-1], grid[1:, 1:], grid[1:, :-1]], -1).reshape(-1, 3)
        put(p, n, np.zeros((len(p), 2)), [pole, 0, 0, 0], np.tile([1., 0, 0, 0], (len(p), 1)), tone, f, 1)
    around([(0, 1.05, 0), (TOP - 2.2, 1.05, 0)], (236, 240, 246))
    t = np.linspace(-np.pi / 2, np.pi / 2, 11)
    around([(TOP - .6 + 2.3 * np.sin(a), 2.3 * np.cos(a), np.sin(a)) for a in t], (255, 206, 40))

    # The cloth: each column goes with the two joints that it is between.
    u, v = np.meshgrid(np.linspace(0, 1, ACROSS + 1), np.linspace(0, 1, DOWN + 1))
    x = LEFT + (RIGHT - LEFT) * u
    p = np.stack([x, HIGH + (LOW - HIGH) * v, np.zeros(x.shape)], -1).reshape(-1, 3)
    smooth = lambda k: k * k * (3 - 2 * k)
    a, b = smooth(np.clip((-x - 1) / 7, 0, 1)), smooth(np.clip((-x - 8) / 12, 0, 1))
    weights = np.stack([1 - a, a * (1 - b), a * b, np.zeros(x.shape)], -1).reshape(-1, 4)
    grid = np.arange(x.size).reshape(x.shape)
    f = np.stack([grid[:-1, :-1], grid[1:, :-1], grid[1:, 1:], grid[:-1, :-1], grid[1:, 1:], grid[:-1, 1:]], -1).reshape(-1, 3)
    # (it goes to the left from its pole, and is seen from the front: its picture's left is at its end)
    put(p, np.tile([0, .25, .97], (len(p), 1)), np.stack([1 - u, v], -1).reshape(-1, 2), [pole, near, far, 0], weights, (255, 255, 255), f, 0)

    looks = lambda t: struct.pack('<4i2I4fI4i', t, light, -1, -1, 1, 1, 1, 1, 1, 1, 0, t, t, t, t)
    bones = [(-1, i, -2, -1, np.asarray(j.rest)[:3, 3], np.eye(3), np.asarray(j.rest)[:3, 3]) for i, j in enumerate(ds.joints)]
    pack.bindings.append((make_pack.IS_ENEMY, ds.key, len(pack.models)))
    pack.models.append(make_pack.pack_model('flag', bones, [np.linalg.inv(j.rest) for j in ds.joints], [looks(sheet), looks(white)], None, ranges,
                                            np.concatenate(corners), np.concatenate(index), []))
