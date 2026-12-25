"""Step 1: the pictures to enlarge, from the dumps and the ROM.

    python tools/textures/collect.py ROM WORK DUMP_FOLDER... [--seen]

--seen: of the 3D textures only those in the dumps, for a pack that is added to another (add.py).

Everything is enlarged in its surroundings. A BG is drawn from 8x8 characters: each is cut out of a place where it stands
next to what it most often stands next to (so its edges fit there), as a patch of 16x16 characters with 2 more around it. A
sprite is taken with the sprites it touches, a 3D texture with itself around it where it repeats. All of these go onto
sheets (WORK/rgb, WORK/alpha: colors, with the see-through parts filled from what is next to them, and what is see-through)
and WORK/items.pkl says where each is.
"""
import glob
import heapq
import os
import pickle
import sys
from concurrent.futures import ProcessPoolExecutor

import numpy as np
from PIL import Image

from common import State, char_keys, hash_bytes, hash_rows, load_texture, mix, rgb, sprite_key
import rom

N, EDGE, PAD, SHEET = 16, 2, 16, 480


def color_id(colors):
    return hash_bytes(np.asarray(colors, '<u2').tobytes(), 7)


def patches_of(ids, flips):
    """The picture in patches of N x N characters with EDGE around them."""
    h, w = ids.shape
    H, W = -(-h // N) * N, -(-w // N) * N
    p = ((EDGE, H - h + EDGE), (EDGE, W - w + EDGE))
    ids, flips = np.pad(ids, p), np.pad(flips, p)
    S = N + 2 * EDGE
    win = np.lib.stride_tricks.sliding_window_view
    a = win(ids, (S, S))[::N, ::N].reshape(-1, S, S)
    return a, win(flips, (S, S))[::N, ::N].reshape(-1, S, S)


def different(a, f):
    """Which patches to keep to have one of each."""
    if not len(a):
        return np.zeros(0, np.int64)
    ids = hash_rows(a.reshape(len(a), -1).view(np.uint8), 11) ^ hash_rows(f.reshape(len(f), -1), 12)
    return np.unique(ids, return_index=True)[1]


def read_dump(folder):
    """A dump's characters (id -> picture, colors), patches and sprites. Of the first two, those of spare tiles by themselves."""
    chars, sprites, seen_maps = ({}, {}), {}, set()
    found, known = ([], []), (set(), set())
    for path in sorted(glob.glob(folder + '/*.st')):
        st = State(path)
        for l in st.layers():
            used, back = np.unique(l.row.astype(np.uint32) << 16 | l.char, return_inverse=True)
            back = back.reshape(l.map.shape)
            keys = char_keys(l.px)
            ids = np.zeros(len(used), np.uint64)
            for i, u in enumerate(used):
                row, ch = u >> 16, u & 0x3FF
                px = l.px[ch]
                if not px.any() or not l.steady[row]:
                    continue
                numbers = np.unique(px)
                numbers = numbers[numbers > 0]
                colors = l.pal[row][numbers]
                k = np.uint64(mix(int(keys[ch]), color_id(colors)) | 1)
                ids[i] = k
                if int(k) not in chars[l.spare]:
                    chars[l.spare][int(k)] = (int(keys[ch]), px.tobytes(), numbers.astype(np.uint16).tobytes(), colors.tobytes())
            m = ids[back]
            if not m.any():
                continue
            f = l.fx.astype(np.uint8) | l.fy.astype(np.uint8) << 1
            h = hash(m.tobytes() + f.tobytes())
            if h in seen_maps:
                continue
            seen_maps.add(h)
            a, b = patches_of(m, f)
            mid = a[:, EDGE:-EDGE, EDGE:-EDGE].reshape(len(a), -1)
            # (the first map of a level all of it; the later ones, with animated characters in them, where they have new ones)
            new = np.array([i for i in np.unique(m).tolist() if i and i not in known[l.spare]], np.uint64)
            take = np.isin(mid, new).any(1) if len(new) else np.zeros(len(a), bool)
            known[l.spare].update(new.tolist())
            found[l.spare].append((a[take], b[take]))
        read_sprites(st, sprites)
    return chars, [together(l) for l in found], sprites


def together(found):
    """Patches from several places as one array, one of each."""
    S = N + 2 * EDGE
    a = np.concatenate([np.zeros((0, S, S), np.uint64)] + [x for x, _ in found])
    b = np.concatenate([np.zeros((0, S, S), np.uint8)] + [x for _, x in found])
    first = different(a, b)
    return a[first], b[first]


def read_sprites(st, out):
    all_ = st.sprites()
    for s in all_:
        if not s.steady:
            continue
        numbers = np.unique(s.px)
        numbers = numbers[numbers > 0]
        colors = s.pal[numbers]
        key = sprite_key(s.px)
        k = (key, color_id(colors))
        area = np.zeros((s.h + 2 * PAD, s.w + 2 * PAD, 4), np.uint8)
        area[PAD:-PAD, PAD:-PAD] = s.rgba()
        # The sprites that touch it (not turned, of the same priority and none over another): the rest of its picture.
        if not s.a0 & 0x100:
            for t in all_:
                if t is s or t.a0 & 0x100 or (t.a2 ^ s.a2) & 0xC00:
                    continue
                dx, dy = (t.x - s.x + 256) % 512 - 256, (t.y - s.y + 128) % 256 - 128
                if dx < s.w and dx + t.w > 0 and dy < s.h and dy + t.h > 0:
                    continue
                if dx > s.w or dx + t.w < 0 or dy > s.h or dy + t.h < 0:
                    continue
                im = t.rgba()
                if t.a1 & 0x1000:
                    im = im[:, ::-1]
                if t.a1 & 0x2000:
                    im = im[::-1]
                if s.a1 & 0x1000:
                    im, dx = im[:, ::-1], s.w - dx - t.w
                if s.a1 & 0x2000:
                    im, dy = im[::-1], s.h - dy - t.h
                x0, y0 = dx + PAD, dy + PAD
                xa, ya = max(x0, 0), max(y0, 0)
                xb, yb = min(x0 + t.w, area.shape[1]), min(y0 + t.h, area.shape[0])
                if xa < xb and ya < yb:
                    cut = im[ya - y0:yb - y0, xa - x0:xb - x0]
                    at = area[ya:yb, xa:xb]
                    at[cut[..., 3] > 0] = cut[cut[..., 3] > 0]
        more = int((area[..., 3] > 0).sum())
        if k not in out or more > out[k][0]:
            out[k] = (more, s.w, s.h, numbers.astype(np.uint16).tobytes(), colors.tobytes(), area)


def read_textures(folder):
    return [load_texture(p) for p in sorted(glob.glob(folder + '/*.tx'))]


def bleed(color, alpha):
    """The see-through pixels colored as what is next to them."""
    known = alpha > 0
    if known.all() or not known.any():
        return color
    o, known = color.astype(np.float32) * known[..., None], known.copy()
    h, w = known.shape
    while not known.all():
        p, k = np.pad(o, ((1, 1), (1, 1), (0, 0))), np.pad(known, 1).astype(np.float32)
        total, count = np.zeros_like(o), np.zeros((h, w), np.float32)
        for dy in range(3):
            for dx in range(3):
                if dy != 1 or dx != 1:
                    total += p[dy:dy + h, dx:dx + w]
                    count += k[dy:dy + h, dx:dx + w]
        n = ~known & (count > 0)
        o[n] = total[n] / count[n][:, None]
        known |= n
    return np.clip(o + .5, 0, 255).astype(np.uint8)


def repeats(im, axis):
    """Whether a texture goes on across its border on this axis (the step there against the steps inside)."""
    v = im.astype(np.float32)
    v = np.moveaxis(v[..., :3] * (v[..., 3:] / 255) + v[..., 3:] * .5, axis, 0)
    return bool(np.abs(v[0] - v[-1]).mean() <= max(np.percentile(np.abs(np.diff(v, axis=0)).mean((1, 2)), 90) * 1.25, 2))


def around(im, ty, tx):
    im = np.pad(im, ((PAD, PAD), (0, 0), (0, 0)), mode='wrap' if ty else 'edge')
    return np.pad(im, ((0, 0), (PAD, PAD), (0, 0)), mode='wrap' if tx else 'edge')


def like(a, b):
    """Whether a change of colors that is one matrix makes a into b (a fade, a tint): one of them is enough then."""
    if len(a) < 5:
        return False
    x, y = rgb(a).astype(np.float64) / 255, rgb(b).astype(np.float64) / 255
    m = np.c_[x, np.ones(len(x))]
    fit, *_ = np.linalg.lstsq(m, y, rcond=None)
    return bool(np.abs(m @ fit - y).max() < 0.05) and len(a) >= 8


class Sheets:
    """Pictures put side by side on sheets, those that can be see-through on a second kind of sheet too."""

    def __init__(self, work):
        self.work, self.n, self.page = work, 0, None
        self.x = self.y = self.row = 0
        for d in ('rgb', 'alpha'):
            os.makedirs(work + '/' + d, exist_ok=True)

    def add(self, im):
        """im: RGBA. Gives (sheet, x, y); the sheet has an alpha one if any on it does."""
        h, w = im.shape[:2]
        if self.page is None or self.x + w > self.size:
            self.x, self.y, self.row = 0, self.y + self.row, 0
        if self.page is None or self.y + h > self.size or w > self.size:
            self.flush()
            self.size = max(SHEET, w, h)
            self.page = np.zeros((self.size, self.size, 4), np.uint8)
            self.page[..., 3] = 255
            self.x = self.y = self.row = 0
        at = (self.n, self.x, self.y)
        self.page[self.y:self.y + h, self.x:self.x + w] = np.dstack([bleed(im[..., :3], im[..., 3]), im[..., 3]])
        self.x += w
        self.row = max(self.row, h)
        return at

    size = SHEET

    def flush(self):
        if self.page is None:
            return
        used = self.page[:self.y + self.row + 7 & ~7]
        Image.fromarray(used[..., :3]).save('%s/rgb/%05d.png' % (self.work, self.n))
        if used[..., 3].min() < 255:
            Image.fromarray(np.repeat(used[..., 3:], 3, 2)).save('%s/alpha/%05d.png' % (self.work, self.n))
        self.n += 1
        self.page = None


def choose(a, targets):
    """Patches that together have every character of targets, each where its neighbors are its usual ones."""
    mid = a[:, EDGE:-EDGE, EDGE:-EDGE]
    ids, inv = np.unique(a, return_inverse=True)
    inv = inv.reshape(a.shape).astype(np.int64)
    n = len(ids)
    score = np.zeros(mid.shape, np.float32)
    c = inv[:, EDGE:-EDGE, EDGE:-EDGE]
    for k, (dy, dx) in enumerate(((0, 1), (1, 0), (0, -1), (-1, 0))):
        o = inv[:, EDGE + dy:EDGE + dy + N, EDGE + dx:EDGE + dx + N]
        pair, where, count = np.unique(c * n + o, return_inverse=True, return_counts=True)
        score += np.log1p(count[where].reshape(c.shape).astype(np.float32))
    want = np.isin(ids, np.fromiter(targets, np.uint64, len(targets)))
    best = np.zeros(n, np.float32)
    np.maximum.at(best, c.ravel(), score.ravel())
    good = want[c] & (score >= best[c] * 0.85)
    lists = [np.unique(c[i][good[i]]) for i in range(len(a))]
    left = want.copy()
    left[np.setdiff1d(np.arange(n), np.unique(np.concatenate(lists)) if lists else [])] = False
    heap = [(-len(l), i) for i, l in enumerate(lists) if len(l)]
    heapq.heapify(heap)
    out = []
    while heap:
        c0, i = heapq.heappop(heap)
        now = lists[i][left[lists[i]]]
        if not len(now):
            continue
        if heap and -len(now) > heap[0][0]:
            heapq.heappush(heap, (-len(now), i))
            continue
        left[now] = False
        g = np.isin(c[i], now) & good[i]
        cells, seen = [], set()
        for y, x in np.argwhere(g):
            if c[i][y, x] not in seen:
                seen.add(c[i][y, x])
                cells.append((int(ids[c[i][y, x]]), int(y), int(x)))
        out.append((i, cells))
    return out


def draw(a, f, chars):
    """A patch as RGBA."""
    s = a.shape[0]
    im = np.zeros((s * 8, s * 8, 4), np.uint8)
    for y in range(s):
        for x in range(s):
            if a[y, x]:
                t = picture(chars[int(a[y, x])])
                im[y * 8:y * 8 + 8, x * 8:x * 8 + 8] = t[::-1 if f[y, x] & 2 else 1, ::-1 if f[y, x] & 1 else 1]
    return im


def picture(c):
    _, px, numbers, colors = c
    px = np.frombuffer(px, np.uint8).reshape(8, 8)
    pal = np.zeros((256, 4), np.uint8)
    pal[np.frombuffer(numbers, np.uint16), :3] = rgb(np.frombuffer(colors, np.uint16))
    pal[1:, 3] = 255
    return pal[px]


def main():
    seen = '--seen' in sys.argv
    if seen:
        sys.argv.remove('--seen')
    romfile, work, dumps = sys.argv[1], sys.argv[2], [d for a in sys.argv[3:] for d in sorted(glob.glob(a)) if os.path.isdir(d)]
    items, sheets = [], None
    chars, sprites, parts, spares, spare_parts = {}, {}, [], {}, []
    with ProcessPoolExecutor(12) as ex:
        for (c, c2), (p, p2), s in ex.map(read_dump, dumps):
            chars.update(c)
            spares.update(c2)
            parts.append(p)
            spare_parts.append(p2)
            for k, v in s.items():
                if k not in sprites or v[0] > sprites[k][0]:
                    sprites[k] = v
        dumped = [t for l in ex.map(read_textures, dumps) for t in l]
    print('read %d dumps' % len(dumps), flush=True)
    spares = {i: c for i, c in spares.items() if i not in chars}
    chars.update(spares)
    # One of each picture and colors, less the ones that are another's through a change of colors, and those of one color.
    by_key, targets = {}, set()
    for i, (key, px, numbers, colors) in chars.items():
        if px == px[:1] * 64:
            continue
        by_key.setdefault(key, []).append(i)
    for key, l in by_key.items():
        kept = []
        for i in l:
            colors = np.frombuffer(chars[i][3], np.uint16)
            if not any(like(np.frombuffer(chars[j][3], np.uint16), colors) for j in kept):
                kept.append(i)
        targets.update(kept)
    print('%d BG characters in %d colorings, %d to enlarge (%d of them only in spare tiles)' % (
        len(by_key), len(chars), len(targets), len(targets & spares.keys())))
    for old in [f for d in ('rgb', 'alpha', 'rgb4a', 'rgb4b', 'rgb4', 'rgb16', 'alpha4') for f in glob.glob('%s/%s/*.png' % (work, d))]:
        os.remove(old)
    sheets = Sheets(work)
    chosen = 0
    for places, wanted in ((parts, targets - spares.keys()), (spare_parts, targets & spares.keys())):
        a, f = together(places)
        for i, cells in choose(a, wanted):
            chosen += 1
            at = sheets.add(draw(a[i], f[i], chars))
            for ident, y, x in cells:
                key, px, numbers, colors = chars[ident]
                items.append(dict(kind=1, key=key, w=8, h=8, numbers=numbers, colors=colors, sheet=at[0], x=at[1] + (x + EDGE) * 8,
                                  y=at[2] + (y + EDGE) * 8, flip=int(f[i][y + EDGE, x + EDGE]), px=picture(chars[ident])))
    print('%d patches chosen, %d characters, %d sheets' % (chosen, len(items), sheets.n))
    kept = {}
    for (key, _), (_, w, h, numbers, colors, area) in sprites.items():
        c = np.frombuffer(colors, np.uint16)
        l = kept.setdefault(key, [])
        if any(like(o, c) for o in l):
            continue
        l.append(c)
        at = sheets.add(area)
        items.append(dict(kind=2, key=key, w=w, h=h, numbers=numbers, colors=colors, sheet=at[0], x=at[1] + PAD, y=at[2] + PAD, flip=0,
                          px=area[PAD:-PAD, PAD:-PAD]))
    print('%d sprites in %d colorings, %d sheets' % (len(kept), len(sprites), sheets.n))
    have, count = {}, 0
    for name, t in [(None, t) for t in dumped] + ([] if seen else list(rom.all_textures(romfile))):
        # (first the ones seen in the game: the colors they really have)
        l = have.setdefault(t.key, [])
        if any(np.array_equal(o, t.colors) or like(o, t.colors) for o in l) or (name and l):
            continue
        l.append(t.colors)
        im = t.rgba()
        if not t.alpha.any():
            continue
        count += 1
        at = sheets.add(around(im, repeats(im, 0), repeats(im, 1)))
        items.append(dict(kind=3, key=t.key, w=t.w, h=t.h, numbers=t.numbers.astype(np.uint16).tobytes(), colors=t.colors.tobytes(),
                          sheet=at[0], x=at[1] + PAD, y=at[2] + PAD, flip=0, px=im, format=t.format, name=name))
    sheets.flush()
    print('%d 3D textures, %d with their colorings; %d sheets, %d with an alpha one' %
          (len(have), count, sheets.n, len(glob.glob(work + '/alpha/*'))))
    pickle.dump(items, open(work + '/items.pkl', 'wb'))


if __name__ == '__main__':
    main()
