#!/usr/bin/env python3
"""Makes the model pack of the PC build (pc/render/models.h) out of the player's own games:
make_pack.py NSMB.nds ROMFS_OF_NSMBU_DELUXE OUT.nsmbmodels [FILES_OF_NSMB_WII [PACK]]
ROMFS_OF_NSMBU_DELUXE: the folder of that game's extracted files, with Model and Pack in it.
FILES_OF_NSMB_WII: that game's, with Object, Stage and WorldMap in it. Without it the models from there (wii: before the file's name) stay the DS's.
PACK: a folder with textures for that game in Dolphin (dolphin.py). (FILES_OF_NSMB_WII can be '')"""
import concurrent.futures
import os
import re
import struct
import sys

import numpy as np
from PIL import Image

sys.path[:0] = [os.path.dirname(os.path.abspath(__file__)), os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'elements')]
import bfres  # noqa: E402
import deluxe  # noqa: E402
import dolphin  # noqa: E402
import nsbmd  # noqa: E402
import wii  # noqa: E402
from enemies import MODELS, PICTURES  # noqa: E402
from objects import OBJECTS  # noqa: E402

VERSION = 2
FORMATS = {'RGBA8': 0, 'BC1': 1, 'BC2': 2, 'BC3': 3, 'BC4': 4, 'BC5': 5, 'BC5S': 6, 'BC7': 7}
MAX_BONES = 128
CUT, ENV_IS_LIGHT = 1, 2
IS_ENEMY, IS_PICTURE, IS_OBJECT = 0, 1, 2      # what a model is used for (Models::Open)


def simple(name):
    return name.lower().replace('_', '')


class Pack:
    def __init__(self):
        self.textures, self.texture_data, self.models, self.bindings = {}, [], [], []
        self.lights = {}

    def texture(self, file, texture):
        """Its number; the same picture is only in it once."""
        t = texture
        data = struct.pack('<4I4B', FORMATS[t.format], t.width, t.height, len(t.mips), *t.channels)
        data += b''.join(struct.pack('<I', len(m)) + m for m in t.mips)
        if data not in self.textures:
            self.textures[data] = len(self.texture_data)
            self.texture_data.append(data)
        return self.textures[data]

    def material(self, file, m, looks, options, only=None):
        """For the shader: pictures, how they repeat, the tint. looks: other names of its own picture, by variant; only: the
        variants it is seen in."""
        lights = self.lights                            # (some files have others by these names, which the game replaces)
        find = lambda n: self.texture(file, lights.get(n) or file.textures[n]) if n in file.textures or n in lights else -1
        slots = [m.textures.get(k) for k in (('_a0', '_x0', '_x1') if '_x0' in m.textures else ('_a0', '_a1', '_a2', '_a3'))]
        if options.get('bright'):
            slots = [m.textures['_a0'], 'lm_01e', 'lm_02e']
        slots += [None] * (4 - len(slots))
        lit = bool(slots[1]) and not slots[1].startswith('f_ind')
        tint = m.params.get('tev_color0', (1, 1, 1, 1)) if m.name.startswith('mat_killer_mag') else (*options.get('light', (1, 1, 1)), 1)
        wrap = m.wraps.get('_a0', (0, 0))
        out = struct.pack('<4i2I4fI', find(slots[0]), *(find(s) if lit else -1 for s in slots[1:4]), *wrap, *tint, CUT if options.get('cut') or m.options.get('see_through') else 0)
        others = [find(looks.get(v, {}).get(slots[0], slots[0])) if only is None or v in only else -2 for v in range(4)]
        return out + struct.pack('<4i', *others)

    def finish(self, path):
        with open(path + '.new', 'wb') as f:
            f.write(b'NSMBMODL' + struct.pack('<4I', VERSION, len(self.texture_data), len(self.models), len(self.bindings)))
            for t in self.texture_data:
                f.write(t)
            for m in self.models:
                f.write(m)
            for own, key, model in self.bindings:
                f.write(struct.pack('<3I', own, key, model))
        os.replace(path + '.new', path)


