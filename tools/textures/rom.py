"""The 3D textures in the player's ROM: every NSBMD and NSBTX file, also the ones in its archives."""
import struct
import numpy as np
from common import Texture

SHA1 = 'a22713711b5cd58dfbafc9688dadea66c59888ce'


def unpack(d):
    """LZ77 (type 0x10) undone; anything else as it is."""
    if len(d) < 4 or d[0] != 0x10:
        return d
    n, out, p = d[1] | d[2] << 8 | d[3] << 16, bytearray(), 4
    try:
        while len(out) < n:
            flags = d[p]
            p += 1
            for b in range(8):
                if len(out) >= n:
                    break
                if flags & 0x80 >> b:
                    v = d[p] << 8 | d[p + 1]
                    p += 2
                    count, back = (v >> 12) + 3, (v & 0xFFF) + 1
                    if back > len(out):
                        return d
                    for _ in range(count):
                        out.append(out[-back])
                else:
                    out.append(d[p])
                    p += 1
    except IndexError:
        return d
    return bytes(out[:n])


def files(path):
    """(name, contents) of the ROM's files, and of the files in its archives."""
    d = open(path, 'rb').read()
    fnt, _, fat, size = struct.unpack_from('<IIII', d, 0x40)
    where = [struct.unpack_from('<II', d, fat + 8 * i) for i in range(size // 8)]
    names = {}

    def walk(folder, prefix):
        at, first, _ = struct.unpack_from('<IHH', d, fnt + 8 * (folder & 0xFFF))
        p, i = fnt + at, first
        while d[p]:
            n = d[p]
            p += 1
            name = d[p:p + (n & 127)].decode('ascii', 'replace')
            p += n & 127
            if n & 128:
                sub, = struct.unpack_from('<H', d, p)
                p += 2
                walk(sub, prefix + name + '/')
            else:
                names[i] = prefix + name
                i += 1
    walk(0xF000, '')
    for i, (a, b) in enumerate(where):
        name, x = names.get(i, 'file%d' % i), unpack(d[a:b])
        yield name, x
        if x[:4] == b'NARC':
            yield from narc(name, x)


def narc(name, d):
    p, table, image = struct.unpack_from('<H', d, 12)[0], None, None
    while p + 8 <= len(d):
        kind, size = d[p:p + 4], struct.unpack_from('<I', d, p + 4)[0]
        if kind == b'BTAF':
            n, = struct.unpack_from('<I', d, p + 8)
            table = [struct.unpack_from('<II', d, p + 12 + 8 * i) for i in range(n)]
        elif kind == b'GMIF':
            image = p + 8
        p += max(size, 8)
    for i, (a, b) in enumerate(table or []):
        yield '%s/%d' % (name, i), unpack(d[image + a:image + b])


def dictionary(d, at):
    """A NNS resource dictionary: name -> its data."""
    n = d[at + 1]
    entry = at + struct.unpack_from('<H', d, at + 6)[0]
    unit, names = struct.unpack_from('<HH', d, entry)
    return [(d[entry + names + 16 * i:entry + names + 16 * i + 16].rstrip(b'\0').decode('ascii', 'replace'),
             entry + 4 + unit * i) for i in range(n)]


def pairs(d, mdl):
    """(texture, palette) names of the materials of a file's models."""
    out = set()
    for _, at in dictionary(d, mdl + 8):
        model = mdl + struct.unpack_from('<I', d, at)[0]
        mats = model + struct.unpack_from('<I', d, model + 8)[0]
        tex, pal = struct.unpack_from('<HH', d, mats)
        of = []
        for start in (tex, pal):
            m = {}
            for name, e in dictionary(d, mats + start):
                off, count = struct.unpack_from('<HB', d, e)
                for k in range(count):
                    m[d[mats + off + k]] = name
            of.append(m)
        for k, name in of[0].items():
            out.add((name, of[1].get(k)))
    return out


def textures(name, d):
    """(names, Texture) of a BMD0 or BTX0 file."""
    if d[:4] not in (b'BMD0', b'BTX0'):
        return
    blocks = struct.unpack_from('<%dI' % struct.unpack_from('<H', d, 14)[0], d, 16)
    tex = next((b for b in blocks if d[b:b + 4] == b'TEX0'), None)
    mdl = next((b for b in blocks if d[b:b + 4] == b'MDL0'), None)
    if tex is None:
        return
    info, = struct.unpack_from('<H', d, tex + 0x0E)
    data, = struct.unpack_from('<I', d, tex + 0x14)
    data4, index4 = struct.unpack_from('<II', d, tex + 0x24)
    pal_info, pal_data = struct.unpack_from('<II', d, tex + 0x34)
    pal_size = struct.unpack_from('<H', d, tex + 0x30)[0] << 3
    colors = np.frombuffer(d[tex + pal_data:tex + pal_data + (pal_size or len(d))][:len(d) - tex - pal_data & ~1], '<u2')
    pals = {n: struct.unpack_from('<H', d, e)[0] * 4 for n, e in dictionary(d, tex + pal_info)} if colors.size else {}
    params = {n: struct.unpack_from('<I', d, e)[0] for n, e in dictionary(d, tex + info)}
    want = pairs(d, mdl) if mdl is not None else set()
    names = list(pals)
    for i, (n, param) in enumerate(params.items()):
        fmt = param >> 26 & 7
        texels = (8 << (param >> 20 & 7)) * (8 << (param >> 23 & 7))
        size = texels * (0, 8, 2, 4, 8, 2, 8, 16)[fmt] // 8
        at = (param & 0xFFFF) << 3
        a = d[tex + (data4 if fmt == 5 else data) + at:][:size]
        b = d[tex + index4 + at // 2:][:size // 2] if fmt == 5 else b''
        if not fmt or len(a) < size or len(b) < (size // 2 if fmt == 5 else 0):
            continue
        ps = {p for t, p in want if t == n and p in pals}
        if not ps and names:
            # (no model says which: the palette named after it, or the one in its place)
            like = [p for p in names if p.startswith(n) or n.startswith(p.removesuffix('_pl'))]
            ps = set(like[:4] or [names[min(i, len(names) - 1)]])
        for p in sorted(ps) or [None]:
            yield '%s:%s:%s' % (name, n, p), Texture(param, a, b, colors[pals[p]:] if p else np.zeros(256, np.uint16))


def all_textures(path):
    for name, d in files(path):
        try:
            yield from textures(name, d)
        except (struct.error, IndexError) as e:
            print('skipped', name, e)
