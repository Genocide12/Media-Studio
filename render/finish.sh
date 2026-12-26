#!/usr/bin/env bash
set -euo pipefail
assets=${1:?path to local assets}
output=${2:-NextGen-Cats.mp4}
python3 render/mix.py "$assets"
ffmpeg -v error -y -i mix.wav -af loudnorm=I=-14:TP=-3:LRA=8 -ar 48000 master.wav
ffmpeg -v error -threads 3 -i silent.mp4 -pix_fmt rgb24 -f rawvideo - | \
python3 render/titles.py "$assets/fonts" | \
ffmpeg -loglevel warning -stats -stats_period 4 -y -f rawvideo -pix_fmt rgb24 -s 1080x1920 -r 60 -i - -i master.wav \
 -vf scale=out_color_matrix=bt709 -colorspace bt709 -color_trc bt709 -color_primaries bt709 -pix_fmt yuv420p \
 -c:v libx264 -preset veryfast -crf 16 -threads 5 -c:a aac -b:a 224k -movflags +faststart \
 -metadata title="NextGen • Я хотел всего одного кота" "$output"
