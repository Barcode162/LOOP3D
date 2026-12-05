#!/usr/bin/env bash
# WG2: two machines cook the same island to the byte. The cook (engine/geometry/land.cpp) is built natively (this
# computer's chip, fused multiply-add allowed by -march=native and turned off by the cook itself) and as WebAssembly
# with threads (run by Node, the same .wasm the phone runs), and every land is cooked with 1 and with 8 threads.
# Every fingerprint must agree, and seed 1 at 129 cells must be the one tests/land_test.cpp pins.
#   tools/land_bytes.sh [out-dir]      (needs Emscripten: source /opt/emsdk/emsdk_env.sh)
set -euo pipefail
cd "$(dirname "$0")/.."
OUT="${1:-build/land_bytes}"
mkdir -p "$OUT"
SRC="tools/land_bytes.cpp engine/geometry/land.cpp engine/geometry/mesh.cpp engine/core/math.cpp"
c++ -std=c++20 -O3 -march=native -pthread -I. $SRC -o "$OUT/land_bytes_native"
em++ -std=c++20 -O3 -pthread -I. $SRC -sENVIRONMENT=node -sPTHREAD_POOL_SIZE=8 -sINITIAL_MEMORY=536870912 \
  -sALLOW_MEMORY_GROWTH=1 -sEXIT_RUNTIME=1 -o "$OUT/land_bytes.js" 2> >(grep -v "pthreads-mem-growth" >&2 || true)
JOBS="129 1 1  129 1 8  257 1 1  257 1 8  257 2 1  257 2 8  513 3 1  513 3 8  1025 1 1  1025 1 8"
"$OUT/land_bytes_native" $JOBS > "$OUT/native.txt"
node "$OUT/land_bytes.js" $JOBS > "$OUT/wasm.txt"
node tools/land_bytes.js "$OUT/native.txt" "$OUT/wasm.txt" 456b6cd8e20c4730
