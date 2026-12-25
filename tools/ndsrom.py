"""Lectura mínima de la ROM de NDS: sistema de archivos, LZ77/LZ11, BLZ y overlays (sin dependencias)."""
import struct


class Rom:
    def __init__(self, path):
        self.d = open(path, 'rb').read()
        d = self.d
        self.fnt_off, self.fnt_sz, self.fat_off, self.fat_sz = struct.unpack_from('<IIII', d, 0x40)
        self.files = {}
        self._walk(0xF000, '/')

    def _walk(self, did, path):
        d = self.d
        sub, first, _ = struct.unpack_from('<IHH', d, self.fnt_off + (did & 0xFFF) * 8)
        p = self.fnt_off + sub
        fid = first
        while True:
            ln = d[p]; p += 1
            if ln == 0:
                break
            name = d[p:p + (ln & 0x7F)].decode('latin1'); p += ln & 0x7F
            if ln & 0x80:
                sd = struct.unpack_from('<H', d, p)[0]; p += 2
                self._walk(sd, path + name + '/')
            else:
                self.files[path + name] = fid
                fid += 1

    def file_by_id(self, fid):
        s, e = struct.unpack_from('<II', self.d, self.fat_off + fid * 8)
        return self.d[s:e]

    def get(self, path):
        return self.file_by_id(self.files[path])

    def overlays9(self):
        off, sz = struct.unpack_from('<II', self.d, 0x50)
        res = []
        for k in range(sz // 32):
            ov = struct.unpack_from('<8I', self.d, off + k * 32)
            data = self.file_by_id(ov[6])
            if ov[7] & 0x01000000:
                data = blz(data)
            res.append({'id': ov[0], 'ram': ov[1], 'size': ov[2], 'data': data})
        return res


def lz(d):
    t = d[0]
    n = struct.unpack_from('<I', d, 0)[0] >> 8
    o = bytearray(); p = 4
    while len(o) < n:
        f = d[p]; p += 1
        for b in range(8):
            if len(o) >= n:
                break
            if f & (0x80 >> b):
                if t == 0x10:
                    x = (d[p] << 8) | d[p + 1]; p += 2; ln = (x >> 12) + 3; ds = (x & 0xFFF) + 1
                else:
                    a = d[p] >> 4
                    if a == 0:
                        ln = (((d[p] & 15) << 4) | (d[p + 1] >> 4)) + 0x11; ds = (((d[p + 1] & 15) << 8) | d[p + 2]) + 1; p += 3
                    elif a == 1:
                        ln = (((d[p] & 15) << 12) | (d[p + 1] << 4) | (d[p + 2] >> 4)) + 0x111; ds = (((d[p + 2] & 15) << 8) | d[p + 3]) + 1; p += 4
                    else:
                        ln = a + 1; ds = (((d[p] & 15) << 8) | d[p + 1]) + 1; p += 2
                for _ in range(ln):
                    o.append(o[-ds])
            else:
                o.append(d[p]); p += 1
    return bytes(o)


def blz(d):
    """Compresión 'hacia atrás' de los overlays/ARM9."""
    d = bytearray(d)
    hdr_end = struct.unpack_from('<I', d, len(d) - 8)[0]
    extra = struct.unpack_from('<I', d, len(d) - 4)[0]
    enc_len = hdr_end & 0xFFFFFF
    hdr_len = hdr_end >> 24
    out = bytearray(d) + bytearray(extra)
    src = len(d) - hdr_len
    dst = len(out)
    stop = len(d) - enc_len
    while src > stop:
        src -= 1
        flags = d[src]
        for _ in range(8):
            if src <= stop:
                break
            if flags & 0x80:
                src -= 2
                v = d[src] | (d[src + 1] << 8)
                ln = (v >> 12) + 3
                disp = (v & 0xFFF) + 3
                for _ in range(ln):
                    dst -= 1
                    out[dst] = out[dst + disp]
            else:
                src -= 1
                dst -= 1
                out[dst] = d[src]
            flags = (flags << 1) & 0xFF
    return bytes(out)
