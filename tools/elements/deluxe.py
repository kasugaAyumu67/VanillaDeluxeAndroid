"""New Super Mario Bros. U Deluxe's pictures, for tools/elements: the blocks' tileset, the pictures of its menus and its HUD, its
fonts, and its models drawn from the front. All as RGBA in 8 bits, read from the game's extracted files (romfs).
"""
import io
import os
import struct
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'models'))
import astc
import bfres
import dolphin

DXGI = {'BC1': 71, 'BC2': 74, 'BC3': 77, 'BC4': 80, 'BC5': 83, 'BC5S': 84, 'BC7': 98}


def picture(t):
    """A texture as an RGBA picture, its channels where the game has them (Pillow reads the block formats out of a DDS)."""
    d = t.mips[0]
    if t.format == 'RGBA8':
        im = np.frombuffer(d, np.uint8)[:t.width * t.height * 4].reshape(t.height, t.width, 4)
    elif t.format in ('R8', 'RG8'):
        n = len(t.format) - 1
        im = np.zeros((t.height, t.width, 4), np.uint8)
        im[..., 3] = 255
        im[..., :n] = np.frombuffer(d, np.uint8)[:t.width * t.height * n].reshape(t.height, t.width, n)
    elif t.format == 'ASTC':
        im = astc.decode(d, t.width, t.height)
    else:
        head = (b'DDS ' + struct.pack('<7I44x', 124, 0x1007, t.height, t.width, 0, 0, 1) +
                struct.pack('<2I4s5I', 32, 4, b'DX10', 0, 0, 0, 0, 0) + struct.pack('<5I', 0x1000, 0, 0, 0, 0) +
                struct.pack('<5I', DXGI[t.format], 3, 0, 1, 0))
        im = np.asarray(Image.open(io.BytesIO(head + d)).convert('RGBA'))[:t.height, :t.width]
    c = np.dstack([im, np.zeros(im.shape[:2], np.uint8), np.full(im.shape[:2], 255, np.uint8)])
    return c[..., [{0: 4, 1: 5, 2: 0, 3: 1, 4: 2, 5: 3}[x] for x in t.channels]]


