"""Files of New Super Mario Bros. Wii: archives (U8), models and pictures (BRRES), tilesets. What it reads comes out as bfres.py's does, so that either
game's models go through the same steps."""
import struct

import numpy as np

import bfres
import dolphin

LARGE = 256         # pictures are enlarged up to this size, smoothly: most have 32 pixels, which show on a big screen


def unlz(d):
    """Nintendo's LZ11 and LZ10."""
    kind, size, at = d[0], int.from_bytes(d[1:4], 'little'), 4
    if not size:
        size, at = struct.unpack_from('<I', d, 4)[0], 8
    out = bytearray()
    while len(out) < size:
        flags = d[at]
        at += 1
        for bit in range(7, -1, -1):
            if len(out) >= size:
                break
            if not flags >> bit & 1:
                out.append(d[at])
                at += 1
                continue
            a, b = d[at], d[at + 1]
            if kind == 0x10 or a >> 4 > 1:
                n, back, at = (a >> 4) + (3 if kind == 0x10 else 1), (a & 15) << 8 | b, at + 2
            elif a >> 4 == 0:
                n, back, at = ((a & 15) << 4 | b >> 4) + 0x11, (b & 15) << 8 | d[at + 2], at + 3
            else:
                n, back, at = ((a & 15) << 12 | b << 4 | d[at + 2] >> 4) + 0x111, (d[at + 2] & 15) << 8 | d[at + 3], at + 4
            piece = bytes(out[-back - 1:])
            out += (piece * (n // len(piece) + 1))[:n]
    return bytes(out)


def archive(d):
    """{path: bytes}"""
    root = struct.unpack_from('>I', d, 4)[0]
    count = struct.unpack_from('>I', d, root + 8)[0]
    names, out, inside = root + count * 12, {}, [('', count)]
    for i in range(1, count):
        what, start, size = struct.unpack_from('>III', d, root + i * 12)
        while i >= inside[-1][1]:
            inside.pop()
        name = inside[-1][0] + text(d, names + (what & 0xFFFFFF))
        if what >> 24:
            inside.append((name + '/', size))
        else:
            out[name] = d[start:start + size]
    return out


def text(d, at):
    return d[at:d.index(b'\0', at)].decode('latin1')


def group(d, at):
    """[(name, where)]"""
    n = struct.unpack_from('>I', d, at + 4)[0]
    return [(text(d, at + a), at + b) for a, b in (struct.unpack_from('>II', d, at + 16 + 16 * i) for i in range(1, n + 1))]


# ---- Pictures ----
def rgb5a3(v):
    v, out = v.astype(np.int32), np.empty(v.shape + (4,), np.uint8)
    solid = v >> 15 != 0
    for i, s in enumerate((10, 5, 0)):
        out[..., i] = np.where(solid, (v >> s & 31) * 255 // 31, (v >> (8 - 4 * i) & 15) * 17)
    out[..., 3] = np.where(solid, 255, (v >> 12 & 7) * 255 // 7)
    return out


def rgb565(v):
    v = v.astype(np.int32)
    return np.stack([(v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31, np.full(v.shape, 255)], -1).astype(np.uint8)


def ia8(v):
    return np.stack([v & 255] * 3 + [v >> 8], -1).astype(np.uint8)


# by format: how wide and high one of its blocks is, bits of a pixel
BLOCKS = {0: (8, 8, 4), 1: (8, 4, 8), 2: (8, 4, 8), 3: (4, 4, 16), 4: (4, 4, 16), 5: (4, 4, 16), 6: (4, 4, 32), 8: (8, 8, 4), 9: (8, 4, 8), 10: (4, 4, 16), 14: (8, 8, 4)}


def size_of(w, h, form):
    bw, bh, bits = BLOCKS[form]
    return -(-w // bw) * -(-h // bh) * bw * bh * bits // 8


def picture(d, w, h, form, palette=None):
    bw, bh, bits = BLOCKS[form]
    across, down = -(-w // bw), -(-h // bh)
    b = np.frombuffer(d, np.uint8, across * down * bw * bh * bits // 8).reshape(down, across, -1)

    def flat(a):
        return a.transpose(0, 2, 1, 3, *range(4, a.ndim)).reshape(down * bh, across * bw, *a.shape[4:])[:h, :w]
    if form == 6:
        a = b.reshape(down, across, 2, 4, 4, 2)
        return flat(np.stack([a[:, :, 0, :, :, 1], a[:, :, 1, :, :, 0], a[:, :, 1, :, :, 1], a[:, :, 0, :, :, 0]], -1))
    if form == 14:
        s = b.reshape(down, across, 2, 2, 8)
        c = s[..., :4].astype(np.int32)
        c0, c1 = c[..., 0] << 8 | c[..., 1], c[..., 2] << 8 | c[..., 3]
        a, z, four = rgb565(c0).astype(np.int32), rgb565(c1).astype(np.int32), (c0 > c1)[..., None]
        between = np.where(four, (a * 5 + z * 3) // 8, (a + z) // 2), np.where(four, (a * 3 + z * 5) // 8, (a + z) // 2 * [1, 1, 1, 0])
        colors = np.stack([a, z, *between], -2)
        which = np.stack([s[..., 4:] >> k & 3 for k in (6, 4, 2, 0)], -1).astype(np.int64)
        px = np.take_along_axis(colors[:, :, :, :, None], which[..., None].repeat(4, -1), -2)
        return flat(px.transpose(0, 1, 2, 4, 3, 5, 6).reshape(down, across, 8, 8, 4)).astype(np.uint8)
    if bits == 4:
        v = flat(np.stack([b >> 4, b & 15], -1).reshape(down, across, bh, bw))
    elif bits == 8:
        v = flat(b.reshape(down, across, bh, bw))
    else:
        v = flat(b.reshape(down, across, bh, bw, 2).astype(np.uint16) @ np.array([256, 1], np.uint16))
    if form in (0, 1):
        return np.stack([v * (17 if form == 0 else 1)] * 4, -1).astype(np.uint8)
    if form == 2:
        return np.stack([(v & 15) * 17] * 3 + [(v >> 4) * 17], -1).astype(np.uint8)
    if form in (8, 9, 10):
        return palette[np.minimum(v.astype(np.int64) & 0x3FFF, len(palette) - 1)]
    return {3: ia8, 4: rgb565, 5: rgb5a3}[form](v)


def enlarged(a, wrap):
    """Twice as large as often as fits, smoothly; what is over its edges is what the model shows there."""
    from PIL import Image
    h, w = a.shape[:2]
    k = 1
    while max(h, w) * k * 2 <= LARGE and k < 8:
        k *= 2
    how = ['wrap' if x == 0 else 'symmetric' if x == 1 else 'edge' for x in wrap]
    a = np.pad(np.pad(a, ((0, 0), (4, 4), (0, 0)), how[0]), ((4, 4), (0, 0), (0, 0)), how[1]).astype(np.float32)
    a[..., :3] *= a[..., 3:] / 255
    a = np.stack([np.asarray(Image.fromarray(a[..., c]).resize((a.shape[1] * k, a.shape[0] * k), Image.BICUBIC)) for c in range(4)], -1)[4 * k:-4 * k, 4 * k:-4 * k]
    a = np.clip(a, 0, 255)
    a[..., :3] = np.minimum(a[..., :3] * 255 / np.maximum(a[..., 3:], 1), 255)
    return a


def resized(a, w, h):
    from PIL import Image
    return np.stack([np.asarray(Image.fromarray(a[..., c]).resize((w, h), Image.BICUBIC)) for c in range(4)], -1)


def as_texture(name, a):
    """A picture (its sizes are powers of two) as a texture, with its smaller ones."""
    a, h, w, mips = a.astype(np.float32), *a.shape[:2], []
    while True:
        mips.append(np.clip(a + .5, 0, 255).astype(np.uint8).tobytes())
        if a.shape[0] == a.shape[1] == 1:
            return bfres.Texture(name, w, h, 'RGBA8', True, (2, 3, 4, 5), mips)
        a = (a[::2] + a[1::2]) / 2 if a.shape[0] > 1 else a
        a = (a[:, ::2] + a[:, 1::2]) / 2 if a.shape[1] > 1 else a


# ---- Models ----
class Reader:
    def __init__(self, d, at, pictures):
        self.d, self.at, self.pictures = d, at, pictures

    def i(self, o): return struct.unpack_from('>i', self.d, o)[0]
    def h(self, o): return struct.unpack_from('>h', self.d, o)[0]

    def model(self, name):
        d, at, i, h = self.d, self.at, self.i, self.h
        new = i(at + 8) >= 10
        parts = [i(at + 0x10 + 4 * k) for k in range(14 if new else 11)]
        parts = parts if new else parts[:6] + [0, 0] + parts[6:]
        groups = [group(d, at + p) if p else [] for p in parts]
        head = at + 0x14 + 4 * (14 if new else 11)
        lists, bones_, points, normals, colors, places, _, _, materials_, _, shapes_ = groups[:11]
        by_id, bones, where = {}, [], {o: k for k, (_, o) in enumerate(bones_)}
        for k, (bone, o) in enumerate(bones_):
            world = np.vstack([np.array(struct.unpack_from('>12f', d, o + 0x70)).reshape(3, 4), [0, 0, 0, 1]])
            parent = where.get(o + i(o + 0x5C), -1) if i(o + 0x5C) else -1
            by_id[i(o + 0x0C)] = k
            bones.append(bfres.Bone(bone, parent, world, world))
        o = head + i(head + 0x24)
        nodes = [by_id.get(n, -1) for n in struct.unpack_from('>%di' % i(o), d, o + 4)]
        used = {}
        for kind, o in lists:
            while kind.startswith('Draw') and d[o] != 1:
                if d[o] == 4:
                    material, shape, bone = struct.unpack_from('>3H', d, o + 1)
                    used.setdefault(shape, (material, bone))
                o += 8 if d[o] == 4 else 5
        materials = [self.material(k, o) for k, o in materials_]
        numbers = {i(o + 0x0C): k for k, (_, o) in enumerate(materials_)}
        find = lambda which, n: next(o for _, o in which if i(o + 0x10) == n)
        shapes = []
        for k, o in shapes_:
            arrays = {'p': self.array(find(points, h(o + 0x48)), 3)}
            if h(o + 0x4A) >= 0:
                arrays['n'] = self.array(find(normals, h(o + 0x4A)), 3)
            if h(o + 0x4C) >= 0:
                arrays['c'] = self.colors(find(colors, h(o + 0x4C)))
            if h(o + 0x50) >= 0:
                arrays['t0'] = self.array(find(places, h(o + 0x50)), 2)
            shape = self.shape(k, o, arrays, nodes, bones)
            if shape:
                shapes.append(shape._replace(material=numbers[used[i(o + 0x3C)][0]]))
        return bfres.Model(name, bones, materials, shapes)

    def material(self, name, o):
        i, pictures = self.i, []
        for k in range(i(o + 0x2C)):
            at = o + i(o + 0x30) + 0x34 * k
            pictures.append((text(self.d, at + i(at)), tuple({0: 2, 1: 0, 2: 1}[i(at + 0x18 + 4 * x)] for x in (0, 1))))
        out, wraps = {}, {}
        own = [p for p in pictures if not p[0].startswith('lm_')]
        if own:
            out['_a0'], wraps['_a0'] = own[0]
            self.pictures.setdefault(own[0][0], own[0][1])
        if len(own) < len(pictures):                    # (the light on it is as on Deluxe's)
            out.update(_a1='lm_01e', _a2='lm_02e')
        return bfres.Material(name, out, {}, {}, wraps, {'see_through': i(o + 0x10) < 0})

    def array(self, o, wide):
        data, comps, form = o + self.i(o + 8), self.i(o + 0x14), self.i(o + 0x18)
        shift, step, count = self.d[o + 0x1C], self.d[o + 0x1D], struct.unpack_from('>H', self.d, o + 0x1E)[0]
        kind = ('u1', 'i1', '>u2', '>i2', '>f4')[form]
        n = min(wide, step // np.dtype(kind).itemsize)
        raw = np.frombuffer(self.d, np.uint8, step * count, data).reshape(count, step)[:, :n * np.dtype(kind).itemsize]
        out = np.zeros((count, wide))
        out[:, :n] = np.frombuffer(raw.tobytes(), kind).reshape(count, n) / (1 if form == 4 else 1 << shift)
        return out

    def colors(self, o):
        data, form, step, count = o + self.i(o + 8), self.i(o + 0x18), self.d[o + 0x1C], struct.unpack_from('>H', self.d, o + 0x1E)[0]
        raw = np.frombuffer(self.d, np.uint8, step * count, data).reshape(count, step).astype(np.int32)
        if form == 0:
            out = rgb565(raw[:, 0] << 8 | raw[:, 1])
        elif form in (1, 2):
            out = np.concatenate([raw[:, :3], np.full((count, 1), 255)], 1)
        elif form == 3:
            out = np.stack([(raw[:, k // 2] >> (4 - k % 2 * 4) & 15) * 17 for k in range(4)], -1)
        elif form == 4:
            v = raw[:, 0] << 16 | raw[:, 1] << 8 | raw[:, 2]
            out = np.stack([(v >> s & 63) * 255 // 63 for s in (18, 12, 6, 0)], -1)
        else:
            out = raw[:, :4]
        return out / 255.0

    def shape(self, name, o, arrays, nodes, bones):
        d, i = self.d, self.i
        low, high, one = i(o + 0x0C) & 0xFFFFFFFF, i(o + 0x10) & 0xFFFFFFFF, i(o + 8)
        fields, size = [], 0                            # of a corner: what, where, how many bytes
        for k in range(9):
            if low >> k & 1:
                fields.append(('m' if k == 0 else 'x', size, 1))
                size += 1
        for what, how in [('p', low >> 9 & 3), ('n', low >> 11 & 3), ('c', low >> 13 & 3), ('c1', low >> 15 & 3)] + [('t%d' % k, high >> 2 * k & 3) for k in range(8)]:
            if how == 1:
                raise ValueError('%s: corners that are not in lists are not known' % name)
            if how:
                fields.append((what, size, how - 1))
                size += how - 1
        q = o + 0x24 + i(o + 0x2C)
        end, slots, corners, faces, n = q + i(o + 0x28), {}, [], [], 0
        while q < end:
            c = d[q]
            if c == 0:
                q += 1
            elif c in (0x20, 0x28, 0x30, 0x38):
                node, to = struct.unpack_from('>HH', d, q + 1)
                if c == 0x20:
                    slots[(to & 0xFFF) // 12] = node
                q += 5
            elif c == 8:
                q += 6
            elif c == 0x10:
                q += 5 + 4 * (struct.unpack_from('>H', d, q + 1)[0] + 1)
            elif c & 0x80:
                count = struct.unpack_from('>H', d, q + 1)[0]
                v = np.frombuffer(d, np.uint8, count * size, q + 3).reshape(count, size).astype(np.int64)
                q += 3 + count * size
                at = {what: v[:, x] if wide == 1 else v[:, x] << 8 | v[:, x + 1] for what, x, wide in fields}
                node = np.array([slots[k // 3] for k in at['m']]) if 'm' in at else np.full(count, one)
                bone = np.array([nodes[k] if k >= 0 else -1 for k in node])
                turn = np.array([bones[b].world if b >= 0 else np.eye(4) for b in bone])
                p = np.einsum('nij,nj->ni', turn[:, :3, :3], arrays['p'][at['p']]) + turn[:, :3, 3]
                m = np.einsum('nij,nj->ni', turn[:, :3, :3], arrays['n'][at['n']]) if 'n' in at else np.tile([0.0, 0, 1], (count, 1))
                color = arrays['c'][at['c']] if 'c' in at else np.ones((count, 4))
                corners.append((p, m, color, arrays['t0'][at['t0']] if 't0' in at else np.zeros((count, 2)), np.maximum(bone, 0)))
                kind = c & 0xF8                         # (round the other way than in Deluxe's)
                if kind == 0x90:
                    faces += [(n + k, n + k + 2, n + k + 1) for k in range(0, count - 2, 3)]
                elif kind == 0x98:
                    faces += [(n + k, n + k + 2, n + k + 1) if k % 2 == 0 else (n + k, n + k + 1, n + k + 2) for k in range(count - 2)]
                elif kind == 0xA0:
                    faces += [(n, n + k + 1, n + k) for k in range(1, count - 1)]
                elif kind == 0x80:
                    faces += [f for k in range(0, count - 3, 4) for f in ((n + k, n + k + 2, n + k + 1), (n + k, n + k + 3, n + k + 2))]
                n += count
            else:
                raise ValueError('%s: %02X is not known in its list' % (name, c))
        if not faces:
            return None
        p, m, color, uv, bone = (np.concatenate([c[k] for c in corners]) for k in range(5))
        joints, weights = np.zeros((n, 4), int), np.zeros((n, 4))
        joints[:, 0], weights[:, 0] = bone, 1
        m = m / np.maximum(np.linalg.norm(m, axis=1, keepdims=True), 1e-9)
        return bfres.Shape(name, 0, p, m, [uv], color, joints, weights, np.array(faces, np.int64).reshape(-1, 3))


class File:
    """An archive's models and textures."""
    motions = {}

    def __init__(self, d, pictures=None):
        self.models, self.textures, self.files = {}, {}, archive(d)
        for name, d in self.files.items():
            if d[:4] != b'bres':
                continue
            sorts = dict(group(d, struct.unpack_from('>H', d, 12)[0] + 8))
            wraps = {}
            for kind, where in sorts.items():
                if kind.startswith('3DModels'):
                    for name, at in group(d, where):
                        self.models[name] = Reader(d, at, wraps).model(name)
            colors = {}
            for name, at in group(d, sorts['Palettes(NW4R)']) if 'Palettes(NW4R)' in sorts else []:
                form, n = struct.unpack_from('>IH', d, at + 0x18)
                colors[name] = (ia8, rgb565, rgb5a3)[form](np.frombuffer(d, '>u2', n, at + struct.unpack_from('>i', d, at + 0x10)[0]))
            for name, at in group(d, sorts['Textures(NW4R)']) if 'Textures(NW4R)' in sorts else []:
                w, h, form = struct.unpack_from('>HHI', d, at + 0x1C)
                if name.startswith('lm_'):
                    continue
                data = d[at + struct.unpack_from('>i', d, at + 0x10)[0]:]
                own = pictures.get(dolphin.hashed(data[:size_of(w, h, form)])) if pictures and pictures.files else None
                if own is not None:                         # (a pack for Dolphin has it larger)
                    k = max(dolphin.LARGE // max(w, h, 1), 1)
                    k = min(1 << k.bit_length() - 1, max(own.shape[1] // w, 1), max(own.shape[0] // h, 1))
                    if not (w & w - 1 or h & h - 1):
                        self.textures[name] = as_texture(name, dolphin.resized(own, w * (1 << k.bit_length() - 1), h * (1 << k.bit_length() - 1)))
                        continue
                a = enlarged(picture(data, w, h, form, colors.get(name)), wraps.get(name, (2, 2)))
                self.textures[name] = as_texture(name, a if not (w & w - 1 or h & h - 1) else resized(a, 256, 128))
        self.textures.update({n: as_texture(n, np.full((1, 1, 4), 255.0)) for n in ('lm_01e', 'lm_02e')})       # (Deluxe's take their places)


class Game:
    """folder: the one with Object, Stage and WorldMap in it."""

    def __init__(self, folder, pictures=None):
        self.folder, self.known, self.pictures = folder, {}, pictures       # pictures: a dolphin.Pack

    def model(self, name):
        if name not in self.known:
            with open('%s/%s.arc' % (self.folder, name), 'rb') as f:
                self.known[name] = File(f.read(), self.pictures)
        return self.known[name]

    def tiles(self, name):
        """A tileset's picture: 256 blocks, 32 in a row, of 32 pixels; the outer 4 of each repeat the block's edges."""
        files = archive(open('%s/Stage/Texture/%s.arc' % (self.folder, name), 'rb').read())
        return picture(unlz(next(d for n, d in files.items() if n.endswith('_tex.bin.LZ'))), 1024, 256, 5)