def mesh(shapes, colored=False):
    """The corners and faces of shapes, for the pack: position, normal, uv, joints, weights, color."""
    corners, index, ranges, n, at = [], [], [], 0, 0
    kind = np.dtype([('p', '<f4', 3), ('n', '<f4', 3), ('uv', '<f4', 2), ('j', 'u1', 4), ('w', 'u1', 4), ('c', 'u1', 4)])
    for s in shapes:
        v = np.zeros(len(s.position), kind)
        v['p'], v['n'] = s.position, s.normal
        if s.uv:
            v['uv'] = s.uv[0]
        w = np.round(s.weights * 255).astype(int)
        w[:, 0] += 255 - w.sum(1)
        v['j'], v['w'], v['c'] = s.joints, w, 255
        if colored and s.color is not None:
            v['c'][:, :3] = np.round(s.color[:, :3] * 255)
        corners.append(v)
        index.append((s.index + n).astype('<u4').ravel())
        ranges.append((s.material, at, s.index.size))
        n += len(v)
        at += s.index.size
    return np.concatenate(corners), np.concatenate(index), ranges


def pack_model(name, bones, joints, materials, shapes, ranges, corners, index, motions):
    """bones: (parent, joint, before, follows (one, or two: between them), pivot, linear 3x3, place); joints: 4x4, the other way around."""
    if len(bones) > MAX_BONES:
        raise ValueError('%s has too many bones' % name)
    out = name.encode()[:31].ljust(32, b'\0')
    out += struct.pack('<7I', len(bones), len(joints), len(materials), len(ranges), len(corners), len(index), len(motions))
    for parent, joint, before, follows, pivot, linear, place in bones:
        follows = follows if isinstance(follows, tuple) else (follows, -1)
        out += struct.pack('<5i15f', parent, joint, before, *follows, *pivot, *np.asarray(linear).ravel(), *place)
    for m in joints:
        out += struct.pack('<12f', *m[:3].ravel())
    out += b''.join(materials)
    for material, first, count in ranges:
        out += struct.pack('<3I', material, first, count)
    out += corners.tobytes() + index.tobytes()
    for number, laps, mask, frames in motions:
        out += struct.pack('<4I', number, laps, mask, len(frames)) + np.asarray(frames, '<f4').tobytes()
    return out


def fit(ds, shapes, options):
    """How large Deluxe's is made, and where it is put: (size, shift). By how wide and high both are at rest."""
    a = ds.position
    if 'spikes' in options:                             # (corners that only faces longer than this have: nobody sees those)
        p = a[ds.faces]
        longest = np.linalg.norm(p - np.roll(p, 1, 1), axis=2).max(1)
        a = a[np.unique(ds.faces[longest < options['spikes']])]
    b = np.concatenate([s.position for s in shapes])
    lo_a, hi_a, lo_b, hi_b = a.min(0), a.max(0), b.min(0), b.max(0)
    ratio = (hi_a - lo_a)[:2] / np.maximum((hi_b - lo_b)[:2], 1e-3)
    size = options.get('scale') or float(np.sqrt(ratio[0] * ratio[1]))
    size = np.array(size) if isinstance(size, tuple) else size
    lo_b, hi_b = np.minimum(size * lo_b, size * hi_b), np.maximum(size * lo_b, size * hi_b)
    shift = (lo_a + hi_a) / 2 - (lo_b + hi_b) / 2
    if abs(lo_a[1]) < 1.5:                              # it stands
        shift[1] = lo_a[1] - lo_b[1]
    shift = shift + np.array([0, options.get('up', 0), options.get('out', 0)])
    return size, shift, ratio


