#!/usr/bin/env python3
"""Pone el ORIGINAL en el mapa del mundo 1 con la partida que se pida y ejecuta órdenes del arnés.
Entra al 1-1 desde map.state, escribe la partida (casillas hechas, caminos abiertos, casilla,
Monedas Estrella) y muere para que el mapa se recargue con ella.

  python3 tools/emu/mapa.py --nodes 1,2,3 --paths 1,2,3,4 --node 3 --coins 10 -- "press UP 6" "run 60" "shot /tmp/a.ppm"

Variables: HARNESS (por defecto /tmp/h2/harness), STATE (/tmp/h2/map.state), ROM.
"""
import argparse, os, subprocess

S = 0x2088bdc          # partida en RAM
M = 0x21B6A3C          # Mario (x, y)
ROM = os.environ.get('ROM', '/mnt/user-data/uploads/0434_-_New_Super_Mario_Bros___USA_.nds')


def build(nodes, paths, node, coins, extra, node_flag=0xd7):
    L = ['load %s' % os.environ.get('STATE', '/tmp/h2/map.state'), 'press RIGHT 10', 'run 120', 'press A 6', 'run 420']
    for n in nodes:
        L.append('poke %x %x 1' % (S + 112 + n, node_flag))
    for p in paths:
        L.append('poke %x c0 1' % (S + 312 + p))
    L += ['poke %x %x 1' % (S + 40, node), 'poke %x %x' % (S + 24, coins)]
    for _ in range(60):
        L += ['poke %x %x' % (M + 4, (-4000 * 4096) & 0xFFFFFFFF), 'run 1']
    L += ['run 900'] + list(extra)
    return L


def run(lines):
    txt = '/tmp/mapa_cmds.txt'
    open(txt, 'w').write('\n'.join(lines) + '\n')
    r = subprocess.run([os.environ.get('HARNESS', '/tmp/h2/harness'), ROM, txt], capture_output=True, text=True)
    os.remove(txt)
    return r.stderr


if __name__ == '__main__':
    a = argparse.ArgumentParser()
    a.add_argument('--nodes', default='')
    a.add_argument('--paths', default='')
    a.add_argument('--node', type=int, default=0)
    a.add_argument('--coins', type=int, default=0)
    a.add_argument('cmds', nargs='*')
    o = a.parse_args()
    ints = lambda s: [int(x) for x in s.split(',') if x]
    print(run(build(ints(o.nodes), ints(o.paths), o.node, o.coins, o.cmds))[-4000:])
