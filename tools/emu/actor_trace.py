#!/usr/bin/env python3
"""Traza de un actor del juego ORIGINAL (melonDS): posición fx32 fotograma a fotograma.

Carga la zona (copia temporal de la ROM con la FAT del 1-1 apuntando a ella), acerca a Mario
hasta DIST px a la izquierda del actor para que aparezca, lo congela ahí (poke cada fotograma)
y busca en la RAM pares (x, -y) fx32 cerca de la posición del sprite. Luego vuelca esas
direcciones cada fotograma.

Uso: actor_trace.py ROM HARNESS MAP_STATE ZONA INDICE_SPRITE [FOTOGRAMAS] [DIST]
Salida (stdout): por candidato, una línea por fotograma "f x y" en píxeles (y hacia abajo).
"""
import os, struct, subprocess, sys, tempfile
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from ndsrom import Rom, lz

MARIO = 0x21B6A3C
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from visible_test import make_rom  # noqa: E402


def sprite(r, zone, idx):
    d = r.get('/course/%s.bin' % zone)
    if d[:1] == b'\x10':
        d = lz(d)
    o = struct.unpack_from('<I', d, 6 * 8)[0]
    t, x, y = struct.unpack_from('<HHH', d, o + idx * 12)
    return t, x, y, d[o + idx * 12 + 6:o + idx * 12 + 12]


def approach(px, py, dist):
    lines = ['load %s', 'press RIGHT 10', 'run 120', 'press A 6', 'run 420']
    y = int(-py * 4096) & 0xFFFFFFFF
    for i in range(60):
        x = int((px - dist - 320 + min(i, 40) * 8) * 4096) & 0xFFFFFFFF
        lines += ['poke %x %x' % (MARIO, x), 'poke %x %x' % (MARIO + 4, y), 'run 1']
    return lines, y, int((px - dist) * 4096) & 0xFFFFFFFF


def run(harness, rom, lines, cwd):
    tmp = tempfile.mkdtemp()
    s = os.path.join(tmp, 's.txt')
    open(s, 'w').write('\n'.join(lines) + '\n')
    p = subprocess.run([harness, rom, s], cwd=cwd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
                       timeout=900, text=True)
    return p.stderr.splitlines()


def main():
    rom_path, harness, map_state, zone, idx = sys.argv[1:6]
    frames = int(sys.argv[6]) if len(sys.argv) > 6 else 240
    dist = float(sys.argv[7]) if len(sys.argv) > 7 else 120
    idx = int(idx)
    cwd = os.path.dirname(os.path.dirname(os.path.abspath(map_state)))
    r = Rom(rom_path)
    t, sx, sy, data = sprite(r, zone, idx)
    print('# sprite %d en %s (%d,%d) datos %s' % (t, zone, sx, sy, data.hex()))
    tmp = tempfile.mkdtemp()
    rom = os.path.join(tmp, 'z.nds')
    make_rom(r, zone, None, rom)
    px, py = sx * 16, sy * 16 + 16
    lines, my, mx = approach(px, py, dist)
    lines[0] = lines[0] % map_state
    dump = os.path.join(tmp, 'd')
    run(harness, rom, lines + ['dump %s 2000000 4194304' % dump], cwd)
    ram = open(dump, 'rb').read()
    cand = []
    for a in range(0x100000, 0x3F0000, 4):
        x, y = struct.unpack_from('<ii', ram, a)
        if abs(x / 4096 - px) < 64 and abs(-y / 4096 - sy * 16) < 64 and a != (MARIO & 0x3FFFFF):
            cand.append(a)
    print('# candidatos', ' '.join('%x' % (0x2000000 + a) for a in cand[:24]))
    cand = cand[:24]
    body = []
    for f in range(frames):
        body += ['poke %x %x' % (MARIO, mx), 'poke %x %x' % (MARIO + 4, my), 'run 1']
        for a in cand:
            body += ['peek %x 4' % (0x2000000 + a), 'peek %x 4' % (0x2000004 + a)]
    w = [int(l.strip(), 16) for l in run(harness, rom, lines + body, cwd) if len(l.strip()) == 8]
    out = [struct.pack('<II', w[j], w[j + 1]).hex() for j in range(0, len(w) - 1, 2)]  # peek da palabras de 32 bits
    n = len(cand)
    for k, a in enumerate(cand):
        print('## %x' % (0x2000000 + a))
        prev = None
        for f in range(len(out) // n):
            x, y = struct.unpack('<ii', bytes.fromhex(out[f * n + k]))
            v = (x / 4096, -y / 4096)
            if v != prev:
                print(f, '%.4f %.4f' % v)
            prev = v


if __name__ == '__main__':
    main()
