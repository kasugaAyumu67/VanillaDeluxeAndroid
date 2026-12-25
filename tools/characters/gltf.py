"""A character from a .glb file (glTF, as Blender and most other programs write it; .vrm is that too): a model with bones, of a person or
something with a person's limbs. Which bone is which is told by its name, as Mixamo, Rigify, Unreal, 3ds Max's Biped and VRoid name
them. It may stand with its arms down: they are put straight here."""
import io
import json
import re
import struct

import numpy as np
from PIL import Image

import figure

KINDS = {5120: 'i1', 5121: 'u1', 5122: '<i2', 5123: '<u2', 5125: '<u4', 5126: '<f4'}
ACROSS = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}
PACKED = ('KHR_draco_mesh_compression', 'EXT_meshopt_compression', 'KHR_mesh_quantization', 'KHR_texture_basisu', 'EXT_texture_webp')
# The names of each bone, without the side; the first that there is.
NAMES = {'hips': ('hips', 'hip', 'pelvis', 'cog'), 'spine': ('spine', 'torso', 'abdomen', 'waist', 'chest', 'body'), 'head': ('head',),
         'arm': ('upperarm', 'uparm', 'armupper', 'arm', 'shoulder'), 'forearm': ('forearm', 'lowerarm', 'armlower', 'lowarm', 'elbow'),
         'hand': ('hand', 'wrist'), 'leg': ('upperleg', 'upleg', 'thigh', 'legupper', 'leg'),
         'shin': ('lowerleg', 'shin', 'calf', 'leglower', 'lowleg', 'knee', 'leg'), 'foot': ('foot', 'ankle')}
NEEDED = ('hips', 'head', 'arm_l', 'arm_r', 'leg_l', 'leg_r')
VRM = {'hips': 'hips', 'spine': 'spine', 'head': 'head', 'UpperArm': 'arm', 'LowerArm': 'forearm', 'Hand': 'hand', 'UpperLeg': 'leg', 'LowerLeg': 'shin',
       'Foot': 'foot'}


def srgb(c):
    c = np.clip(c, 0, 1)
    return np.where(c <= .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055)


def between(a, b):
    """The turn that takes a's direction to b's."""
    a, b = a / np.linalg.norm(a), b / np.linalg.norm(b)
    v, c = np.cross(a, b), a @ b
    if c < -.9999:
        return np.diag([-1.0, -1.0, 1.0])
    k = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]])
    return np.eye(3) + k + k @ k / (1 + c)


