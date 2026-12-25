#!/usr/bin/env python3
"""Objetos del fondo (bgdat) cerca de una casilla: python3 tools/objs.py B04_1 76 25 [radio]"""
import os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ndsrom import Rom
from rom import ROM
z, cx, cy = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
rr = int(sys.argv[4]) if len(sys.argv) > 4 else 4
r = Rom(ROM)
d = r.get('/course/%s_bgdat.bin' % z)
if d[:4] == b'LZ77' or d[:1] == b'\x10':
    from ndsrom import lz
    d = lz(d[4:] if d[:4] == b'LZ77' else d)
for i in range(0, len(d) - 9, 10):
    t, x, y, w, h = struct.unpack_from('<5H', d, i)
    if t == 0xFFFF:
        break
    if x + w >= cx - rr and x <= cx + rr and y + h >= cy - rr and y <= cy + rr:
        print('ts%d obj%d (%d,%d) %dx%d' % ((t >> 12) & 3, t & 0xFFF, x, y, w, h))
