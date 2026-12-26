#!/bin/bash
# Puts the program that draws scenes, web pages and the music wallpaper into a
# folder: frame-tools.exe from frame-rust. Runs in GitHub Actions on Windows.
# Usage: get-scenes.sh <folder>
set -e
out=${1:?folder}; mkdir -p "$out" player
file=frame-rust-v3.3.0-win64-portable.zip
sum=f624b4a0cac1efeb67090083489faa1d7d183e0e1d5f67565ec21516652be137
# A copy is kept in the release "komponenty", in case the author removes the file.
if ! gh release download komponenty --pattern "$file" --dir player --clobber; then
  curl -fsSL -o "player/$file" "https://github.com/aliumutidiz/frame-rust/releases/download/v3.3.0/$file"
  echo "$sum  player/$file" | sha256sum -c -
  gh release upload komponenty "player/$file" --clobber
fi
echo "$sum  player/$file" | sha256sum -c -
7z x -y -oplayer/scenes "player/$file" > /dev/null
# Its libmpv (100 MB) is only for films, and we have a player for those.
cp player/scenes/bin/frame-tools.exe "$out/"
cp player/scenes/LICENSE "$out/LICENSE.txt"
cp player/scenes/THIRD_PARTY_NOTICES.txt "$out/"
ls -la "$out"
