#!/bin/bash
# Renders the whole film's pictures as 12 pieces, 4 at a time:  tools/render_all.sh <timeline.json> <outdir> [piece numbers...]
set -e
TL=$1; OUT=$2; shift 2
cd "$(dirname "$0")/.."
TOTAL=$(python3 -c "import json,math;print(math.ceil(json.load(open('$TL'))['duration']*30))")
N=12; SIZE=$(( (TOTAL + N - 1) / N ))
PIECES=${@:-$(seq 0 $((N-1)))}
for i in $PIECES; do a=$((i*SIZE)); b=$(( (i+1)*SIZE )); [ $b -gt $TOTAL ] && b=$TOTAL; echo "$i $a $b"; done |
  xargs -P 4 -n 3 sh -c 'X264_PRESET=veryfast X264_CRF=15 node tools/render.js video "'"$TL"'" "'"$OUT"'/part_$(printf %02d $0).mp4" $1 $2 2>&1 | grep -v "^\[" ; echo "piece $0 done"'
