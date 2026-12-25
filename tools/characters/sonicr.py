"""Sonic R's racers (Sega Saturn) as figures, from the player's own disc.

MISC/PLAYERS.BIN has ten of them. Each one's model: parts of four-cornered faces, drawn from edge to edge as the Saturn does; a part turns
as a whole. Packed beside it: the faces' colors at their corners, for 32 ways that the light can come from, and all of its motions, a place
and three angles for each part. The colors that the pictures use are in the tracks' files."""
import struct
from collections import namedtuple

import numpy as np

import figure
import saturn

NAMES = ['Sonic', 'Tails', 'Knuckles', 'Amy', 'Dr. Robotnik', 'Metal Sonic', 'Tails Doll', 'Metal Knuckles', 'EggRobo', 'Super Sonic']
MODELS = [0x62d40, 0x66ab8, 0x6a368, 0x6e2e4, 0x7456c, 0x78c14, 0x7c9d4, 0x808dc, 0x84b0c, 0x8c730]
PACKED = [0x50, 0xa29c, 0x14bb4, 0x1f4d4, 0x28ad0, 0x2fb08, 0x3a0b0, 0x46290, 0x4f744, 0x5888c]
LIGHTS = [0x598, 0x560, 0x600, 0x5e8, 0x520, 0x5c8, 0x550, 0x5f8, 0x530, 0x588]     # how long one is
WHITE = 7                                               # its number in the palettes
FINE = 8                                                # how much larger the pictures are made
# The sounds of a race, in the tracks' LEV1.SFX and so on: a list of what is played for each, then a tone bank as Sega's sound driver has
# them. The notes of its first voice, by what is heard.
BANK = 0xea
JUMP, RUSH, DASH, SKID, RING = 47, 54, 53, 37, 38
VOICE = {'jump': JUMP, 'triple_jump': RUSH, 'spin_jump': RUSH, 'cannon': DASH, 'win': RING, 'skid': SKID}

Racer = namedtuple('Racer', 'parts pictures palettes light motion')

# How a part's own x, y and z lie at rest (figure.py's axes).
X, Y, Z = np.eye(3)
UPRIGHT = np.stack([-Z, -Y, -X], 1)
DOWN = np.radians(14)                                   # (its nose; so it looks straight ahead)
HEAD = np.stack([np.cos(DOWN) * Z - np.sin(DOWN) * Y, np.cos(DOWN) * Y + np.sin(DOWN) * Z, -X], 1)
ARM = {'l': np.stack([X, Z, -Y], 1), 'r': np.stack([-X, Z, Y], 1)}
LEG = np.stack([-Y, Z, -X], 1)


def hand(side):
    """The arm goes along its y; the way that the elbow bends it (as measured in the motions) is forward."""
    out, bend = (X, np.array([.5, 0, .87])) if side == 'l' else (-X, np.array([.5, 0, -.87]))
    own = np.stack([np.cross([0, 1, 0], bend), [0, 1, 0], bend], 1)
    return np.stack([np.cross(out, Z), out, Z], 1) @ own.T


# The parts, {number: bone}. A shin has its shoe with it. (Sonic's left shoe is a part of its own, for a motion with his foot: his left
# leg is the right one mirrored.)
SONIC = {4: 'spine', 5: 'head', 11: 'tail', 1: 'arm_l', 0: 'forearm_l', 3: 'arm_r', 2: 'forearm_r', 10: 'leg_r', 9: 'shin_r'}
SUPER_SONIC = {0: 'spine', 1: 'head', 10: 'tail', 4: 'arm_l', 2: 'forearm_l', 8: 'arm_r', 6: 'forearm_r', 9: 'leg_r', 7: 'shin_r'}
SHIN_FACES, SHIN = 7, 10.2                              # of a shin with its shoe: the first ones are the shin; how long it is
RACERS = {'Sonic': SONIC, 'Super Sonic': SUPER_SONIC}


