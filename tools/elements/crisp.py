"""Small pictures of flat shapes (letters, signs) enlarged with sharp edges, where nothing better is there.

Between two colors a small picture has a few mixed pixels, which say where the edge is. Enlarged smoothly the edge is wide; here
it is made as narrow as one drawn at the new size: at each place the lightest and darkest colors around say what is on its two sides.
"""
import numpy as np
from PIL import Image


def bigger(a, k, how):
    return np.asarray(Image.fromarray(a).resize((a.shape[1] * k, a.shape[0] * k), how), np.float32)


def channel(a, k, soft):
    """One channel, 0 to 255; soft: how much the steps of slanted edges are smoothed first, in its pixels."""
    a = np.pad(a.astype(np.float32), 4, mode='edge')
    around = np.stack([np.roll(a, (y, x), (0, 1)) for y in (-1, 0, 1) for x in (-1, 0, 1)])
    low, high = (bigger(v, k, Image.BILINEAR) for v in (around.min(0), around.max(0)))
    if soft:                                                    # (Pillow blurs no floats: two passes of a small kernel)
        w = np.array([soft / 4, 1 - soft / 2, soft / 4], np.float32)
        for axis in (0, 1):
            a = w[0] * np.roll(a, 1, axis) + w[1] * a + w[2] * np.roll(a, -1, axis)
    v = bigger(a, k, Image.BICUBIC)
    at = np.clip(((v - low) / np.maximum(high - low, 1) - .5) * k * .6 + .5, 0, 1)
    return (low + (high - low) * at)[4 * k:-4 * k, 4 * k:-4 * k]


def enlarge(a, k, soft=1.0):
    """A picture (RGBA, 0 to 255), k times as large. What is outside of it counts as black: it has black edges."""
    a = np.asarray(a, np.float32)
    show = channel(a[..., 3], k, soft)
    rgb = np.dstack([channel(a[..., i] * a[..., 3] / 255, k, soft) for i in range(3)])
    rgb = np.clip(rgb * 255 / np.maximum(show, 1)[..., None], 0, 255)
    return np.dstack([rgb, show]).astype(np.float32)