def pairs_of(ds, model, spec):
    """The DS joint of each bone that has one: {bone: joint}; {bone: the one it goes along with}; those that don't hang
    on their parent: {bone: whether they are at the joint's own place}."""
    joints = {j.name: i for i, j in enumerate(ds.joints)}
    names = {b.name: i for i, b in enumerate(model.bones)}
    pairs, follows, exact = {}, {}, {}
    used = set()
    for part in spec.split():
        j, b = part.split('=')
        if j[0] == '+':
            follows[names[j[1:]]] = tuple(names[n] for n in b.split(','))
            continue
        if j not in joints:
            continue
        b = b.split(',')
        first = names[b[0].lstrip('!@')]
        if b[0][0] in '!@':
            exact[first] = b[0][0] == '@'
        pairs[first] = joints[j]
        used.add(j)
        for other in b[1:]:
            follows[names[other]] = first
    for j, i in joints.items():
        for b, k in names.items():
            if simple(j) == simple(b) and j not in used and k not in pairs and k not in follows:
                pairs[k] = i
    return pairs, follows, exact


def limb(position, owners, first, tree, origin):
    """Which way a limb points: from its joint to the middle of all that hangs on it."""
    mine, grown = {first}, True
    while grown:
        more = {i for i, p in enumerate(tree) if p in mine} - mine
        mine |= more
        grown = bool(more)
    p = position[np.isin(owners, list(mine))]
    if not len(p):
        return None
    way = (p.min(0) + p.max(0)) / 2 - origin if len(p) < 4 else np.median(p, 0) - origin
    return way / max(np.linalg.norm(way), 1e-6)


def turn(a, b):
    """The smallest turn that takes the direction a to b."""
    v, c = np.cross(a, b), float(a @ b)
    if c < -0.999:
        return np.diag([-1.0, -1.0, 1.0])
    k = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]])
    return np.eye(3) + k + k @ k / (1 + c)


def arms(ds, model, pairs, shapes, options):
    """How the arms are turned at first, {bone: 3x3}: in the two models they don't point the same way at rest."""
    position = np.concatenate([s.position for s in shapes])
    owners = np.concatenate([s.joints[np.arange(len(s.joints)), s.weights.argmax(1)] for s in shapes])
    turns, angles = {}, []
    for i, b in enumerate(model.bones):
        j = pairs.get(i, -1)
        if j >= 0 and simple(b.name).startswith(('arm', 'hand', 'lhand', 'rhand', 'lefthand', 'righthand')) and b.parent not in turns:
            to = limb(ds.position, ds.joint, j, [q.parent for q in ds.joints], ds.joints[j].rest[:3, 3])
            way = limb(position, owners, i, [q.parent for q in model.bones], b.world[:3, 3])
            if to is not None and way is not None and b.name not in options.get('still', ()):
                turns[i] = turn(way, to)
                angles.append('%s %.0f' % (b.name, np.degrees(np.arccos(np.clip(way @ to, -1, 1)))))
        elif b.parent in turns:
            turns[i] = turns[b.parent]
    return turns, angles


def turned(model, angle):
    """The model turned around its height."""
    c, s = np.cos(np.radians(angle)), np.sin(np.radians(angle))
    r = np.array([[c, 0, s, 0], [0, 1, 0, 0], [-s, 0, c, 0], [0, 0, 0, 1]])
    return model._replace(bones=[b._replace(world=r @ b.world) for b in model.bones],
                          shapes=[s._replace(position=s.position @ r[:3, :3].T, normal=s.normal @ r[:3, :3].T) for s in model.shapes])


def mirrored(model):
    """The model with its left and right exchanged (one that doesn't move by itself)."""
    m = np.diag([-1.0, 1, 1, 1])
    return model._replace(bones=[b._replace(world=m @ b.world @ m) for b in model.bones],
                          shapes=[s._replace(position=s.position * [-1, 1, 1], normal=s.normal * [-1, 1, 1], index=s.index.reshape(-1, 3)[:, ::-1].copy()) for s in model.shapes])


