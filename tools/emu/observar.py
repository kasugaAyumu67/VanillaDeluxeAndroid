#!/usr/bin/env python3
"""Observa actores en el ORIGINAL con Mario quieto en un punto (sin tocar nada) y resume su vida.

  python3 tools/emu/observar.py ZONA X Y FOTOGRAMAS [clase,clase…]
  (X, Y en píxeles del nivel; Y negativo = por encima del nivel). Clases = objectID del juego
  (sprite -> objectID: tabla Stage::objectIDTable 0x020C22B8 en la RAM).

Salida: por objeto (uid) de esas clases: fotograma en que aparece y desaparece, posición inicial y
final, velocidad media; y la lista de fotogramas de aparición por clase (para periodos de disparo).
Fotogramas crudos en /tmp/obs/<zona>.txt ("O f uid clase ajustes x y").
"""
import os, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..'))
sys.path.insert(0, HERE)
from ndsrom import Rom
from visible_test import make_rom
ROM = os.environ.get('FIXTURE', '/mnt/user-data/uploads/0434_-_New_Super_Mario_Bros___USA_.nds')
H = os.environ.get('HARNESS_DIR', '/home/claude/tools_dl/harness')
MARIO = 0x21B6A3C


def main():
    zone, x, y, frames = sys.argv[1], float(sys.argv[2]), float(sys.argv[3]), int(sys.argv[4])
    want = set(int(c) for c in sys.argv[5].split(',')) if len(sys.argv) > 5 else None
    tmp = tempfile.mkdtemp()
    rom = os.path.join(tmp, 'z.nds')
    make_rom(Rom(ROM), zone, None, rom)
    L = ['load %s/map.state' % H, 'press RIGHT 10', 'run 120', 'press A 6', 'run 420']
    # DESDE=x0: antes de quedarse quieto, Mario va de x0 a x a 3 px/f (sin registrar), para que la
    # cámara avance y el juego cree los sprites del camino (el original los crea al desplazarse).
    if os.environ.get('DESDE'):
        x0 = float(os.environ['DESDE'])
        y0 = float(os.environ.get('DESDE_Y', y))  # altura del recorrido (por encima del terreno)
        while abs(x0 - x) > 3:
            x0 += 3 if x > x0 else -3
            L += ['poke %x %x' % (MARIO, int(x0 * 4096) & 0xFFFFFFFF), 'poke %x %x' % (MARIO + 4, int(-y0 * 4096) & 0xFFFFFFFF), 'run 1']
    for f in range(frames):
        L += ['poke %x %x' % (MARIO, int(x * 4096) & 0xFFFFFFFF), 'poke %x %x' % (MARIO + 4, int(-y * 4096) & 0xFFFFFFFF), 'run 1', 'objs']
    open(tmp + '/s.txt', 'w').write('\n'.join(L) + '\n')
    raw = subprocess.run([H + '/harness', rom, tmp + '/s.txt'], capture_output=True, text=True).stderr.splitlines()
    rows = [l.split() for l in raw if l.startswith('O ')]
    if not rows:
        print('sin objetos')
        return
    f0 = int(rows[0][1])
    os.makedirs('/tmp/obs', exist_ok=True)
    open('/tmp/obs/%s.txt' % zone, 'w').write('\n'.join(' '.join(['O', str(int(r[1]) - f0)] + r[2:]) for r in rows) + '\n')
    life = {}
    for r in rows:
        f, uid, cls = int(r[1]) - f0, r[2], int(r[3])
        if want and cls not in want:
            continue
        px, py = float(r[5]), float(r[6])
        e = life.setdefault(uid, [cls, f, f, px, py, px, py, r[4]])
        e[2], e[5], e[6] = f, px, py
    spawns = {}
    for uid, (cls, a, b, x0, y0, x1, y1, st) in sorted(life.items(), key=lambda kv: kv[1][1]):
        n = max(1, b - a)
        print('clase %3d uid %s ajustes %s f %4d-%4d  (%.1f,%.1f)->(%.1f,%.1f)  v (%.3f,%.3f)' % (cls, uid, st, a, b, x0, y0, x1, y1, (x1 - x0) / n, (y1 - y0) / n))
        spawns.setdefault(cls, []).append(a)
    for cls, fs in spawns.items():
        gaps = [b - a for a, b in zip(fs, fs[1:])]
        print('clase %d: apariciones %s  intervalos %s' % (cls, fs[:12], gaps[:12]))


if __name__ == '__main__':
    main()
