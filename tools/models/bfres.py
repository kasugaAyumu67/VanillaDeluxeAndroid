"""Models of New Super Mario Bros. U Deluxe (Switch): .szs (Yaz0, SARC) with a .bfres (FRES 8.1) and its textures (BNTX)."""
import re
import struct
from collections import namedtuple

import numpy as np

import dolphin

Bone = namedtuple('Bone', 'name parent local world')
Texture = namedtuple('Texture', 'name width height format srgb channels mips')      # format: BC1 .. BC7, BC5S (-1 to 1), RGBA8; mips: bytes each
Material = namedtuple('Material', 'name textures params infos wraps options')     # wraps: by sampler, (u, v): 0 repeat, 1 mirror, 2 clamp
Shape = namedtuple('Shape', 'name material position normal uv color joints weights index')
Model = namedtuple('Model', 'name bones materials shapes')
Motion = namedtuple('Motion', 'name frames loops joints euler')           # joints: name -> (scale, rotation, translation, curves)


# What each of Yaz0's code bytes says about the next eight: that many bytes as they are, or (0) some that were there before.
RUNS = [[len(r) if r[0] == '1' else 0 for r in re.findall('1+|0', format(code, '08b'))] for code in range(256)]


def yaz0(d):
    if d[:4] != b'Yaz0':
        return d
    size, = struct.unpack_from('>I', d, 4)
    d = d + bytes(32)                                                       # (the last code byte's eight may go past the end)
    out, p, done = bytearray(), 16, 0
    while done < size:
        runs = RUNS[d[p]]
        p += 1
        for r in runs:
            if r:
                out += d[p:p + r]
                p += r
                done += r
                continue
            a = d[p]
            far, n = ((a & 15) << 8 | d[p + 1]) + 1, a >> 4
            if n:
                n += 2
                p += 2
            else:
                n = d[p + 2] + 0x12
                p += 3
            at = done - far
            if far >= n:
                out += out[at:at + n]
            else:
                out += (out[at:] * (n // far + 1))[:n]
            done += n
    return bytes(out[:size])


def sarc(d):
    """The files of an archive."""
    e = '<' if d[6:8] == b'\xff\xfe' else '>'
    data, = struct.unpack_from(e + 'I', d, 12)
    count, = struct.unpack_from(e + 'H', d, 0x1A)
    names = 0x20 + count * 16 + 8
    out = {}
    for i in range(count):
        _, attr, a, b = struct.unpack_from(e + '4I', d, 0x20 + i * 16)
        at = names + (attr & 0xFFFF) * 4
        out[d[at:d.index(b'\0', at)].decode()] = d[data + a:data + b]
    return out


FORMATS = {0x02: 'R8', 0x09: 'RG8', 0x0B: 'RGBA8', 0x1A: 'BC1', 0x1B: 'BC2', 0x1C: 'BC3', 0x1D: 'BC4', 0x1E: 'BC5', 0x20: 'BC7', 0x2D: 'ASTC'}
BLOCK = {'R8': (1, 1), 'RG8': (1, 2), 'RGBA8': (1, 4), 'BC1': (4, 8), 'BC2': (4, 16), 'BC3': (4, 16), 'BC4': (4, 8), 'BC5': (4, 16), 'BC5S': (4, 16), 'BC7': (4, 16), 'ASTC': (4, 16)}


def linear(d, width, height, size, block_height):
    """A picture (in blocks of size bytes) out of the Switch's order: groups of 64 bytes x 8 lines, block_height of them on
    top of each other."""
    pitch = -(-width * size // 64)                      # in groups
    x = np.arange(width * size)
    y = np.arange(height)[:, None]
    group = 512
    at = (y // (8 * block_height)) * (pitch * block_height * group) + (x // 64) * (block_height * group) + (y // 8 % block_height) * group
    gx, gy = x % 64, y % 8
    at = at + ((gx % 64) // 32 << 8 | (gy % 8) // 2 << 6 | (gx % 32) // 16 << 5 | (gy % 2) << 4 | gx % 16)
    a = np.frombuffer(d, np.uint8)
    return np.where(at < len(a), a[np.minimum(at, len(a) - 1)], 0).astype(np.uint8).tobytes()


def bntx(d, layer=0):
    """The textures of a BNTX file, by name; of those with several layers, this one."""
    count, = struct.unpack_from('<I', d, 0x24)
    infos, = struct.unpack_from('<Q', d, 0x28)
    out = {}
    for i in range(count):
        p, = struct.unpack_from('<Q', d, infos + 8 * i)
        mips, = struct.unpack_from('<H', d, p + 0x16)
        kind, _, w, h = struct.unpack_from('<4I', d, p + 0x1C)
        layout, = struct.unpack_from('<I', d, p + 0x34)
        total, = struct.unpack_from('<I', d, p + 0x50)
        layers = max(struct.unpack_from('<I', d, p + 0x30)[0], 1)
        name, = struct.unpack_from('<Q', d, p + 0x60)
        where, = struct.unpack_from('<Q', d, p + 0x70)
        form = 'BC5S' if kind == 0x1E02 else FORMATS.get(kind >> 8)
        name = d[name + 2:name + 2 + struct.unpack_from('<H', d, name)[0]].decode()
        if form is None:
            raise ValueError('%s: texture format %X is not known' % (name, kind))
        edge, size = BLOCK[form]
        total //= layers
        starts = [struct.unpack_from('<Q', d, where + 8 * m)[0] + min(layer, layers - 1) * total for m in range(mips)] + [0]
        starts[mips] = starts[0] + total
        levels = []
        tall = layout & 7
        for m in range(mips):
            bw, bh = -(-max(w >> m, 1) // edge), -(-max(h >> m, 1) // edge)
            while tall and bh <= 8 << tall - 1:
                tall -= 1
            levels.append(linear(d[starts[m]:starts[m + 1]], bw, bh, size, 1 << tall))
        out[name] = Texture(name, w, h, form, kind & 0xFF == 6, d[p + 0x58:p + 0x5C], levels)
    return out


def matrix(scale, rotation, position):
    x, y, z, w = rotation
    m = np.eye(4)
    m[:3, :3] = [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                 [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                 [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]
    m[:3, :3] *= scale
    m[:3, 3] = position
    return m


def euler(x, y, z):
    """A quaternion of rotations around x, then y, then z."""
    cx, cy, cz, sx, sy, sz = (*np.cos(np.array([x, y, z]) / 2), *np.sin(np.array([x, y, z]) / 2))
    return (sx * cy * cz - cx * sy * sz, cx * sy * cz + sx * cy * sz, cx * cy * sz - sx * sy * cz, cx * cy * cz + sx * sy * sz)


ATTRIBUTES = {0x0101: ('u1', 1, 255), 0x0901: ('u1', 2, 255), 0x0902: ('i1', 2, 127), 0x0B01: ('u1', 4, 255), 0x0B02: ('i1', 4, 127),
              0x0203: ('u1', 1, 0), 0x1403: ('<u4', 1, 0), 0x0903: ('u1', 2, 0), 0x0B03: ('u1', 4, 0), 0x0A05: ('<f2', 1, 0), 0x1201: ('<u2', 2, 65535),
              0x1202: ('<i2', 2, 32767), 0x1205: ('<f2', 2, 0), 0x1501: ('<u2', 4, 65535), 0x1502: ('<i2', 4, 32767), 0x1505: ('<f2', 4, 0),
              0x1405: ('<f4', 1, 0), 0x1705: ('<f4', 2, 0), 0x1805: ('<f4', 3, 0), 0x1905: ('<f4', 4, 0), 0x0201: ('u1', 1, 255)}


class File:
    """A .bfres: its models and textures."""

    def __init__(self, d):
        if d[:4] != b'FRES' or self_version(d) != (8, 1):
            raise ValueError('not a model file of this game')
        self.d = d
        self.data = self.q(self.q(0x90) + 8)
        at = d.find(b'BNTX\0\0\0\0')
        self.textures = bntx(d[at:]) if at >= 0 else {}
        first = self.q(0x28)
        self.models = {}
        for i in range(self.h(0xBC)):
            m = self.model(first + i * 0x78)
            self.models[m.name] = m

        self.motions = {}
        for i in range(self.h(0xBE)):
            m = self.motion(self.q(0x38) + i * 0x60)
            self.motions[m.name] = m

    def q(self, at): return struct.unpack_from('<Q', self.d, at)[0]
    def w(self, at): return struct.unpack_from('<I', self.d, at)[0]
    def h(self, at): return struct.unpack_from('<H', self.d, at)[0]
    def f(self, at, n): return struct.unpack_from('<%df' % n, self.d, at)
    def s(self, at): return self.d[at + 2:at + 2 + self.h(at)].decode('utf-8', 'replace') if at else ''

    def model(self, p):
        bones, list_ = self.skeleton(self.q(p + 0x20))
        materials = [self.material(self.q(p + 0x40) + i * 0xB8) for i in range(self.h(p + 0x6C))]
        shapes = [self.shape(self.q(p + 0x30) + i * 0x70, self.q(p + 0x28), bones, list_) for i in range(self.h(p + 0x6A))]
        return Model(self.s(self.q(p + 0x10)), bones, materials, shapes)

    def skeleton(self, p):
        first, n = self.q(p + 0x18), self.h(p + 0x4C)
        bones = []
        for i in range(n):
            b = first + i * 0x60
            parent = struct.unpack_from('<h', self.d, b + 0x2A)[0]
            r = self.f(b + 0x44, 4)
            if self.w(b + 0x34) & 0x1000:
                r = euler(*r[:3])
            local = matrix(self.f(b + 0x38, 3), r, self.f(b + 0x54, 3))
            bones.append(Bone(self.s(self.q(b)), parent, local, bones[parent].world @ local if parent >= 0 else local))
        count = self.h(p + 0x4E) + self.h(p + 0x50)
        list_ = np.frombuffer(self.d, '<u2', count, self.q(p + 0x20)) if count else np.zeros(0, int)
        return bones, list_

    def material(self, p):
        names = self.q(p + 0x38)
        samplers = self.dictionary(self.q(p + 0x50))
        textures = [self.s(self.q(names + 8 * i)) for i in range(self.d[p + 0xA8])]
        wraps = {n: tuple(self.d[self.q(p + 0x48) + 0x20 * i:][:2]) for i, n in enumerate(samplers)}
        assign, options = self.q(p + 0x28), {}
        for i, n in enumerate(self.dictionary(self.q(assign + 0x38))):
            options[n] = self.s(self.q(self.q(assign + 0x30) + 8 * i))
        params, source = {}, self.q(p + 0x68)
        for i, name in enumerate(self.dictionary(self.q(p + 0x60))):
            e = self.q(p + 0x58) + i * 0x20
            kind, size, at = self.d[e + 0x10], self.d[e + 0x11], self.h(e + 0x12)
            raw = self.d[source + at:source + at + size]
            form = {0: '?', 4: 'i', 8: 'I', 12: 'f'}.get(kind & ~3 if kind < 16 else 12, 'f')
            params[name] = struct.unpack('<%d%s' % (size // struct.calcsize(form), form), raw)
        infos = {}
        for i, name in enumerate(self.dictionary(self.q(p + 0x20))):
            e = self.q(p + 0x18) + i * 0x18
            at, n, kind = self.q(e + 8), self.h(e + 0x10), self.d[e + 0x12]
            infos[name] = [self.s(self.q(at + 8 * k)) if kind == 2 else struct.unpack_from('<i' if kind == 0 else '<f', self.d, at + 4 * k)[0]
                           for k in range(n)]
        return Material(self.s(self.q(p + 0x10)), dict(zip(samplers, textures)), params, infos, wraps, options)

    def motion(self, p):
        flags, frames = self.w(p + 0x48), self.w(p + 0x4C)
        joints = {}
        for i in range(self.h(p + 0x58)):
            b = self.q(p + 0x30) + i * 0x28
            what, at = self.w(b + 0x18), self.q(b + 0x10)
            base = {}
            for bit, name, n in ((3, 's', 3), (4, 'r', 4), (5, 't', 3)):
                if what >> bit & 1:
                    base[name] = self.f(at, n)
                    at += 4 * n
            curves = []
            for k in range(self.d[b + 0x1E]):
                c = self.q(b + 8) + k * 0x30
                kind, keys, target = self.h(c + 0x10), self.h(c + 0x12), self.w(c + 0x14)
                size, offset = self.f(c + 0x20, 2)
                times = np.frombuffer(self.d, {0: '<f4', 1: '<u2', 2: 'u1'}[kind & 3], keys, self.q(c)).astype(float) / (32 if kind & 3 == 1 else 1)
                n = {0: 4, 1: 2}.get(kind >> 4 & 7, 1)
                values = np.frombuffer(self.d, {0: '<f4', 1: '<i2', 2: 'i1'}[kind >> 2 & 3], keys * n, self.q(c + 8)).astype(float).reshape(keys, n) * size
                values[:, 0] += offset
                curves.append((target, kind >> 4 & 7, times, values))
            joints[self.s(self.q(b))] = (base.get('s'), base.get('r'), base.get('t'), curves)
        return Motion(self.s(self.q(p + 0x10)), frames, bool(flags & 4), joints, bool(flags & 0x1000))

    def dictionary(self, p):
        if not p:
            return []
        return [self.s(self.q(p + 8 + 16 * (i + 1) + 8)) for i in range(self.w(p + 4))]

    def shape(self, p, buffers, bones, list_):
        v = buffers + self.h(p + 0x62) * 0x60
        count, at = self.w(v + 0x58), self.data + self.w(v + 0x50)
        starts, strides = [], []
        for i in range(self.d[v + 0x55]):
            starts.append(at)
            strides.append(self.w(self.q(v + 0x40) + 16 * i))
            at = -(-(at + self.w(self.q(v + 0x38) + 16 * i)) // 8) * 8
        a = {}
        for i in range(self.d[v + 0x54]):
            e = self.q(v + 0x10) + 16 * i
            kind, off, buf = self.h(e + 8), self.h(e + 12), self.h(e + 14)
            start, stride = starts[buf] + off, strides[buf]
            if kind == 0x0E02:
                u = np.ndarray(count, '<u4', self.d, start, (stride,)).astype(np.int64)
                a[self.s(self.q(e))] = np.stack([((u >> s & 0x3FF) ^ 0x200) - 0x200 for s in (0, 10, 20)], 1) / 511
                continue
            form, n, whole = ATTRIBUTES[kind]
            x = np.ndarray((count, n), form, self.d, start, (stride, np.dtype(form).itemsize))
            a[self.s(self.q(e))] = x / whole if whole else x.astype(float if 'f' in form else int)
        position, normal = a['_p0'][:, :3].astype(float), a['_n0'][:, :3].astype(float)
        rigid = self.d[p + 0x66]
        joints, weights = np.zeros((count, 4), int), np.zeros((count, 4))
        if rigid == 0:
            joints[:, 0] = self.h(p + 0x60)
            weights[:, 0] = 1
        else:
            i = np.concatenate([a[k] for k in ('_i0', '_i1') if k in a], 1)[:, :4]
            joints[:, :i.shape[1]] = list_[i]
            if '_w0' in a and rigid > 1:
                w = np.concatenate([a[k] for k in ('_w0', '_w1') if k in a], 1)[:, :4]
                weights[:, :w.shape[1]] = w
                weights[:, rigid:] = 0                  # (it says how many count)
            else:
                weights[:, 0] = 1
        joints[weights == 0] = 0
        weights /= np.maximum(weights.sum(1, keepdims=True), 1e-6)
        if rigid <= 1:                                  # these are where their joint is
            world = np.array([b.world for b in bones])[joints[:, 0]]
            position = np.einsum('nij,nj->ni', world[:, :3, :3], position) + world[:, :3, 3]
            normal = np.einsum('nij,nj->ni', world[:, :3, :3], normal)
        normal /= np.maximum(np.linalg.norm(normal, axis=1, keepdims=True), 1e-6)
        uv = [a[k][:, :2].astype(float) for k in ('_u0', '_u1', '_u2') if k in a]
        color = a['_c0'].astype(float) if '_c0' in a else None
        m = self.q(p + 0x20)
        form = {0: 'u1', 1: '<u2', 2: '<u4'}[self.w(m + 0x28)]
        index = np.frombuffer(self.d, form, self.w(m + 0x2C), self.data + self.w(m + 0x20)).astype(int) + self.w(m + 0x30)
        if self.w(m + 0x24) != 3:
            raise ValueError('its faces are not triangles')
        return Shape(self.s(self.q(p + 0x10)), self.h(p + 0x5E), position, normal, uv, color, joints, weights, index.reshape(-1, 3))


def pose(model, motion, frame):
    """Where a model's joints are at a frame of a motion."""
    world = []
    for b in model.bones:
        local = b.local
        if b.name in motion.joints:
            scale, rotation, translation, curves = motion.joints[b.name]
            size = np.linalg.norm(local[:3, :3], axis=0)
            v = np.zeros(12)                            # as the curves count: scale 1-3, translation 4-6, rotation 8-11
            v[1:4] = size if scale is None else scale
            v[4:7] = local[:3, 3] if translation is None else translation
            v[8:12] = (0, 0, 0, 1) if rotation is None else rotation
            for target, kind, times, values in curves:
                i = int(np.clip(np.searchsorted(times, frame, 'right') - 1, 0, max(len(times) - 2, 0)))
                span = times[i + 1] - times[i] if len(times) > 1 else 1
                t = np.clip((frame - times[i]) / span if span else 0, 0, 1)
                c = values[i]
                v[target // 4] = c[0] + t * (c[1] + t * (c[2] + t * c[3])) if kind == 0 else c[0] + t * c[1] if kind == 1 else c[0]
            if rotation is None and not any(8 <= c[0] // 4 < 12 for c in curves):
                m = local.copy()
                m[:3, :3] = local[:3, :3] / size * v[1:4]
                m[:3, 3] = v[4:7]
            else:
                r = euler(*v[8:11]) if motion.euler else v[8:12] / max(np.linalg.norm(v[8:12]), 1e-9)
                m = matrix(v[1:4], r, v[4:7])
            local = m
        world.append(world[b.parent] @ local if b.parent >= 0 else local)
    return world


def self_version(d):
    v, = struct.unpack_from('<I', d, 8)
    return v >> 16, v >> 8 & 0xFF


def load(d):
    """The .bfres of a .szs."""
    for name, f in sarc(yaz0(d)).items():
        if f[:4] == b'FRES':
            return File(f)
    raise ValueError('no model file in it')


class Game:
    """The game's extracted files (romfs)."""

    def __init__(self, folder, pictures=None):
        self.folder, self.packs, self.wii = folder, {}, None        # wii: a wii.Game, for the names that start with wii:
        self.pictures = pictures or dolphin.Pack()                  # those that take the place of some of its own

    def model(self, name):
        if name.startswith('wii:'):
            return self.wii.model(name[4:])
        return self.pictures.into(name, self.found(name))

    def found(self, name):
        import os
        short = 'Model/' + name + '.Nin_NX_NVN.szs'
        path = self.folder + '/' + short
        if os.path.exists(path):
            return load(open(path, 'rb').read())
        for pack in ('cobPack', 'jyotyuActorPack'):
            if pack not in self.packs:
                self.packs[pack] = sarc(yaz0(open('%s/Pack/%s.pack' % (self.folder, pack), 'rb').read()))
            if short in self.packs[pack]:
                return load(self.packs[pack][short])
        raise KeyError(name)
