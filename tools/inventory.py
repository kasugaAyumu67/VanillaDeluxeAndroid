#!/usr/bin/env python3
"""Inventario universal de la ROM: niveles, zonas y actores (sprites) con su clase original.

Uso: python3 tools/inventory.py ROM.nds [--out generated] [--force]

Genera (JSON y CSV):
  zones.json / zones.csv      cada zona: nivel, tileset, fondos, entradas, vistas, actores
  actors.json / actors.csv    cada ID de sprite: clase, variantes, apariciones, zonas, estado, familia
  levels.csv                  cada nivel: zonas, actores pendientes, estado
  priorities.csv              cola ordenada por zonas que desbloquea / esfuerzo
Solo se regenera si cambia la ROM, este script o data/actor_registry.json (manifiesto con hashes).
"""
import argparse, collections, csv, hashlib, json, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ndsrom import Rom

VERSION = 1
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
# Tabla sprite -> clase de actor (overlay 0, comprobada en la RAM del original: 0x020C22B8).
CLASS_TABLE_SIG = struct.pack('<3H', 165, 166, 169)  # sprites 71-73
N_SPRITES = 326
WORLD = {c: i + 1 for i, c in enumerate('ABCDEFGH')}


def sha(b):
    return hashlib.sha1(b).hexdigest()


def class_table(rom):
    ov0 = [o for o in rom.overlays9() if o['id'] == 0][0]['data']
    i = ov0.find(CLASS_TABLE_SIG)
    base = i - 71 * 2
    return list(struct.unpack_from('<%dH' % N_SPRITES, ov0, base))


def blocks(course):
    return [course[struct.unpack_from('<I', course, k * 8)[0]:][:struct.unpack_from('<I', course, k * 8 + 4)[0]] for k in range(14)]


