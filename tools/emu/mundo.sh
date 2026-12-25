#!/usr/bin/env bash
# Compara un mundo entero con el original en una orden y da un informe corto.
#   tools/emu/mundo.sh 1            todas las zonas del mundo 1 (3 a la vez)
#   tools/emu/mundo.sh A02_1 A04_1  solo esas zonas
#   TRAMOS=1 ...                     añade los tramos de movimiento de cada diferencia
cd "$(dirname "$0")/../.."
Z=("$@")
if [ ${#Z[@]} -eq 1 ] && [[ "${Z[0]}" =~ ^[1-8]$ ]]; then
  mapfile -t Z < <(python3 -c "import json;[print(z['zone']) for z in json.load(open('/tmp/inv/zones.json')) if z['world']==${Z[0]}]")
fi
mkdir -p /tmp/traza
printf '%s\n' "${Z[@]}" | xargs -P 3 -I{} sh -c 'timeout 900 python3 tools/emu/trazar.py {} > /tmp/traza/{}.log 2>&1 || echo "{}: FALLÓ ($(tail -1 /tmp/traza/{}.log))"'
for z in "${Z[@]}"; do
  python3 tools/emu/comparar.py "$z" ${TRAMOS:+--tramos} 2>/dev/null | sed "s/^/$z /" | grep -v "coinciden, 0 difieren" || echo "$z: todo coincide"
done
