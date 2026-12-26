#!/usr/bin/env bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
bash render/render.sh 540 300 "$tmp/plate.mp4"
python3 render/foley.py "$tmp/foley.wav"
ffmpeg -v error -y -i "$tmp/plate.mp4" -i "$tmp/foley.wav" \
  -map 0:v:0 -map 1:a:0 -c:v copy -af 'loudnorm=I=-16:TP=-2:LRA=7' \
  -c:a aac -profile:a aac_low -ar 44100 -ac 2 -b:a 160k -disposition:a:0 default \
  -movflags +faststart nextgen-preview.mp4
python3 render/verify_audio.py nextgen-preview.mp4 5
