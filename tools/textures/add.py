"""Another pack's pictures added to a pack (those that it doesn't have yet).

    python tools/textures/add.py PACK.nsmbhd OTHER.nsmbhd RESULT.nsmbhd

So more of the game can be enlarged later without doing all of it again: collect.py --seen only takes what is in the dumps,
not the ROM's 3D textures too. The file is described in pc/render/hdtex.cpp.
"""
import os
import struct
import sys

import zstandard


def read(path):
    """The pack's file and its index: (key, kind, class, w, h, numbers) -> {colors: (offset, size)}."""
    f = open(path, 'rb')
    head = f.read(24)
    if head[:8] != b'NSMBHD01':
        sys.exit(path + ' is not a texture pack')
    at, size = struct.unpack_from('<QQ', head, 8)
    f.seek(at)
    d = zstandard.ZstdDecompressor().decompress(f.read(size))
    items, p = {}, 4
    for _ in range(struct.unpack_from('<I', d)[0]):
        key, kind, cls, w, h, n, variants = struct.unpack_from('<QBBHHHH', d, p)
        p += 18
        numbers = d[p:p + 2 * n]
        p += 2 * n
        found = items.setdefault((key, kind, cls, w, h, numbers), {})
        for _ in range(variants):
            found[d[p:p + 2 * n]] = struct.unpack_from('<QI', d, p + 2 * n)
            p += 2 * n + 12
    return f, at, items


def main():
    first, second, target = sys.argv[1:4]
    f, end, items = read(first)
    g, _, more = read(second)
    added = 0
    with open(target + '.part', 'wb') as o:
        f.seek(0)
        left = end
        while left:
            part = f.read(min(left, 1 << 24))
            o.write(part)
            left -= len(part)
        places = {}
        have = {(k[0], k[1]): k for k in items}
        for key, variants in more.items():
            own = items.setdefault(have.get(key[:2], key), {})
            for colors, (at, size) in variants.items():
                if colors in own:
                    continue
                if at not in places:
                    g.seek(at)
                    places[at] = o.tell(), size
                    o.write(g.read(size))
                own[colors] = places[at]
                added += 1
        index = bytearray(struct.pack('<I', len(items)))
        for (key, kind, cls, w, h, numbers), variants in items.items():
            index += struct.pack('<QBBHHHH', key, kind, cls, w, h, len(numbers) // 2, len(variants)) + numbers
            for colors, (at, size) in variants.items():
                index += colors + struct.pack('<QI', at, size)
        index = zstandard.ZstdCompressor(level=12).compress(bytes(index))
        at = o.tell()
        o.write(index)
        o.seek(8)
        o.write(struct.pack('<QQ', at, len(index)))
    os.replace(target + '.part', target)
    print('%d pictures, %d colorings added, %.0f MB' % (len(items), added, os.path.getsize(target) / 1e6))


if __name__ == '__main__':
    main()
