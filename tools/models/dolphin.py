"""A texture pack for the Dolphin emulator, with larger pictures for New Super Mario Bros. Wii (Load/Textures/SMN...).

Its files are named after what the Wii game has in memory: tex1_WIDTHxHEIGHT_HASH_FORMAT.png, where HASH is the 64-bit xxHash of the
picture's own data. So the Wii game's models find theirs by hashing what they have (wii.py). Deluxe and the DS game show many of the same
things: the names below say what each picture is, and those that a pack has take the place of Deluxe's smaller ones. For these the
Wii game's own files aren't needed. A pack may have any of them; what it doesn't have stays as it is without it.
"""
import os
import re
import struct
import sys

import numpy as np
from PIL import Image

LARGE = 512             # what goes into a model has at most so many pixels each way

# What the pictures show
QUESTION = {            # the ? block's 16 steps: the common one, underground's, the volcano's
    '': '''dde2e0ec38e66a50 7feb9586c99d2650 d6b85807b7ba08fd 73785a87bf8e5cf0 ac673c8aa5ffa47a 016d777bfaf1ff26 d7af89a8b0745ecd bdafb664ed96161c
           19250c536d0795a0 983f3e37ea17a455 ddef9009c7ad9303 554cbdc93844a838 7d422a28722dcf87 dd48a045d67885bb 097a12f87bcb9ec8 f8db273cf9d4af8a''',
    '_B': '''974f4f44ff34a2d2 dbaa7dd3bf09901e 3e1ee809d5b10b7a 701e5c51336f9136 ee5f09ea31aea10f 43c80de8b13fd4fb bb16e79cc40cc6d0 7bbb8e147fcc93cd
             80f3fa84b1a82b14 69d02b4f808bbea3 e18eaa98760181e6 8be93f93f88811b2 494dc341ef5077f3 4bc4db5a132985c5 de8c689b6f2b99b3 95c6038c158d1650''',
    '_R': '''2391bbbd4c9f69a9 f21b8b70ca01b014 a3234b07308dbb16 d1c86b23fc64ab8f cb7c267ce891ba13 6b785b5ab449843b 09e2b650f09777b9 250be56503a43315
             5860e9ef4500ecbc cd0f01b9e548d1be bca5d5f009142e71 813a959d52d7b7d5 394ebf5933310dc2 db9c5f9173307715 689ccb523d06f6fd 6d39900797d966b8'''}
QUESTION = {k: v.split() for k, v in QUESTION.items()}
SMOKE = '''a7580c0e42924650 a479d83c30b098fc e0525b1c7871fc9e 7b043c700f738361 7b2a4ad0ea50fbe8 57f09d5149eff3c4 a3184433ade9475f
           f1fc5d08efb391b4'''.split()
HIT, RING, CHIP, SPARKLES = '9843a441c8f4be45', '3aa0d844ca3f8d00', '7d261e31cfa0ae29', 'ed02b6a56c874587'
PINK_FLOWER, BLUE_FLOWER, FLOWER_STEM = '70691e9061a86403', 'a87cce18809f25a2', '50c409eaa89c5315'

# Pictures of Deluxe's models and backgrounds: which one takes the place, and how: as it is, as large as what is seen of the other
# (fitted), or only what is in the circle in its middle (round).
INSTEAD = {
    'switch': {'switch_P': ('4a9f071a0a21308b', 'whole'), 'switch_hatena': ('5518569abad03dde', 'whole'), 'switch_bikkuri': ('161f4067857f97ad', 'whole')},
    'goal_set': {'goal_flag.0': ('34b421fa9bab2c7f', 'fitted'), 'goal_flag.1': ('44259de05ed7e2a3', 'whole')},
    'middle_flag': {'middle_flag.0': ('34b421fa9bab2c7f', 'fitted'), 'middle_flag.1': ('405c92f7e10b9589', 'round')},
    'bros': {'bros_boomerang': ('9ce8139efffffac9', 'whole')},
    'choropoo': {'choropoo': ('5ab570fa51a6e15a', 'whole')},
    'gabon': {'gabon_eye.0': ('6bea980c48163d4a', 'whole')},
    'dv_Shiro': {'B_shiro_candlefire': ('b0b58202938471c4', 'whole')},
}

ONES = (1 << 64) - 1
P1, P2, P3, P4, P5 = 11400714785074694791, 14029467366897019727, 1609587929392839161, 9650029242287828579, 2870177450012600261


