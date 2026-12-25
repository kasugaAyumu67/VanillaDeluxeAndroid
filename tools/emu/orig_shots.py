#!/usr/bin/env python3
"""Capturas del juego ORIGINAL (melonDS) de cualquier zona y de cualquier actor, para identificarlo
y como referencia visual. Sin tocar la ROM del usuario: hace una copia temporal en la que la entrada
de la FAT del 1-1 apunta a la zona pedida, entra desde el mapa y teletransporta a Mario.

Uso: orig_shots.py ROM HARNESS MAP_STATE salida/ ID [ID...]   (o ZONA:x,y)
Requiere generated/zones.json (tools/inventory.py).
"""
import json, os, struct, subprocess, sys, tempfile
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from ndsrom import Rom

MARIO = 0x21B6A3C


def swap_rom(src, zone, dst):
    r = Rom(src); d = bytearray(r.d)
    for suf in ('.bin', '_bgdat.bin'):
        a = r.files['/course/A01_1' + suf]; b = r.files['/course/%s%s' % (zone, suf)]
        d[r.fat_off + a * 8:r.fat_off + a * 8 + 8] = d[r.fat_off + b * 8:r.fat_off + b * 8 + 8]
    open(dst, 'wb').write(d)


def shot(rom, harness, map_state, zone, px, py, out, cwd):
    tmp = tempfile.mkdtemp()
    swap_rom(rom, zone, os.path.join(tmp, 'z.nds'))
    lines = ['load %s' % map_state, 'press RIGHT 10', 'run 120', 'press A 6', 'run 420']
    x = int(px * 4096) & 0xFFFFFFFF
    y = int(-py * 4096) & 0xFFFFFFFF
    for _ in range(40):  # mantenerlo en el sitio mientras la cámara llega
        lines += ['poke %x %x' % (MARIO, x), 'poke %x %x' % (MARIO + 4, y), 'run 1']
    lines += ['run 20', 'shot %s' % out, 'peek 2085ab4 4']
    open(os.path.join(tmp, 's.txt'), 'w').write('\n'.join(lines) + '\n')
    r = subprocess.run([harness, os.path.join(tmp, 'z.nds'), os.path.join(tmp, 's.txt')], cwd=cwd,
                       stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, timeout=600, text=True)
    last = [l for l in r.stderr.splitlines() if len(l.strip()) == 8]
    return struct.unpack('<i', bytes.fromhex(last[-1].strip()))[0] / 4096.0 if last else None


def main():
    rom, harness, map_state, outdir = sys.argv[1:5]
    os.makedirs(outdir, exist_ok=True)
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
    zones = json.load(open(os.path.join(root, 'generated', 'zones.json')))
    cwd = os.path.dirname(os.path.dirname(os.path.abspath(map_state))) if map_state.startswith('/') else '.'
    for arg in sys.argv[5:]:
        if ':' in arg:
            zone, xy = arg.split(':'); px, py = map(float, xy.split(',')); tag = zone
        else:
            sid = int(arg)
            # primera aparición, prefiriendo los primeros mundos
            cand = [(z['zone'], s) for z in zones for s in z['sprites'] if s['type'] == sid and z['zone'][0] in 'ABCDEFGH']
            if not cand:
                print(sid, 'sin aparición'); continue
            zone, s = cand[0]
            px, py = s['x'] * 16 - 24, s['y'] * 16 + 16
            tag = 'id%d_%s' % (sid, zone)
        out = os.path.join(os.path.abspath(outdir), tag + '.ppm')
        camx = shot(rom, harness, map_state, zone, px, py, out, cwd)
        ok = os.path.exists(out)
        if ok and camx is not None and ':' not in arg:
            # Marca la x del actor (línea roja) para identificarlo en la captura.
            from PIL import Image, ImageDraw
            im = Image.open(out).convert('RGB'); d = ImageDraw.Draw(im)
            ax = s['x'] * 16 - camx
            d.line([(ax, 0), (ax, 191)], fill=(255, 0, 0)); d.line([(ax + 16, 0), (ax + 16, 191)], fill=(255, 0, 0))
            im.crop((0, 0, 256, 192)).save(out[:-4] + '.png'); os.remove(out)
        print(tag, 'ok' if ok else 'FALLO')


if __name__ == '__main__':
    main()
