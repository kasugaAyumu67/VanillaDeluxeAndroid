"""ASTC pictures (LDR profile, 2D blocks) as RGBA, as the format's specification decodes them."""
import functools

import numpy as np

# How many values a number has: (bits, trits, quints)
WEIGHTS = {(0, 2): (1, 0, 0), (0, 3): (0, 1, 0), (0, 4): (2, 0, 0), (0, 5): (0, 0, 1), (0, 6): (1, 1, 0), (0, 7): (3, 0, 0),
           (1, 2): (1, 0, 1), (1, 3): (2, 1, 0), (1, 4): (4, 0, 0), (1, 5): (2, 0, 1), (1, 6): (3, 1, 0), (1, 7): (5, 0, 0)}
COLORS = [(8, 0, 0), (6, 1, 0), (5, 0, 1), (7, 0, 0), (5, 1, 0), (4, 0, 1), (6, 0, 0), (4, 1, 0), (3, 0, 1), (5, 0, 0), (3, 1, 0),
          (2, 0, 1), (4, 0, 0), (2, 1, 0), (1, 0, 1), (3, 0, 0), (1, 1, 0)]


def size(n, kind):
    bits, trit, quint = kind
    return n * bits + (-(-8 * n // 5) if trit else 0) + (-(-7 * n // 3) if quint else 0)


def trits(t):
    if t >> 2 & 7 == 7:
        c, t4, t3 = (t >> 5) << 2 | t & 3, 2, 2
    else:
        c = t & 31
        t4, t3 = (2, t >> 7) if t >> 5 & 3 == 3 else (t >> 7, t >> 5 & 3)
    if c & 3 == 3:
        return (c >> 3 & 1) << 1 | (c >> 2 & 1) & ~(c >> 3 & 1), c >> 4, 2, t3, t4
    if c >> 2 & 3 == 3:
        return c & 3, 2, 2, t3, t4
    return (c >> 1 & 1) << 1 | (c & 1) & ~(c >> 1 & 1), c >> 2 & 3, c >> 4, t3, t4


def quints(q):
    if q >> 1 & 3 == 3 and q >> 5 == 0:
        n = ~q & 1
        return 4, 4, (q & 1) << 2 | (q >> 4 & n) << 1 | q >> 3 & n
    if q >> 1 & 3 == 3:
        q2, c = 4, (q >> 3 & 3) << 3 | (~(q >> 5) & 3) << 1 | q & 1
    else:
        q2, c = q >> 5, q & 31
    return (c >> 3, 4, q2) if c & 7 == 5 else (c & 7, c >> 3, q2)


TRITS, QUINTS = [trits(i) for i in range(256)], [quints(i) for i in range(128)]


def numbers(v, n, kind):
    """n numbers out of the bits v: (trit or quint, bits) each."""
    bits, trit, quint = kind
    mask = (1 << bits) - 1
    if not trit and not quint:
        return [(0, v >> i * bits & mask) for i in range(n)]
    out = []
    group, parts, table = (5, (2, 2, 1, 2, 1), TRITS) if trit else (3, (3, 2, 2), QUINTS)
    while len(out) < n:
        low, high, at = [], 0, 0
        for p in parts:
            low.append(v & mask)
            v >>= bits
            high |= (v & (1 << p) - 1) << at
            v >>= p
            at += p
            if len(out) + len(low) == n:
                break
        out += list(zip(table[high], low))
    return out


def spread(v, bits, to):
    """v's bits again and again, up to that many."""
    r, n = 0, 0
    while n < to:
        r, n = r << bits | v, n + bits
    return r >> n - to


def pattern(text, v):
    """A number written as the specification does: 'b000b0bb0', a the lowest bit of v."""
    return functools.reduce(lambda r, c: r << 1 | (0 if c == '0' else v >> ord(c) - 97 & 1), text, 0)


COLOR_TRIT = {1: ('0', 204), 2: ('b000b0bb0', 93), 3: ('cb000cbcb', 44), 4: ('dcb000dcb', 22), 5: ('edcb000ed', 11), 6: ('fedcb000f', 5)}
COLOR_QUINT = {1: ('0', 113), 2: ('b0000bb00', 54), 3: ('cb0000cbc', 26), 4: ('dcb0000dc', 13), 5: ('edcb0000e', 6)}
WEIGHT_TRIT = {1: ('0', 50), 2: ('b000b0b', 23), 3: ('cb000cb', 11)}
WEIGHT_QUINT = {1: ('0', 28), 2: ('b0000b0', 13)}


@functools.lru_cache(None)
def color(d, v, kind):
    bits, trit, _ = kind
    if kind[1:] == (0, 0):
        return spread(v, bits, 8)
    text, c = (COLOR_TRIT if trit else COLOR_QUINT)[bits]
    a = 511 if v & 1 else 0
    t = (d * c + pattern(text, v)) ^ a
    return a & 0x80 | t >> 2


@functools.lru_cache(None)
def weight(d, v, kind):
    bits, trit, _ = kind
    if kind[1:] == (0, 0):
        t = spread(v, bits, 6)
    elif not bits:
        t = (0, 32, 63)[d] if trit else (0, 16, 32, 47, 63)[d]
    else:
        text, c = (WEIGHT_TRIT if trit else WEIGHT_QUINT)[bits]
        a = 127 if v & 1 else 0
        t = (d * c + pattern(text, v)) ^ a
        t = a & 0x20 | t >> 2
    return t + (t > 32)


@functools.lru_cache(None)
def partition(seed, count, bw, bh):
    """Which part each pixel belongs to."""
    low = 0xFFFFFFFF
    small = bw * bh < 31
    seed += (count - 1) * 1024
    p = seed
    p ^= p >> 15
    p = (p - (p << 17)) & low
    p = (p + (p << 7)) & low
    p = (p + (p << 4)) & low
    p ^= p >> 5
    p = (p + (p << 16)) & low
    p ^= p >> 7
    p ^= p >> 3
    p = (p ^ p << 6) & low
    p ^= p >> 17
    s = [(p >> 4 * i & 15) ** 2 for i in range(8)]
    a, b = (4 if seed & 2 else 5), (6 if count == 3 else 5)
    odd, even = (a, b) if seed & 1 else (b, a)
    s = [v >> (even if i & 1 else odd) for i, v in enumerate(s)]
    out = np.zeros((bh, bw), np.int64)
    for y in range(bh):
        for x in range(bw):
            u, v = (x * 2, y * 2) if small else (x, y)
            w = [(s[2 * i] * u + s[2 * i + 1] * v + (p >> 14 - 4 * i)) & 63 for i in range(4)]
            w[count:] = [0] * (4 - count)
            out[y, x] = max(range(4), key=lambda i: (w[i], -i))
    return out


@functools.lru_cache(None)
def infill(w, h, bw, bh):
    """For each pixel the four weights of the grid it is between, and how much of each."""
    at, much = np.zeros((bh, bw, 4), np.int64), np.zeros((bh, bw, 4), np.int64)
    ds, dt = (1024 + bw // 2) // (bw - 1), (1024 + bh // 2) // (bh - 1)
    for t in range(bh):
        for s in range(bw):
            gs, gt = (ds * s * (w - 1) + 32) >> 6, (dt * t * (h - 1) + 32) >> 6
            v, fs, ft = (gs >> 4) + (gt >> 4) * w, gs & 15, gt & 15
            w11 = (fs * ft + 8) >> 4
            at[t, s] = v, v + 1, v + w, v + w + 1
            much[t, s] = 16 - fs - ft + w11, fs - w11, ft - w11, w11
    return np.where(much > 0, at, 0), much


def signed(a, b):
    b = b >> 1 | a & 0x80
    a = a >> 1 & 0x3F
    return (a - 64 if a & 32 else a), b


def ends(mode, v):
    """The two colors of a part."""
    def blue(r, g, b, a):
        return (r + b) >> 1, (g + b) >> 1, b, a

    def held(c):
        return tuple(min(max(x, 0), 255) for x in c)

    if mode == 0:
        return (v[0],) * 3 + (255,), (v[1],) * 3 + (255,)
    if mode == 1:
        a = v[0] >> 2 | v[1] & 0xC0
        return (a,) * 3 + (255,), (min(a + (v[1] & 63), 255),) * 3 + (255,)
    if mode == 4:
        return (v[0],) * 3 + (v[2],), (v[1],) * 3 + (v[3],)
    if mode == 5:
        d, a = signed(v[1], v[0])
        e, b = signed(v[3], v[2])
        return held((a, a, a, b)), held((a + d,) * 3 + (b + e,))
    if mode in (6, 10):
        alpha = (v[4], v[5]) if mode == 10 else (255, 255)
        return tuple(x * v[3] >> 8 for x in v[:3]) + alpha[:1], tuple(v[:3]) + alpha[1:]
    if mode in (8, 12):
        a, b = (v[0], v[2], v[4]), (v[1], v[3], v[5])
        alpha = (v[6], v[7]) if mode == 12 else (255, 255)
        return (a + alpha[:1], b + alpha[1:]) if sum(b) >= sum(a) else (blue(*b, alpha[1]), blue(*a, alpha[0]))
    if mode in (9, 13):
        p = [signed(v[i + 1], v[i]) for i in range(0, len(v), 2)]
        a, d = [b for _, b in p], [o for o, _ in p]
        if mode == 9:
            a, d = a + [255], d + [0]
        c = [x + y for x, y in zip(a, d)]
        return (held(a), held(c)) if sum(d[:3]) >= 0 else (held(blue(*c)), held(blue(*a)))
    raise ValueError('a color mode for HDR (%d)' % mode)


def grid(b):
    """The size of the grid of weights, their kind, whether there are two for each place."""
    a, dual, high = b >> 5 & 3, b >> 10 & 1, b >> 9 & 1
    if b & 3:
        r, c = b >> 4 & 1 | (b & 3) << 1, b >> 7 & 3
        w, h = ((c + 4, a + 2), (c + 8, a + 2), (a + 2, c + 8), (a + 2, (c & 1) + 6) if c < 2 else ((c & 1) + 2, a + 2))[b >> 2 & 3]
    else:
        r = b >> 4 & 1 | (b >> 2 & 3) << 1
        kind = b >> 7 & 3
        if kind == 2:
            w, h, dual, high = a + 6, (b >> 9 & 3) + 6, 0, 0
        else:
            w, h = ((12, a + 2), (a + 2, 12), None, ((6, 10), (10, 6), (0, 0), (0, 0))[a])[kind]
    if r < 2 or not w:
        raise ValueError('a reserved block mode')
    return w, h, WEIGHTS[high, r], dual


BACKWARD = bytes(int('{:08b}'.format(i)[::-1], 2) for i in range(256))


def block(d, bw, bh):
    b = int.from_bytes(d, 'little')
    if b & 0x1FF == 0x1FC:
        return np.broadcast_to(np.frombuffer(d, '<u2', 4, 8) >> 8, (bh, bw, 4))
    w, h, kind, dual = grid(b & 0x7FF)
    n = w * h * (1 + dual)
    top = 128 - size(n, kind)
    weights = [weight(*x, kind) for x in numbers(int.from_bytes(d.translate(BACKWARD), 'big') & (1 << 128 - top) - 1, n, kind)]
    count = (b >> 11 & 3) + 1
    if count == 1:
        modes, start = [b >> 13 & 15], 17
    else:
        start, cem = 29, b >> 23 & 63
        if cem & 3 == 0:
            modes = [cem >> 2] * count
        else:
            top -= 3 * count - 4
            cem |= (b >> top & (1 << 3 * count - 4) - 1) << 6
            modes = [((cem & 3) - 1 + (cem >> 2 + i & 1)) << 2 | cem >> 2 + count + 2 * i & 3 for i in range(count)]
    if dual:
        top -= 2
        second = b >> top & 3
    many = [((m >> 2) + 1) * 2 for m in modes]
    for c in COLORS:
        if size(sum(many), c) <= top - start:
            break
    else:
        raise ValueError('no room for the colors')
    values = [color(*x, c) for x in numbers(b >> start & (1 << size(sum(many), c)) - 1, sum(many), c)]
    pairs, at = [], 0
    for m, k in zip(modes, many):
        pairs.append(ends(m, values[at:at + k]))
        at += k
    where, much = infill(w, h, bw, bh)
    g = np.array(weights, np.int64).reshape(-1, 1 + dual)
    t = np.repeat(((g[where, 0] * much).sum(-1) + 8 >> 4)[..., None], 4, 2)
    if dual:
        t[..., second] = (g[where, 1] * much).sum(-1) + 8 >> 4
    e = np.array(pairs, np.int64)
    part = partition(b >> 13 & 0x3FF, count, bw, bh) if count > 1 else np.zeros((bh, bw), np.int64)
    a, z = e[part, 0] * 257, e[part, 1] * 257
    return (a * (64 - t) + z * t + 32 >> 6) >> 8


def decode(d, width, height, bw=4, bh=4):
    """The blocks of a picture, in rows, as an array of height x width x 4."""
    across, down = -(-width // bw), -(-height // bh)
    out, known = np.zeros((down * bh, across * bw, 4), np.uint8), {}
    for y in range(down):
        for x in range(across):
            at = (y * across + x) * 16
            k = d[at:at + 16]
            if k not in known:
                known[k] = block(k, bw, bh)
            out[y * bh:y * bh + bh, x * bw:x * bw + bw] = known[k]
    return out[:height, :width]
