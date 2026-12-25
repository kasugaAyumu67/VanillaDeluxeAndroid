#!/usr/bin/env bash
# Probar un sprite en su primer sitio real del juego con una sola orden y salida corta.
#
#   tools/probar.sh 37                         con la entrada actual del registro
#   tools/probar.sh 37 /tmp/spiny.json         con entradas de prueba (PORT_REG_EXTRA), sin tocar data/
#   CLASE=PortGenericEnemy tools/probar.sh 37  imprime el estado de esos actores cada 30 f
#   N=2 tools/probar.sh 37                     usa la 3.ª aparición (empieza en 0)
#   SHOT=1 tools/probar.sh 37                  además una captura /tmp/probar_<tipo>.png (con Xvfb)
#   MAPA=60,200 tools/probar.sh 37             mapa de texto alrededor de Mario en esos fotogramas
#   DX=8 tools/probar.sh 323              Mario encima del sprite (por defecto 48 px a la izquierda)
#   FRAMES=300 (por defecto)
set -u
cd "$(dirname "$0")/.."
T="$1"; EXTRA="${2:-}"
GODOT="${GODOT:-/home/claude/guardado/godot/Godot_v4.7.2-stable_linux.x86_64}"
export FIXTURE="${FIXTURE:-/mnt/user-data/uploads/0434_-_New_Super_Mario_Bros___USA_.nds}"
export MOD_ASSETS="${MOD_ASSETS:-/mnt/user-data/uploads/generar_mod_assets/mod_assets}"
INV="${INV:-/tmp/inv}"
[ -f "$INV/zones.json" ] || python3 tools/inventory.py "$FIXTURE" --out "$INV" --quiet
read -r LV AREA X Y <<<"$(python3 - "$T" "${N:-0}" "$INV" <<'P'
import json, sys
t, n, inv = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
occ = [(z['level'], z['area'], s['x'], s['y']) for z in json.load(open(inv + '/zones.json')) for s in z['sprites'] if s['type'] == t]
lv, a, x, y = occ[min(n, len(occ) - 1)]
print(lv, a, max(24, x * 16 + int(__import__("os").environ.get("DX", "-48"))), y * 16 - 24)
P
)"
echo "sprite $T en ${LV}_$AREA, Mario en ($X,$Y)"
[ -n "$EXTRA" ] && export PORT_REG_EXTRA="$(readlink -f "$EXTRA")"
RUN=(--headless)
if [ "${SHOT:-}" = "1" ]; then RUN=(--rendering-driver opengl3); export SHOTS=${SHOTF:-120} OUT=/tmp TAG="probar_$T"; fi
CMD=("$GODOT" "${RUN[@]}" --path . --fixed-fps 60 res://port_tests/plat_check.tscn)
[ "${SHOT:-}" = "1" ] && CMD=(xvfb-run -a "${CMD[@]}")
LEVEL=$LV AREA=$AREA X=$X Y=$Y FRAMES="${FRAMES:-300}" ACT="${CLASE:-}" MAPA="${MAPA:-}" timeout 120 "${CMD[@]}" 2>&1 \
  | grep -E "^act |^mapa|^\| |^  [a-z] |SCRIPT ERROR|Parse Error|^f +(60|150|300) " -A1 | grep -v "^--" | grep -v "backtrace" | head -${LINEAS:-60}
