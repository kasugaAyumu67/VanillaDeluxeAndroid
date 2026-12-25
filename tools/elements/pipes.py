"""New Super Mario Bros. U Deluxe's pipes in place of the DS game's: for make.py.

The DS puts its pipes together from squares of 16x16 with a texture each (decomp/src/Graphics/PipeRenderer.cpp): ends, the pipe between them,
crossings and broken ends, for four directions and in three colors, and the mini ones. Deluxe has a model of an end and one of the
pipe between (a unit is a DS pixel) and a picture of a ball for each color: what looks the ball's way has the ball's color there. Its
tileset's pictures of pipes are for its editor only: they don't show in the game.

Deluxe has no crossings and broken ends. The crossings are one pipe before the other, the broken ends have the shape of the DS's.
"""
import numpy as np
from PIL import Image

import common
import deluxe
import nsbmd

T = 256                                         # new pixels to a square
U = T // 16                                     # and to a unit
UP, LEFT, DOWN, RIGHT = 0, 1, 2, 3              # where an end's mouth is: quarter turns

# The squares of I_dokan.nsbtx and I_mamedokan.nsbtx: (what, half) for the large ones.
LARGE = {'I_do_lu': ('up', 'l'), 'I_do_ru': ('up', 'r'), 'I_do_d_ld': ('down', 'l'), 'I_do_d_rd': ('down', 'r'),
         'I_do_ld': ('upright', 'l'), 'I_do_rd': ('upright', 'r'), 'I_do_yoko_u': ('flat', 'u'), 'I_do_yoko_d': ('flat', 'd'),
         'I_do_yoko_lu': ('left', 'u'), 'I_do_yoko_ld': ('left', 'd'), 'I_do_yoko_ru': ('right', 'u'), 'I_do_yoko_rd': ('right', 'd')}
MINI = {'I_mamedokan_u': 'up', 'I_mamedokan_d': 'down', 'I_mamedokan_l': 'left', 'I_mamedokan_r': 'right', 'I_mamedokan_tt': 'upright',
        'I_mamedokan_yt': 'flat'}
BROKEN = {'I_do_ashiba_l': 'l', 'I_do_ashiba_ld': 'l', 'I_do_ashiba_r': 'r', 'I_do_ashiba_rd': 'r',
          'I_do_hahen_l': 'l', 'I_do_hahen_ld': 'l', 'I_do_hahen_r': 'r', 'I_do_hahen_rd': 'r'}
MINI_BROKEN = ('I_mamedokan_a_d', 'I_mamedokan_a_u', 'I_mamedokan_h_d', 'I_mamedokan_h_u')
COLORS = (('green', 0, 0), ('red', 1, 256), ('yellow', 2, 512))         # Deluxe's picture, the DS's first color


