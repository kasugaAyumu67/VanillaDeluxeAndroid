#!/usr/bin/env python3
"""Repite en el original (arnés melonDS) una partida: replay_orig.py ROM entradas.txt fotogramas salida.txt [timer_inicial_hex]
Escribe 17 palabras desde 0x21b6a3c por fotograma (mismo formato que full_mario.txt)."""
import subprocess, sys, os
rom, inp, n, out = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4]
start = int(sys.argv[5], 16) if len(sys.argv) > 5 else 0x18c458
H = os.path.dirname(os.path.abspath(__file__))
ev = {}
for l in open(inp):
    p = l.split()
    if len(p) >= 3: ev.setdefault(int(p[0]), []).append((p[1], p[2]))
L = ['load %s/map.state' % H, 'press RIGHT 10', 'run 120', 'press A 6', 'until 20ca8b4 %x 3000' % start]
if os.path.exists(out): os.remove(out)
for f in range(n):
    for a, k in ev.get(f, []): L.append(('hold ' if a == 'press' else 'release ') + k)
    L.append('log %s 21b6a3c 17 1' % out)
open('/tmp/rep_s.txt', 'w').write('\n'.join(L) + '\n')
print(subprocess.run([H + '/harness', rom, '/tmp/rep_s.txt'], capture_output=True, text=True).stderr[-200:])
