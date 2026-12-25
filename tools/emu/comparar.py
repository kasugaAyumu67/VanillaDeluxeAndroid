#!/usr/bin/env python3
"""Compara las trazas de tools/emu/trazar.py (original vs port) y da UNA línea por sprite:
recorrido en X/Y, velocidad típica (px por fotograma) y si coinciden.
  python3 tools/emu/comparar.py A02_1 [--todo]   (--todo: también los que coinciden)
Emparejado: objeto del original -> sprite de la zona con la misma clase (tabla de la ROM, /tmp/inv)
y más cercano a donde aparece (< 64 px)."""
import collections, json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from segmentos import describe
OUT = '/tmp/traza'


def simbolos():
    """dirección -> 'Clase::función' de los comentarios '// 020E1538' de NSMB-Code-Reference."""
    import re
    ref = os.environ.get('NSMB_REF', '/home/claude/ref/NSMB-Code-Reference/include')
    out = {}
    for dp, _, fs in os.walk(ref):
        for f in fs:
            if f.endswith('.hpp'):
                t = open(os.path.join(dp, f), encoding='utf-8', errors='ignore').read()
                cls = (re.findall(r'class (\w+)\s*(?::|\{)', t) or [f[:-4]])[0]
                for m in re.finditer(r'//\s*([0-9A-Fa-f]{8})\s*\n\s*[^\n(]*?\b(\w+)\(', t):
                    out[int(m.group(1), 16)] = m.group(2)
    return out


def estados(pts, sym):
    """[(f, x, y, estado)] -> 'walkState 160f > turnState 10f > ...' (solo si hay nombres)."""
    seq = []
    for q in pts:
        n = sym.get(q[3]) if len(q) > 3 else None
        if n is None:
            continue
        if seq and seq[-1][0] == n:
            seq[-1][2] = q[0]
        else:
            seq.append([n, q[0], q[0]])
    return ' > '.join('%s %df' % (n.replace('State', ''), b - a + 2) for n, a, b in seq[:10])


def sig(pts):
    """pts: [(f, x, y)] cada 2 f -> (rango x, rango y, |v| típica x, |v| típica y)"""
    if len(pts) < 4:
        return None
    xs = [p[1] for p in pts]; ys = [p[2] for p in pts]
    def vt(k):
        c = collections.Counter(round(abs(pts[i + 1][k] - pts[i][k]) / max(1, pts[i + 1][0] - pts[i][0]), 2)
                                for i in range(len(pts) - 1))
        c.pop(0.0, None)
        return c.most_common(1)[0][0] if c else 0.0
    axes = [k for k, r in ((1, max(xs) - min(xs)), (2, max(ys) - min(ys))) if r >= 16]
    return (max(xs) - min(xs), max(ys) - min(ys), vt(1), vt(2), per(pts, axes))


def per(pts, axes=(1, 2)):
    """Fotogramas típicos entre cambios de sentido (0 si no hay): para ciclos (pirañas, Podoboo...)."""
    t = []
    for k in axes:
        last = None
        for i in range(1, len(pts) - 1):
            if (pts[i][k] - pts[i - 1][k]) * (pts[i + 1][k] - pts[i][k]) < 0 or \
                    (pts[i][k] != pts[i - 1][k] and pts[i + 1][k] == pts[i][k]):
                if last is not None:
                    t.append(pts[i][0] - last)
                last = pts[i][0]
    c = collections.Counter(round(v / 4) * 4 for v in t)
    return c.most_common(1)[0][0] if c else 0


