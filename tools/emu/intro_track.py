#!/usr/bin/env python3
"""Mide la intro del ORIGINAL (melonDS, arnés) y escribe data/intro_track.json para scripts/port/menu/intro.gd.

  python3 tools/emu/intro_track.py [ROM]

Arranque -> título -> A, A, A (partida nueva) -> la escena empieza; se guarda la RAM de los actores
de la escena en cada fotograma (1706) y se lee:
  308 (Mario, ajustes 4): x +0x60, y +0x64, giro Y +0xA2, escala +0xF0 (8192 = normal),
          animación = puntero +0x128 a su bloque J0AC de pl_ttl, fotograma +0x150, largo/bucle +0x14C
  309 (Peach) y 306 (Bowser Jr.): x, y, giro; animación por su largo (+0x1B0, bit 30 = sin bucle)
          y fotograma +0x1B4 (peach_ttl / koopajr_ttl)
  305 (nube): x, y, tamaño +0x124 (8192 = 1), visible si el estado +0x120 tiene bits 8-11
  312 (flores): x de dibujo +0x1A4 -> desplazamiento del escenario (177,85 - x)
Sólo números (nada de la ROM va al repositorio)."""
import json, os, struct, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, os.path.join(HERE, '..'))
from ndsrom import Rom, lz
ROM = sys.argv[1] if len(sys.argv) > 1 else os.environ.get('FIXTURE', '/mnt/user-data/uploads/0434_-_New_Super_Mario_Bros___USA_.nds')
H = os.path.join(os.environ.get('HARNESS_DIR', '/home/claude/tools_dl/harness'), 'harness')
N = 1706          # la escena se destruye en el fotograma 1706
BOOT = ['run 400', 'press A 6', 'run 120', 'press A 6', 'run 120', 'press A 6', 'run 37']   # -> fotograma 0
LO, HI = 0x2100000, 0x2300000