class File:
    def __init__(self, path):
        d = open(path, 'rb').read()
        if d[:4] != b'glTF' or struct.unpack_from('<I', d, 4)[0] != 2:
            raise ValueError('this is not a .glb file')
        at, self.data = 12, b''
        while at + 8 <= len(d):
            size, kind = struct.unpack_from('<I4s', d, at)
            part = d[at + 8:at + 8 + size]
            if kind == b'JSON':
                self.j = json.loads(part)
            elif kind == b'BIN\0':
                self.data = part
            at += 8 + size
        for e in self.j.get('extensionsRequired', []):
            if e in PACKED:
                raise ValueError('it is packed (%s): export it again without that' % e)
        self.nodes = self.j.get('nodes', [])
        self.parent = {c: i for i, n in enumerate(self.nodes) for c in n.get('children', [])}
        self.at = {}

    def view(self, i):
        v = self.j['bufferViews'][i]
        if 'uri' in self.j['buffers'][v['buffer']]:
            raise ValueError('its data is in another file: export it as one .glb')
        start = v.get('byteOffset', 0)
        return self.data[start:start + v['byteLength']], v.get('byteStride', 0)

    def values(self, i):
        a = self.j['accessors'][i]
        kind, n = np.dtype(KINDS[a['componentType']]), ACROSS[a['type']]
        out = np.zeros((a['count'], n), kind)
        if 'bufferView' in a:
            d, stride = self.view(a['bufferView'])
            out = np.ndarray((a['count'], n), kind, d, a.get('byteOffset', 0), (stride or kind.itemsize * n, kind.itemsize)).copy()
        if 'sparse' in a:
            s = a['sparse']
            which = np.frombuffer(self.view(s['indices']['bufferView'])[0], KINDS[s['indices']['componentType']], s['count'], s['indices'].get('byteOffset', 0))
            out[which] = np.frombuffer(self.view(s['values']['bufferView'])[0], kind, s['count'] * n, s['values'].get('byteOffset', 0)).reshape(-1, n)
        if a.get('normalized'):
            out = np.maximum(out / np.iinfo(kind).max, -1)
        return out

    def place(self, i):
        """Where a node is: 4x4."""
        if i not in self.at:
            n, m = self.nodes[i], np.eye(4)
            if 'matrix' in n:
                m = np.array(n['matrix'], float).reshape(4, 4).T
            else:
                x, y, z, w = n.get('rotation', (0, 0, 0, 1))
                m[:3, :3] = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                                      [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                                      [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]) * n.get('scale', (1, 1, 1))
                m[:3, 3] = n.get('translation', (0, 0, 0))
            self.at[i] = self.place(self.parent[i]) @ m if i in self.parent else m
        return self.at[i]

    def above(self, i):
        while i in self.parent:
            i = self.parent[i]
            yield i

    def picture(self, i):
        t = self.j['textures'][i]
        if 'source' not in t:
            raise ValueError('it has a picture of an unknown kind: export it with PNG or JPEG ones')
        image = self.j['images'][t['source']]
        if 'bufferView' not in image:
            raise ValueError('its pictures are in other files: export it as one .glb')
        out = Image.open(io.BytesIO(self.view(image['bufferView'])[0])).convert('RGBA')
        size = min(1 << (max(out.size) - 1).bit_length(), 2048)         # (make_pack.texture's are square)
        return np.array(out if out.size == (size, size) else out.resize((size, size), Image.LANCZOS))


def named(f, joints):
    """{bone: its node}"""
    out = {}
    e = f.j.get('extensions', {})
    human = e.get('VRMC_vrm', e.get('VRM', {})).get('humanoid', {}).get('humanBones', {})
    human = {k: v['node'] for k, v in human.items()} if isinstance(human, dict) else {b['bone']: b['node'] for b in human}
    for name, node in human.items():
        side = '_l' if name.startswith('left') else '_r' if name.startswith('right') else ''
        if (kind := VRM.get(name[len('left') if side == '_l' else len('right') if side else 0:])):
            out[kind + side] = node
    if out:
        return out
    names = {}
    for i in sorted(joints, key=lambda i: sum(1 for _ in f.above(i))):          # (what is nearer to the hips first)
        words = re.findall(r'[A-Z]+(?![a-z])|[A-Z]?[a-z]+', f.nodes[i].get('name', '').split(':')[-1])
        words = [w.lower() for w in words]
        side = next(('_' + w[0] for w in words if w in ('l', 'r', 'left', 'right')), '')
        words = [w for w in words if w not in ('l', 'r', 'left', 'right', 'def', 'bip', 'j', 'c', 'b', 'bn', 'jnt', 'joint', 'bone', 'mixamorig')]
        names.setdefault((''.join(words), side), i)
    for side in ('', '_l', '_r'):
        for bone, those in NAMES.items():
            if (bone + side) in figure.BONES:
                for name in those:
                    if (name, side) in names and names[name, side] not in out.values():
                        out[bone + side] = names[name, side]
                        break
        # ("leg" is a thigh, or what is below one)
        if side and 'leg' + side in out and 'shin' + side in out and out['leg' + side] not in f.above(out['shin' + side]):
            out['leg' + side], out['shin' + side] = out['shin' + side], out['leg' + side]
    return out


