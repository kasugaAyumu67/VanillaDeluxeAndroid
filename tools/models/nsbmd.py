"""Models of the DS game (.nsbmd): their joints at rest, and their mesh as the DS would draw it then."""
import os
import struct
import sys
from collections import namedtuple

import numpy as np

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'textures'))
from rom import dictionary, files, unpack  # noqa: E402,F401

Joint = namedtuple('Joint', 'name parent rest')
# Each corner: position, texture coordinates (texels), joint, material. key: what the program knows the model by.
Model = namedtuple('Model', 'name key joints materials position uv joint material faces info')

PIVOT = [(4, 5, 7, 8), (3, 5, 6, 8), (3, 4, 6, 7), (1, 2, 7, 8), (0, 2, 6, 8), (0, 1, 6, 7), (1, 2, 4, 5), (0, 2, 3, 5), (0, 1, 3, 4)]


def blocks(d, tag):
    for i in range(struct.unpack_from('<H', d, 14)[0]):
        b, = struct.unpack_from('<I', d, 16 + 4 * i)
        if d[b:b + 4] == tag:
            return b
    return None


def model_key(d, at):
    """(pc/game/Models.cpp has the same) from the model's size, what the DS's library knows of it and its textures' names."""
    h = 0x811C9DC5
    mats = at + struct.unpack_from('<I', d, at + 8)[0]
    names = mats + struct.unpack_from('<H', d, mats)[0]
    count, size = d[names + 1], struct.unpack_from('<H', d, names + 2)[0]
    for w in struct.unpack_from('<I', d, at) + struct.unpack_from('<11I', d, at + 0x14) + struct.unpack_from('<%dI' % (count * 4), d, names + size - 16 * count):
        h = (h ^ w) * 0x01000193 & 0xFFFFFFFF
        h ^= h >> 15
    return h


def node_matrix(d, at):
    flag, m00 = struct.unpack_from('<Hh', d, at)
    p, t, r, s = at + 4, np.zeros(3), np.eye(3), np.ones(3)
    if not flag & 1:
        t = np.array(struct.unpack_from('<3i', d, p)) / 4096
        p += 12
    if not flag & 2:
        if flag & 8:
            a, b = np.array(struct.unpack_from('<2h', d, p)) / 4096
            p += 4
            r = np.zeros(9)
            place = flag >> 4 & 15
            r[place] = -1 if flag & 0x100 else 1
            c, e = -b if flag & 0x200 else b, -a if flag & 0x400 else a
            r[list(PIVOT[place])] = a, b, c, e
            r = r.reshape(3, 3)
        else:
            r = np.array((m00,) + struct.unpack_from('<8h', d, p)).reshape(3, 3) / 4096
            p += 16
    if not flag & 4:
        s = np.array(struct.unpack_from('<3i', d, p)) / 4096
    m = np.eye(4)
    m[:3, :3] = r.T * s                         # (the DS's vectors are rows)
    m[:3, 3] = t
    return m


def read(d):
    """The models of a file."""
    b = blocks(d, b'MDL0')
    return [read_model(d, b + struct.unpack_from('<I', d, e)[0], name) for name, e in dictionary(d, b + 8)] if b is not None else []