def together(file, model, parts):
    """Parts of a file as one stiff model: the model, where it is, how large, how far it is turned (degrees, against the clock).
    joints: the DS's (lower, where that is, upper, where that is) that bend a part, or none."""
    materials, shapes, bones = [], [], list(model.bones[:1])
    for name, place, size, turn, *joints in parts:
        other = file.models[name]
        c, s = np.cos(np.radians(turn)), np.sin(np.radians(turn))
        r = np.array([[c, s, 0], [-s, c, 0], [0, 0, 1]])
        if joints:
            low, at_low, high, at_high = joints
            first = len(bones)
            for bone, at in ((low, at_low), (high, at_high)):
                world = np.eye(4)
                world[1, 3] = at
                bones.append(bfres.Bone(bone, 0 if bone == low else first, world, world))
        for s in other.shapes:
            p = s.position * size @ r + place
            j, w = np.zeros_like(s.joints), np.zeros_like(s.weights)
            w[:, 0] = 1
            if joints:                                  # (halfway up between the two it follows both)
                t = np.clip((p[:, 1] - (at_low + at_high) / 2) / (at_high - at_low), 0, 1)
                j[:, 0], j[:, 1], w[:, 0], w[:, 1] = first, first + 1, 1 - t, t
            shapes.append(s._replace(position=p, normal=s.normal @ r, joints=j, weights=w, material=s.material + len(materials)))
        materials += other.materials
    return model._replace(bones=bones, materials=materials, shapes=shapes)


def tile(game, name):
    """The first picture of a loop in the common tileset, as a texture."""
    for d in bfres.sarc(bfres.yaz0(open(game.folder + '/Unit/Pa0_jyotyu.szs', 'rb').read())).values():
        at = d.find(b'BNTX\0\0\0\0')
        found = bfres.bntx(d[at:]) if at >= 0 else {}
        if name in found:
            a = deluxe.picture(found[name])[:found[name].width]
            own = name == 'hatena_anime_L' and game.pictures.question('', 256, a)
            return texture(name, own[0] if own else a)
    raise KeyError(name)


def texture(name, a):
    """A square picture as a texture."""
    a, size, mips = a.astype(np.float32), len(a), []
    while True:
        mips.append(np.clip(a + .5, 0, 255).astype(np.uint8).tobytes())
        if len(a) == 1:
            return bfres.Texture(name, size, size, 'RGBA8', True, (2, 3, 4, 5), mips)
        a = (a[::2, ::2] + a[1::2, ::2] + a[::2, 1::2] + a[1::2, 1::2]) / 4


def red(a):
    """The yellow made red; white stays."""
    a = a.astype(np.float32)
    white = a[..., :3].min(-1, keepdims=True)
    return np.concatenate([white + (a[..., :1] - white) * [1, .12, .16], a[..., 3:]], -1)


def capped(a, cap, dots):
    """The Toad house's mushroom, which is the lower left of its picture, in other colors: red and white there."""
    n = len(a) * 4
    a = np.stack([np.asarray(Image.fromarray(a[..., c].astype(np.float32)).resize((n, n), Image.BICUBIC)) for c in range(4)], -1).clip(0, 255)
    part = a[int(n * .45):, :int(n * .36), :3]
    mine = (np.abs(part[..., 1] - part[..., 2]) < 40) & (part[..., 0] > 110)
    white = np.clip((part[..., 1:].mean(-1) / 255 - .5) * 3 + .5, 0, 1)[..., None]
    part[mine] = (np.float32(cap) * (1 - white) + np.float32(dots) * white)[mine]
    return a