def main():
    zone = sys.argv[1]
    todo = '--todo' in sys.argv
    z = next(x for x in json.load(open('/tmp/inv/zones.json')) if x['zone'] == zone)
    cls = {a['id']: a['class'] for a in json.load(open('/tmp/inv/actors.json'))}
    names = json.load(open('data/spritedb_cache.json'))
    sprites = [(s['type'], s['x'], s['y']) for s in z['sprites']]
    # original
    o = collections.defaultdict(list); ocls = {}
    for l in open('%s/%s_orig.txt' % (OUT, zone)):
        p = l.split()
        if len(p) < 7 or p[0] != 'O':
            continue
        uid = int(p[2]); ocls[uid] = int(p[3])
        o[uid].append((int(p[1]), float(p[5]), float(p[6])) + ((int(p[7], 16),) if len(p) > 7 else ()))
    orig = {}
    for uid, pts in o.items():
        c = ocls[uid]; f, x, y = pts[0][:3]
        best = None
        for t, sx, sy in sprites:
            if cls.get(t) == c:
                d = abs(x - (sx * 16 + 8)) + abs(y - (sy * 16 + 16))
                if d < 64 and (best is None or d < best[0]):
                    best = (d, (t, sx, sy))
        if best and best[1] not in orig:
            orig[best[1]] = pts
    port = collections.defaultdict(list)
    for l in open('%s/%s_port.txt' % (OUT, zone)):
        p = l.split()
        if len(p) == 7 and p[0] == 'P':
            port[(int(p[2]), int(p[3]), int(p[4]))].append((int(p[1]), float(p[5]), float(p[6])))
    try:
        cam = [float(x) for x in open('%s/%s_cam.txt' % (OUT, zone))]
    except OSError:
        cam = []
    bo = [int(l.split()[1]) for l in open('%s/%s_orig.txt' % (OUT, zone)) if l.startswith('B ')]
    bp = [int(l.split()[1]) for l in open('%s/%s_port.txt' % (OUT, zone)) if l.startswith('B ')]
    if bo or bp:
        print('golpes de música  orig %s | port %s' % (bo[:8], bp[:8]))
    sym = simbolos()
    ok = mal = solo = 0
    # Monedas, monedas estrella y la bandera: en el original Mario las recoge al pasar (el recorrido
    # forzado del port no recoge); agua, lava y efectos: controladores sin movimiento propio.
    IGNORAR = {57, 235, 106, 32, 231, 234, 316, 317, 318, 319, 320, 315, 324, 325}
    for key in sorted(k for k in set(orig) | set(port) if k[0] not in IGNORAR):
        a, b = orig.get(key, []), port.get(key, [])
        # Solo lo que pasa con el actor cerca de la pantalla (fuera, el original lo congela y lo borra
        # sin limpiar su memoria, y el port lo reinicia): borde de la cámara del original ± 96 px.
        def vis(q):
            c = cam[min(len(cam) - 1, q[0] // 2)] if cam else None
            return c is None or c - 96 <= q[1] <= c + 256 + 96
        a = [q for q in a if vis(q)]
        b = [q for q in b if vis(q)]
        if a and b:  # mismos fotogramas en los dos (el original crea y borra según la pantalla)
            b = [q for q in b if a[0][0] <= q[0] <= a[-1][0]]
        so, sp = sig([q[:3] for q in a]), sig(b)
        name = names.get(str(key[0]), {}).get('name', '?')[:26]
        if so is None or sp is None:
            solo += 1
            if so is not None and (so[0] > 2 or so[1] > 2):
                print('%3d %-26s (%d,%d) solo en el original: rx %.0f ry %.0f v %.2f/%.2f T%d' % ((key[0], name, key[1], key[2]) + so))
            continue
        # Periodo solo si hay un vaivén de verdad (los saltitos de menos de 2 px del suelo no cuentan).
        # El periodo y la vy "típica" solo cuentan en movimientos amplios: en saltitos de pocos px la
        # muestra cada 2 f los hace ruidosos (los tramos de --tramos sirven para mirarlos).
        per_ok = abs(so[4] - sp[4]) <= 8 or max(so[0], so[1], sp[0], sp[1]) < 16
        vy_ok = abs(so[3] - sp[3]) <= 0.07 or max(so[1], sp[1]) < 16
        same = abs(so[0] - sp[0]) <= 8 and abs(so[1] - sp[1]) <= 8 and abs(so[2] - sp[2]) <= 0.07 and vy_ok and per_ok
        ok += same; mal += not same
        if not same and '--tramos' in sys.argv:
            print('      o: ' + describe([q[:3] for q in a])[:150])
            e = estados(a, sym)
            if e:
                print('      estados o: ' + e[:150])
            print('      p: ' + describe(b)[:150])
        if todo or not same:
            print('%3d %-26s (%d,%d) %s orig rx %.0f ry %.0f v %.2f/%.2f T%d | port rx %.0f ry %.0f v %.2f/%.2f T%d' % (
                (key[0], name, key[1], key[2], 'OK ' if same else 'DIF') + so + sp))
    print('%s: %d coinciden, %d difieren, %d sin pareja (no aparecen en los dos)' % (zone, ok, mal, solo))


if __name__ == '__main__':
    main()
