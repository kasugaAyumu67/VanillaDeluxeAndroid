#!/usr/bin/env bash
# Repite en el port la partida grabada del 1-1 (pruebas_melonds/inputs_full.txt) y cuenta los
# fotogramas en que Mario se separa más de 0,05 px del original (full_mario.txt.gz). Referencia
# 2026-12-07: 125 de 2260 (no debe subir).
cd "$(dirname "$0")/../.."
mkdir -p /home/claude/test
INPUTS=pruebas_melonds/inputs_full.txt END=2300 FIXTURE="${FIXTURE:-/mnt/user-data/uploads/0434_-_New_Super_Mario_Bros___USA_.nds}" \
  timeout 500 "${GODOT:-/home/claude/guardado/godot/Godot_v4.7.2-stable_linux.x86_64}" --headless --path . res://port_tests/replay.tscn > /tmp/rep.log 2>&1
python3 - <<'P'
import gzip
def s(v):
    v = int(v, 16); return v - (1 << 32) if v & 0x80000000 else v
O = {int(l.split()[0]): (s(l.split()[1]) / 4096, -s(l.split()[2]) / 4096) for l in gzip.open('pruebas_melonds/full_mario.txt.gz', 'rt')}
P = {int(l.split()[0]): (float(l.split()[1]), float(l.split()[2])) for l in open('/home/claude/test/port_xy.txt')}
bad = [f for f in sorted(P) if f in O and (abs(P[f][0] - O[f][0]) > 0.05 or abs(P[f][1] - O[f][1]) > 0.05)]
print('Mario 1-1: %d de %d fotogramas distintos (> 0,05 px)%s' % (len(bad), len(P), (', primero f%d' % bad[0]) if bad else ''))
P
