#!/bin/bash
# Uso: tools/ver_personaje.sh "mario luigi" "big fire leaf" "idle walk dead"   (VP_SHOT=1 guarda recortes en /tmp/vp)
# Necesita FIXTURE (ROM) y MOD_ASSETS; corre 4 a la vez y da una línea por caso.
cd "$(dirname "$0")/.."
G=${GODOT:-/home/claude/guardado/godot/Godot_v4.7.2-stable_linux.x86_64}
mkdir -p /tmp/vp
for C in $1; do for F in $2; do for K in $3; do
  ( CH=$C FORM=$F CASE=$K NOMENU=1 timeout 200 xvfb-run -a -s "-screen 0 1280x720x24" "$G" --path . --rendering-driver opengl3 res://port_tests/ver_personaje.tscn 2>&1 | grep -E "^VP|SCRIPT ERROR" | head -3 ) &
  while [ "$(jobs -r | wc -l)" -ge 4 ]; do sleep 0.5; done
done; done; done; wait
