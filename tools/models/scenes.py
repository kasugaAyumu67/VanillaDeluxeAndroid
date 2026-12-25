"""The backgrounds of New Super Mario Bros. U Deluxe (Model/dv_*): scenes in 3D that the program draws behind a level in place of the
DS's two pictures (pc/render/scenery.h). This reads them; make_scenes.py says which goes with which background of the DS and packs them."""
import struct
import zlib
from types import SimpleNamespace

import numpy as np

import bfres
from scene_looks import LOOKS, OPENING, USE

COLORS = ['mat_color0', 'tev_color0', 'tev_color1', 'tev_color2', 'konst0', 'konst1', 'konst3']     # as the program's Material has them
SHADER = ['mat0', 'tev0', 'tev1', 'tev2', 'k0', 'k1', 'k3']


def aamp(d):
    """The fogs of an environment file: by number, (on, start, end, color)."""
    out = {}
    names = {zlib.crc32(b'Fog%d' % i): i for i in range(8)}
    want = {zlib.crc32(n): n.decode() for n in (b'enable', b'Start', b'End', b'Color')}

    def walk(at):
        _, lists, nl, objects, no = struct.unpack_from('<IHHHH', d, at)
        for i in range(nl):
            walk(at + lists * 4 + 12 * i)
        for i in range(no):
            o = at + objects * 4 + 8 * i
            name, first, count = struct.unpack_from('<IHH', d, o)
            if name not in names:
                continue
            v = {}
            for k in range(count):
                p = o + first * 4 + 8 * k
                key, where = struct.unpack_from('<II', d, p)
                if key in want:
                    q, kind = p + (where & 0xFFFFFF) * 4, where >> 24
                    v[want[key]] = struct.unpack_from('<4f', d, q) if kind == 6 else struct.unpack_from('<f' if kind == 1 else '<I', d, q)[0]
            out[names[name]] = (bool(v.get('enable')), v.get('Start', 0), v.get('End', 1), v.get('Color', (0, 0, 0, 1))[:3])
    walk(0x30 + struct.unpack_from('<I', d, 0x14)[0])
    return out