def hashed(d):
    """xxHash, 64 bits, of the bytes, as the file names have it."""
    turn = lambda x, n: (x << n | x >> 64 - n) & ONES
    step = lambda x: turn(x * P2 & ONES, 31) * P1 & ONES
    n, i = len(d), len(d) // 32 * 32
    if i:
        lanes, words = [], struct.unpack('<%dQ' % (i // 8), d[:i])
        for k, v in enumerate((P1 + P2, P2, 0, -P1)):
            v &= ONES
            for w in words[k::4]:
                v = v + w * P2 & ONES
                v = (v << 31 | v >> 33) * P1 & ONES
            lanes.append(v)
        h = sum(turn(v, r) for v, r in zip(lanes, (1, 7, 12, 18))) & ONES
        for v in lanes:
            h = (h ^ step(v)) * P1 + P4 & ONES
    else:
        h = P5
    h = h + n & ONES
    for i in range(i, n - 7, 8):
        h = turn(h ^ step(struct.unpack_from('<Q', d, i)[0]), 27) * P1 + P4 & ONES
    i = n // 8 * 8
    if n - i >= 4:
        h = turn(h ^ struct.unpack_from('<I', d, i)[0] * P1 & ONES, 23) * P2 + P3 & ONES
        i += 4
    for b in d[i:]:
        h = turn(h ^ b * P5 & ONES, 11) * P1 & ONES
    h = (h ^ h >> 33) * P2 & ONES
    h = (h ^ h >> 29) * P3 & ONES
    return '%016x' % (h ^ h >> 32)


def resized(a, w, h):
    """Smoothly, the colors weighed by how much each pixel shows."""
    if a.shape[:2] == (h, w):
        return a
    parts = np.concatenate([a[..., :3] * a[..., 3:] / 255, a[..., 3:]], -1)
    how = Image.BOX if a.shape[1] % w == 0 and a.shape[0] % h == 0 else Image.LANCZOS
    out = np.stack([np.asarray(Image.fromarray(parts[..., c]).resize((w, h), how)) for c in range(4)], -1)
    out[..., :3] /= np.maximum(out[..., 3:] / 255, 1e-3)
    return np.clip(out, 0, 255)


def box_of(a):
    ys, xs = np.nonzero(a[..., 3] > 127)
    return xs.min(), ys.min(), xs.max() + 1, ys.max() + 1


def in_place(new, old, how):
    """The pack's picture as the one that takes the place of Deluxe's."""
    h, w = old.shape[:2]
    k = max(min(new.shape[1] // w, new.shape[0] // h, LARGE // max(w, h)), 1)
    k = 1 << k.bit_length() - 1                             # (its sizes stay powers of two)
    if how == 'fitted':
        (x0, y0, x1, y1), (a, b, c, e) = box_of(new), (v * k for v in box_of(old))
        behind = old[old[..., 3] < 8][:, :3].mean(0) if (old[..., 3] < 8).any() else np.zeros(3)     # (which some materials show)
        out = np.zeros((h * k, w * k, 4), np.float32)
        out[..., :3] = behind
        own = resized(new[y0:y1, x0:x1], c - a, e - b)
        out[b:e, a:c] = np.concatenate([own[..., :3] * own[..., 3:] / 255 + behind * (1 - own[..., 3:] / 255), own[..., 3:]], -1)
        return out
    out = resized(new, w * k, h * k).copy()
    if how == 'round':
        y, x = np.mgrid[0:h * k, 0:w * k] + .5
        x0, y0, x1, y1 = (v * k for v in box_of(old))
        far = np.hypot((x - (x0 + x1) / 2) / (x1 - x0), (y - (y0 + y1) / 2) / (y1 - y0))
        out[..., 3] = np.clip((.5 - far) * (x1 - x0), 0, 1) * 255
    return out


class Pack:
    """folder: any folder with such files in it or further down; None: there is no pack."""

    def __init__(self, folder=None):
        self.folder, self.files, self.known = folder, {}, {}
        for path, _, names in sorted(os.walk(folder)) if folder else ():
            for n in sorted(names, key=lambda n: (len(n), n)):      # (the shortest first: the others are "... - ALTERNATE" and so on)
                m = re.match(r'tex1_\d+x\d+_(?:m_)?([0-9a-f]{16})_(?:[0-9a-f$]+_)?\d+(?!.*_mip\d).*\.(?:png|dds)$', n, re.I)
                if m:
                    self.files.setdefault(m[1].lower(), os.path.join(path, n))

    def __contains__(self, name):
        return name in self.files and self.get(name) is not None

    def get(self, name):
        """A picture by its hash: RGBA, 0 to 255; None if the pack doesn't have it."""
        if name not in self.known:
            a = None
            if name in self.files:
                try:
                    with Image.open(self.files[name]) as im:
                        a = np.asarray(im.convert('RGBA'))
                except Exception as e:                              # (a file that isn't whole, or of a kind that can't be read)
                    print('%s: %s' % (self.files[name], e), file=sys.stderr)
            self.known[name] = a
        a = self.known[name]                                        # (kept as bytes: a pack's pictures are large)
        return None if a is None else a.astype(np.float32)

    def all(self, names):
        """Several that belong together, or None."""
        found = [self.get(n) for n in names]
        return None if any(a is None for a in found) else found

    def question(self, theme, size, corners):
        """The ? block's steps. The pictures have an eighth more on each side, which repeats their edges. corners: a picture of Deluxe's
        whose corners are cut, as all of its blocks are."""
        found, show = self.all(QUESTION[theme]), resized(np.asarray(corners, np.float32), size, size)[..., 3:]
        return found and [np.concatenate([b[..., :3], np.minimum(b[..., 3:], show)], -1)
                          for a in found for n in [len(a) // 8] for b in [resized(a[n:-n, n:-n], size, size)]]

    def into(self, name, file):
        """Puts what the pack has in the place of the pictures of one of Deluxe's files (bfres.File)."""
        for texture, (new, how) in INSTEAD.get(name, {}).items() if self.files else ():
            if texture in file.textures and new in self:
                import deluxe
                import wii
                old = file.textures[texture]
                file.textures[texture] = wii.as_texture(texture, in_place(self.get(new), np.asarray(deluxe.picture(old), np.float32), how))
        return file
