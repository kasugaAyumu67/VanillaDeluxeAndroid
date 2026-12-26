#!/bin/bash
# Builds the wasm2c'd game with tools/wasm/harness/harness.c for x86-64 and runs it for SECONDS (default 5).
#   tools/wasm/run_harness.sh OUT_DIR [SECONDS]     (OUT_DIR is build_decomp.sh's, with decomp.c in it)
# The wasm2c runtime (wasm-rt*.h/.c/.inc) comes from WASM2C_RT, the wabt source's wasm2c directory.
set -eu
OUT="$1"; SECS="${2:-5}"; CC="${CC:-clang-18}"
RT="${WASM2C_RT:-/tmp/wabt-src/wasm2c}"
cp "$RT"/wasm-rt.h "$RT"/wasm-rt-impl.c "$RT"/wasm-rt-impl.h "$RT"/wasm-rt-impl-tableops.inc "$RT"/wasm-rt-mem-impl.c "$RT"/wasm-rt-mem-impl-helper.inc "$OUT/"
"$CC" -O0 -w -c "$OUT/decomp.c" -I"$OUT" -o "$OUT/decomp.o"
"$CC" -O0 -w -c "$OUT/wasm-rt-impl.c" -I"$OUT" -o "$OUT/wasm-rt-impl.o"
"$CC" -O0 -w -c "$OUT/wasm-rt-mem-impl.c" -I"$OUT" -o "$OUT/wasm-rt-mem-impl.o"
python3 tools/wasm/gen_stubs.py "$OUT/decomp.h" tools/wasm/harness/harness.c "$OUT/stubs.c"
"$CC" -O0 -w -I"$OUT" -c tools/wasm/harness/harness.c -o "$OUT/harness.o"
"$CC" -O0 -w -I"$OUT" -c "$OUT/stubs.c" -o "$OUT/stubs.o"
"$CC" -o "$OUT/harness" "$OUT/harness.o" "$OUT/stubs.o" "$OUT/decomp.o" "$OUT/wasm-rt-impl.o" "$OUT/wasm-rt-mem-impl.o" -lm
"$OUT/harness" "$SECS"
