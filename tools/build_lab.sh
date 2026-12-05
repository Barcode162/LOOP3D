#!/usr/bin/env bash
# Builds the phone lab (WG1, docs/LAB.md) into <out>/ (default site/lab): its page and scripts, and the world cook
# as one WebAssembly file (lab_cook.js). Needs Emscripten (em++). tools/build_site.sh calls it.
set -euo pipefail
cd "$(dirname "$0")/.."
out="${1:-site/lab}"
mkdir -p "$out"
em++ -O3 -std=c++20 -I. web/lab/lab_cook.cpp engine/geometry/world_gen.cpp engine/geometry/land.cpp engine/geometry/mesh.cpp engine/core/math.cpp -o "$out/lab_cook.js" \
  -sMODULARIZE=1 -sEXPORT_NAME=createLabCook -sENVIRONMENT=worker,node -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=64MB \
  -sEXPORTED_FUNCTIONS=_lab_cook -sSINGLE_FILE=1
cp web/lab/lab.html "$out/index.html"
cp web/lab/lab_core.js web/lab/lab_gpu.js web/lab/lab_ui.js web/lab/lab_worker.js "$out/"
stamp="$(git rev-parse --short HEAD 2>/dev/null || echo dev) $(date -u +%F)"
sed -i "s|__BUILD__|$stamp|" "$out/index.html"
echo "the lab is in $out ($(du -sh "$out" | cut -f1))"
