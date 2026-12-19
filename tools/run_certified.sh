#!/bin/sh
# run_certified.sh: the certified Glass-Shatter runs on both lattices, one backend at a time.
# Order: C11 -O3, wasm32, Metal, then C11 -O0 on two entity counts per lattice (bit-exact parity leg).
# Writes only under build/certified/ inside this workspace.
set -u
cd "$(dirname "$0")/.."
OUT=build/certified
mkdir -p "$OUT"
: > "$OUT/status.txt"
shasum -a 256 native/liquidlight_core.c native/liquidlight_core.h native/liquidlight_query.h native/liquidlight_tables.h \
  native/liquidlight_experiment.c native/liquidlight_experiment.h native/liquidlight_metal.mm \
  tests/bench_glass_shatter.c tests/bench_glass_shatter.h tests/bench_glass_shatter_wasm.mjs \
  wasm/liquidlight_core.wasm wasm/liquidlight_bench.wasm \
  build/bench_glass_shatter_o3 build/bench_glass_shatter_o0 build/liquidlight_metal > "$OUT/SOURCES.sha256"
date -u +%Y-%m-%dT%H:%M:%SZ > "$OUT/started.txt"
uptime > "$OUT/uptime-start.txt"

./build/bench_glass_shatter_o3 --backend-name cpu-c11-O3 --out "$OUT/bench-o3.json" 2> "$OUT/bench-o3.log"
echo "cpu-c11-O3 rc=$?" >> "$OUT/status.txt"
node tests/bench_glass_shatter_wasm.mjs --out "$OUT/bench-wasm.json" 2> "$OUT/bench-wasm.log"
echo "wasm32-simd128 rc=$?" >> "$OUT/status.txt"
./build/liquidlight_metal --out "$OUT/bench-metal.json" > "$OUT/bench-metal-cross.json" 2> "$OUT/bench-metal.log"
echo "metal rc=$?" >> "$OUT/status.txt"
./build/bench_glass_shatter_o0 --n 100,10000 --backend-name cpu-c11-O0 --out "$OUT/bench-o0.json" 2> "$OUT/bench-o0.log"
echo "cpu-c11-O0 rc=$?" >> "$OUT/status.txt"

uptime > "$OUT/uptime-end.txt"
date -u +%Y-%m-%dT%H:%M:%SZ > "$OUT/finished.txt"