def stamped(game, letter):
    """A letter of Mario's font as the Wii game's cannon has its numbers: gold, lit from below."""
    font = deluxe.Font(bfres.sarc(bfres.yaz0(open(game.folder + '/Font/BmpFont_US.szs', 'rb').read()))['redpro_MarioFontSolid_86.bffnt'])
    show = Image.fromarray(np.round(font.glyph(letter)[1] * 255).astype(np.uint8))
    size = round(show.width * 224 / show.height), 224
    a = np.zeros((256, 256), np.float32)
    a[14:238, 128 - size[0] // 2:128 - size[0] // 2 + size[0]] = np.asarray(show.resize(size, Image.BICUBIC), np.float32) / 255
    a = np.clip((a - .5) * 3 + .5, 0, 1)
    smooth = lambda x: sum(np.roll(x, (i, j), (0, 1)) for i in (-1, 0, 1) for j in (-1, 0, 1)) / 9
    edge = smooth(np.roll(a, -4, 0) - np.roll(a, 4, 0))[..., None]                  # (over 0 at its upper edges)
    color = np.float32([176, 124, 0]) * (1 - .8 * np.clip(edge, 0, 1)) + np.float32([80, 100, 40]) * np.clip(-edge, 0, 1)
    return np.concatenate([np.clip(color, 0, 255), a[..., None] * 255], -1)


def on_top(lower, upper):
    """A picture over one of a single color."""
    show = upper[..., 3:] / 255
    return np.concatenate([upper[..., :3] * show + lower[0, 0, :3] * (1 - show), np.full_like(show, 255)], -1)


def cube(front):
    """A block of 16 with this front on all of its sides (the DS's is one, which shows on the map; Deluxe's is only seen from the front)."""
    turns = [np.array(r, float) for r in ([[1, 0, 0], [0, 1, 0], [0, 0, 1]], [[0, 0, 1], [0, 1, 0], [-1, 0, 0]], [[-1, 0, 0], [0, 1, 0], [0, 0, -1]],
                                          [[0, 0, -1], [0, 1, 0], [1, 0, 0]], [[1, 0, 0], [0, 0, 1], [0, -1, 0]], [[1, 0, 0], [0, 0, -1], [0, 1, 0]])]
    side, n = (front.position + [0, 0, 8]) * 7.5 / 8, len(front.position)
    return front._replace(position=np.concatenate([side @ r.T for r in turns]), normal=np.concatenate([front.normal @ r.T for r in turns]),
                          uv=[np.tile(u, (6, 1)) for u in front.uv], color=None, joints=np.tile(front.joints, (6, 1)), weights=np.tile(front.weights, (6, 1)),
                          index=np.concatenate([front.index.reshape(-1, 3) + n * i for i in range(6)]))


def make_replacement(pack, game, files, spec, use=IS_ENEMY):
    ds_names, file_name, model_name, joints_spec, options = spec
    if file_name.startswith('wii:') and not game.wii:
        return []
    file = game.model(file_name)
    for old, new in options.get('sharper', {}).items():
        file.textures[old] = tile(game, new)
    for new, old in options.get('red', {}).items():
        file.textures[new] = texture(new, red(deluxe.picture(file.textures[old])))
    for new, old in options.get('instead', {}).items():
        file.textures[new] = file.textures[old]
    for new, old in options.get('swapped', {}).items():
        file.textures[new] = texture(new, deluxe.picture(file.textures[old])[..., [2, 1, 0, 3]])
    for new, (old, cap, dots) in options.get('cap', {}).items():
        file.textures[new] = texture(new, capped(deluxe.picture(file.textures[old]), cap, dots))
    for new, letter in options.get('letter', {}).items():
        file.textures[new] = texture(new, stamped(game, letter))
    for new, lower, upper in options.get('one', []):
        file.textures[new] = texture(new, on_top(deluxe.picture(file.textures[lower]), deluxe.picture(file.textures[upper])))
        for m in file.models[model_name].materials:
            if m.textures.get('_a0') == lower and m.textures.get('_a1') == upper:
                m.textures.update({'_a0': new, **{'_a%d' % i: m.textures['_a%d' % (i + 1)] for i in range(1, 4)}})
                m.wraps['_a0'] = m.wraps['_a1']
    model = file.models[model_name]
    if 'parts' in options:
        model = together(file, model, options['parts'])
    model = turned(mirrored(model) if options.get('mirrored') else model, options.get('turned', 0))
    shapes = [cube(s) if s.name == options.get('cube') else s for s in model.shapes if s.name not in options.get('hide', ())]
    materials = [pack.material(file, m, options.get('looks', {}), options) for m in model.materials]
    for i, s in enumerate(shapes):
        if s.name in options.get('only', {}):
            materials.append(pack.material(file, model.materials[s.material], options.get('looks', {}), options, options['only'][s.name]))
            shapes[i] = s._replace(material=len(materials) - 1)
    corners, index, ranges = mesh(shapes, file_name.startswith('wii:') or options.get('shaded'))
    report = []
    for ds_name in ds_names:
        for ds in nsbmd.read(files[ds_name]):
            if not len(ds.position):
                continue
            pairs, follows, exact = pairs_of(ds, model, joints_spec)
            size, shift, ratio = fit(ds, shapes, options)
            if 'scale' in options and 'middle' not in options:                      # the root at the DS's own
                root = next(i for i in range(len(model.bones)) if i in pairs)
                shift = ds.joints[pairs[root]].rest[:3, 3] - size * model.bones[root].world[:3, 3] + [0, options.get('up', 0), options.get('out', 0)]
            turns, angles = arms(ds, model, pairs, shapes, options)
            for name, (axis, angle) in options.get('bent', {}).items():
                for i, b in enumerate(model.bones):
                    if b.name == name:
                        a = np.zeros(4)
                        a['xyz'.index(axis)], a[3] = np.sin(np.radians(angle) / 2), np.cos(np.radians(angle) / 2)
                        turns[i] = bfres.matrix(1, a, 0)[:3, :3]
            bones = []
            for i, b in enumerate(model.bones):
                joint, before, p = pairs.get(i, -1), -1, b.parent
                while p >= 0 and before < 0:
                    before = pairs.get(p, -1)
                    p = model.bones[p].parent
                pivot, linear = b.world[:3, 3], turns.get(i, np.eye(3)) * size * options.get('sizes', {}).get(b.name, 1)
                place = ds.joints[joint].rest[:3, 3] if joint >= 0 else np.zeros(3)
                if joint >= 0 and (b.parent < 0 or before < 0 or i in exact):       # it is where the DS's own joint takes it
                    before = -2
                    if not exact.get(i):
                        place = size * pivot + shift
                above = b.parent
                while above in follows:                 # (that one hangs on this one)
                    above = model.bones[above].parent
                bones.append((above, joint, before, follows.get(i, -1), pivot, linear, place))
            if bones[0][1] < 0:                         # its root moves with nothing: it is at the model's place
                bones[0] = (*bones[0][:2], -2, bones[0][3], bones[0][4], bones[0][5], size * bones[0][4] + shift)
            rest = [np.linalg.inv(j.rest) for j in ds.joints]
            pack.bindings.append((use, ds.key, len(pack.models)))
            pack.models.append(pack_model(ds_name, bones, rest, materials, shapes, ranges, corners, index, []))
            report.append('%-14s %08X  %-20s %5d faces  size %s (%.2f x %.2f)  %s' % (
                ds_name, ds.key, model_name, len(index) // 3, ' '.join('%.3f' % x for x in np.ravel(size)), *ratio,
                ' '.join('%s=%s' % (ds.joints[j].name, model.bones[b].name) for b, j in pairs.items())))
            loose = [j.name for i, j in enumerate(ds.joints) if i not in pairs.values()]
            if angles:
                report.append('%25s turned at first: %s' % ('', ', '.join(angles)))
            if loose:
                report.append('%25s joints without a bone: %s' % ('', ' '.join(loose)))
    return report


def make_picture(pack, game, spec):
    name, number, size, up, parts, motions, looks = spec
    looks = {1: {'nokonoko.1': 'nokonoko.2', 'nokonoko_shell.1': 'nokonoko_shell.2'}} if looks == 'koopa' else {}
    models, starts, bones, shapes, materials, places = [], [], [], [], [], []
    for part in parts:
        file, model = game.model(part[0]), None
        model = file.models[part[1]]
        start, base = len(bones), len(materials)
        starts.append(start)
        models.append((file, model))
        places.append((part[2], np.array(part[3], float)) if len(part) > 2 else (None, np.zeros(3)))
        bones += model.bones
        materials += [pack.material(file, m, looks, {}) for m in model.materials]
        shapes += [s._replace(joints=s.joints + start, material=s.material + base) for s in model.shapes]
    corners, index, ranges = mesh(shapes)
    fitted = np.diag([size, size, size, 1.0])
    fitted[1, 3] = up
    out = []
    for motion, (laps, span, *names) in motions.items():
        lifted = fitted.copy()
        if isinstance(names[-1], dict):
            lifted[1, 3] += names.pop()['up']
        count = 1
        for (file, model), n in zip(models, names):
            if n and span is None:
                count = max(count, file.motions[n[0]].frames * n[1] if n is names[0] or not names[0] else 0)
        if span:
            count = span[1] - span[0]
        frames, mask, at = [], 0, 0
        for k, ((file, model), n) in enumerate(zip(models, names)):
            for _ in model.shapes:
                if n or span == (0, 0):
                    mask |= 1 << at
                at += 1
        for t in range(count + 1 if count > 1 or span is None else 1):
            row, before = [], None
            for (file, model), n, (bone, place) in zip(models, names, places):
                if n:
                    m = file.motions[n[0]]
                    when = t + span[0] if span else t / count * m.frames * n[1]
                    if n[1] > 1 or (m.loops and not span):
                        when = when % m.frames if when < count * n[1] else m.frames
                    world = bfres.pose(model, m, when)
                else:
                    world = [b.world for b in model.bones]
                if bone is not None:
                    j = [b.name for b in models[0][1].bones].index(bone)
                    lift = np.eye(4)
                    lift[:3, 3] = place
                    world = [before[j] @ np.linalg.inv(np.block([[models[0][1].bones[j].world[:3, :3], np.zeros((3, 1))], [0, 0, 0, 1]])) @ lift @ w
                             for w in world]
                before = before or world
                row += [(lifted @ w @ np.linalg.inv(b.world))[:3] for w, b in zip(world, model.bones)]
            frames.append(row)
        out.append((motion, laps, mask, np.array(frames)))
    packed = [(b.parent, -1, -1, -1, b.world[:3, 3], np.eye(3), (0, 0, 0)) for b in bones]
    pack.bindings.append((IS_PICTURE, number, len(pack.models)))
    pack.models.append(pack_model(name, packed, [], materials, shapes, ranges, corners, index, out))
    return ['%-14s %8d  %-20s %5d faces  motions %s' % (name, number, '+'.join(p[1] for p in parts), len(index) // 3,
                                                        ' '.join('%d:%d' % (m[0], len(m[3])) for m in out))]


def make(rom, romfs, target, wii_files=None, textures=None):
    files = {}
    for path, d in nsbmd.files(rom):
        name = os.path.basename(path)
        if d[:4] == b'LZ77':
            d = nsbmd.unpack(d[4:])
        elif d[:4] not in (b'BMD0',):
            continue
        if d[:4] == b'BMD0' and name.endswith('.nsbmd'):
            files.setdefault(name[:-6], d)
    game, pack = bfres.Game(romfs, dolphin.Pack(textures)), Pack()
    game.wii = wii.Game(wii_files, game.pictures) if wii_files else None
    pack.lights = {n: t for n, t in game.model('kuribo').textures.items() if n in ('lm_01e', 'lm_02e')}
    for spec in MODELS:
        print('\n'.join(make_replacement(pack, game, files, spec)))
    for spec in OBJECTS:
        print('\n'.join(make_replacement(pack, game, files, spec, IS_OBJECT)))
    for spec in PICTURES:
        print('\n'.join(make_picture(pack, game, spec)))
    os.makedirs(os.path.dirname(os.path.abspath(target)), exist_ok=True)
    pack.finish(target)
    print('%s: %d models, %d textures, %.1f MB' % (target, len(pack.models), len(pack.texture_data), os.path.getsize(target) / 1e6))


if __name__ == '__main__':
    if len(sys.argv) not in (4, 5, 6):
        raise SystemExit(__doc__)
    make(*sys.argv[1:])
