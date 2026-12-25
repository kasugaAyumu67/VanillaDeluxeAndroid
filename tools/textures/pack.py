"""Step 3: the pack, from the enlarged sheets.

    python tools/textures/pack.py WORK PACK.nsmbhd

A picture's colors are the upscaler's, less how far they are from the game's when made small again (it shifts them a
little), and never darker or lighter than what the game has around that place (it draws outlines where there are none); its
edges are the enlarged alpha. Where it made up something else (it strays too far), the picture is enlarged plainly.
The file is described in pc/render/hdtex.cpp.
"""
import collections
import os
import pickle
import struct
import sys
from concurrent.futures import ProcessPoolExecutor

import numpy as np
import zstandard
from PIL import Image

Image.MAX_IMAGE_PIXELS = None
CLASSES = (256, 512, 1024, 2048)
STRAY = 8        # (of 255, on average) how far from the game's colors is too far
OVER = 5


def resize(x, w, h, how):
    return np.stack([np.asarray(Image.fromarray(x[..., c].astype(np.float32)).resize((w, h), how)) for c in range(x.shape[2])], -1)


def blur(x, s):
    r = int(s * 3 + .5)
    k = np.exp(-np.arange(-r, r + 1) ** 2 / (2 * s * s)).astype(np.float32)
    k /= k.sum()
    for axis in (0, 1):
        p = np.pad(x, [(r, r) if i == axis else (0, 0) for i in range(3)], mode='edge')
        x = sum(k[i] * np.take(p, np.arange(i, i + x.shape[axis]), axis) for i in range(2 * r + 1))
    return x


def shift(x, by, axis):
    """x moved by one, its edge repeated."""
    n = x.shape[axis]
    return np.take(x, np.clip(np.arange(n) - by, 0, n - 1), axis)


def pixels(im, w, h):
    """RGBA8 as it is stored: each byte less the one a pixel to the left; and compressed."""
    assert im.shape == (h, w, 4), im.shape
    d = im.copy()
    d[:, 1:] -= im[:, :-1]
    return zstandard.ZstdCompressor(level=12).compress(d.tobytes())


