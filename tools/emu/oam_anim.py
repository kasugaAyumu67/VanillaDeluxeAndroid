#!/usr/bin/env python3
"""Animación OAM de un actor 2D del original: por fotograma, piezas (dx, dy, w, h, tile del NCG,
volteos, paleta) relativas a la posición del actor. Para sprites 2D que el juego compone con
varias entradas OAM y sube el NCG entero a VRAM (límite 1D de 128 bytes).

Uso: oam_anim.py ROM HARNESS MAP_STATE ZONA INDICE NCG DIR_ACTOR FOTOGRAMAS [DIST]
  DIR_ACTOR: dirección (hex) del x fx32 del actor (de actor_trace.py).
"""
import os, struct, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, '..'))
from ndsrom import Rom, lz
from actor_trace import approach, sprite, MARIO
from visible_test import make_rom

SZ = {(0, 0): (8, 8), (0, 1): (16, 16), (0, 2): (32, 32), (0, 3): (64, 64), (1, 0): (16, 8), (1, 1): (32, 8),
      (1, 2): (32, 16), (1, 3): (64, 32), (2, 0): (8, 16), (2, 1): (8, 32), (2, 2): (16, 32), (2, 3): (32, 64)}
CAM = 0x2085AB4


def main():
    rom_path, harness, map_state, zone, idx, ncg, addr, frames = sys.argv[1:9]
    dist = float(sys.argv[9]) if len(sys.argv) > 9 else 80
    idx, frames, addr = int(idx), int(frames), int(addr, 16)
    r = Rom(rom_path)
    g = lz(r.get(ncg))
    t, sx, sy, _ = sprite(r, zone, idx)
    tmp = tempfile.mkdtemp(); rom = tmp + '/z.nds'; make_rom(r, zone, None, rom)
    lines, my, mx = approach(sx * 16, sy * 16 + 16, dist)
    lines[0] = lines[0] % map_state
    for f in range(frames):
        lines += ['poke %x %x' % (MARIO, mx), 'poke %x %x' % (MARIO + 4, my), 'run 1',
                  'dump %s/f%d' % (tmp, f), 'peek %x 8' % addr, 'peek %x 8' % CAM]
    open(tmp + '/s.txt', 'w').write('\n'.join(lines) + '\n')
    p = subprocess.run([harness, rom, tmp + '/s.txt'], cwd=os.path.dirname(os.path.dirname(map_state)),
                       stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    pk = [l.strip() for l in p.stderr.splitlines() if len(l.strip()) == 16]
    base = None
    for f in range(frames):
        ax, ay = struct.unpack('<ii', bytes.fromhex(pk[2 * f]))
        cx, cy = struct.unpack('<ii', bytes.fromhex(pk[2 * f + 1]))
        ax, ay, cx, cy = ax / 4096, -ay / 4096, cx / 4096, -cy / 4096
        o = open('%s/f%d_oam.bin' % (tmp, f), 'rb').read()[:1024]
        v = open('%s/f%d_aobj.bin' % (tmp, f), 'rb').read()
        parts = []
        for i in range(128):
            a0, a1, a2 = struct.unpack_from('<HHH', o, i * 8)
            if (a0 >> 8) & 3 == 2 or not (a0 >> 13) & 1:
                continue
            ti = a2 & 1023
            blk = v[ti * 128:ti * 128 + 64]
            if base is None:
                k = g.find(blk) if any(blk) else -1
                if k < 0 or k % 64:
                    continue
                base = ti * 2 - k // 64
            nt = ti * 2 - base
            if nt < 0 or nt * 64 + 64 > len(g) or v[ti * 128:ti * 128 + 64] != g[nt * 64:nt * 64 + 64]:
                continue
            y = a0 & 255; x = a1 & 511
            x = x - 512 if x >= 256 else x
            y = y - 256 if y >= 192 else y
            w, h = SZ[(a0 >> 14, a1 >> 14)]
            parts.append((round(x - (ax - cx)), y, w, h, nt, (a1 >> 12) & 1, (a1 >> 13) & 1, a2 >> 12))
        print(f, 'actor %.3f %.3f cam %.3f %.3f' % (ax, ay, cx, cy), parts)


if __name__ == '__main__':
    main()
