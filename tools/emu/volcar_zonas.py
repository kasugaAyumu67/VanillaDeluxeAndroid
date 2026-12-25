#!/usr/bin/env python3
"""Vuelca la RAM del juego ORIGINAL dentro de cada zona (overlays de sus actores cargados):
  python3 tools/emu/volcar_zonas.py A01_1 A02_1 ...   ->  /tmp/ram/<zona>.bin  (no va al repositorio)"""
import os, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..')); sys.path.insert(0, HERE)
from ndsrom import Rom
from visible_test import make_rom
ROM = os.environ.get('FIXTURE', '/mnt/user-data/uploads/0434_-_New_Super_Mario_Bros___USA_.nds')
H = os.environ.get('HARNESS_DIR', '/home/claude/tools_dl/harness')
os.makedirs('/tmp/ram', exist_ok=True)
r = Rom(ROM)
for z in sys.argv[1:]:
    t = tempfile.mkdtemp(); rom = os.path.join(t, 'z.nds'); make_rom(r, z, None, rom)
    s = os.path.join(t, 's.txt')
    open(s, 'w').write('\n'.join(['load %s/map.state' % H, 'press RIGHT 10', 'run 120', 'press A 6', 'run 480',
                                  'dump /tmp/ram/%s.bin 2000000 4194304' % z]) + '\n')
    subprocess.run([H + '/harness', rom, s], capture_output=True)
    print(z, os.path.exists('/tmp/ram/%s.bin' % z))
