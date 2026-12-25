#!/usr/bin/env python3
"""Clasificación automática visible / invisible de cada actor en el juego ORIGINAL (melonDS).
Para cada ID: carga una zona donde aparece (copia temporal de la ROM), captura la pantalla junto al
actor, repite con ESE sprite desplazado fuera del nivel y compara. Sin diferencia => invisible
(controlador). Escribe generated/visibility.json (incremental: no repite IDs ya medidos).

Uso: visible_test.py ROM HARNESS MAP_STATE [ID ...]   (sin IDs: todos los pendientes)
"""
import json, os, struct, subprocess, sys, tempfile
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from ndsrom import Rom

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
MARIO = 0x21B6A3C


def make_rom(r, zone, hide_index, dst):
    d = bytearray(r.d)
    fo = r.fat_off
    for suf in ('.bin', '_bgdat.bin'):
        a = r.files['/course/A01_1' + suf]; b = r.files['/course/%s%s' % (zone, suf)]
        d[fo + a * 8:fo + a * 8 + 8] = d[fo + b * 8:fo + b * 8 + 8]
    if hide_index is not None:
        fid = r.files['/course/%s.bin' % zone]
        start = struct.unpack_from('<I', d, fo + fid * 8)[0]
        boff = struct.unpack_from('<I', d, start + 6 * 8)[0]
        struct.pack_into('<H', d, start + boff + hide_index * 12 + 2, 0x0FF0)  # x fuera del nivel
    open(dst, 'wb').write(d)


def capture(harness, rom, map_state, px, py, out, cwd):
    lines = ['load %s' % map_state, 'press RIGHT 10', 'run 120', 'press A 6', 'run 420']
    y = int(-py * 4096) & 0xFFFFFFFF
    # Se acerca desde 320 px a la izquierda, como si la cámara avanzara: el juego crea los
    # sprites al entrar en su franja de aparición (un salto directo se la saltaría).
    for i in range(60):
        x = int((px - 320 + min(i, 40) * 8) * 4096) & 0xFFFFFFFF
        lines += ['poke %x %x' % (MARIO, x), 'poke %x %x' % (MARIO + 4, y), 'run 1']
    lines += ['shot %s' % out]
    s = out + '.txt'
    open(s, 'w').write('\n'.join(lines) + '\n')
    subprocess.run([harness, rom, s], cwd=cwd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=600)


def main():
    rom_path, harness, map_state = sys.argv[1:4]
    cwd = os.path.dirname(os.path.dirname(os.path.abspath(map_state)))
    zones = json.load(open(os.path.join(ROOT, 'generated', 'zones.json')))
    actors = json.load(open(os.path.join(ROOT, 'generated', 'actors.json')))
    ids = [int(a) for a in sys.argv[4:]] or [a['id'] for a in actors if a['status'] in ('pendiente', 'importado')]
    outp = os.path.join(ROOT, 'generated', 'visibility.json')
    res = json.load(open(outp)) if os.path.exists(outp) else {}
    r = Rom(rom_path)
    import numpy as np
    from PIL import Image
    tmp = tempfile.mkdtemp()
    for sid in ids:
        if str(sid) in res:
            continue
        cand = [(z, k, s) for z in zones if z['zone'][0] in 'ABCDEFGH' for k, s in enumerate(z['sprites']) if s['type'] == sid]
        if not cand:
            continue
        z, k, s = cand[0]
        px, py = s['x'] * 16 - 24, s['y'] * 16 + 16
        shots = []
        for tag, hide in (('a', None), ('b', k)):
            rp = os.path.join(tmp, tag + '.nds'); op = os.path.join(tmp, tag + '.ppm')
            if os.path.exists(op):
                os.remove(op)
            make_rom(r, z['zone'], hide, rp)
            capture(harness, rp, map_state, px, py, op, cwd)
            shots.append(np.asarray(Image.open(op).convert('RGB'))[:192].astype(int) if os.path.exists(op) else None)
        if shots[0] is None or shots[1] is None:
            res[str(sid)] = {'zone': z['zone'], 'error': 'captura'}
        else:
            m = np.abs(shots[0] - shots[1]).sum(2) > 24
            diff = int(m.sum())
            res[str(sid)] = {'zone': z['zone'], 'diff_px': diff, 'visible': diff > 40}
            if diff > 40:
                # Recorte del actor (zona que cambia) para identificarlo a simple vista.
                ys, xs = np.nonzero(m)
                box = (max(0, xs.min() - 4), max(0, ys.min() - 4), min(256, xs.max() + 5), min(192, ys.max() + 5))
                cd = os.path.join(ROOT, 'generated', 'actor_crops'); os.makedirs(cd, exist_ok=True)
                Image.fromarray(shots[0][box[1]:box[3], box[0]:box[2]].astype('uint8')).save(os.path.join(cd, '%d.png' % sid))
                res[str(sid)]['box'] = [int(v) for v in box]
        print(sid, res[str(sid)], flush=True)
        json.dump(res, open(outp, 'w'), indent=0)


if __name__ == '__main__':
    main()