def parse_zone(rom, name):
    c = rom.get('/course/%s.bin' % name)
    b = blocks(c)
    sprites = []
    sp = b[6]
    for k in range(0, len(sp) - 1, 12):
        t = struct.unpack_from('<H', sp, k)[0]
        if t == 0xFFFF or k + 12 > len(sp):
            break
        x, y = struct.unpack_from('<HH', sp, k + 2)
        sprites.append({'type': t, 'x': x, 'y': y, 'data': sp[k + 6:k + 12].hex()})
    ents = len(b[5]) // 20
    views = len(b[7]) // 16
    ts = struct.unpack_from('<H', b[3], 4)[0] if len(b[3]) >= 6 else -1
    bg_top = struct.unpack_from('<H', b[2], 2)[0] if len(b[2]) >= 4 else -1
    bg_bot = struct.unpack_from('<H', b[4], 2)[0] if len(b[4]) >= 4 else -1
    time = struct.unpack_from('<H', b[0], 4)[0] if len(b[0]) >= 6 else 0
    return {'zone': name, 'level': name.split('_')[0], 'area': int(name.split('_')[1]) if '_' in name else 0,
            'world': WORLD.get(name[0], 0), 'tileset': ts, 'bg_top': bg_top, 'bg_bottom': bg_bot, 'time': time,
            'entrances': ents, 'views': views, 'sprites': sprites, 'hash': sha(c)}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('rom')
    ap.add_argument('--out', default=os.path.join(ROOT, 'generated'))
    ap.add_argument('--force', action='store_true')
    ap.add_argument('--quiet', action='store_true')
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    names_path = os.path.join(ROOT, 'data', 'actor_registry.json')
    known = json.load(open(names_path, encoding='utf-8')) if os.path.exists(names_path) else {}
    zone_over = known.get('_zones', {})
    # Mediciones automáticas en el original (tools/emu): visibilidad al cargar y archivos propios.
    def _load(n):
        q = os.path.join(ROOT, 'generated', n)
        return json.load(open(q)) if os.path.exists(q) else {}
    vis = _load('visibility.json'); files = _load('actor_files.json')
    rom_bytes = open(a.rom, 'rb').read()
    key = {'version': VERSION, 'rom': sha(rom_bytes), 'script': sha(open(__file__, 'rb').read()),
           'actors_json': sha(json.dumps(known, sort_keys=True).encode()),
           'measured': [sha(open(os.path.join(ROOT, 'generated', n), 'rb').read()) if os.path.exists(os.path.join(ROOT, 'generated', n)) else ''
                        for n in ('visibility.json', 'actor_files.json')]}
    man_path = os.path.join(a.out, 'manifest.json')
    if not a.force and os.path.exists(man_path) and json.load(open(man_path)).get('key') == key:
        print('inventario al día (sin cambios)')
        return
    rom = Rom(a.rom)
    cls = class_table(rom)
    zones = [parse_zone(rom, p.split('/')[-1][:-4]) for p in sorted(rom.files)
             if p.startswith('/course/') and not p.endswith('_bgdat.bin')]
    # --- actores ---
    occ = collections.Counter(); zones_of = collections.defaultdict(set); levels_of = collections.defaultdict(set)
    for z in zones:
        for s in z['sprites']:
            occ[s['type']] += 1
            zones_of[s['type']].add(z['zone']); levels_of[s['type']].add(z['level'])
    by_class = collections.defaultdict(list)
    for sid in range(N_SPRITES):
        by_class[cls[sid]].append(sid)

    def info(sid):
        k = known.get(str(sid), {})
        return k
    status_of = {sid: info(sid).get('status', 'pendiente') for sid in occ}
    done = {s for s, st in status_of.items() if st in ('jugable', 'verificado')}
    actors = []
    for sid in sorted(occ):
        k = info(sid)
        sib = [x for x in by_class[cls[sid]] if x != sid]
        # Familia: la anotada a mano o "variante" si comparte clase con un actor ya hecho.
        v = vis.get(str(sid), {})
        fam = k.get('family') or ('variante' if any(x in done for x in sib) else
                                  ('invisible al cargar' if v.get('visible') is False else
                                   ('visible' if v.get('visible') else 'sin clasificar')))
        actors.append({'id': sid, 'name': k.get('name', 'Sprite %d' % sid), 'class': cls[sid], 'variants': sib,
                       'family': fam, 'status': status_of[sid], 'occurrences': occ[sid],
                       'zones': sorted(zones_of[sid]), 'levels': sorted(levels_of[sid]),
                       'visible': v.get('visible'), 'files': files.get(str(sid), {}).get('files', []),
                       'cost': k.get('cost', 0.3 if fam == 'variante' else (0.2 if fam == 'controlador' else 1.0))})
    amap = {x['id']: x for x in actors}
    # --- niveles y zonas ---
    for z in zones:
        types = sorted({s['type'] for s in z['sprites']})
        z['actor_types'] = types
        z['missing'] = [t for t in types if t not in done]
        # 'completable': solo faltan controladores que no bloquean (anotados blocking=false).
        # Bloquean los visibles (o sin medir) salvo anotación blocking=false.
        blocking = [t for t in z['missing'] if known.get(str(t), {}).get('blocking', vis.get(str(t), {}).get('visible') is not False)]
        z['blocking'] = blocking
        # jugable: todos sus actores visibles están hechos (los invisibles al cargar quedan pendientes).
        z['status'] = zone_over.get(z['zone'], 'jugable' if not blocking else 'importado')
    lv = collections.OrderedDict()
    for z in zones:
        lv.setdefault(z['level'], []).append(z)
    # --- prioridades: cuánto desbloquea cada actor pendiente (crédito 1/|faltantes| por zona) ---
    prio = []
    for z in zones:
        if z['status'] == 'verificado':
            z['missing'] = []
    for x in actors:
        if x['status'] in ('jugable', 'verificado'):
            continue
        credit = 0.0; completes = 0
        for zn in x['zones']:
            z = next(q for q in zones if q['zone'] == zn)
            if not z['missing']:
                continue
            nb = len(z['blocking']) or 1
            if x['id'] not in z['blocking']:
                continue
            credit += 1.0 / nb
            completes += nb == 1
        prio.append({'id': x['id'], 'name': x['name'], 'class': x['class'], 'family': x['family'],
                     'occurrences': x['occurrences'], 'zones': len(x['zones']), 'completes_now': completes,
                     'unlock_credit': round(credit, 3), 'cost': x['cost'], 'score': round(credit / x['cost'], 3)})
    prio.sort(key=lambda p: (-p['score'], -p['zones']))
    # --- salida ---
    for z in zones:
        z['sprites'] = z['sprites']  # se conservan los 6 bytes originales de cada sprite
    json.dump(zones, open(os.path.join(a.out, 'zones.json'), 'w'), indent=0)
    json.dump(actors, open(os.path.join(a.out, 'actors.json'), 'w'), indent=0)
    with open(os.path.join(a.out, 'zones.csv'), 'w', newline='') as f:
        w = csv.writer(f); w.writerow(['zona', 'nivel', 'mundo', 'tileset', 'fondo_sup', 'fondo_inf', 'tiempo', 'entradas', 'vistas', 'sprites', 'tipos', 'pendientes', 'estado'])
        for z in zones:
            w.writerow([z['zone'], z['level'], z['world'], z['tileset'], z['bg_top'], z['bg_bottom'], z['time'], z['entrances'], z['views'],
                        len(z['sprites']), len(z['actor_types']), ' '.join(map(str, z['missing'])), z['status']])
    with open(os.path.join(a.out, 'actors.csv'), 'w', newline='') as f:
        w = csv.writer(f); w.writerow(['id', 'nombre', 'clase', 'familia', 'estado', 'visible', 'apariciones', 'zonas', 'niveles', 'variantes', 'archivos'])
        for x in actors:
            w.writerow([x['id'], x['name'], x['class'], x['family'], x['status'], x['visible'], x['occurrences'], len(x['zones']), len(x['levels']), ' '.join(map(str, x['variants'])), ' '.join(f.split('/')[-1] for f in x['files'])])
    with open(os.path.join(a.out, 'levels.csv'), 'w', newline='') as f:
        w = csv.writer(f); w.writerow(['nivel', 'mundo', 'zonas', 'zonas_jugables', 'pendientes', 'estado'])
        for name, zs in lv.items():
            miss = sorted({t for z in zs for t in z['missing']})
            ok = sum(z['status'] in ('jugable', 'verificado') for z in zs)
            w.writerow([name, zs[0]['world'], len(zs), ok, ' '.join(map(str, miss)), 'jugable' if ok == len(zs) else 'importado'])
    with open(os.path.join(a.out, 'priorities.csv'), 'w', newline='') as f:
        w = csv.DictWriter(f, fieldnames=list(prio[0].keys()) if prio else ['id']); w.writeheader(); w.writerows(prio)
    # Formato que lee el selector de niveles del juego (res://generated/inventory.json).
    areas = {z['zone']: {'state': z['status'], 'missing': z['missing'], 'tileset': z['tileset'], 'entrances': z['entrances'],
                         'sprites': dict(collections.Counter(str(s['type']) for s in z['sprites']))} for z in zones}
    json.dump({'version': VERSION, 'areas': areas, 'queue': [p['id'] for p in prio]}, open(os.path.join(a.out, 'inventory.json'), 'w'))
    json.dump({'key': key, 'zones': len(zones), 'actor_types': len(actors)}, open(man_path, 'w'), indent=1)
    ok_st = ('jugable', 'verificado')
    playable = sum(z['status'] in ok_st for z in zones)
    print('zonas %d | tipos de actor %d | hechos %d | zonas jugables %d | niveles jugables %d/%d' % (
        len(zones), len(actors), len(done), playable,
        sum(all(z['status'] in ok_st for z in zs) for zs in lv.values()), len(lv)))


if __name__ == '__main__':
    main()