class Game:
    def __init__(self, path):
        with saturn.Disc(path) as disc:
            files = disc.files()
            if 'MISC/PLAYERS.BIN' not in files or 'BEACH/TRACK1.BIN' not in files:
                raise ValueError('this disc is not Sonic R')
            self.players = disc.read(*files['MISC/PLAYERS.BIN'])
            self.track = saturn.unpack(disc.read(*files['BEACH/TRACK1.BIN']))
            self.bank = disc.read(*files['BEACH/LEV1.SFX'])[BANK:] if 'BEACH/LEV1.SFX' in files else b''

    def racer(self, who):
        d, at = self.players, MODELS[who]
        size, more, _ = struct.unpack_from('>3I', d, at)
        at += 12
        pictures, parts = d[at + size:at + size + more], []
        while struct.unpack_from('>I', d, at)[0] != 0xffffffff:
            n = struct.unpack_from('>I', d, at)[0]
            faces = n // 48
            corners = np.frombuffer(d, '>i4', faces * 12, at + 4).reshape(faces, 4, 3).astype(float)
            at += 4 + n
            parts.append((corners, np.frombuffer(d, '>u2', faces * 8, at).reshape(faces, 8).astype(int)))
            at += 16 * faces
        more, size = saturn.unpack(d, PACKED[who]), LIGHTS[who]
        light = np.frombuffer(more, '>u2', size * 16).reshape(32, -1, 4)
        joints, = struct.unpack_from('>I', more, size * 32)
        motion = np.frombuffer(more, '>i4', (len(more) - size * 32 - 4) // 4, size * 32 + 4)
        motion = motion[:len(motion) // (joints * 6) * joints * 6].reshape(-1, joints, 6).astype(float)
        colors, = struct.unpack_from('>I', self.track, 0x50)
        palettes = [np.frombuffer(self.track, '>u2', 16, colors + 8 * i) for i in struct.unpack_from('>4I', d, 0)]
        return Racer(parts, pictures, palettes, light, motion)


    def note(self, note):
        """One of the bank's sounds as it is played at this note: (-1 to 1, its rate)."""
        d = self.bank
        first, = struct.unpack_from('>H', d, 8)
        for i in range(struct.unpack_from('b', d, first + 2)[0] + 1):
            r = d[first + 4 + 32 * i:first + 36 + 32 * i]
            if not r[0] <= note <= r[1]:
                continue
            at, end = struct.unpack_from('>I', r, 2)[0], struct.unpack_from('>H', r, 8)[0] + 1
            eight, at = at >> 20 & 1, at & 0xfffff
            a = np.frombuffer(d, 'i1' if eight else '>i2', end, at) / (128 if eight else 32768)
            base, fine = struct.unpack_from('Bb', r, 25)
            return a, 44100 * 2 ** ((note - base + fine / 128) / 12)
        raise ValueError('this disc has other sounds than Sonic R')

    def sounds(self):
        """For voice.pack."""
        found = {note: self.note(note) for note in set(VOICE.values())} if self.bank else {}
        return {slot: found[note] for slot, note in VOICE.items() if found}


def rgb(c):
    c = np.asarray(c).astype(int)
    return np.stack([c & 31, c >> 5 & 31, c >> 10 & 31], -1).astype(float)


def turns(motion):
    """Each part's 3x3 in each picture of the motions."""
    a = -motion[..., 3:] * 2 * np.pi / 4096
    c, s, o, e = np.cos(a), np.sin(a), np.zeros(a.shape[:-1]), np.ones(a.shape[:-1])
    rows = lambda *r: np.stack([np.stack(q, -1) for q in r], -2)
    x = rows((e, o, o), (o, c[..., 0], -s[..., 0]), (o, s[..., 0], c[..., 0]))
    y = rows((c[..., 1], o, s[..., 1]), (o, e, o), (-s[..., 1], o, c[..., 1]))
    z = rows((c[..., 2], -s[..., 2], o), (s[..., 2], c[..., 2], o), (o, o, e))
    return x @ z @ y


def picture(racer, face):
    """A face's picture as numbers of colors, turned as it is drawn."""
    w, h, at = (face[3] >> 8) * 8, face[3] & 255, face[2] * 8
    b = np.frombuffer(racer.pictures, np.uint8, w * h // 2, at)
    a = np.stack([b >> 4, b & 15], 1).reshape(h, w)
    if face[6] & 0x10:
        a = a[:, ::-1]
    return a if face[6] & 0x20 else a[::-1]


def finer(a, times):
    """The picture larger, each color with smooth edges."""
    h, w = a.shape
    y, x = (np.arange(h * times) + .5) / times - .5, (np.arange(w * times) + .5) / times - .5
    best, out = np.full((h * times, w * times), -1.0), np.zeros((h * times, w * times), int)

    def weights(at, n):                                 # (of a wide, soft brush: no steps are left)
        d = at[:, None] - np.arange(-3, n + 3)[None]
        k = np.exp(-d * d / (2 * .62 ** 2))
        m = np.zeros((len(at), n))
        for i in range(n + 6):
            m[:, np.clip(i - 3, 0, n - 1)] += k[:, i]
        return m / m.sum(1, keepdims=True)
    across, down = weights(x, w), weights(y, h)
    for color in np.unique(a):
        much = down @ (a == color).astype(float) @ across.T
        out = np.where(much > best, color, out)
        best = np.maximum(much, best)
    return out


def smooth(corners, crease):
    """Normals at the faces' corners (n x 4 x 3): for the shape, one for each place; and for the light, with edges sharper than crease (degrees)."""
    n = np.cross(corners[:, 2] - corners[:, 0], corners[:, 3] - corners[:, 1])
    unit = n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
    places, where = np.unique(np.round(corners.reshape(-1, 3), 3), axis=0, return_inverse=True)
    where = where.reshape(-1, 4)
    whole, light = np.zeros_like(corners), np.zeros_like(corners)
    limit = np.cos(np.radians(crease))
    for p in range(len(places)):
        f, c = np.nonzero(where == p)
        whole[f, c] = n[np.unique(f)].sum(0)
        for i, j in zip(f, c):
            near = np.unique(f[unit[f] @ unit[i] >= limit])
            light[i, j] = n[near].sum(0) if len(near) else n[i]
    for a in (whole, light):
        a /= np.maximum(np.linalg.norm(a, axis=2, keepdims=True), 1e-9)
    return whole, light


def between(corner, n):
    """What the four corners (.. x 4 x k) have, at n x n even places from edge to edge."""
    t = np.linspace(0, 1, n)
    u, v = np.meshgrid(t, t)
    w = np.stack([(1 - u) * (1 - v), u * (1 - v), u * v, (1 - u) * v], -1).reshape(-1, 4)
    return np.einsum('pc,fck->fpk', w, corner), w


def make(game, name, steps=6, rounder=.6, crease=70):
    """A racer as a Figure."""
    racer = game.racer(NAMES.index(name))
    parts, first, faces = RACERS[name], np.cumsum([0] + [len(c) for c, _ in racer.parts]), []
    turn = turns(racer.motion)

    def link(a, b):                                     # (where b starts, in a's own axes)
        way = racer.motion[:, b, :3] - racer.motion[:, a, :3]
        return np.median(np.einsum('fji,fj->fi', turn[:, a], way), 0)
    number = {bone: part for part, bone in parts.items()}
    joints, place, axes = {}, {}, {}

    def put(bone, at, axis):
        joints[bone] = place[bone] = at
        axes[bone] = axis
    put('spine', np.zeros(3), UPRIGHT)
    for bone, axis in (('head', HEAD), ('tail', UPRIGHT)):
        put(bone, UPRIGHT @ link(number['spine'], number[bone]), axis)
    tip = lambda bone, axis, end: (lambda v: v[v[:, axis] == end(v[:, axis])].mean(0))(racer.parts[number[bone]][0].reshape(-1, 3))
    shoulder = sum(UPRIGHT @ link(number['spine'], number['arm_' + side]) * [way, 1, 1] for side, way in (('l', 1), ('r', -1))) / 2
    for side, way in (('l', X), ('r', -X)):
        put('arm_' + side, shoulder * [way[0], 1, 1], ARM[side])
        # (the two sticks of an arm in one line, and a little into each other)
        elbow = place['arm_' + side] + ARM[side] @ tip('arm_' + side, 0, np.max) - way
        put('forearm_' + side, elbow, hand(side))
        place['forearm_' + side] = elbow - hand(side) @ tip('forearm_' + side, 1, np.min)
    put('leg_r', UPRIGHT @ link(number['spine'], number['leg_r']), LEG)
    put('shin_r', place['leg_r'] + LEG @ [7.5, 0, 0], LEG)
    put('foot_r', place['shin_r'] + LEG @ [SHIN, 0, 0], LEG)
    for bone in ('leg', 'shin', 'foot'):
        joints[bone + '_l'] = joints[bone + '_r'] * [-1, 1, 1]
    del joints['tail']
    joints['hips'] = np.array([0, joints['leg_l'][1], 0])
    joints['spine'] = np.array([0, joints['leg_l'][1] + 2, 0])
    joints = {b: joints[b] for b in figure.BONES if b in joints}
    names = list(joints)

    corners, colors, owners, shown = [], [], [], []
    mean = rgb(racer.light).mean(0)
    for part, bone in parts.items():
        quads, records = racer.parts[part]
        at = quads @ axes[bone].T + place[bone]
        for i, face in enumerate(records):
            owner = bone
            if bone.startswith('shin') and i >= SHIN_FACES:
                owner = 'foot' + bone[4:]
            corners.append(at[i])
            colors.append(mean[first[part] + i])
            owners.append(names.index('spine' if owner == 'tail' else owner))
            shown.append((picture(racer, face), racer.palettes[face[5]]))
            if owner[:-2] in ('leg', 'shin', 'foot'):   # (the other one, its corners the other way around)
                corners.append(at[i][::-1] * [-1, 1, 1])
                colors.append(colors[-1][::-1])
                owners.append(names.index(owner[:-1] + 'l'))
                shown.append((shown[-1][0][::-1], shown[-1][1]))
    corners, colors, owners = np.array(corners), np.array(colors), np.array(owners)
    # What is white is that at its brightest, whatever light the race is run in. (Super Sonic's is his own, golden.)
    whites = [(rgb(palette[p]) + colors[i].mean(0) - 16)[p == WHITE] for i, (p, palette) in enumerate(shown) if p.min() != p.max()]
    white = 30.5 / np.concatenate(whites).max(0)
    if name == 'Super Sonic':
        white = 1.2 * white.min() * (white / white.min()) ** .25
    whole, light = np.zeros_like(corners), np.zeros_like(corners)
    for bone in np.unique(owners):
        mine = owners == bone
        whole[mine], light[mine] = smooth(corners[mine], crease)

    # Every face in small ones, a little rounder than it was: each new corner goes toward the planes that touch the face's own corners.
    position, w = between(corners, steps + 1)
    normal, _ = between(light, steps + 1)
    normal /= np.maximum(np.linalg.norm(normal, axis=2, keepdims=True), 1e-9)
    onto = position[:, :, None] - np.einsum('fpck,fck->fpc', position[:, :, None] - corners[:, None], whole)[..., None] * whole[:, None]
    position = position * (1 - rounder) + np.einsum('pc,fpck->fpk', w, onto) * rounder
    grid = np.arange((steps + 1) ** 2).reshape(steps + 1, -1)
    a, b, c, d = grid[:-1, :-1].ravel(), grid[:-1, 1:].ravel(), grid[1:, 1:].ravel(), grid[1:, :-1].ravel()
    small = np.stack([a, b, c, a, c, d], 1).reshape(-1, 3)

    # The pictures of all faces that have more than one color, with the light that is on them, in one.
    pictured = [i for i, (p, _) in enumerate(shown) if p.min() != p.max()]
    times, size, edge = FINE, 1024, 8
    while True:
        spots, x, y, row = {}, 0, 0, 0
        for i in sorted(pictured, key=lambda i: -shown[i][0].shape[0]):
            h, wide = (n * times + 2 * edge for n in shown[i][0].shape)
            if x + wide > size:
                x, y, row = 0, y + row, 0
            spots[i], x, row = (x, y), x + wide, max(row, h)
        if y + row <= size:
            break
        times -= 1
    sheet = np.zeros((size, size, 4), np.uint8)
    uv, color = np.zeros(position.shape[:2] + (2,)), np.ones(position.shape)
    lit, _ = between(colors, steps + 1)
    for i, (p, palette) in enumerate(shown):
        if i not in spots:
            color[i] = (rgb(palette[p[0, 0]]) + lit[i] - 16) * white / 31
            continue
        big = finer(p, times)
        h, wide = big.shape
        u, v = np.meshgrid(np.clip((np.arange(-edge, wide + edge) + .5) / wide, 0, 1), np.clip((np.arange(-edge, h + edge) + .5) / h, 0, 1))
        on = np.stack([(1 - u) * (1 - v), u * (1 - v), u * v, (1 - u) * v], -1) @ colors[i]
        big = np.pad(big, edge, 'edge')
        x, y = spots[i]
        sheet[y:y + h + 2 * edge, x:x + wide + 2 * edge, :3] = np.round(np.clip((rgb(palette[big]) + on - 16) * white / 31, 0, 1) * 255)
        sheet[y:y + h + 2 * edge, x:x + wide + 2 * edge, 3] = np.where(big > 0, 255, 0)
        uv[i] = (w @ [[0, 0], [1, 0], [1, 1], [0, 1]] * [wide, h] + [x + edge, y + edge]) / size

    n, each = len(corners), len(w)
    index = small[None] + np.arange(n)[:, None, None] * each
    pictured = np.isin(np.arange(n), pictured)
    shapes = [(-1, False, index[~pictured].reshape(-1, 3)), (0, True, index[pictured].reshape(-1, 3))]
    bones = np.zeros((n * each, 4), int)
    bones[:, 0] = np.repeat(owners, each)
    low = position[..., 1].min()
    position = position - [0, low, 0]
    joints = {b: p - [0, low, 0] for b, p in joints.items()}
    return figure.Figure(joints, position.reshape(-1, 3), normal.reshape(-1, 3), uv.reshape(-1, 2), np.clip(color, 0, 1).reshape(-1, 3), bones,
                         np.tile([1.0, 0, 0, 0], (n * each, 1)), [sheet], shapes)
