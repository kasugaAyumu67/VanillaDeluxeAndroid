#!/usr/bin/env python3
"""Lista compacta de lo que falta en un mundo, para trabajar sin releer código ni datos.

Uso: python3 tools/mundo.py 2            (mundo 2; usa /tmp/inv de tools/inventory.py)
     python3 tools/mundo.py 2 --nyb      (también los valores de cada nybble que aparecen)

Por sprite pendiente: apariciones, niveles, un ejemplo (zona, casilla) para probarlo con
port_tests/plat_check.tscn, nombre de data/spritedb_cache.json y los nybbles (numeración Sprite DB:
bytes 1,0,5,4,3,2) que cambian entre apariciones, que son los parámetros a mirar.
Orden: primero los que más niveles desbloquean.
"""
import collections, json, os, subprocess, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
INV = os.environ.get('INV', '/tmp/inv')
ROM = os.environ.get('FIXTURE', '/mnt/user-data/uploads/0434_-_New_Super_Mario_Bros___USA_.nds')
ORDER = [1, 0, 5, 4, 3, 2]


def nyb(hexdata, i):
    b = bytes.fromhex(hexdata)[ORDER[i >> 1]]
    return b >> 4 if i % 2 == 0 else b & 15


def main():
    w = int(sys.argv[1])
    show_nyb = '--nyb' in sys.argv
    if not os.path.exists(os.path.join(INV, 'zones.json')):
        subprocess.run([sys.executable, os.path.join(ROOT, 'tools/inventory.py'), ROM, '--out', INV, '--quiet'], check=True)
    zones = [z for z in json.load(open(os.path.join(INV, 'zones.json'))) if z['world'] == w]
    reg = json.load(open(os.path.join(ROOT, 'data/actor_registry.json')))
    cache_p = os.path.join(ROOT, 'data/spritedb_cache.json')
    cache = json.load(open(cache_p)) if os.path.exists(cache_p) else {}
    done = {k for k, v in reg.items() if isinstance(v, dict) and v.get('status') in ('jugable', 'verificado')}
    occ = collections.defaultdict(list)
    for z in zones:
        for s in z['sprites']:
            if str(s['type']) not in done:
                occ[s['type']].append((z['zone'], s['x'], s['y'], s['data']))
    levels = sorted({z['level'] for z in zones})
    blocked = {lv: {t for t, o in occ.items() if any(x[0].startswith(lv) for x in o)} for lv in levels}
    print('Mundo %d: %d niveles, %d completos, %d tipos pendientes' % (
        w, len(levels), sum(1 for b in blocked.values() if not b), len(occ)))
    for lv in levels:
        print('  %s %s' % (lv, 'OK' if not blocked[lv] else ' '.join(map(str, sorted(blocked[lv])))))

    def score(t):
        return (-sum(1 for b in blocked.values() if b == {t}), -len({o[0][:3] for o in occ[t]}), -len(occ[t]))
    print()
    for t in sorted(occ, key=score):
        o = occ[t]
        e = reg.get(str(t), {}) if isinstance(reg.get(str(t)), dict) else {}
        name = cache.get(str(t), {}).get('name') or e.get('name') or '?'
        lv = sorted({x[0][:3] for x in o})
        varying = [i for i in range(12) if len({nyb(x[3], i) for x in o}) > 1]
        z, x, y, d = o[0]
        line = '%3d %-34s x%-3d %s  ej %s (%d,%d) px(%d,%d) datos %s' % (
            t, name[:34], len(o), ','.join(lv), z, x, y, x * 16 + 8, y * 16 + 16, d)
        if varying:
            line += '  nyb~ ' + ','.join(map(str, varying))
        print(line)
        if show_nyb and varying:
            for i in varying:
                print('      n%-2d %s' % (i, sorted(collections.Counter(nyb(x[3], i) for x in o).items())))


if __name__ == '__main__':
    main()
