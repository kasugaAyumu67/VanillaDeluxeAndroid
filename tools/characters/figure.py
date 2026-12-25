"""A character as the tools here know it, and how it becomes a pack for the PC build: it takes the place of the DS's Mario, whose joints
move it, so it does all that he does.

A Figure stands at rest with its arms straight out to both sides: x to its left, y up, z where it looks. Its size doesn't matter, but its
soles are at y = 0. Its bones are those of BONES that it has; all else (a tail, hair) goes along with one of them."""
import os
import struct
import sys
from collections import namedtuple

import numpy as np

sys.path[:0] = [os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'models')]
import make_pack  # noqa: E402
import nsbmd  # noqa: E402

# Each one's parent, and the joint of the DS's that turns it.
BONES = {'hips': (None, 'skl_root'), 'spine': ('hips', 'spin'), 'head': ('spine', 'face_1')}
for side in 'lr':
    BONES.update({'arm_' + side: ('spine', 'arm_%s1' % side), 'forearm_' + side: ('arm_' + side, 'arm_%s2' % side),
                  'hand_' + side: ('forearm_' + side, 'wrist_%s1' % side), 'leg_' + side: ('hips', 'leg_%s1' % side),
                  'shin_' + side: ('leg_' + side, 'leg_%s2' % side), 'foot_' + side: ('shin_' + side, 'ankle_%s1' % side)})

# joints: {bone: where it turns}. Of each corner: position, normal, uv, color (0 to 1), bones (4, numbers in list(joints)) and weights.
# pictures: RGBA arrays, square, 2^n across. shapes: (picture or -1, whether it has holes, faces (n x 3)). light: its colors have none in them.
Figure = namedtuple('Figure', 'joints position normal uv color bones weights pictures shapes light', defaults=(False,))

IS_FACE = 3                                             # (beside make_pack.IS_ENEMY and so on)
NORMAL, FIRE, SHELL, STAR = range(4)                    # how the DS's Mario looks (PC_beginModel tells it)
HEIGHT = 18.7                                           # Mario's with his cap, in the units of his model

BODIES = ('player/mario_model_LZ.bin',)                 # (two in it: large and small)
HEADS = ('player/mario_head_cap_LZ.bin', 'player/mario_head_nocap_LZ.bin', 'player/mario_deadhead_LZ.bin', 'player/mario_deadhead_n_LZ.bin',
         'player/cap_model_LZ.bin')


def bones_of(figure, ds, size, first, sizes):
    """For make_pack.pack_model. first: how many bones there are before these; sizes: {bone: how much larger}."""
    joints = {j.name: i for i, j in enumerate(ds.joints)}
    names, out = list(figure.joints), []
    for name in names:
        parent, joint = BONES[name]
        while parent and parent not in names:
            parent = BONES[parent][0]
        pivot = np.asarray(figure.joints[name], float)
        rest = ds.joints[joints[joint]].rest[:3, 3]
        linear = np.eye(3) * size * sizes.get(name, 1)
        if parent is None:                              # as high as its own legs are long
            out.append((-1, joints[joint], -2, -1, pivot, linear, np.array([rest[0], size * pivot[1], rest[2]])))
        else:
            out.append((first + names.index(parent), joints[joint], joints[BONES[parent][1]], -1, pivot, linear, rest))
    return out


def daylight(across=64):
    """What comes from each side, on the half of a ball that is seen: from above and a little from the left."""
    x, y = np.meshgrid(*[(np.arange(across) + .5) / across * 2 - 1] * 2)
    r = np.maximum(np.hypot(x, y), 1)
    n = np.stack([x / r, -y / r, np.sqrt(np.maximum(1 - (x / r) ** 2 - (y / r) ** 2, 0))], -1)
    light = .68 + .38 * np.clip(n @ (np.array([-.3, .75, .6]) / np.linalg.norm([-.3, .75, .6])), -.4, 1)
    return np.dstack([np.round(np.clip(light[..., None] * [1, 1, 1] + [0, .005, .02], 0, 1) * 255), np.full((across, across), 255)]).astype(np.uint8)


