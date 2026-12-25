#!/usr/bin/env python3
"""Recorre una zona con Mario desplazándose solo (posición forzada, por encima del suelo) en el juego
ORIGINAL (melonDS) y en el PORT, y guarda los actores cada 2 fotogramas:
  python3 tools/emu/trazar.py A02_1 [vx=2] [alto=96]  ->  /tmp/traza/<zona>_orig.txt y _port.txt
Original: "O f uid clase ajustes x y" (comando objs del arnés). Port: "P f tipo cx cy x y".
Luego: python3 tools/emu/comparar.py A02_1
"""
import json, os, struct, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, os.path.join(HERE, '..'))
sys.path.insert(0, HERE)
from ndsrom import Rom
from visible_test import make_rom
ROM = os.environ.get('FIXTURE', '/mnt/user-data/uploads/0434_-_New_Super_Mario_Bros___USA_.nds')
H = os.environ.get('HARNESS_DIR', '/home/claude/tools_dl/harness')
GODOT = os.environ.get('GODOT', '/home/claude/guardado/godot/Godot_v4.7.2-stable_linux.x86_64')
MARIO = 0x21B6A3C
CAM = 0x2085AB4  # borde izquierdo de la cámara (fx32), ver oam_anim.py
OUT = '/tmp/traza'


def main():
    zone = sys.argv[1]
    vx = float(sys.argv[2]) if len(sys.argv) > 2 else 2.0
    alto = float(sys.argv[3]) if len(sys.argv) > 3 else 96.0
    os.makedirs(OUT, exist_ok=True)
    z = next(x for x in json.load(open('/tmp/inv/zones.json')) if x['zone'] == zone)
    xs = [s['x'] * 16 for s in z['sprites']] or [512]
    # Entrada principal aproximada: la del port (la misma de la ROM), leída de la primera línea "f 30" del port.
    lv, area = zone.split('_')
    env = dict(os.environ, FIXTURE=ROM, LEVEL=lv, AREA=area, FRAMES='31')
    out = subprocess.run([GODOT, '--headless', '--path', ROOT, '--fixed-fps', '60', 'res://port_tests/plat_check.tscn'],
                         env=env, capture_output=True, text=True).stdout
    st = [l for l in out.splitlines() if l.startswith('f ')]
    x0, y0 = (float(v) for v in st[0].split('pos (')[1].split(')')[0].split(', ')) if st else (64.0, 400.0)
    y = float(os.environ.get("SWEEP_Y", "-48"))  # por encima del nivel: Mario no toca bloques ni enemigos (antes y0 - alto)
    frames = int((max(xs) + 256 - x0) / vx)
    # ORIGINAL
    tmp = tempfile.mkdtemp()
    rom = os.path.join(tmp, 'z.nds')
    make_rom(Rom(ROM), zone, None, rom)
    L = ['load %s/map.state' % H, 'press RIGHT 10', 'run 120', 'press A 6', 'run 420']
    L.append('peekt T 20ca8b4')  # reloj del nivel al empezar (el port arranca su recorrido en el mismo valor)
    yy = int(-y * 4096) & 0xFFFFFFFF
    for f in range(frames):
        L += ['poke %x %x' % (MARIO, int((x0 + vx * f) * 4096) & 0xFFFFFFFF), 'poke %x %x' % (MARIO + 4, yy), 'run 1']
        if f % 2 == 0:
            L.append('objs')
        if f % 2 == 0:
            L.append('peek %x 4' % CAM)
        L.append('peekt B 2088b9c')  # bgmVariables[2]: golpe de la música (saltito de los Goombas)
    s = os.path.join(tmp, 's.txt')
    open(s, 'w').write('\n'.join(L) + '\n')
    p = subprocess.run([H + '/harness', rom, s], capture_output=True, text=True)
    raw = p.stderr.splitlines()
    t0 = next((int(l.split()[2], 16) / 4096 for l in raw if l.startswith('T ')), None)
    lines = [l for l in raw if l.startswith('O ')]
    beats = [l for l in raw if l.startswith('B ') and not l.endswith('00000000') and not l.endswith('ffffffff')]
    cams = []
    f_now = 0
    for l in raw:
        if l.startswith('O '):
            f_now = int(l.split()[1])
        elif len(l.strip()) == 8:
            v = int(l.strip(), 16)
            cams.append('C %d %.1f' % (f_now, (v - (1 << 32) if v & 0x80000000 else v) / 4096))
    f0 = int(lines[0].split()[1]) if lines else 0
    open('%s/%s_orig.txt' % (OUT, zone), 'w').write('\n'.join(
        'O %d %s' % ((int(l.split()[1]) - f0), ' '.join(l.split()[2:])) for l in lines) + '\n' +
        '\n'.join('C %d %s' % (int(c.split()[1]) - f0, c.split()[2]) for c in cams) + '\n' +
        ''.join('B %d\n' % (int(b.split()[1]) - f0) for b in beats))
    # PORT
    camf = '%s/%s_cam.txt' % (OUT, zone)
    open(camf, 'w').write('\n'.join(c.split()[2] for c in cams) + '\n')  # cámara del original cada 2 f
    env.update(FRAMES=str(frames + 32 + 600), SWEEP='%f,%f,%f' % (x0, y, vx), SWEEP_CAM=camf, SWEEP_T=('%f' % t0) if t0 else '')
    out = subprocess.run([GODOT, '--headless', '--path', ROOT, '--fixed-fps', '60', 'res://port_tests/plat_check.tscn'],
                         env=env, capture_output=True, text=True, timeout=int(os.environ.get('TIMEOUT', '240'))).stdout
    open('%s/%s_port.txt' % (OUT, zone), 'w').write('\n'.join(l for l in out.splitlines() if l.startswith(('P ', 'C ', 'B ', 'S0 '))) + '\n')
    print('%s: %d fotogramas, port %d líneas, original %d líneas, T %s' % (zone, frames, out.count('\nP '), len(lines), t0))


if __name__ == '__main__':
    main()