def read_model(d, at, name):
    sbc, mats, shps, evps = (at + x for x in struct.unpack_from('<4I', d, at + 4))
    pos_scale, = struct.unpack_from('<i', d, at + 0x1C)
    nodes = dictionary(d, at + 0x40)
    local = [node_matrix(d, at + 0x40 + struct.unpack_from('<I', d, e)[0]) for _, e in nodes]
    mat_list = [mats + struct.unpack_from('<I', d, e)[0] for _, e in dictionary(d, mats + 4)]
    mat_names = [n for n, _ in dictionary(d, mats + 4)]
    shp_list = [shps + struct.unpack_from('<I', d, e)[0] for _, e in dictionary(d, shps)]
    textures = {}
    tex, pal = struct.unpack_from('<HH', d, mats)
    for start, k in ((tex, 0), (pal, 1)):
        for n, e in dictionary(d, mats + start):
            off, count = struct.unpack_from('<HB', d, e)
            for i in range(count):
                textures.setdefault(d[mats + off + i], [None, None])[k] = n
    world, parents = [np.eye(4)] * len(nodes), [-1] * len(nodes)
    stack = [np.eye(4) for _ in range(32)]
    owner = [0] * 32
    now, who, mat, visible = np.eye(4), 0, 0, True
    out = dict(position=[], uv=[], joint=[], material=[], faces=[])
    p, scaled = sbc, False
    while True:
        op, option = d[p] & 31, d[p] >> 5
        if op == 1:
            break
        if op == 0:
            p += 1
        elif op == 2:
            visible = d[p + 2] & 1
            p += 3
        elif op == 3:
            now, who = stack[d[p + 1]], owner[d[p + 1]]
            p += 2
        elif op == 4:
            mat = d[p + 1]
            p += 2
        elif op == 5:
            if visible:
                shape(d, shp_list[d[p + 1]], now @ np.diag([pos_scale / 4096] * 3 + [1]) if scaled else now, who, mat, stack, owner,
                      pos_scale / 4096, out)
            p += 2
        elif op == 6:
            node, parent = d[p + 1], d[p + 2]
            n = 4
            store = restore = None
            if option & 1:
                store = d[p + n]
                n += 1
            if option & 2:
                restore = d[p + n]
                n += 1
            if restore is not None:
                now = stack[restore]
            if node != parent:
                parents[node] = parent
            joint = local[node]
            if d[p + 3] & 1 and node != parent:             # it takes its parent's scale back
                joint = np.diag([*(1 / np.linalg.norm(local[parent][:3, :3], axis=0)), 1]) @ joint
                joint[:3, 3] = local[node][:3, 3]
            now, who = now @ joint, node
            world[node] = now
            if store is not None:
                stack[store], owner[store] = now, node
            p += n
        elif op in (7, 8):
            p += 2 + (option & 1) + (option >> 1 & 1)
        elif op == 9:
            total, best = np.zeros((4, 4)), (-1, 0)
            for i in range(d[p + 2]):
                slot, node, w = d[p + 3 + 3 * i:p + 6 + 3 * i]
                inv = np.array(struct.unpack_from('<12i', d, evps + node * 0x54)).reshape(4, 3) / 4096
                m = np.eye(4)
                m[:3] = inv.T
                total += w / 256 * (stack[slot] @ m)
                best = max(best, (w, node))
            total /= total[3, 3]
            stack[d[p + 1]], owner[d[p + 1]] = total, best[1]
            now, who = total, best[1]
            p += 3 + 3 * d[p + 2]
        elif op == 10:
            p += 9
        elif op == 11:
            scaled = option == 0
            p += 1
        elif op in (12, 13):
            p += 3
        else:
            raise ValueError('command %d' % op)
    joints = [Joint(nodes[i][0], parents[i], world[i]) for i in range(len(nodes))]
    arrays = {k: np.array(v) for k, v in out.items()}
    return Model(name, model_key(d, at), joints, [(mat_names[i], *textures.get(i, (None, None))) for i in range(len(mat_list))],
                 arrays['position'].reshape(-1, 3), arrays['uv'].reshape(-1, 2), arrays['joint'].astype(int), arrays['material'].astype(int),
                 arrays['faces'].astype(int).reshape(-1, 3), struct.unpack_from('<4B', d, at + 0x14))


PARAMS = {0x10: 1, 0x11: 0, 0x12: 1, 0x13: 1, 0x14: 1, 0x15: 0, 0x16: 16, 0x17: 12, 0x18: 16, 0x19: 12, 0x1A: 9, 0x1B: 3, 0x1C: 3, 0x20: 1,
          0x21: 1, 0x22: 1, 0x23: 2, 0x24: 1, 0x25: 1, 0x26: 1, 0x27: 1, 0x28: 1, 0x29: 1, 0x2A: 1, 0x2B: 1, 0x30: 1, 0x31: 1, 0x32: 1,
          0x33: 1, 0x34: 32, 0x40: 1, 0x41: 0}


