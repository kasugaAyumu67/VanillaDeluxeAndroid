#!/usr/bin/env python3
"""Archivos de la ROM que carga cada actor en el juego ORIGINAL (melonDS con registro de lecturas del
cartucho). Para cada ID: carga una zona donde aparece; repite cambiando ese tipo por un controlador
invisible (117) y compara qué archivos se leen. Los nombres de esos archivos (kuribo, nokonoko, ...)
identifican el actor y son sus recursos. Salida incremental: generated/actor_files.json

Uso: actor_files.py ROM HARNESS MAP_STATE [ID ...]
"""
import bisect, json, os, struct, subprocess, sys, tempfile
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from ndsrom import Rom

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
NEUTRAL = 117


def make_rom(r, zone, replace_type, dst):
    d = bytearray(r.d); fo = r.fat_off
    for suf in ('.bin', '_bgdat.bin'):
        a = r.files['/course/A01_1' + suf]; b = r.files['/course/%s%s' % (zone, suf)]
        d[fo + a * 8:fo + a * 8 + 8] = d[fo + b * 8:fo + b * 8 + 8]
    if replace_type is not None:
        fid = r.files['/course/%s.bin' % zone]
        start = struct.unpack_from('<I', d, fo + fid * 8)[0]
        boff, bsz = struct.unpack_from('<II', d, start + 6 * 8)
        for k in range(0, bsz - 1, 12):
            t = struct.unpack_from('<H', d, start + boff + k)[0]
            if t == 0xFFFF:
                break
            if t == replace_type:
                struct.pack_into('<H', d, start + boff + k, NEUTRAL)
    open(dst, 'wb').write(d)


def reads(harness, rom, map_state, cwd, tmp):
    log = os.path.join(tmp, 'reads.txt')
    s = os.path.join(tmp, 's.txt')
    open(s, 'w').write('\n'.join(['load %s' % map_state, 'press RIGHT 10', 'run 120', 'cartlog on x',
                                  'press A 6', 'run 420', 'cartlog off %s' % log]) + '\n')
    subprocess.run([harness, rom, s], cwd=cwd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=600)
    return [int(l, 16) for l in open(log)] if os.path.exists(log) else []


def main():
    rom_path, harness, map_state = sys.argv[1:4]
    cwd = os.path.dirname(os.path.dirname(os.path.abspath(map_state)))
    zones = json.load(open(os.path.join(ROOT, 'generated', 'zones.json')))
    actors = json.load(open(os.path.join(ROOT, 'generated', 'actors.json')))
    ids = [int(a) for a in sys.argv[4:]] or [a['id'] for a in actors]
    outp = os.path.join(ROOT, 'generated', 'actor_files.json')
    res = json.load(open(outp)) if os.path.exists(outp) else {}
    r = Rom(rom_path)
    # intervalos de archivos para traducir direcciones a nombres
    names = {fid: p for p, fid in r.files.items()}
    iv = sorted((struct.unpack_from('<II', r.d, r.fat_off + fid * 8) + (fid,)) for fid in names)
    starts = [a for a, _, _ in iv]

    def file_of(addr):
        i = bisect.bisect_right(starts, addr) - 1
        if i >= 0 and iv[i][0] <= addr < iv[i][1]:
            return names[iv[i][2]]
        return None
    tmp = tempfile.mkdtemp()
    for sid in ids:
        if str(sid) in res or sid == NEUTRAL:
            continue
        cand = [z for z in zones if z['zone'][0] in 'ABCDEFGH' and sid in z['actor_types']]
        if not cand:
            continue
        z = cand[0]
        got = []
        for rep in (None, sid):
            rp = os.path.join(tmp, 'z.nds'); make_rom(r, z['zone'], rep, rp)
            got.append({file_of(a) for a in reads(harness, rp, map_state, cwd, tmp)} - {None})
        files = sorted(got[0] - got[1])
        res[str(sid)] = {'zone': z['zone'], 'files': files}
        print(sid, z['zone'], files, flush=True)
        json.dump(res, open(outp, 'w'), indent=0)


if __name__ == '__main__':
    main()
