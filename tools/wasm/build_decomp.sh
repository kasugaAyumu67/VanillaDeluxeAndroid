#!/bin/bash
# Compiles the decomp (decomp/src) and the PC game glue (pc/game, minus Context.S) to wasm32 objects and links them with wasm-ld, for the wasm32 probe.
#   tools/wasm/build_decomp.sh [OUT_DIR]     (default build/wasm; run from the repo root)
# Prints OK/FAIL per unit, then the symbols no unit defines (the host's to provide: assets from the ROM, OS and PC calls).
# Units the PC build replaces (tools/wasm/replaced.txt, the same list as tools/pc/build.py REPLACED) are left out:
# pc/game provides their symbols. The units with ARM asm and the ones the PC build replaces fail on purpose; they are listed, not hidden.
set -u
OUT="${1:-build/wasm}"
CLANG="${CLANG:-clang-18}"
WASM_LD="${WASM_LD:-wasm-ld}"
mkdir -p "$OUT/obj"
FLAGS=(--target=wasm32-unknown-unknown -DNSMB_PC -O2 -std=gnu++98 -ffreestanding -fno-builtin -fno-exceptions -fno-rtti
       -fsigned-char -fshort-wchar -fno-strict-aliasing -ffunction-sections -fdata-sections -fwrapv
       -fno-delete-null-pointer-checks -fno-threadsafe-statics -fno-use-cxa-atexit -fno-stack-protector
       -fno-asynchronous-unwind-tables -fno-vectorize -fno-slp-vectorize -w
       -include tools/wasm/shim.h -Idecomp/include -Ipc/game)
ok=0; fail=0
while IFS= read -r src; do
  n=$(echo "$src" | tr '/' '_' | sed 's/\.cpp$//')
  if "$CLANG" "${FLAGS[@]}" -c "$src" -o "$OUT/obj/$n.o" 2>"$OUT/obj/$n.err"; then
    ok=$((ok+1)); echo "OK $src"
  else
    fail=$((fail+1)); echo "FAIL $src :: $(grep -m1 error "$OUT/obj/$n.err" | cut -c1-160)"
  fi
done < <(find decomp/src pc/game -name '*.cpp' | sort | grep -v -x -F -f tools/wasm/replaced.txt)
echo "units: $ok ok, $fail failed"
"$WASM_LD" --no-entry --no-gc-sections --export-dynamic --error-limit=0 -o "$OUT/decomp.wasm" "$OUT"/obj/*.o 2>"$OUT/link.err"
grep -o 'undefined symbol: .*' "$OUT/link.err" | sed 's/undefined symbol: //' | sort -u > "$OUT/missing.txt"
echo "undefined symbols: $(wc -l < "$OUT/missing.txt") (see $OUT/missing.txt)"
