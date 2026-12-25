"""The data track of a Sega Saturn disc as an image (.bin with raw sectors, .iso, or the .cue beside them), and RNC, the packing that
Sonic R has its files in."""
import os
import re
import struct


class Disc:
    def __init__(self, path):
        if path.lower().endswith('.cue'):
            names = re.findall(r'^\s*FILE\s+"([^"]+)"', open(path, encoding='utf-8', errors='replace').read(), re.M)
            if not names:
                raise ValueError('the .cue file names no track')
            path = os.path.join(os.path.dirname(path), names[0])
        self.f = open(path, 'rb')
        head = self.f.read(16)
        raw = head[:12] == b'\0' + b'\xff' * 10 + b'\0'
        self.size, self.skip = (2352, 16 if head[15] == 1 else 24) if raw else (2048, 0)
        if self.read(0, 15) != b'SEGA SEGASATURN':
            raise ValueError('this is not the first track of a Sega Saturn disc')

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.f.close()

    def read(self, sector, size):
        n = (size + 2047) // 2048
        self.f.seek(sector * self.size)
        d = self.f.read(n * self.size)
        return b''.join(d[i * self.size + self.skip:i * self.size + self.skip + 2048] for i in range(n))[:size]

    def files(self):
        """{name with its folders: (sector, size)}"""
        found = {}

        def folder(sector, size, name):
            d, at = self.read(sector, size), 0
            while at < len(d):
                n = d[at]
                if not n:                               # (no entry goes over a sector's end)
                    at = (at // 2048 + 1) * 2048
                    continue
                r = d[at:at + n]
                at += n
                start, length = struct.unpack_from('<I', r, 2)[0], struct.unpack_from('<I', r, 10)[0]
                who = r[33:33 + r[32]]
                if who in (b'\0', b'\1'):
                    continue
                who = name + who.decode('latin1').split(';')[0]
                if r[25] & 2:
                    folder(start, length, who + '/')
                else:
                    found[who] = start, length
        root = self.read(16, 2048)
        if root[1:6] != b'CD001':
            raise ValueError('the disc has no files')
        folder(struct.unpack_from('<I', root, 158)[0], struct.unpack_from('<I', root, 166)[0], '')
        return found


def unpack(d, at=0):
    """What is packed there (RNC, method 2)."""
    if d[at:at + 4] != b'RNC\2':
        raise ValueError('packed data is not where it should be')
    size, = struct.unpack_from('>I', d, at + 4)
    p, out, have, left = at + 18, bytearray(), 0, 0

    def bit():
        nonlocal p, have, left
        if not left:
            have, left, p = d[p], 8, p + 1
        left -= 1
        return have >> left & 1

    def back():
        nonlocal p
        o = 0
        if bit():
            o = bit()
            if bit():
                o = o << 1 | bit() | 4
                if not bit():
                    o = o << 1 | bit()
            elif not o:
                o = bit() + 2
        p += 1
        return (o << 8 | d[p - 1]) + 1

    def copy(o, n):
        for _ in range(n):
            out.append(out[-o])

    bit()
    bit()
    while len(out) < size:
        while True:
            if not bit():
                out.append(d[p])
                p += 1
            elif not bit():
                n = bit() + 4
                if bit():
                    n = (n - 1 << 1) + bit()
                if n != 9:
                    copy(back(), n)
                else:
                    n = (bit() << 3 | bit() << 2 | bit() << 1 | bit()) * 4 + 12
                    out += d[p:p + n]
                    p += n
            elif not bit():
                p += 1
                copy(d[p - 1] + 1, 2)
            elif bit():
                n = d[p] + 8
                p += 1
                if n == 8:
                    bit()
                    break
                copy(back(), n)
            else:
                copy(back(), 3)
    return bytes(out)