def camera(d):
    """The values of a .camera file: name, size and floats of each."""
    out, at = {}, 0
    while at + 4 <= len(d):
        n, = struct.unpack_from('<I', d, at)
        name = d[at + 4:at + 4 + n].decode()
        size, = struct.unpack_from('<I', d, at + 4 + n)
        out[name] = struct.unpack_from('<%df' % (size // 4), d, at + 8 + n)
        at += 8 + n + size
    return out


def curves(f, at, count):
    """(as in bfres.File.motion) what each moves (a byte offset), its times and values."""
    out = []
    for k in range(count):
        c = at + k * 0x30
        kind, keys, target = f.h(c + 0x10), f.h(c + 0x12), f.w(c + 0x14)
        size, offset = f.f(c + 0x20, 2)
        times = np.frombuffer(f.d, {0: '<f4', 1: '<u2', 2: 'u1'}[kind & 3], keys, f.q(c)).astype(float) / (32 if kind & 3 == 1 else 1)
        n = {0: 4, 1: 2}.get(kind >> 4 & 7, 1)
        values = np.frombuffer(f.d, {0: '<f4', 1: '<i2', 2: 'i1'}[kind >> 2 & 3], keys * n, f.q(c + 8)).astype(float).reshape(keys, n) * size
        values[:, 0] += offset
        out.append((target, kind >> 4 & 7, times, values))
    return out


def value(curve, frame):
    _, kind, times, values = curve
    i = int(np.clip(np.searchsorted(times, frame, 'right') - 1, 0, max(len(times) - 2, 0)))
    span = times[i + 1] - times[i] if len(times) > 1 else 1
    t = np.clip((frame - times[i]) / span if span else 0, 0, 1)
    c = values[i]
    return c[0] + t * (c[1] + t * (c[2] + t * c[3])) if kind == 0 else c[0] + t * c[1] if kind == 1 else c[0]


def material_motions(f):
    """What moves in the materials: (frames, {material: {parameter: ([(offset, value)], [curve])}}) of each motion."""
    out = []
    for i in range(f.h(0xC0)):
        p = f.q(0x48) + i * 0x78
        if f.d[p:p + 4] != b'FMAA':
            raise ValueError('its material motions are not where they should be')
        frames, count, mats = f.w(p + 0x68), f.h(p + 0x64), {}
        for k in range(count):
            m = f.q(p + 0x30) + 0x40 * k
            infos, all_, constants = f.q(m + 8), f.q(m + 0x18), f.q(m + 0x20)
            params = {}
            for j in range(params_of(f, m)):
                e = infos + 0x18 * j
                first, floats, ints, fixed, n = struct.unpack_from('<5H', f.d, e + 8)
                still = [struct.unpack_from('<If', f.d, constants + 8 * (fixed + x)) for x in range(n)] if n else []
                params[f.s(f.q(e))] = (still, curves(f, all_ + 0x30 * first, floats) if floats else [])
            mats[f.s(f.q(m))] = params
        out.append((frames, mats))
    return out


def params_of(f, m):
    """How many parameters of a material move: the list ends where its constants start (or its curves)."""
    first = f.q(m + 8)
    ends = [x for x in (f.q(m + 0x18), f.q(m + 0x20)) if x > first]
    return (min(ends) - first) // 0x18 if first and ends else 0


class Scene:
    scale, start = 1.0, (0.0, 0.0, 0.0)             # its own units -> the program's

    def __init__(self, game, name):
        self.name = name
        files = bfres.sarc(bfres.yaz0(open('%s/Model/%s.Nin_NX_NVN.szs' % (game.folder, name), 'rb').read()))
        self.file = f = game.pictures.into(name, bfres.File(files['output.bfres']))
        self.camera = camera(files.get(name + '.camera', b''))
        env = [v for k, v in files.items() if k.endswith('.baglenv')]
        self.fogs = aamp(env[0]) if env else {}
        self.models = list(f.models.values())
        self.motions = material_motions(f)
        self.moves = list(f.motions.values())
        self.looks = {m: k for k, names in USE[name].items() for m in names.split()}


class Opening(Scene):
    """Princess Peach's castle and the land around it, out of Deluxe's opening (Demo/Opening.szs): two files, their materials' pictures
    put in the order of what they are: the surface, the light, the shine, the bumps, how much of the shine."""

    def __init__(self, game, scale, start):
        self.name, self.scale, self.start = 'Opening', scale, start
        files = bfres.sarc(bfres.yaz0(open(game.folder + '/Demo/Opening.szs', 'rb').read()))
        self.file, self.models, self.motions, self.moves = SimpleNamespace(textures={}), [], [], []
        self.camera, self.fogs, self.looks = {}, {}, {}
        for name in ('DV_CastleforOutside', 'CastleOutside'):
            f = bfres.File(bfres.sarc(files[name + '.sarc'])['output.bfres'])
            model, = f.models.values()
            self.file.textures.update({name + '/' + k: t for k, t in f.textures.items()})
            materials = []
            for m in model.materials:
                order = [None] * 5
                for sampler, t in m.textures.items():
                    order[1 if t.startswith('lm_01') else 2 if t.startswith('lm_02') else 3 if t.endswith('_nml') else 4 if t.endswith('_spm') else 0] = t, m.wraps[sampler]
                bumps = order[3] and f.textures[order[3][0]].format == 'BC5S'
                look = OPENING['plain' if not order[1] else 'bumps' if bumps and order[4] else 'soft bumps' if bumps else 'light']
                self.looks[m.name] = look[m.infos['gsys_render_state_mode'][0] == 'mask']
                order = {'_a%d' % i: o for i, o in enumerate(order) if o}
                materials.append(m._replace(textures={k: name + '/' + o[0] for k, o in order.items()}, wraps={k: o[1] for k, o in order.items()}))
            self.models.append(model._replace(materials=materials))
            self.motions += material_motions(f)[:1]
            self.moves += list(f.motions.values())[:1]


def srt(v):
    """The program's texture matrix of (kind, scale x and y, turn, move x and y), as rows (u, v, 1)."""
    _, sx, sy, r, tx, ty = v
    c, s = np.cos(r), np.sin(r)
    return np.array([[sx * c, sx * s, sx * (0.5 - 0.5 * c - 0.5 * s - tx)],
                     [-sy * s, sy * c, sy * (0.5 * s - 0.5 * c - 0.5 + ty) + 1]])


MOVES, BENDS, PAINT, REF = 0, 30, 40, 68          # where a material's texture matrices, bends, colors and ref are in its numbers
NUMBERS = 69
MOST_JOINTS = 8                                 # of a part (scenery_shaders.h)
CORNER = np.dtype([('p', '<f4', 3), ('n', 'i1', 4), ('c', 'u1', 4), ('uv', '<f4', 6)])


def params(m):
    """A material's numbers, as the program keeps them."""
    v = np.zeros(NUMBERS, np.float32)
    for i in range(6):
        v[MOVES + 5 * i:MOVES + 5 * i + 5] = m.params.get('texmtx%d' % i, (0, 1, 1, 0, 0, 0))[1:]
    for i in range(2):
        v[BENDS + 5 * i:BENDS + 5 * i + 5] = m.params.get('ind_texmtx%d' % i, 0)
    for i, n in enumerate(COLORS):
        v[PAINT + 4 * i:PAINT + 4 * i + 4] = m.params.get(n, 1)
    v[REF] = m.params.get('gsys_alpha_test_ref_value', (.5,))[0]
    return v


def number_of(name, offset):
    if name.startswith('texmtx') and int(name[6]) < 6:
        return MOVES + 5 * int(name[6]) + offset // 4 - 1 if offset else None
    if name.startswith('ind_texmtx') and int(name[10]) < 2:
        return BENDS + 5 * int(name[10]) + offset // 4
    return PAINT + 4 * COLORS.index(name) + offset // 4 if name in COLORS else None


def samples(at, frames, most):
    """What at(frame) gives at even steps, as few as it takes."""
    n = 2
    while True:
        x = np.linspace(0, frames, n)
        y = np.array([at(t) for t in x])
        t = np.linspace(0, frames, 47)
        real = np.array([at(k) for k in t])
        i = np.clip((t / frames * (n - 1)).astype(int), 0, n - 2)
        f = t / frames * (n - 1) - i
        f = f.reshape(f.shape + (1,) * (y.ndim - 1))
        wrong = np.abs(y[i] * (1 - f) + y[i + 1] * f - real).max()
        if n >= most or wrong < 1e-3 * max(1e-3, np.abs(real).max()):
            return y
        n = n * 2 - 1 if n > 2 else 9


def build(scene):
    """What the program needs of a scene: materials, tracks (numbers of materials that change), joints that move, parts and corners."""
    blends = {('src_alpha', 'one_minus_src_alpha'): 1, ('src_alpha', 'one'): 2, ('one', 'one_minus_src_alpha'): 3, ('one', 'one'): 4,
              ('one_minus_dst_color', 'one'): 5, ('dst_color', 'zero'): 6, ('zero', 'src_color'): 6}
    textures, materials, tracks, joints, parts, corners, index = [], [], [], [], [], [], []
    where = {}
    for model in scene.models:
        first, bone_at = len(materials), {}
        for m in model.materials:
            look = scene.looks.get(m.name)
            I = m.infos
            ids = []
            for k in range(6):
                t = m.textures.get('_a%d' % k)
                if t is not None and t in scene.file.textures:
                    if t not in textures:
                        textures.append(t)
                    ids.append(textures.index(t))
                else:
                    ids.append(-1)
            blend = 0
            if I['gsys_render_state_blend_mode'][0] != 'none':
                how = I['gsys_color_blend_rgb_src_func'][0], I['gsys_color_blend_rgb_dst_func'][0]
                blend = blends[how]
            face = I['gsys_render_state_display_face'][0]
            where[m.name] = len(materials)
            materials.append(dict(name=m.name, look=look, textures=ids, wraps=[m.wraps.get('_a%d' % k, (0, 0)) for k in range(6)], blend=blend,
                                  write=I['gsys_depth_test_write'][0] == 'true', test=I['gsys_depth_test_enable'][0] == 'true', face=face,
                                  cut=I['gsys_render_state_mode'][0] == 'mask', priority=I['priority'][0], numbers=params(m)))
        own = {b.name for b in model.bones}
        moving = [mv for mv in scene.moves if any(c[3] and n in own for n, c in mv.joints.items())]
        world = {}
        if moving:
            mv = moving[0]
            units = np.diag([scene.scale] * 3 + [1.0])
            units[:3, 3] = scene.start
            back = np.linalg.inv(units)
            rest = np.array([np.linalg.pinv(b.world) for b in model.bones])
            cache = {}

            def at(t):
                if t not in cache:
                    cache[t] = units @ np.array(bfres.pose(model, mv, t)) @ rest @ back
                return cache[t]
        for s in model.shapes:
            if materials[first + s.material]['look'] is None:
                continue
            b = int(s.joints[0, 0])
            joint, count = -1, 1
            v = np.zeros(len(s.position), CORNER)
            each, which = np.unique(s.joints[:, 0], return_inverse=True)
            if moving and 1 < len(each) <= MOST_JOINTS and (s.weights[:, 0] > .999).all():
                # A flag: its corners go with several joints, which are one after the other then.
                parts_ = [samples(lambda t: at(t)[int(k)][:3], mv.frames, 65) for k in each]
                if max(np.abs(m - np.eye(4)[:3]).max() for m in parts_) > 1e-4:
                    joint, count = len(joints), len(each)
                    joints += [(mv.frames, m.astype(np.float32)) for m in parts_]
                    v['n'][:, 3] = which.reshape(-1)
            elif moving:
                if b not in bone_at:
                    m = samples(lambda t: at(t)[b][:3], mv.frames, 65)
                    bone_at[b] = -1
                    if np.abs(m - np.eye(4)[:3]).max() > 1e-4:
                        bone_at[b] = len(joints)
                        joints.append((mv.frames, m.astype(np.float32)))
                joint = bone_at[b]
            v['p'] = s.position * scene.scale + np.asarray(scene.start)
            v['n'][:, :3] = np.round(s.normal * 127)
            v['c'] = 255 if s.color is None else np.round(np.clip(np.pad(s.color, ((0, 0), (0, 4 - s.color.shape[1])), constant_values=1), 0, 1) * 255)
            for k, uv in enumerate(s.uv[:3]):
                v['uv'][:, 2 * k:2 * k + 2] = uv
            i = np.asarray(s.index).reshape(-1)
            parts.append(dict(material=first + s.material, joint=joint, joints=count, first=sum(len(x) for x in index), count=len(i)))
            index.append(i + sum(len(x) for x in corners))
            corners.append(v)
    for frames, mats in scene.motions:
        for name, ps in mats.items():
            if name not in where:
                continue
            m = materials[where[name]]
            for p, (still, moving) in ps.items():
                for offset, x in still:
                    n = number_of(p, offset)
                    if n is not None:
                        m['numbers'][n] = x
                for c in moving:
                    n = number_of(p, c[0])
                    if n is not None:
                        y = samples(lambda t: value(c, t), frames, 257)
                        if np.ptp(y) > 1e-6:
                            tracks.append((where[name], n, frames, y.astype(np.float32)))
                        else:
                            m['numbers'][n] = y[0]
    # Those without gaps first, by their priority, then the others by theirs.
    parts.sort(key=lambda p: (materials[p['material']]['blend'] != 0, materials[p['material']]['priority']))
    return dict(textures=textures, materials=materials, tracks=tracks, joints=joints, parts=parts,
                corners=np.concatenate(corners), index=np.concatenate(index).astype(np.uint32))
