#!/usr/bin/env python3
"""Mide en el original cuánto debe solaparse la cabeza de Mario con el borde de un bloque para golpearlo.
Bloque ? en la celda (18,26): x 288..304, y 416..432. Mario pequeño en el suelo (y=480), salta recto con A."""
import subprocess, sys
ROM = "/mnt/user-data/uploads/New Super Mario Bros. (USA)/0434 - New Super Mario Bros. (USA).nds"
H = "/home/claude/tools_dl/harness"
def run(xc, face=""):
    L = ['load %s/map.state' % H, 'press RIGHT 10', 'run 120', 'press A 6', 'until 20ca8b4 18c458 3000']
    fx = int(round(xc * 4096)) & 0xFFFFFFFF
    if face: L += ['hold %s' % face, 'run 3', 'release %s' % face, 'run 12']
    # reponer a Mario quieto en el suelo en xc durante 4 fotogramas, luego saltar sin dirección
    for _ in range(4):
        L += ['poke 21b6a3c %x' % fx, 'poke 21b6a40 %x' % ((-480 * 4096) & 0xFFFFFFFF), 'run 1']
    L += ['hold A']
    for i in range(45): L += ['log /tmp/hs.txt 21b6a3c 10 1']
    open('/tmp/hs_s.txt', 'w').write('\n'.join(L) + '\n')
    import os
    if os.path.exists('/tmp/hs.txt'): os.remove('/tmp/hs.txt')
    subprocess.run([H + '/harness', ROM, '/tmp/hs_s.txt'], capture_output=True)
    s32 = lambda v: v - (1 << 32) if v & 0x80000000 else v
    R = [[int(x, 16) for x in l.split()[1:]] for l in open('/tmp/hs.txt')]
    ys = [-s32(r[1]) / 4096 for r in R]; xs = [s32(r[0]) / 4096 for r in R]
    return min(ys), xs[-1]
if __name__ == '__main__':
    for edge, base in (("derecha", 304.0), ("izquierda", 288.0)):
        for d in [-2.0, -1.5, -1.0, -0.75, -0.5, -0.25, -0.0625, 0.0, 0.0625, 0.25, 0.5, 0.75, 1.0, 1.5, 2.0]:
            xc = base + d
            pk, xe = run(xc)
            print(edge, "d=%+.4f" % d, "x_centro=%.4f" % xc, "pico y=%.3f" % pk)