class Font:
    """A .bffnt's characters."""

    def __init__(self, d):
        self.map, self.widths, p = {}, {}, 0x14                 # widths: glyph -> (empty on the left, its own, to the next)
        for _ in range(struct.unpack_from('<H', d, 16)[0]):
            kind, size = d[p:p + 4], struct.unpack_from('<I', d, p + 4)[0]
            if kind == b'TGLP':
                self.w, self.h = d[p + 8], d[p + 9]
                _, _, _, self.across, self.down, _, self.sheet_h, _ = struct.unpack_from('<IHHHHHHI', d, p + 12)
            elif kind == b'CWDH':
                a, b = struct.unpack_from('<HH', d, p + 8)
                self.widths.update({a + i: struct.unpack_from('<bBB', d, p + 16 + 3 * i) for i in range(b - a + 1)})
            elif kind == b'CMAP':
                a, b, how = struct.unpack_from('<IIH', d, p + 8)
                q = p + 24
                if how == 0:
                    first, = struct.unpack_from('<H', d, q)
                    self.map.update({c: first + c - a for c in range(a, b + 1)})
                elif how == 1:
                    self.map.update({a + i: struct.unpack_from('<H', d, q + 2 * i)[0] for i in range(b - a + 1)})
                else:
                    for i in range(struct.unpack_from('<H', d, q)[0]):
                        c, g = struct.unpack_from('<IH', d, q + 4 + 8 * i)
                        self.map[c] = g
            p += size
        self.pictures, self.cells = d[d.find(b'BNTX'):], {}
        t, = bfres.bntx(self.pictures).values()
        self.mask = t.format == 'BC4'                       # (one channel: the outline's part, then the letter's)
        self.sheet = picture(t)[::-1]                       # (stored from the bottom up)

    def raw(self, c):
        """A character of a font without outlines: how much of each pixel it covers, 0 to 1."""
        assert self.mask
        return self.cell(c, True)

    def cell(self, c, whole=False):
        """A character with all of the room it has in the font: light and how much it shows, 0 to 1."""
        n, each = self.map[ord(c)], self.across * self.down
        if n // each not in self.cells:
            t, = bfres.bntx(self.pictures, n // each).values()
            self.cells[n // each] = picture(t)[::-1].astype(np.float32) / 255
        x, y = n % each % self.across * (self.w + 1), n % each // self.across * (self.h + 1)
        g = self.cells[n // each][y + 1:y + 1 + self.h, x + 1:x + 1 + self.w]
        if self.mask and whole:
            return g[..., :3].max(-1) if g[..., 3].min() > .99 else g[..., 3]
        if self.mask:
            v = g[..., :3].max(-1) if g[..., 3].min() > .99 else g[..., 3]
            return np.clip((v - .55) / .4, 0, 1), np.clip(v / .45, 0, 1)
        return g[..., :3].max(-1), g[..., 3]

    def glyph(self, c):
        """A character: what is seen of it, light 0 to 1, and how much it shows, 0 to 1."""
        n = self.map[ord(c)]
        assert n < self.across * self.down, c               # (the first sheet)
        cw, ch = self.w + 1, self.h + 1
        x, y = n % self.across * cw, n // self.across * ch
        g = self.sheet[y:y + ch, x:x + cw].astype(np.float32) / 255
        if self.mask:
            v = g[..., :3].max(-1) * 1.0 if g[..., 3].min() > .99 else g[..., 3]
            light, show = np.clip((v - .55) / .4, 0, 1), np.clip(v / .45, 0, 1)
            light = np.repeat(light[..., None], 3, -1)
        else:
            light, show = g[..., :3], g[..., 3]
        ys, xs = np.nonzero(show > .02)
        return light[ys.min():ys.max() + 1, xs.min():xs.max() + 1], show[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


class Deluxe:
    def __init__(self, romfs, textures=None):
        """textures: a folder with a pack for Dolphin (dolphin.py), or None."""
        self.romfs, self.pictures = romfs, dolphin.Pack(textures)
        self.layouts = bfres.sarc(self.read('Pack/Layout.pack'))
        self.fonts = bfres.sarc(bfres.yaz0(self.read('Font/BmpFont_US.szs')))
        self.game = bfres.Game(romfs, self.pictures)
        self.cache = {}

    def read(self, path):
        with open(os.path.join(self.romfs, path), 'rb') as f:
            return f.read()

    def icon(self, layout, name):
        """A picture of a layout."""
        if layout not in self.cache:
            files = {}
            for d in bfres.sarc(bfres.yaz0(self.layouts['Layout/' + layout + '.Nin_NX_NVN.szs'])).values():
                if d[:4] in (b'SARC', b'Yaz0'):
                    files.update(bfres.sarc(bfres.yaz0(d)))
            self.cache[layout] = {k.split('^')[0]: v for d in files.values() if d[:4] == b'BNTX' for k, v in bfres.bntx(d).items()}
        return picture(self.cache[layout][name])

    def tiles(self, name):
        """A tileset's pictures by name (not to be changed: the next one who asks gets the same)."""
        if ('tiles', name) not in self.cache:
            out = {}
            for d in bfres.sarc(bfres.yaz0(self.read('Unit/' + name + '.szs'))).values():
                at = d.find(b'BNTX\0\0\0\0')
                if at >= 0:
                    out.update(bfres.bntx(d[at:]))
            out = {k: np.array(picture(v)) for k, v in out.items() if not k.endswith('_nml')}
            for a in out.values():
                a.flags.writeable = False
            self.cache['tiles', name] = out
        return self.cache['tiles', name]

    def font(self, name):
        if name not in self.cache:
            self.cache[name] = Font(self.fonts['redpro_' + name + '.bffnt'])
        return self.cache[name]

    def draw(self, file, model, size, scale, center, turn=0.0, tip=0.0, over=4, hollow=0.0, only=None):
        """A model from the front, turned around its height: size (w, h) in pixels, scale pixels a unit, center what is in the
        picture's middle, hollow how much darker what is stamped into it (a coin) is; only: just what has this
        texture."""
        what = ('drawn', file, model, size, scale, center, turn, tip, over, hollow, only)
        if what not in self.cache:
            self.cache[what] = self.drawn(*what[1:])
        return self.cache[what].copy()

    def drawn(self, file, model, size, scale, center, turn, tip, over, hollow, only):
        key = ('model', file, model)
        if key not in self.cache:
            f = self.game.model(file)
            parts = []
            for s in f.models[model].shapes:
                m = f.models[model].materials[s.material]
                t = m.textures.get('_a0')
                parts.append((t, s.position, s.normal, s.uv[0] if s.uv else np.zeros((len(s.position), 2)),
                              picture(f.textures[t]).astype(np.float32) if t in f.textures else None, s.index.reshape(-1, 3),
                              m.wraps.get('_a0', (0, 0))))
            self.cache[key] = parts
        w, h = size[0] * over, size[1] * over
        color, depth = np.zeros((h, w, 4), np.float32), np.full((h, w), -1e9, np.float32)
        c, s = np.cos(turn), np.sin(turn)
        r = np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
        c, s = np.cos(tip), np.sin(tip)
        r = np.array([[1, 0, 0], [0, c, -s], [0, s, c]]) @ r
        sun = np.array([-.35, .65, .68]) / np.linalg.norm([-.35, .65, .68])
        half = (sun + [0, 0, 1]) / np.linalg.norm(sun + [0, 0, 1])
        for name, pos, nrm, uv, tex, faces, wrap in self.cache[key]:
            if only and name != only:
                continue
            p = (pos - np.asarray(center)) @ r.T
            n = nrm @ r.T
            n = n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-6)
            light = .74 + .38 * np.clip(n @ sun, 0, 1)
            if hollow:
                deep, inside = np.abs(pos[:, 2]), np.hypot(pos[:, 0], pos[:, 1]) < .85 * np.hypot(pos[:, 0], pos[:, 1]).max()
                light = light * np.where(inside, 1 - hollow * (1 - deep / deep.max()), 1)
            gloss = .5 * np.clip(n @ half, 0, 1) ** 40
            scr = np.stack([w / 2 + p[:, 0] * scale * over, h / 2 - p[:, 1] * scale * over, p[:, 2]], 1)
            raster(color, depth, scr[faces], uv[faces], light[faces], gloss[faces], tex, wrap)
        a = color[..., 3:]
        small = (color * np.concatenate([np.repeat(a, 3, -1), np.ones_like(a)], -1)).reshape(size[1], over, size[0], over, 4).mean((1, 3))
        small[..., :3] /= np.maximum(small[..., 3:], 1e-6)
        small[..., 3] *= 255
        return np.clip(small + .5, 0, 255).astype(np.uint8)


def texel(tex, st, wrap):
    """Bilinear."""
    h, w = tex.shape[:2]

    def at(i, n, how):
        if how == 2:
            return np.clip(i, 0, n - 1)
        if how == 1:
            i = i % (2 * n)
            return np.where(i < n, i, 2 * n - 1 - i)
        return i % n
    x, y = st[:, 0] * w - .5, st[:, 1] * h - .5
    x0, y0 = np.floor(x).astype(int), np.floor(y).astype(int)
    fx, fy = (x - x0)[:, None], (y - y0)[:, None]
    xa, xb, ya, yb = at(x0, w, wrap[0]), at(x0 + 1, w, wrap[0]), at(y0, h, wrap[1]), at(y0 + 1, h, wrap[1])
    return (tex[ya, xa] * (1 - fx) + tex[ya, xb] * fx) * (1 - fy) + (tex[yb, xa] * (1 - fx) + tex[yb, xb] * fx) * fy


def raster(color, depth, tri, uv, light, gloss, tex, wrap):
    h, w = depth.shape
    lo, hi = np.floor(tri[..., :2].min(1)).astype(int), np.ceil(tri[..., :2].max(1)).astype(int)
    area = (tri[:, 1, 1] - tri[:, 2, 1]) * (tri[:, 0, 0] - tri[:, 2, 0]) + (tri[:, 2, 0] - tri[:, 1, 0]) * (tri[:, 0, 1] - tri[:, 2, 1])
    for t in np.nonzero(np.abs(area) > 1e-9)[0]:
        x0, y0, x1, y1 = max(lo[t, 0], 0), max(lo[t, 1], 0), min(hi[t, 0], w - 1), min(hi[t, 1], h - 1)
        if x0 > x1 or y0 > y1:
            continue
        a, b, c = tri[t]
        x, y = np.arange(x0, x1 + 1) + .5, (np.arange(y0, y1 + 1) + .5)[:, None]
        u = ((b[1] - c[1]) * (x - c[0]) + (c[0] - b[0]) * (y - c[1])) / area[t]
        v = ((c[1] - a[1]) * (x - c[0]) + (a[0] - c[0]) * (y - c[1])) / area[t]
        k = 1 - u - v
        z = u * a[2] + v * b[2] + k * c[2]
        on = (u >= -1e-6) & (v >= -1e-6) & (k >= -1e-6) & (z > depth[y0:y1 + 1, x0:x1 + 1])
        if not on.any():
            continue
        u, v, k = u[on][:, None], v[on][:, None], k[on][:, None]
        st = u * uv[t, 0] + v * uv[t, 1] + k * uv[t, 2]
        rgba = texel(tex, st, wrap) if tex is not None else np.full((len(u), 4), 200, np.float32)
        keep = rgba[:, 3] > 127
        l, g = u[:, 0] * light[t, 0] + v[:, 0] * light[t, 1] + k[:, 0] * light[t, 2], u[:, 0] * gloss[t, 0] + v[:, 0] * gloss[t, 1] + k[:, 0] * gloss[t, 2]
        ys, xs = np.nonzero(on)
        ys, xs = ys[keep] + y0, xs[keep] + x0
        depth[ys, xs] = z[on][keep]
        color[ys, xs, :3] = np.clip(rgba[keep, :3] * l[keep, None] + 255 * g[keep, None], 0, 255)
        color[ys, xs, 3] = 1
