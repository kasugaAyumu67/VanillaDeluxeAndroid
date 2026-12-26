#!/bin/bash
# Builds the wasm32 probe of the game: tools/wasm/compile_units.py compiles the units (with the PC build's IR rewrites),
# gen_rom_slots.py makes the ROM's slots, wasm-ld links decomp.wasm (host calls are imports of module "env"), and wasm2c
# converts it to C when WASM2C points to it.
#   tools/wasm/build_decomp.sh [OUT_DIR]     (default build/wasm; run from the repo root)
set -eu
OUT="${1:-build/wasm}"
WASM_LD="${WASM_LD:-wasm-ld}"
CLANG="${CLANG:-clang-18}" 
export CLANG
mkdir -p "$OUT"
python3 tools/wasm/compile_units.py "$OUT" | tee "$OUT/units.log" | tail -1
grep ^FAIL "$OUT/units.log" || true
python3 tools/wasm/gen_rom_slots.py "$OUT/rom_slots.c"
"$CLANG" --target=wasm32-unknown-unknown -O2 -c "$OUT/rom_slots.c" -o "$OUT/rom_slots.o"
# Host functions (PCH_*, OS_*Context, PC_startThread) stay undefined: wasm-ld makes them imports of module "env".
# The module's memory covers the DS address map (0x02000000 .. the stacks and the watch area at 0x0C880000).
"$WASM_LD" --no-entry --allow-undefined --export-dynamic --export=PC_start --error-limit=0 \
  --initial-memory=$((0x0C890000)) -o "$OUT/decomp.wasm" "$OUT"/obj/*.o "$OUT/rom_slots.o" 2>"$OUT/link.err"
echo "link exit $?: $(grep -c 'error:' "$OUT/link.err") errors (see $OUT/link.err)"
if [ -x "${WASM2C:-}" ] && [ -f "$OUT/decomp.wasm" ]; then
  "$WASM2C" "$OUT/decomp.wasm" -o "$OUT/decomp.c" && echo "wasm2c: $OUT/decomp.c"
fi