def face(figure, across=256, turned=24, finer=4):
    """Its head as a picture with a dark line around it, for the HUD: RGBA, the colors times how opaque it is."""
    bones, size = list(figure.joints), across * finer
    mine = figure.bones[np.arange(len(figure.bones)), figure.weights.argmax(1)] == bones.index('head')
    a = np.radians(turned)
    turn, light = np.array([[np.cos(a), 0, np.sin(a)], [0, 1, 0], [-np.sin(a), 0, np.cos(a)]]), daylight()
    p = (figure.position - figure.joints['head']) @ turn.T
    low, high = p[mine].min(0), p[mine].max(0)
    scale = size * .9 / max((high - low)[:2])
    x, y = (p[:, 0] - (low + high)[0] / 2) * scale + size / 2, size / 2 - (p[:, 1] - (low + high)[1] / 2) * scale
    image, depth = np.zeros((size, size, 4)), np.full((size, size), -np.inf)
    for number, holes, faces in figure.shapes:
        for t in faces[mine[faces].all(1)]:
            tx, ty = x[t], y[t]
            left, right, top, end = int(tx.min()), int(tx.max()) + 2, int(ty.min()), int(ty.max()) + 2
            area = (tx[1] - tx[0]) * (ty[2] - ty[0]) - (tx[2] - tx[0]) * (ty[1] - ty[0])
            if abs(area) < 1e-9:
                continue
            u, v = np.meshgrid(np.arange(left, right) + .5, np.arange(top, end) + .5)
            b = ((u - tx[0]) * (ty[2] - ty[0]) - (tx[2] - tx[0]) * (v - ty[0])) / area
            c = ((tx[1] - tx[0]) * (v - ty[0]) - (u - tx[0]) * (ty[1] - ty[0])) / area
            w = np.stack([1 - b - c, b, c], -1)
            z = w @ p[t, 2]
            seen = (w >= -1e-6).all(-1) & (z > depth[top:end, left:right])
            color = np.concatenate([w @ figure.color[t], np.ones(z.shape + (1,))], -1)
            if figure.light:
                m = w @ (figure.normal[t] @ turn.T)
                m = np.clip((m[..., :2] * [1, -1] / np.linalg.norm(m, axis=-1, keepdims=True) * .5 + .5) * len(light), 0, len(light) - 1).astype(int)
                color[..., :3] *= light[m[..., 1], m[..., 0], :3] / 255
            if number >= 0:
                sheet = figure.pictures[number]
                at = np.floor(w @ figure.uv[t] * [sheet.shape[1], sheet.shape[0]]).astype(int) % [sheet.shape[1], sheet.shape[0]]
                color = color * sheet[at[..., 1], at[..., 0]] / 255
                seen &= not holes or color[..., 3] > .5
            depth[top:end, left:right][seen] = z[seen]
            image[top:end, left:right][seen] = color[seen]
    there = image[..., 3] > 0
    line = there.copy()
    for step in range(int(size * .022)):                # (round: every other step also goes askew)
        line[1:] |= line[:-1].copy()
        line[:-1] |= line[1:].copy()
        line[:, 1:] |= line[:, :-1].copy()
        line[:, :-1] |= line[:, 1:].copy()
        if step % 2:
            line[1:, 1:] |= line[:-1, :-1].copy()
            line[:-1, :-1] |= line[1:, 1:].copy()
            line[1:, :-1] |= line[:-1, 1:].copy()
            line[:-1, 1:] |= line[1:, :-1].copy()
    image[line & ~there] = 24 / 255, 24 / 255, 32 / 255, 1
    return np.round(image.reshape(across, finer, across, finer, 4).mean((1, 3)) * 255).astype(np.uint8)


def add(pack, files, looks, size=1.0, small_head=1.0):
    """To a make_pack.Pack. looks: {NORMAL: a Figure, FIRE: ..., ...}; those that there are none for look as NORMAL. Returns its face."""
    figures = []
    for f in looks.values():
        if not any(f is g for g in figures):
            figures.append(f)
    head = face(looks[NORMAL])
    pack.bindings.append((IS_FACE, 0, pack.texture(None, make_pack.texture('', head))))
    materials, corners, index, ranges, at, base = [], [], [], [], 0, 0
    firsts = np.cumsum([0] + [len(f.joints) for f in figures])
    for number, f in enumerate(figures):
        seen = [v for v in range(4) if looks.get(v, looks[NORMAL]) is f]
        pictures = [pack.texture(None, make_pack.texture('', p)) for p in f.pictures]
        light = pack.texture(None, make_pack.texture('', daylight())) if f.light else -1
        white = pack.texture(None, make_pack.texture('', np.full((4, 4, 4), 255, np.uint8)))
        kind = np.dtype([('p', '<f4', 3), ('n', '<f4', 3), ('uv', '<f4', 2), ('j', 'u1', 4), ('w', 'u1', 4), ('c', 'u1', 4)])
        v = np.zeros(len(f.position), kind)
        w = np.round(f.weights * 255).astype(int)
        w[np.arange(len(w)), w.argmax(1)] += 255 - w.sum(1)
        v['p'], v['n'], v['uv'], v['j'], v['w'] = f.position, f.normal, f.uv, f.bones + firsts[number], w
        v['c'][:, :3], v['c'][:, 3] = np.round(np.clip(f.color, 0, 1) * 255), 255
        corners.append(v)
        for picture, holes, faces in f.shapes:
            t = pictures[picture] if picture >= 0 else white
            ranges.append((len(materials), at, faces.size))
            materials.append(struct.pack('<4i2I4fI4i', t, light, -1, -1, 0, 0, 1, 1, 1, 1, make_pack.CUT if holes else 0, *(t if k in seen else -2 for k in range(4))))
            index.append((np.asarray(faces) + base).astype('<u4').ravel())
            at += faces.size
        base += len(v)
    corners, index = np.concatenate(corners), np.concatenate(index)
    for name in BODIES:
        for i, ds in enumerate(nsbmd.read(files[name])):
            bones = []
            for number, f in enumerate(figures):
                bones += bones_of(f, ds, size * HEIGHT / looks[NORMAL].position[:, 1].max(), int(firsts[number]), {'head': small_head if i else 1.0})
            pack.bindings.append((make_pack.IS_ENEMY, ds.key, len(pack.models)))
            pack.models.append(make_pack.pack_model(ds.name, bones, [np.linalg.inv(j.rest) for j in ds.joints], materials, None, ranges, corners, index, []))
    # His own heads and cap: nothing.
    for name in HEADS:
        for ds in nsbmd.read(files[name]):
            pack.bindings.append((make_pack.IS_ENEMY, ds.key, len(pack.models)))
            pack.models.append(make_pack.pack_model('nothing', [(-1, -1, -2, -1, np.zeros(3), np.eye(3), np.zeros(3))], [np.linalg.inv(j.rest) for j in ds.joints],
                                                    [], [], [], corners[:0], index[:0], []))
    return head