def read(path):
    """The file's character as a Figure."""
    f = File(path)
    skins = f.j.get('skins', [])
    joints = {i for s in skins for i in s['joints']}
    if not joints:
        raise ValueError('this model has no bones')
    nodes = named(f, joints)
    missing = [b for b in NEEDED if b not in nodes]
    if missing:
        raise ValueError('these bones were not found by their names: ' + ', '.join(b.replace('_l', ' (left)').replace('_r', ' (right)') for b in missing))
    names = [b for b in figure.BONES if b in nodes]
    bone_of = {n: names.index(b) for b, n in nodes.items()}

    def owner(i):
        return bone_of[i] if i in bone_of else next((bone_of[a] for a in f.above(i) if a in bone_of), names.index('hips'))
    at = {b: f.place(nodes[b])[:3, 3] for b in names}
    # x to its left, whichever way it was exported
    facing = np.diag([-1.0, 1.0, -1.0]) if at['leg_l'][0] + at['arm_l'][0] < at['leg_r'][0] + at['arm_r'][0] else np.eye(3)
    at = {b: facing @ p for b, p in at.items()}

    # Its limbs straight: each bone's turn, and where it is then.
    turn, to = {}, {}
    ends = {'arm': 'forearm', 'forearm': 'hand', 'leg': 'shin', 'shin': 'foot'}
    for b in names:
        kind, side = b[:-2] if b[-2:-1] == '_' else b, b[-2:]
        up = figure.BONES[b][0]
        while up and up not in names:
            up = figure.BONES[up][0]
        turn[b] = turn[up] if up else np.eye(3)
        to[b] = to[up] + turn[up] @ (at[b] - at[up]) if up else at[b]
        end = ends.get(kind)
        if end and end + side in names:
            way = at[end + side] - at[b]
            if kind in ('arm', 'forearm'):
                turn[b] = between(way, np.array([1.0 if side == '_l' else -1.0, 0, 0]))
            else:
                turn[b] = between(way, way * [0, 1, 1])
        elif kind in ('foot', 'hips', 'spine', 'head'):
            turn[b] = np.eye(3)
    turns, was, now = (np.array([d[b] for b in names]) for d in (turn, at, to))

    out = {k: [] for k in ('p', 'n', 'uv', 'c', 'b', 'w')}
    pictures, sheets, shapes, count = [], {}, [], 0
    for i, node in enumerate(f.nodes):
        if 'mesh' not in node:
            continue
        for part in f.j['meshes'][node['mesh']]['primitives']:
            a = part['attributes']
            if part.get('mode', 4) not in (4, 5, 6) or 'POSITION' not in a:
                continue
            p = f.values(a['POSITION']).astype(float)
            n = len(p)
            index = f.values(part['indices']).ravel().astype(int) if 'indices' in part else np.arange(n)
            if part.get('mode', 4) == 4:
                faces = index[:len(index) // 3 * 3].reshape(-1, 3)
            elif part['mode'] == 5:
                faces = np.array([(index[k], index[k + 1 + k % 2], index[k + 2 - k % 2]) for k in range(len(index) - 2)]).reshape(-1, 3)
            else:
                faces = np.stack([np.full(len(index) - 2, index[0]), index[1:-1], index[2:]], 1)
            if 'NORMAL' in a:
                normal = f.values(a['NORMAL']).astype(float)
            else:
                normal = np.zeros((n, 3))
                flat = np.cross(p[faces[:, 1]] - p[faces[:, 0]], p[faces[:, 2]] - p[faces[:, 0]])
                for k in range(3):
                    np.add.at(normal, faces[:, k], flat)
            if 'skin' in node and 'JOINTS_0' in a:
                skin = skins[node['skin']]
                back = f.values(skin['inverseBindMatrices']).astype(float).reshape(-1, 4, 4).transpose(0, 2, 1) if 'inverseBindMatrices' in skin \
                    else np.tile(np.eye(4), (len(skin['joints']), 1, 1))
                moves = np.array([f.place(k) for k in skin['joints']]) @ back
                j, w = f.values(a['JOINTS_0']).astype(int), f.values(a['WEIGHTS_0']).astype(float)
                w[w.sum(1) == 0, 0] = 1
                w /= w.sum(1, keepdims=True)
                m = np.einsum('vk,vkab->vab', w, moves[j])
                j = np.array([owner(k) for k in skin['joints']])[j]
            else:
                m = np.tile(f.place(i), (n, 1, 1))
                j, w = np.tile([owner(i), 0, 0, 0], (n, 1)), np.tile([1.0, 0, 0, 0], (n, 1))
            p = np.einsum('vab,vb->va', m[:, :3, :3], p) + m[:, :3, 3]
            normal = np.einsum('vab,vb->va', np.linalg.inv(m[:, :3, :3]).transpose(0, 2, 1), normal)
            if np.linalg.det(m[0, :3, :3]) < 0:
                faces = faces[:, ::-1]
            p, normal = p @ facing.T, normal @ facing.T
            # (a bone's weights together: two of the file's can be one here)
            whole = np.zeros((n, len(names)))
            for k in range(4):
                np.add.at(whole, (np.arange(n), j[:, k]), w[:, k])
            b = np.argsort(-whole, 1)[:, :4]
            w = np.take_along_axis(whole, b, 1)
            w /= w.sum(1, keepdims=True)
            p = np.einsum('vk,vka->va', w, np.einsum('vkab,vkb->vka', turns[b], p[:, None] - was[b]) + now[b])
            normal = np.einsum('vk,vkab,vb->va', w, turns[b], normal)
            normal /= np.maximum(np.linalg.norm(normal, axis=1, keepdims=True), 1e-9)

            look = f.j['materials'][part['material']] if 'material' in part else {}
            base = look.get('pbrMetallicRoughness', {})
            shown = base.get('baseColorTexture')
            if shown is None and look.get('emissiveTexture'):
                shown = look['emissiveTexture']
            picture, uv = -1, np.zeros((n, 2))
            if shown is not None:
                if shown['index'] not in sheets:
                    sheets[shown['index']] = len(pictures)
                    pictures.append(f.picture(shown['index']))
                picture = sheets[shown['index']]
                uv = f.values(a['TEXCOORD_%d' % shown.get('texCoord', 0)]).astype(float) if 'TEXCOORD_%d' % shown.get('texCoord', 0) in a else uv
                if (t := shown.get('extensions', {}).get('KHR_texture_transform')):
                    s, r = np.array(t.get('scale', (1, 1))), t.get('rotation', 0)
                    uv = uv * s @ np.array([[np.cos(r), -np.sin(r)], [np.sin(r), np.cos(r)]]) + t.get('offset', (0, 0))
            factor = np.array(base.get('baseColorFactor', (1, 1, 1, 1)), float)
            color = np.tile(factor[:3], (n, 1))
            if 'COLOR_0' in a:
                color = color * f.values(a['COLOR_0'])[:, :3]
            shapes.append((picture, look.get('alphaMode', 'OPAQUE') != 'OPAQUE' and picture >= 0, faces + count))
            count += n
            for k, v in zip(('p', 'n', 'uv', 'c', 'b', 'w'), (p, normal, uv, srgb(color), np.pad(b, ((0, 0), (0, 4 - b.shape[1]))), np.pad(w, ((0, 0), (0, 4 - w.shape[1]))))):
                out[k].append(v)
    if not shapes:
        raise ValueError('this file has no model')
    # (what has the same looks at once)
    kinds = {}
    for picture, holes, faces in shapes:
        kinds.setdefault((picture, holes), []).append(faces)
    v = {k: np.concatenate(p) for k, p in out.items()}
    low = np.array([0, v['p'][:, 1].min(), 0])
    return figure.Figure({b: p - low for b, p in to.items()}, v['p'] - low, v['n'], v['uv'], v['c'], v['b'], v['w'], pictures,
                         [(*k, np.concatenate(faces)) for k, faces in kinds.items()], True)
