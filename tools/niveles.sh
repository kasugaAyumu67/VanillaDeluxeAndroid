#!/usr/bin/env bash
# Pasada rápida por niveles: los carga en paralelo (autoplay, sin render) y da UNA línea por nivel
# con los errores de script y los sprites que faltan. Para ver muchos niveles gastando poco.
#   tools/niveles.sh B01 B02 ...      o   tools/niveles.sh 2   (todo el mundo 2)
set -u
cd "$(dirname "$0")/.."
GODOT="${GODOT:-/home/claude/guardado/godot/Godot_v4.7.2-stable_linux.x86_64}"
export FIXTURE="${FIXTURE:-/mnt/user-data/uploads/0434_-_New_Super_Mario_Bros___USA_.nds}"
export MOD_ASSETS="${MOD_ASSETS:-/mnt/user-data/uploads/generar_mod_assets/mod_assets}"
L=("$@")
if [ ${#L[@]} -eq 1 ] && [[ "${L[0]}" =~ ^[1-8]$ ]]; then
  [ -f /tmp/inv/zones.json ] || python3 tools/inventory.py "$FIXTURE" --out /tmp/inv --quiet
  mapfile -t L < <(python3 -c "import json;print('\\n'.join(sorted({z['level'] for z in json.load(open('/tmp/inv/zones.json')) if z['world']==${L[0]}})))")
fi
mkdir -p /tmp/niveles
for lv in "${L[@]}"; do
  LEVEL=$lv timeout 90 "$GODOT" --headless --path . --fixed-fps 60 res://port_tests/autoplay.tscn > /tmp/niveles/$lv.log 2>&1 &
done
wait
for lv in "${L[@]}"; do
  f=/tmp/niveles/$lv.log
  grep -q "no existe\|not found\|Cannot open" $f 2>/dev/null && continue
  e=$(grep -c "SCRIPT ERROR" $f)
  o=$(grep "^ERROR:" $f | grep -vc "leaked")
  first=$(grep -m1 -A1 "SCRIPT ERROR" $f | tail -1 | sed 's/^ *at: //' | cut -c1-90)
  [ "$o" != "0" ] && first="$first $(grep "^ERROR:" $f | grep -v leaked | head -1 | cut -c1-80)"
  printf "%-4s errores %-3s otros %-2s %s\n" "$lv" "$e" "$o" "$first"
done
python3 tools/mundo.py "$(python3 -c "print(ord('${L[0]:0:1}')-64)")" 2>/dev/null | sed -n '1,14p'
