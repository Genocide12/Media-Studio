#!/usr/bin/env bash
# Clean plate, without external assets. Run from repository root.
set -euo pipefail
g++ -std=c++17 -O3 -march=native -ffast-math -fopenmp render/voxel.cpp -o voxel
width=${1:-1080}
height=$((width*16/9))
frames=${2:-1200}
output=${3:-silent.mp4}
./voxel "$width" 0 "$frames" | ffmpeg -y -hide_banner -loglevel warning -stats_period 10 -stats \
  -f rawvideo -pix_fmt rgb24 -s "${width}x${height}" -r 60 -i - \
  -vf scale=out_color_matrix=bt709 -colorspace bt709 -color_trc bt709 -color_primaries bt709 \
  -pix_fmt yuv420p -c:v libx264 -preset ultrafast -crf 12 -threads 3 "$output"
test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$output")" = "$frames"