def run(lines):
    tmp = tempfile.mkdtemp()
    open(tmp + '/s.txt', 'w').write('\n'.join(lines).replace('@', tmp) + '\n')
    subprocess.run([H, ROM, tmp + '/s.txt'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True)
    return tmp


def bca(path):
    d = Rom(ROM).get(path)
    if d[:4] == b'LZ77':
        d = d[4:]
    if d[:1] == b'\x10':
        d = lz(d)
    jnt = struct.unpack_from('<I', d, 0x10)[0]
    p = jnt + 8
    cnt = d[p + 1]
    for cand in (p + 4 + struct.unpack_from('<H', d, p + 6)[0], p + 12 + 4 * cnt):
        esz = struct.unpack_from('<H', d, cand)[0]
        if 4 <= esz <= 64:
            nb = cand + 4 + cnt * esz
            names = [d[nb + 16 * i:nb + 16 * i + 16].rstrip(b'\0').decode('latin1') for i in range(cnt)]
            if all(n and n.isprintable() for n in names):
                return d, [(jnt + struct.unpack_from('<I', d, cand + 4 + i * esz)[0], names[i]) for i in range(cnt)]
    raise SystemExit('diccionario no encontrado: ' + path)


def keys(vals, tol):
    """Fotogramas clave con interpolación lineal (error <= tol por columna)."""
    out, i = [[0] + list(vals[0])], 0
    while i < len(vals) - 1:
        k = i + 1
        while k + 1 < len(vals):
            ok = all(abs(vals[i][c] + (vals[k + 1][c] - vals[i][c]) * (m - i) / (k + 1 - i) - vals[m][c]) <= tol[c]
                     for m in range(i + 1, k + 2) for c in range(len(vals[0])))
            if not ok:
                break
            k += 1
        out.append([k] + list(vals[k]))
        i = k
    return [[round(v, 3) if isinstance(v, float) else v for v in r] for r in out]


def segs(per):
    """(nombre, fotograma, largo, bucle) por fotograma -> tramos [desde, nombre, inicio, velocidad, bucle]."""
    out = []
    for f, (n, cur, ln, loop) in enumerate(per):
        if out and out[-1][1] == n:
            s = out[-1]
            if s[3] is None:
                if f - s[5] == 1:
                    s[3] = round((cur - s[2]) % ln if loop and ln > 0 else cur - s[2], 4)
                continue
            pred = s[2] + s[3] * (f - s[5])
            pred = pred % ln if loop and ln > 0 else min(pred, ln)
            if abs(pred - cur) < 0.01 or (loop and abs(abs(pred - cur) - ln) < 0.01) or (not loop and cur >= ln - 1 and pred >= ln - 1):
                continue
        out.append([f, n, round(cur, 4), None, loop, f])
    return [[s[0], s[1], s[2], s[3] or 0.0, s[4]] for s in out]


def main():
    tmp = run(BOOT + ['dump @/ram.bin 2000000 4194304', 'save @/s0.state'])
    ram = open(tmp + '/ram.bin', 'rb').read()
    R = lambda a: struct.unpack_from('<I', ram, a - 0x2000000)[0]
    objs = {}
    for a in range(LO, HI, 4):
        if R(a + 0x24) == a and R(a + 0x30) == a:
            objs.setdefault((R(a + 0xc) & 0xffff, R(a + 8)), a)
    need = {'M': (308, 4), 'P': (309, 0), 'J': (306, 1), 'C': (305, 0), 'F0': (312, 0), 'F1': (312, 1)}
    A = {k: objs[v] for k, v in need.items()}
    base = min(A.values()) & ~0xff
    size = max(A.values()) + 0x600 - base
    lines = ['load %s/s0.state' % tmp]
    for f in range(N):
        lines += ['dump @/f%d.bin %x %d' % (f, base, size), 'run 1']
    t2 = run(lines)
    fr = [open('%s/f%d.bin' % (t2, f), 'rb').read() for f in range(N)]
    w = lambda f, a: struct.unpack_from('<i', fr[f], a - base)[0]
    U = lambda f, a: w(f, a) & 0xffffffff
    # Mario: base del archivo pl_ttl en RAM = puntero de la 1.ª animación (walk) - su desplazamiento
    d, lst = bca('/player/pl_ttl_LZ.bin')
    mb = U(0, A['M'] + 0x128) - dict((n, a) for a, n in lst)['walk']
    mnames = {mb + a: n for a, n in lst}
    lens = {}
    for p in ('/peach_ttl', '/koopajr_ttl'):
        dd, ll = bca('/enemy%s.nsbca' % p)
        lens[p] = {struct.unpack_from('<H', dd, a + 4)[0]: n for a, n in ll}
    T = {}
    a = A['M']
    T['M'] = {'pos': keys([(w(f, a + 0x60) / 4096, -w(f, a + 0x64) / 4096, U(f, a + 0xa0) >> 16, w(f, a + 0xf0) / 8192) for f in range(N)], (0.1, 0.1, 0, 0.003)),
              'anim': segs([(mnames.get(U(f, a + 0x128), '?'), w(f, a + 0x150) / 4096, (U(f, a + 0x14c) & 0xfffffff) / 4096,
                             not U(f, a + 0x14c) & 0x40000000) for f in range(N)])}
    for k, p in (('P', '/peach_ttl'), ('J', '/koopajr_ttl')):
        a = A[k]
        per = []
        for f in range(N):
            ln = (U(f, a + 0x1b0) & 0xfffffff) // 4096
            per.append((lens[p].get(ln, '?%d' % ln), w(f, a + 0x1b4) / 4096, ln, not U(f, a + 0x1b0) & 0x40000000))
        T[k] = {'pos': keys([(w(f, a + 0x60) / 4096, -w(f, a + 0x64) / 4096, U(f, a + 0xa0) >> 16) for f in range(N)], (0.1, 0.1, 0)),
                'anim': segs(per)}
    a = A['C']
    T['C'] = keys([(w(f, a + 0x60) / 4096, -w(f, a + 0x64) / 4096, w(f, a + 0x124) / 8192, 1 if U(f, a + 0x120) & 0xf00 else 0) for f in range(N)],
                  (0.1, 0.1, 0.003, 0))
    a = A['F0']
    x0 = w(5, a + 0x70) / 4096
    T['pan'] = keys([(x0 - w(max(f, 1), a + 0x1a4) / 4096,) for f in range(N)], (0.02,))
    T['F'] = [{'x': round(w(5, A[k] + 0x70) / 4096, 3), 'y': round(-w(5, A[k] + 0x74) / 4096, 3), 'scale': w(5, A[k] + 0x190) / 4096,
               'len': w(5, A[k] + 0x1b0) / 4096} for k in ('F0', 'F1')]
    T['length'] = 1712
    out = os.path.join(ROOT, 'data', 'intro_track.json')
    json.dump(T, open(out, 'w'), separators=(',', ':'))
    for k in 'MPJ':
        print(k, ' '.join('%d:%s' % (s[0], s[1]) for s in T[k]['anim']))
    print('->', out)


if __name__ == '__main__':
    main()
