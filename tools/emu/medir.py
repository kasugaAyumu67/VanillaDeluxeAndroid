#!/usr/bin/env python3
"""Mide un sprite en el juego ORIGINAL y resume su movimiento en pocas líneas.

  python3 tools/emu/medir.py TIPO [ZONA] [N] [FOTOGRAMAS] [DIST]
Busca la N-ésima aparición del sprite (en ZONA si se da, si no la primera del juego), lo traza con
actor_trace.py (melonDS, Mario quieto a DIST px a la izquierda) y, por cada dirección de RAM que se
mueve, imprime: recorrido en X e Y, velocidades distintas (px/f) y cambios de sentido (fotogramas),
que es lo que hace falta para fijar velocidad, distancia y periodo en el port.
"""
import collections, os, struct, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..'))
from ndsrom import Rom, lz

ROM = os.environ.get('FIXTURE', '/mnt/user-data/uploads/0434_-_New_Super_Mario_Bros___USA_.nds')
H = os.environ.get('HARNESS_DIR', '/home/claude/tools_dl/harness')


def find(r, t, zone, n):
    zones = [zone] if zone else sorted(p[8:-4] for p in r.files if p.startswith('/course/') and p.endswith('.bin') and '_bgdat' not in p and len(p) == 17)
    k = 0
    for z in zones:
        d = r.get('/course/%s.bin' % z)
        if d[:1] == b'\x10':
            d = lz(d)
        o, sz = struct.unpack_from('<II', d, 6 * 8)
        for i in range(sz // 12):
            tt, x, y = struct.unpack_from('<HHH', d, o + i * 12)
            if tt == 0xFFFF:
                break
            if tt == t:
                if k == n:
                    return z, i
                k += 1
    return None, None


def main():
    a = sys.argv[1:]
    t = int(a[0])
    zone = a[1] if len(a) > 1 and a[1] != '-' else None
    n = int(a[2]) if len(a) > 2 else 0
    frames = a[3] if len(a) > 3 else '300'
    dist = a[4] if len(a) > 4 else '120'
    z, i = find(Rom(ROM), t, zone, n)
    if z is None:
        sys.exit('no encontrado')
    out = subprocess.run([sys.executable, os.path.join(HERE, 'actor_trace.py'), ROM, H + '/harness', H + '/map.state',
                          z, str(i), frames, dist], capture_output=True, text=True).stdout
    print('\n'.join(l for l in out.splitlines() if l.startswith('# sprite')))
    tracks = collections.OrderedDict()
    cur = None
    for l in out.splitlines():
        if l.startswith('## '):
            cur = l[3:]
            tracks[cur] = []
        elif cur and l and l[0].isdigit():
            f, x, y = l.split()
            tracks[cur].append((int(f), float(x), float(y)))
    shown = 0
    for addr, pts in tracks.items():
        if len(pts) < 3:
            continue
        xs = [p[1] for p in pts]; ys = [p[2] for p in pts]
        vx = collections.Counter(round(pts[j + 1][1] - pts[j][1], 4) for j in range(len(pts) - 1) if pts[j + 1][0] == pts[j][0] + 1)
        vy = collections.Counter(round(pts[j + 1][2] - pts[j][2], 4) for j in range(len(pts) - 1) if pts[j + 1][0] == pts[j][0] + 1)
        flips = []
        for j in range(1, len(pts) - 1):
            for k in (1, 2):
                if (pts[j][k] - pts[j - 1][k]) * (pts[j + 1][k] - pts[j][k]) < 0:
                    flips.append('%s%d' % ('xy'[k - 1], pts[j][0]))
        print('%s x %.1f..%.1f y %.1f..%.1f  vx %s  vy %s  giros %s' % (
            addr, min(xs), max(xs), min(ys), max(ys), dict(vx.most_common(3)), dict(vy.most_common(3)), ' '.join(flips[:8])))
        shown += 1
        if shown >= 4:
            break


if __name__ == '__main__':
    main()