def shape(d, at, now, who, mat, stack, owner, pos_scale, out):
    ofs, size = struct.unpack_from('<II', d, at + 8)
    p, end = at + ofs, at + ofs + size
    signed = lambda v, bits: (v ^ 1 << bits - 1) - (1 << bits - 1)
    st, v, run, kind = (0, 0), [0, 0, 0], [], 0

    def put():
        q = now @ np.array([*np.array(v) / 4096, 1])
        out['position'].append(q[:3])
        out['uv'].append(st)
        out['joint'].append(who)
        out['material'].append(mat)
        run.append(len(out['position']) - 1)
        n = len(run)
        f = out['faces']
        if kind == 0 and n == 3:
            f.append(run[:])
            run.clear()
        elif kind == 1 and n == 4:
            f.extend([[run[0], run[1], run[2]], [run[0], run[2], run[3]]])
            run.clear()
        elif kind == 2 and n >= 3:
            f.append(run[-3:] if n & 1 else [run[-2], run[-3], run[-1]])
        elif kind == 3 and n >= 4 and not n & 1:
            a, b, c, e = run[-4:]
            f.extend([[a, b, e], [a, e, c]])
    while p < end:
        ops = d[p:p + 4]
        p += 4
        for op in ops:
            if op == 0:
                continue
            n = PARAMS[op]
            a = struct.unpack_from('<%dI' % n, d, p)
            p += 4 * n
            if op == 0x14:
                now, who = stack[a[0] & 31], owner[a[0] & 31]
            elif op == 0x1B:
                now = now @ np.diag([signed(x, 32) / 4096 for x in a] + [1])
            elif op == 0x22:
                st = (signed(a[0] & 0xFFFF, 16) / 16, signed(a[0] >> 16, 16) / 16)
            elif op == 0x23:
                v = [signed(a[0] & 0xFFFF, 16), signed(a[0] >> 16, 16), signed(a[1] & 0xFFFF, 16)]
                put()
            elif op == 0x24:
                v = [signed((a[0] >> s & 0x3FF) << 6, 16) for s in (0, 10, 20)]
                put()
            elif op == 0x25:
                v = [signed(a[0] & 0xFFFF, 16), signed(a[0] >> 16, 16), v[2]]
                put()
            elif op == 0x26:
                v = [signed(a[0] & 0xFFFF, 16), v[1], signed(a[0] >> 16, 16)]
                put()
            elif op == 0x27:
                v = [v[0], signed(a[0] & 0xFFFF, 16), signed(a[0] >> 16, 16)]
                put()
            elif op == 0x28:
                v = [v[i] + signed(a[0] >> 10 * i & 0x3FF, 10) for i in range(3)]
                put()
            elif op == 0x40:
                kind = a[0] & 3
                run.clear()


def textures(d):
    """The textures of a file: (parameters as the DS has them, the data, the file's colors), of the formats 2 to 4 (4, 16 or 256
    colors)."""
    at = d.find(b'TEX0')
    short, long_ = (lambda o: struct.unpack_from('<H', d, o)[0]), (lambda o: struct.unpack_from('<I', d, o)[0])
    colors = np.frombuffer(d, '<u2', short(at + 0x30) * 4, at + long_(at + 0x38))
    dict_ = at + short(at + 0x0E)
    entries = dict_ + short(dict_ + 6)
    out = []
    for i in range(d[dict_ + 1]):
        param = long_(entries + 4 + i * short(entries))
        bits = {2: 2, 3: 4, 4: 8}.get(param >> 26 & 7)
        if bits:
            first = at + long_(at + 0x14) + (param & 0xFFFF) * 8
            out.append((param, d[first:first + (8 << (param >> 20 & 7)) * (8 << (param >> 23 & 7)) * bits // 8], colors))
    return out
