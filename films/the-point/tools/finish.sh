#!/bin/bash
# Joins the 12 pieces, levels the sound for phones (-16 LUFS) and writes the finished film with captions.
#   tools/finish.sh <outdir> <film.mp4> [crf]
set -e
OUT=$1; FILM=$2; CRF=${3:-23}
cd "$OUT"
ls parts/part_*.mp4 | sort | sed "s/^/file '/; s/$/'/" > parts.txt
ffmpeg -y -loglevel error -f concat -safe 0 -i parts.txt -c copy video_hq.mp4
M=$(ffmpeg -hide_banner -i mix.wav -af loudnorm=I=-16:TP=-1.5:LRA=11:print_format=json -f null - 2>&1 | sed -n '/^{/,/^}/p')
get() { echo "$M" | python3 -c "import json,sys;print(json.load(sys.stdin)['$1'])"; }
ffmpeg -y -loglevel error -i mix.wav -af "loudnorm=I=-16:TP=-1.5:LRA=11:measured_I=$(get input_i):measured_TP=$(get input_tp):measured_LRA=$(get input_lra):measured_thresh=$(get input_thresh):offset=$(get target_offset):linear=true,aresample=48000" -c:a pcm_s16le mix_norm.wav
ffmpeg -y -loglevel error -i video_hq.mp4 -i mix_norm.wav -i captions.srt -map 0:v -map 1:a -map 2:s \
  -c:v libx264 -preset slow -crf "$CRF" -maxrate 2500k -bufsize 5000k -x264-params aq-mode=3 -pix_fmt yuv420p \
  -colorspace bt709 -color_primaries bt709 -color_trc bt709 -profile:v high -level 4.1 \
  -c:a aac -b:a 128k -c:s mov_text -metadata:s:s:0 language=eng -metadata title="The Point of It All" \
  -movflags +faststart "$FILM"
ls -la "$FILM"