def draw(d, model, color, turn, size, center, over=3):
    """A pipe's model, turned by quarters, size and center (what is in the picture's middle) in units."""
    f = d.game.model('obj_dokan')
    ball = deluxe.picture(f.textures['obj_dokan.%d' % color]).astype(np.float32)
    ball[..., 3] = 255
    w, h, k = size[0] * U * over, size[1] * U * over, U * over
    out, depth = np.zeros((h, w, 4), np.float32), np.full((h, w), -1e9, np.float32)
    c, s = ((1, 0), (0, 1), (-1, 0), (0, -1))[turn]
    r = np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]], np.float64)
    for shape in f.models[model].shapes:
        p, n = shape.position @ r.T, shape.normal @ r.T
        n = n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-6)
        seen = np.stack([n[:, 0] * .5 + .5, .5 - n[:, 1] * .5], 1)
        place = np.stack([w / 2 + (p[:, 0] - center[0]) * k, h / 2 - (p[:, 1] - center[1]) * k, p[:, 2]], 1)
        faces = shape.index.reshape(-1, 3)
        shade = np.asarray(shape.color[0] if isinstance(shape.color, (list, tuple)) else shape.color)[:, 0]
        deluxe.raster(out, depth, place[faces], seen[faces], shade[faces], np.zeros(faces.shape), ball, (2, 2))
    a = out[..., 3:]
    small = np.concatenate([out[..., :3] * a, a], -1).reshape(h // over, over, w // over, over, 4).mean((1, 3))
    small[..., :3] /= np.maximum(small[..., 3:], 1e-6)
    small[..., 3] *= 255
    return np.clip(small, 0, 255)


def on(under, a):
    """a on a picture without holes where a is."""
    show, below = a[..., 3:] / 255, under[..., 3:] / 255
    whole = show + below * (1 - show)
    return np.concatenate([(a[..., :3] * show + under[..., :3] * below * (1 - show)) / np.maximum(whole, 1e-6), whole * 255], -1)


def spread(mask):
    """A mask of 16x16 as large as the new square, with slanted edges in place of its steps."""
    size = (T * 20 // 16,) * 2
    m = Image.fromarray(np.pad(mask.astype(np.float32), 2, 'edge')).resize((60, 60), Image.BOX)
    m = np.asarray(m.resize((20 * 3 // 2,) * 2, Image.BOX).resize(size, Image.BICUBIC))
    edge = T * 2 // 16
    return np.clip((m[edge:edge + T, edge:edge + T] - .45) * 9 + .5, 0, 1)


def broken(whole, px, body, colors, own=None):
    """whole, cut off as the DS's picture px is, whose pipe without the damage is body (both of numbers, 0: nothing) in the
    colors own if they aren't px's."""
    light, light_body = (common.rgb(c).astype(np.float32) @ [.3, .59, .11] for c in (colors, colors if own is None else own))
    there = px > 0
    for x in range(16):                         # (beside the pipe nothing is cut)
        if not body[:, x].any():
            near = min((c for c in range(16) if body[:, c].any()), key=lambda c: abs(c - x))
            there[:, x] = there[:, near]
    ratio = np.where((px > 0) & (body > 0), (light[px] + 8) / (light_body[body] + 8), 1)
    dark = spread(ratio < .72)[..., None]
    out = whole.copy()
    out[..., :3] *= 1 - .68 * dark
    out[..., 3] *= spread(there)
    return out


def joint(d, model, wide):
    """The plate where pipes meet."""
    key = ('model', 'obj_dokan_joint', model)
    if key not in d.cache:
        d.draw('obj_dokan_joint', model, (8, 8), .1, (0, 0, 0))
        for part in d.cache[key]:
            part[4][..., 3] = 255
    a = d.draw('obj_dokan_joint', model, (T * wide, T * wide), U * wide * 16 / {'obj_dokan_joint': 33.6, 'obj_dokan_jointS': 16.8}[model], (0, 0, 0))
    return a.astype(np.float32)


def squares(d, files):
    """(name, the DS's texture's parameters, its data, its colors, its new picture) of each."""
    def named(name):
        f = files[name + '.nsbtx']
        at = f.find(b'TEX0')
        first = at + int.from_bytes(f[at + 0x0E:at + 0x10], 'little')
        return dict(zip([n for n, _ in nsbmd.dictionary(f, first)], nsbmd.textures(f)))

    def numbers(texture):
        return np.frombuffer(texture[1], np.uint8).reshape(16, 16)

    half = {'l': np.s_[:, :T], 'r': np.s_[:, T:], 'u': np.s_[:T], 'd': np.s_[T:]}
    pipes = named('I_dokan')
    for color, ball, first in COLORS:
        parts = {'upright': draw(d, 'obj_dokan_B', ball, UP, (32, 16), (0, 0)), 'flat': draw(d, 'obj_dokan_B', ball, LEFT, (16, 32), (0, 0))}
        for what, turn, size, center in (('up', UP, (32, 16), (0, 8)), ('left', LEFT, (16, 32), (-8, 0)), ('down', DOWN, (32, 16), (0, -8)),
                                         ('right', RIGHT, (16, 32), (8, 0))):
            parts[what] = draw(d, 'obj_dokan_A', ball, turn, size, center)
        new = {name: parts[what][half[side]] for name, (what, side) in LARGE.items()}
        for x in 'lr':
            for y in 'ud':
                upright, flat = parts['upright'][half[x]], parts['flat'][half[y]]
                new['I_do_kousa_t_' + x + y] = on(flat, upright)
                new['I_do_kousa_y_' + x + y] = on(upright, flat)
        for name, side in BROKEN.items():
            new[name] = broken(parts['upright'][half[side]], numbers(pipes[name]), numbers(pipes['I_do_%sd' % side]), pipes[name][2][first:])
        assert set(new) == set(pipes), set(new) ^ set(pipes)
        for name, a in new.items():
            yield name + ' ' + color, pipes[name][0], pipes[name][1], pipes[name][2][first:first + 256], a
        if color == 'green':                    # (what flies away when one breaks)
            for side in 'lr':
                t, = nsbmd.textures(files['I_do_hahen_%s.nsbtx' % side])
                yield 'flying ' + side, *t, broken(parts['upright'][half[side]], numbers(t), numbers(pipes['I_do_%sd' % side]), t[2], pipes['I_do_ld'][2])

    mini = named('I_mamedokan')
    parts = {'upright': draw(d, 'obj_dokan_mame_B', 0, UP, (16, 16), (0, 0)), 'flat': draw(d, 'obj_dokan_mame_B', 0, LEFT, (16, 16), (0, 0))}
    for what, turn, center in (('up', UP, (0, 8)), ('left', LEFT, (-8, 0)), ('down', DOWN, (0, -8)), ('right', RIGHT, (8, 0))):
        parts[what] = draw(d, 'obj_dokan_mame_A', 0, turn, (16, 16), center)
    new = {name: parts[what] for name, what in MINI.items()}
    new['I_mamedokan_tate'], new['I_mamedokan_yoko'] = on(parts['flat'], parts['upright']), on(parts['upright'], parts['flat'])
    for name in MINI_BROKEN:
        new[name] = broken(parts['upright'], numbers(mini[name]), numbers(mini['I_mamedokan_tt']), mini[name][2])
    assert set(new) == set(mini), set(new) ^ set(mini)
    for name, a in new.items():
        yield name, *mini[name], a

    plate = joint(d, 'obj_dokan_joint', 2)
    for x in 'lr':
        for y in 'ud':
            name = 'I_do_kanagu_' + x + y
            yield name, *nsbmd.textures(files[name + '.nsbtx'])[0], plate[half[y]][half[x]]
    yield 'I_mamedokan_tome', *nsbmd.textures(files['I_mamedokan_tome.nsbtx'])[0], joint(d, 'obj_dokan_jointS', 1)


def make(files, romfs):
    """The same as a list, for a process of its own."""
    return list(squares(deluxe.Deluxe(romfs), files))
