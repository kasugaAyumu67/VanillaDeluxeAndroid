"""What the texture tools share: the game's pictures as the program dumps them (--texture-dump), and their keys.

A dump has two kinds of files (pc/render/hdtex.cpp writes them, zstd): NNNNNN-E.st, everything the 2D engine E drew from in
a frame with pictures not seen before, and NNNNNN.tx, a 3D texture. The keys are pc/render/hdtex.cpp's: a picture's by its
palette numbers, whatever its colors.
"""
import os
import struct
import sys

import numpy as np
import zstandard

PAL_ROWS = 32 + 80 + 2          # 16 rows of 16 for the BGs, 16 for the sprites, 64 + 16 extended ones of 256, the two whole
PAL_SIZE = 512 + 16384 + 4096
STEADY = 8
SPRITE_W = [8, 16, 8, 8, 16, 32, 8, 8, 32, 32, 16, 8, 64, 64, 32, 8]
SPRITE_H = [8, 8, 16, 8, 16, 8, 32, 8, 32, 16, 32, 8, 64, 32, 64, 8]
M64 = (1 << 64) - 1


def data(*path):
    """A file of the repository, or its copy in the packed maker (tools/hd/nsmb_hd.spec)."""
    return os.path.join(getattr(sys, '_MEIPASS', os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')), *path)


def mix(h, w):
    h = ((h ^ w) * 0x9E3779B97F4A7C15) & M64
    return h ^ (h >> 29)


def hash_bytes(data, seed):
    h = mix(0x6E736D6268640001, seed)
    n = len(data) // 8
    for w in struct.unpack_from('<%dQ' % n, data):
        h = ((h ^ w) * 0x9E3779B97F4A7C15) & M64
        h ^= h >> 29
    rest = data[n * 8:]
    if rest:
        h = mix(h, int.from_bytes(rest, 'little'))
    return mix(h, h >> 32)


def hash_rows(rows, seed):
    """hash_bytes of each row of a (n, 8k) array of bytes."""
    w = np.ascontiguousarray(rows).view('<u8').reshape(len(rows), -1)
    h = np.full(len(rows), mix(0x6E736D6268640001, seed), np.uint64)
    m, s29, s32 = np.uint64(0x9E3779B97F4A7C15), np.uint64(29), np.uint64(32)
    with np.errstate(over='ignore'):
        for k in range(w.shape[1]):
            h = (h ^ w[:, k]) * m
            h ^= h >> s29
        h = (h ^ (h >> s32)) * m
        h ^= h >> s29
    return h


def char_keys(px):
    return hash_rows(px.reshape(-1, 64), 1)


def block_key(number, entries, chars):
    """A 16x16 block of a level's terrain: its number and its four characters (entries of the BG's map), as they are drawn."""
    h = mix(0x6E736D6268640001, 5 | number << 8)
    for e in entries:
        px = chars[int(e) & 0x3FF]
        key = 2 + int(px[0, 0]) if (px == px[0, 0]).all() else int(char_keys(px[None])[0])
        h = mix(h, key ^ (int(e) >> 10 & 3))
    return mix(h, h >> 32)


def sprite_key(px):
    h, w = px.shape
    return hash_bytes(px.tobytes(), 2 | w << 8 | h << 20)


def texture_key(param, a, b):
    h = hash_bytes(a, 3 | (param >> 20 & 0x1FF) << 8 | (param >> 29 & 1) << 20)
    return hash_bytes(b, h) if b else h


def rgb(c):
    """15-bit colors as 8 bits a channel."""
    c = np.asarray(c).astype(np.uint32)
    v = np.stack([c & 31, c >> 5 & 31, c >> 10 & 31], -1)
    return ((v * 255 + 15) // 31).astype(np.uint8)


def unzip(path):
    return zstandard.ZstdDecompressor().decompress(open(path, 'rb').read())


class State:
    """One 2D engine in one frame (a .st file)."""

    def __init__(self, path):
        d = unzip(path)
        assert d[:8] == b'NSMBDS01', path
        self.engine, self.frame = struct.unpack_from('<II', d, 8)
        p = 16
        lines = np.frombuffer(d, np.uint8, 192 * 28, p).reshape(192, 28)
        p += 192 * 28
        self.disp = lines[:, :4].copy().view('<u4')[:, 0]
        self.bgcnt = lines[:, 4:12].copy().view('<u2')
        self.bgx = lines[:, 12:20].copy().view('<u2')
        self.bgy = lines[:, 20:28].copy().view('<u2')
        self.age = np.frombuffer(d, '<u4', PAL_ROWS, p); p += PAL_ROWS * 4
        self.pal = np.frombuffer(d, '<u2', PAL_SIZE, p) & 0x7FFF; p += PAL_SIZE * 2
        self.oam = np.frombuffer(d, '<u2', 512, p); p += 1024
        self.owners = np.frombuffer(d, np.dtype([('owner', '<u4'), ('x', '<i2'), ('y', '<i2'), ('picture', '<u4')]), 128, p); p += 128 * 12
        n, = struct.unpack_from('<I', d, p); p += 4
        self.bg = np.frombuffer(d, np.uint8, n, p); p += n
        n, = struct.unpack_from('<I', d, p); p += 4
        self.obj = np.frombuffer(d, np.uint8, n, p); p += n
        self.level_bg, = struct.unpack_from('<I', d, p); p += 4
        if self.level_bg != 0xFFFFFFFF:
            self.chunk_table = np.frombuffer(d, np.uint8, 512, p).reshape(16, 32); p += 512
            n, = struct.unpack_from('<I', d, p); p += 4
            self.chunks = np.frombuffer(d, '<u2', n, p).reshape(-1, 16, 16); p += n * 2
            n, = struct.unpack_from('<I', d, p); p += 4
            self.entries = np.frombuffer(d, '<u2', n, p).reshape(-1, 2, 2)
        else:
            self.level_bg = -1

    def chars(self, base, c256):
        """The 1024 characters at an address, as (1024, 8, 8) palette numbers."""
        size = 64 if c256 else 32
        at = (base + np.arange(1024 * size)) & (len(self.bg) - 1)
        b = self.bg[at]
        if not c256:
            b = np.stack([b & 15, b >> 4], -1).reshape(-1)
        return b.reshape(1024, 8, 8)

    def layers(self):
        """The BGs' whole maps: a list of Layer."""
        out = []
        for b in range(4):
            seen = {}
            for y in range(192):
                d, c = int(self.disp[y]), int(self.bgcnt[y, b])
                if not d & 0x100 << b or d & 0x80 or d >> 16 & 3 != 1 or (b == 0 and self.engine == 0 and d & 8):
                    continue
                k = (d & 0x7F000007, c & 0xFFBC)
                seen[k] = seen.get(k, 0) + 1
            base = -1
            for (d, c), _ in sorted(seen.items(), key=lambda i: -i[1]):
                mode = d & 7
                tiles = ((c & 0x3C) << 12) + (0 if self.engine else (d & 0x07000000) >> 8)
                maps = ((c & 0x1F00) << 3) + (0 if self.engine else (d & 0x38000000) >> 11)
                if base >= 0 and base != tiles:
                    continue
                extended = (b == 3 and 3 <= mode <= 5) or (b == 2 and mode == 5)
                affine = not extended and ((b == 3 and mode in (1, 2)) or (b == 2 and mode in (2, 4)))
                if mode >= 6 or (extended and c & 0x80):
                    continue
                c256 = bool(extended or affine or c & 0x80)
                ext = bool(c256 and not affine and d & 0x40000000)
                slot = 2 + b if not extended and b < 2 and c & 0x2000 else b
                base = tiles
                mask = len(self.bg) - 1
                if self.engine == 0 and self.level_bg == b:
                    m = self.level_map()
                elif affine:
                    side = 16 << (c >> 14 & 3)
                    m = self.bg[(maps + np.arange(side * side)) & mask].reshape(side, side).astype(np.uint16)
                elif extended:
                    side = 16 << (c >> 14 & 3)
                    m = self.words(maps, side * side).reshape(side, side)
                else:
                    w, h = 1 + (c >> 14 & 1), 1 + (c >> 15 & 1)
                    m = self.words(maps, 1024 * w * h).reshape(h, w, 32, 32).transpose(0, 2, 1, 3).reshape(32 * h, 32 * w)
                out.append(Layer(self, b, m, self.chars(tiles, c256), c256, ext, slot))
                if self.engine == 0 and self.level_bg == b:
                    out.append(Layer(self, b, self.spare_map(), out[-1].px, c256, ext, slot))
                    out[-1].spare = True
        return out

    def words(self, base, n):
        at = (base + np.arange(n * 2)) & (len(self.bg) - 1)
        return self.bg[at].copy().view('<u2')

    def level_map(self):
        """The whole level's terrain as BG map entries, cut to the part it uses."""
        t = self.chunk_table
        used = t < len(self.chunks)
        filled = np.zeros_like(used)
        for y, x in np.argwhere(used):
            filled[y, x] = bool(self.chunks[t[y, x]].any())
        if not filled.any():
            return np.zeros((32, 32), np.uint16)
        ys, xs = np.argwhere(filled.any(1))[:, 0], np.argwhere(filled.any(0))[:, 0]
        y0, y1, x0, x1 = ys[0], ys[-1] + 1, xs[0], xs[-1] + 1
        m = np.zeros(((y1 - y0) * 32, (x1 - x0) * 32), np.uint16)
        for y in range(y0, y1):
            for x in range(x0, x1):
                if not filled[y, x]:
                    continue
                c = self.chunks[t[y, x]]
                e = np.where((c < len(self.entries))[..., None, None], self.entries[np.minimum(c, len(self.entries) - 1)], 0)
                m[(y - y0) * 32:(y - y0 + 1) * 32, (x - x0) * 32:(x - x0 + 1) * 32] = e.transpose(0, 2, 1, 3).reshape(32, 32)
        return m

    def spare_map(self):
        """The tiles that are loaded but nowhere in the level (what a block turns into): each by itself, one apart."""
        t = self.chunk_table[self.chunk_table < len(self.chunks)]
        used = np.zeros(len(self.entries), bool)
        c = self.chunks[np.unique(t)]
        used[c[c < len(used)]] = True
        spare = self.entries[~used & self.entries.any((1, 2))]
        m = np.zeros((-(-max(len(spare), 1) // 8) * 4, 32), np.uint16)
        for i, e in enumerate(spare):
            m[i // 8 * 4 + 1:i // 8 * 4 + 3, i % 8 * 4 + 1:i % 8 * 4 + 3] = e
        return m

    def sprites(self):
        """What is in the OAM: a list of Sprite."""
        disp, out = int(self.disp[0]), []
        for i in range(128):
            a0, a1, a2 = (int(v) for v in self.oam[i * 4:i * 4 + 3])
            if (not a0 & 0x100 and a0 & 0x200) or a0 >> 10 & 3 >= 2:
                continue
            size = a0 >> 14 | (a1 & 0xC000) >> 12
            w, h, c256 = SPRITE_W[size], SPRITE_H[size], bool(a0 & 0x2000)
            n, px = a2 & 0x3FF, np.zeros((h, w), np.uint8)
            for ty in range(h // 8):
                t = (n << (disp >> 20 & 3)) + ((ty * (w // 8)) << (1 if c256 else 0)) if disp & 0x10 else n + ty * 32
                size1 = 64 if c256 else 32
                b = self.obj[(t * 32 + np.arange(w // 8 * size1)) & (len(self.obj) - 1)]
                if not c256:
                    b = np.stack([b & 15, b >> 4], -1).reshape(-1)
                px[ty * 8:ty * 8 + 8] = b.reshape(w // 8, 8, 8).transpose(1, 0, 2).reshape(8, w)
            if not px.any():
                continue
            ext, row = bool(c256 and disp & 0x80000000), a2 >> 12
            at, n, ph = (16896 + row * 256, 256, 96 + row) if ext else (256, 256, 113) if c256 else (256 + row * 16, 16, 16 + row)
            out.append(Sprite(i, a1 & 0x1FF, a0 & 0xFF, a0, a1, a2, px, self.pal[at:at + n], self.age[ph] >= STEADY, self.owners[i]))
        return out


class Layer:
    spare = False           # (not a picture of the game's: see State.spare_map)

    def __init__(self, st, b, m, px, c256, ext, slot):
        self.bg, self.map, self.px, self.c256, self.ext = b, m, px, c256, ext
        rows = 16 if (ext or not c256) else 1
        size = 256 if c256 else 16
        base = 512 + slot * 4096 if ext else 0
        self.pal = st.pal[base:base + rows * size].reshape(rows, size)
        ph = 32 + slot * 16 if ext else 112 if c256 else 0
        self.steady = st.age[ph:ph + rows] >= STEADY
        self.row = (m >> 12) if rows == 16 else np.zeros_like(m)
        self.char = m & 0x3FF
        self.fx, self.fy = (m & 0x400) != 0, (m & 0x800) != 0

    def picture(self):
        """Its palette numbers and palette rows, a pixel each."""
        t = self.px[self.char]
        t = np.where(self.fx[..., None, None], t[..., ::-1], t)
        t = np.where(self.fy[..., None, None], t[..., ::-1, :], t)
        h, w = self.map.shape
        return t.transpose(0, 2, 1, 3).reshape(h * 8, w * 8), np.kron(self.row, np.ones((8, 8), self.row.dtype))

    def rgba(self):
        n, r = self.picture()
        return np.dstack([rgb(self.pal[r, n]), np.where(n, 255, 0).astype(np.uint8)])


class Sprite:
    def __init__(self, i, x, y, a0, a1, a2, px, pal, steady, owner):
        self.i, self.x, self.y, self.a0, self.a1, self.a2 = i, x, y, a0, a1, a2
        self.px, self.pal, self.steady, self.owner = px, pal, steady, owner
        self.h, self.w = px.shape

    def rgba(self):
        return np.dstack([rgb(self.pal[self.px]), np.where(self.px, 255, 0).astype(np.uint8)])


class Texture:
    """A 3D texture: its picture from the DS's memory (format, size and color 0 as in the texture register)."""

    def __init__(self, param, a, b, pal):
        self.param, self.a, self.b, self.pal = param & 0x3FF00000, bytes(a), bytes(b), np.asarray(pal, np.uint16) & 0x7FFF
        self.format = param >> 26 & 7
        self.w, self.h = 8 << (param >> 20 & 7), 8 << (param >> 23 & 7)
        self.key = texture_key(param, self.a, self.b)
        self.decode()

    def decode(self):
        d, f = np.frombuffer(self.a, np.uint8), self.format
        n = self.w * self.h
        pal = np.zeros(65536 * 2 + 8, np.uint16)
        pal[:len(self.pal)] = self.pal
        clear0 = bool(self.param >> 29 & 1)
        if f in (1, 6):
            bits = 5 if f == 1 else 3
            num, al = d & ((1 << bits) - 1), d >> bits
            alpha = ((al << 2) + (al >> 1)) if f == 1 else al
            self.alpha = (alpha.astype(np.uint32) * 255 // 31).astype(np.uint8)
        elif f in (2, 3, 4):
            if f == 2:
                num = np.stack([d & 3, d >> 2 & 3, d >> 4 & 3, d >> 6], -1).reshape(-1)
            elif f == 3:
                num = np.stack([d & 15, d >> 4], -1).reshape(-1)
            else:
                num = d
            self.alpha = np.where((num == 0) & clear0, 0, 255).astype(np.uint8)
        if f in (1, 2, 3, 4, 6):
            self.numbers = np.unique(num[self.alpha > 0])
            self.color = rgb(pal[num])
        elif f == 5:
            blocks, info = np.frombuffer(self.a, np.uint8).reshape(-1, 4), np.frombuffer(self.b, '<u2')
            t = np.stack([blocks & 3, blocks >> 2 & 3, blocks >> 4 & 3, blocks >> 6], -1)       # (block, row, column)
            at, mode = (info & 0x3FFF).astype(np.int64) * 2, info >> 14
            c = [rgb(pal[at + k]).astype(np.int32) for k in range(4)]
            two, mixed = (mode & 1) == 1, mode
            opaque = mode >= 2
            c2 = np.where((mode == 1)[:, None], (c[0] + c[1]) // 2, np.where((mode == 3)[:, None], (c[0] * 5 + c[1] * 3) // 8, c[2]))
            c3 = np.where((mode == 3)[:, None], (c[0] * 3 + c[1] * 5) // 8, c[3])
            table = np.stack([c[0], c[1], c2, c3], 1).astype(np.uint8)
            px = np.take_along_axis(table[:, None, None], t[..., None, None].astype(np.int64), 3)[..., 0, :] if False else table[np.arange(len(t))[:, None, None], t]
            al = np.where((t == 3) & ~opaque[:, None, None], 0, 255).astype(np.uint8)
            bh, bw = self.h // 4, self.w // 4
            self.color = px.reshape(bh, bw, 4, 4, 3).transpose(0, 2, 1, 3, 4).reshape(-1, 3)
            self.alpha = al.reshape(bh, bw, 4, 4).transpose(0, 2, 1, 3).reshape(-1)
            used = set()
            for k in range(4):
                has = (t == k).any((1, 2))
                real = has & ((k < 2) | ((k == 2) & np.isin(mode, (0, 2))) | ((k == 3) & (mode == 2)))
                used.update((at[real] + k).tolist())
                if k >= 2:                      # (a color made of the first two)
                    made = has & ((mode == 3) | ((mode == 1) & (k == 2)))
                    used.update(at[made].tolist())
                    used.update((at[made] + 1).tolist())
            self.numbers = np.array(sorted(used), np.int64)
        elif f == 7:
            c = np.frombuffer(self.a, '<u2')
            self.color, self.alpha = rgb(c & 0x7FFF), np.where(c >> 15, 255, 0).astype(np.uint8)
            self.numbers = np.zeros(0, np.int64)
        self.colors = pal[self.numbers.astype(np.int64)]
        self.color, self.alpha = self.color.reshape(self.h, self.w, 3), self.alpha.reshape(self.h, self.w)

    def rgba(self):
        return np.dstack([self.color, self.alpha])


def load_texture(path):
    d = unzip(path)
    assert d[:8] == b'NSMBDT01', path
    param, an, bn, n = struct.unpack_from('<IIII', d, 8)
    return Texture(param, d[24:24 + an], d[24 + an:24 + an + bn], np.frombuffer(d, '<u2', n, 24 + an + bn))
