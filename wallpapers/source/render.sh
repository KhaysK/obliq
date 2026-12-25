#!/bin/bash
# Draws every wallpaper again. Needs gcc and ffmpeg. Usage: ./render.sh <output folder> [scene ...]
set -e
here=$(cd "$(dirname "$0")" && pwd); out=${1:?output folder}; shift || true; mkdir -p "$out/previews"
tool=$(mktemp -d)/wallpapers
gcc -O3 -march=native -ffast-math -fopenmp "$here/wallpapers.c" -o "$tool" -lm
raw="-f rawvideo -pix_fmt rgb24"; bt="-colorspace bt709 -color_primaries bt709 -color_trc bt709 -color_range tv"
want() { [ ${#scenes[@]} -eq 0 ] || [[ " ${scenes[*]} " == *" $1 "* ]]; }
scenes=("$@")
for s in mountains milkyway dunes forest waves-dark waves-light; do
  want $s || continue
  "$tool" $s 3840 2160 0 1 1 | ffmpeg -v error -y $raw -s 3840x2160 -i - -frames:v 1 -pix_fmt yuvj444p -q:v 2 "$out/$s.jpg"
  ffmpeg -v error -y -i "$out/$s.jpg" -vf scale=640:360:flags=area -pix_fmt yuvj420p -q:v 3 "$out/previews/$s.jpg"
  echo "$s done"
done
for row in "silk 600 18" "snow 480 21" "sea 420 20" "mist 480 19" "aurora 480 20"; do # scene, frames in the loop, quality
  set -- $row; want $1 || continue
  "$tool" $1 2560 1440 0 $2 $2 | ffmpeg -v error -y $raw -s 2560x1440 -r 30 -i - -vf scale=out_color_matrix=bt709:out_range=tv,format=yuv420p \
    -c:v libx264 -preset medium -crf $3 -g 120 -aq-mode 3 -deblock -1:-1 $bt -movflags +faststart -an "$out/$1.mp4"
  ffmpeg -v error -y -ss 1 -i "$out/$1.mp4" -frames:v 1 -vf scale=640:360:flags=area,format=yuvj420p -q:v 3 "$out/previews/$1.jpg"
  echo "$1 done"
done
