"""New Super Mario Bros. U Deluxe's signs for the places on the map (tower, castle, ...), as in "World 1-": for make.py.

They are characters of its font of pictures, about 70 pixels wide. Upscayl (see tools/textures/enlarge.py) makes them four times as
large; without it crisp.py does. Two are put together: the cannon from Deluxe's model of one, and Bowser's castle from its
castle and Bowser's emblem.
"""
import os
import tempfile

import numpy as np
from PIL import Image, ImageFilter

import crisp
import enlarge
from deluxe import Deluxe

SIGNS = {'tower': '@', 'castle': 'A', 'ghost': 'B', 'arrow': 'P', 'house': 'Q', 'emblem': 'U', 'pipe': 'W'}
EDGE = 8                                        # empty pixels around each, before


def larger(pictures):
    """Four times as large. Outside of their black outlines they count as black, so nothing else gets into the edges."""
    if not os.path.exists(enlarge.U):
        return {name: crisp.enlarge(np.pad(a, ((EDGE, EDGE), (EDGE, EDGE), (0, 0))), 4) for name, a in pictures.items()}
    parts, done = {}, {}
    for name, a in pictures.items():
        a = np.pad(a, ((EDGE, EDGE), (EDGE, EDGE), (0, 0))).astype(np.float32)
        parts['rgb', name] = Image.fromarray((a[..., :3] * a[..., 3:] / 255).astype(np.uint8))
        parts['alpha', name] = Image.fromarray(np.repeat(a[..., 3:], 3, -1).astype(np.uint8))
    with tempfile.TemporaryDirectory() as work:
        os.makedirs(work + '/in')
        for (kind, name), p in parts.items():
            p.save('%s/in/%s_%s.png' % (work, kind, name))
        enlarge.run(work + '/in', work + '/out', 'upscayl-lite-4x')
        for kind, name in parts:
            with Image.open('%s/out/%s_%s.png' % (work, kind, name)) as p:
                done[kind, name] = p.convert('RGB')
    out = {}
    for name in pictures:
        rgb, alpha = (np.asarray(done[kind, name], np.float32) for kind in ('rgb', 'alpha'))
        alpha = np.clip((alpha[..., :1] - 8) * 255 / 239, 0, 255)
        out[name] = np.concatenate([np.clip(rgb * 255 / np.maximum(alpha, 1), 0, 255), alpha], -1)
    return out


def over(below, a, x, y):
    h, w = a.shape[:2]
    part = below[y:y + h, x:x + w]
    show, was = a[..., 3:] / 255, part[..., 3:] / 255
    all_ = show + was * (1 - show)
    part[..., :3] = (a[..., :3] * show + part[..., :3] * was * (1 - show)) / np.maximum(all_, 1e-3)
    part[..., 3:] = all_ * 255


def outlined(a, width):
    """With a black line around it."""
    a = np.pad(a, ((width + 2, width + 2), (width + 2, width + 2), (0, 0)))
    y, x = np.mgrid[-width:width + 1, -width:width + 1]
    alpha = Image.fromarray(a[..., 3].astype(np.uint8))
    wide = np.zeros(a.shape[:2], np.float32)
    for dy, dx in zip(*(v[(abs(np.hypot(x, y) - width) < .8)] for v in (y, x))):
        wide = np.maximum(wide, np.roll(np.asarray(alpha), (dy, dx), (0, 1)))
    out = np.zeros_like(a)
    out[..., 3] = np.maximum(wide, a[..., 3])
    out[..., 3] = np.asarray(Image.fromarray(out[..., 3].astype(np.uint8)).filter(ImageFilter.GaussianBlur(1)))
    over(out, a, 0, 0)
    return out


def cannon(d):
    """Deluxe's cannon, its mouth to the upper left and its bands yellow, as the DS's."""
    k = 5
    whole = np.zeros((40 * k, 66 * k, 4), np.float32)
    gold = np.array([1.5, 1.2, .22], np.float32)
    for model, x, left, width in (('houdai_body', 22, -8, 16), ('houdai_body', 30, -8, 16), ('houdai_mouth', 32, -8, 30), ('houdai_root', 13, -11, 19)):
        a = d.draw('houdai', model, (width * k, 40 * k), k, (left + width / 2, 0, 0)).astype(np.float32)
        a[..., :3] = 255 * (a[..., :3] / 255) ** .75                    # (as light as the other signs)
        if model != 'houdai_body':
            band = np.arange(a.shape[1])[None, :, None] / k + left > (7 if model == 'houdai_mouth' else -99)
            light = a[..., :3].max(-1, keepdims=True)
            a[..., :3] = np.where(band & (light > 70), np.clip(light * gold, 0, 255), a[..., :3])
        over(whole, a, (x + left) * k, 0)
    # The mouth: the model is open there, and looked at from the side.
    y, x = np.mgrid[:40 * k, :66 * k]
    far = np.hypot((x - 53 * k) / (7.5 * k), (y - 20 * k) / (17 * k))[..., None]
    shade = 1 - .45 * y[..., None] / (40 * k)
    ring = np.concatenate([np.array([255, 214, 40]) * shade, np.clip((1 - far) * 40, 0, 1) * 255], -1).astype(np.float32)
    hole = np.concatenate([np.full(y.shape + (3,), 14.0), np.clip((.76 - far) * 40, 0, 1) * 255], -1).astype(np.float32)
    over(whole, ring, 0, 0)
    over(whole, hole, 0, 0)
    show = whole[..., 3:] / 255
    p = np.concatenate([whole[..., :3] * show, whole[..., 3:]], -1)[:, ::-1]
    side = int(np.hypot(*p.shape[:2])) + 4
    p = np.pad(p, (((side - p.shape[0]) // 2,) * 2, ((side - p.shape[1]) // 2,) * 2, (0, 0)))
    p = np.stack([np.asarray(Image.fromarray(p[..., c]).rotate(-45, Image.BICUBIC)) for c in range(4)], -1).clip(0, 255)
    p[..., :3] /= np.maximum(p[..., 3:] / 255, 1e-3)
    return outlined(p, 15)


def make(romfs):
    """name -> picture (RGBA, float, 0 to 255)."""
    d = Deluxe(romfs)
    f = d.font('PictureFontOutline_42_RGBA8')
    pictures = {}
    for name, c in SIGNS.items():
        n = f.map[ord(c)]
        x, y = n % f.across * (f.w + 1) + 1, n // f.across * (f.h + 1) + 1
        pictures[name] = f.sheet[y:y + f.h, x:x + f.w]
    out = larger(pictures)
    out['cannon'] = cannon(d)
    # Bowser's castle: his emblem in front of the castle's gate.
    emblem = Image.fromarray(out.pop('emblem').astype(np.uint8))
    ys, xs = np.nonzero(np.asarray(emblem)[..., 3] > 8)
    emblem = emblem.crop((xs.min(), ys.min(), xs.max() + 1, ys.max() + 1)).resize((150, 150), Image.LANCZOS)
    whole = out['castle'].copy()
    ys, xs = np.nonzero(whole[..., 3] > 8)
    a = outlined(np.asarray(emblem, np.float32), 8)
    over(whole, a, int(xs.min() + xs.max() + 1 - a.shape[1]) // 2, int(ys.max() + 1 - a.shape[0]))
    out['bowser'] = whole
    return out