def sheet(job):
    work, n, items = job
    src = np.asarray(Image.open('%s/rgb/%05d.png' % (work, n)).convert('RGB')).astype(np.float32)
    big = Image.open('%s/rgb16/%05d.png' % (work, n)).convert('RGB')
    H, W = src.shape[:2]
    drift = blur(src - np.asarray(big.reduce(16)).astype(np.float32), 1.0)
    low, high = src, src
    for axis in (0, 1):
        low = np.minimum(np.minimum(low, shift(low, 1, axis)), shift(low, -1, axis))
        high = np.maximum(np.maximum(high, shift(high, 1, axis)), shift(high, -1, axis))
    half = np.asarray(big.reduce(2))
    whole = np.asarray(big) if any(i['kind'] == 3 for i in items) else None
    path = '%s/alpha/%05d.png' % (work, n)
    alpha = alpha4 = None
    if os.path.exists(path):
        alpha = np.asarray(Image.open(path).convert('L')).astype(np.float32)
        alpha4 = np.asarray(Image.open('%s/alpha4/%05d.png' % (work, n)).convert('L')).astype(np.float32)
    out = []

    def cut(x, y, w, h, to_w, to_h, kind, format):
        """A part of the sheet, enlarged to to_w x to_h."""
        s = 16 if kind == 3 else 8
        p = 4                                             # (around it, for the filters)
        x0, y0, x1, y1 = max(x - p, 0), max(y - p, 0), min(x + w + p, W), min(y + h + p, H)
        a = (whole if s == 16 else half)[y0 * s:y1 * s, x0 * s:x1 * s].astype(np.float32)
        a = a + resize(drift[y0:y1, x0:x1], a.shape[1], a.shape[0], Image.BICUBIC)
        a = np.clip(a, resize(low[y0:y1, x0:x1], a.shape[1], a.shape[0], Image.BILINEAR) - OVER,
                    resize(high[y0:y1, x0:x1], a.shape[1], a.shape[0], Image.BILINEAR) + OVER)
        a = a[(y - y0) * s:(y - y0 + h) * s, (x - x0) * s:(x - x0 + w) * s]
        own = src[y:y + h, x:x + w]
        if (to_w, to_h) != (w * s, h * s):
            a = resize(np.clip(a, 0, 255), to_w, to_h, Image.LANCZOS if to_w > w * s or to_h > h * s else Image.BOX)
        al = np.full((to_h, to_w), 255.0, np.float32)
        show = np.ones((h, w), np.float32)
        if alpha is not None and alpha[y:y + h, x:x + w].min() < 255:
            show = alpha[y:y + h, x:x + w] / 255
            soft = format in (1, 6)
            q = alpha4[y0 * 4:y1 * 4, x0 * 4:x1 * 4]
            q = np.asarray(Image.fromarray(q).resize(((x1 - x0) * s, (y1 - y0) * s), Image.BICUBIC))
            # (what is all clear or all solid in the game stays so; for a character or a sprite, whatever stands next to it)
            g = alpha[y0:y1, x0:x1]
            if kind != 3:
                g = np.pad(alpha[y:y + h, x:x + w], ((y - y0, y1 - y - h), (x - x0, x1 - x - w)), mode='edge')
            g = np.asarray(Image.fromarray(g).resize(((x1 - x0) * s, (y1 - y0) * s), Image.BILINEAR))
            if not soft:
                q = (q - 127.5) * (1.5 if s == 8 else 2.5) + 127.5
            q = np.where(g <= .01, 0, np.where(g >= 254.99, 255, np.clip(q, 0, 255)))
            q = q[(y - y0) * s:(y - y0 + h) * s, (x - x0) * s:(x - x0 + w) * s].copy()
            al = q if (to_w, to_h) == (w * s, h * s) else np.asarray(Image.fromarray(q.astype(np.float32)).resize(
                (to_w, to_h), Image.BICUBIC if to_w > w * s or to_h > h * s else Image.BOX))
        small = resize(np.clip(a, 0, 255), w, h, Image.BOX)
        stray = float((np.abs(small - own) * show[..., None]).sum() / max(show.sum() * 3, 1))
        shown = own[show > 0]
        stray -= 0.22 * float(shown.std(0).mean()) if len(shown) else 0      # (hard shapes: their edges alone make some)
        if stray > STRAY:
            y2, x2 = np.pad(own, ((2, 2), (2, 2), (0, 0)), mode='edge').shape[:2]
            big_ = resize(np.pad(own, ((2, 2), (2, 2), (0, 0)), mode='edge'), x2 * to_w // w, y2 * to_h // h, Image.LANCZOS)
            a = big_[2 * to_h // h:2 * to_h // h + to_h, 2 * to_w // w:2 * to_w // w + to_w]
        return np.dstack([np.clip(a + .5, 0, 255), np.clip(al + .5, 0, 255)]).astype(np.uint8), stray

    for it in items:
        if it['kind'] == 3:
            size = max(it['w'], it['h'])
            cls = next((c for c, s in enumerate(CLASSES) if s >= 8 * size), len(CLASSES) - 1)
            if size <= 16:
                cls = 0
            im, stray = cut(it['x'], it['y'], it['w'], it['h'], CLASSES[cls], CLASSES[cls], 3, it['format'])
            data = pixels(im, CLASSES[cls], CLASSES[cls])
        else:
            cls = 0
            im, stray = cut(it['x'], it['y'], it['w'], it['h'], it['w'] * 8, it['h'] * 8, it['kind'], 0)
            if it['flip'] & 1:
                im = im[:, ::-1]
            if it['flip'] & 2:
                im = im[::-1]
            im = im.reshape(it['h'] // 8, 64, it['w'] // 8, 64, 4).transpose(0, 2, 1, 3, 4).reshape(-1, 64, 4)
            data = pixels(im, 64, im.shape[0])
        out.append((it['kind'], it['key'], cls, it['w'], it['h'], it['numbers'], it['colors'], data, stray, it.get('name')))
    return out


def main():
    work, target = sys.argv[1], sys.argv[2]
    items = pickle.load(open(work + '/items.pkl', 'rb'))
    by_sheet = collections.defaultdict(list)
    for i in items:
        by_sheet[i['sheet']].append({k: v for k, v in i.items() if k != 'px'})
    pack, stray = {}, []
    with open(target + '.part', 'wb') as o, ProcessPoolExecutor(int(os.environ.get('JOBS', 10))) as ex:
        o.write(b'NSMBHD01' + bytes(16))
        same = {}
        for l in ex.map(sheet, [(work, n, v) for n, v in sorted(by_sheet.items())]):
            for kind, key, cls, w, h, numbers, colors, data, s, name in l:
                at = same.get(data)
                if at is None:
                    at = same[data] = o.tell()
                    o.write(data)
                pack.setdefault((key, kind, cls, w, h, numbers), []).append((colors, at, len(data)))
                stray.append((s, kind, w, h, name))
        index = bytearray(struct.pack('<I', len(pack)))
        for (key, kind, cls, w, h, numbers), variants in pack.items():
            index += struct.pack('<QBBHHHH', key, kind, cls, w, h, len(numbers) // 2, len(variants)) + numbers
            for colors, at, size in variants:
                index += colors + struct.pack('<QI', at, size)
        index = zstandard.ZstdCompressor(level=12).compress(bytes(index))
        at = o.tell()
        o.write(index)
        o.seek(8)
        o.write(struct.pack('<QQ', at, len(index)))
    os.replace(target + '.part', target)
    print('%d pictures in %d colorings, %.0f MB' % (len(pack), len(stray), os.path.getsize(target) / 1e6))
    far = [s for s in stray if s[0] > STRAY]
    print('%d enlarged plainly' % len(far), collections.Counter(s[1] for s in far), sorted(stray, key=lambda s: -s[0])[:12])


if __name__ == '__main__':
    main()
