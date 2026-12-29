#!/bin/bash
# Puts the live wallpaper player into a folder: mpv.exe, vulkan-1.dll and a
# shader compiler. Runs in GitHub Actions on Windows. Usage: get-player.sh <folder>
set -e
out=${1:?folder}; mkdir -p "$out" player
file=mpv-x86_64-20261210-git-afd386480c.7z
sum=f91b579ecbbf620c7dcd4de100e5a79589fb5ea224e9d2e95c78c792d5eea63a
# The author of these mpv builds removes old files, so a copy is kept in the release "komponenty".
if ! gh release download komponenty --pattern "$file" --dir player --clobber; then
  curl -fsSL -o "player/$file" "https://github.com/shinchiro/mpv-winbuild-cmake/releases/download/20261210/$file"
  echo "$sum  player/$file" | sha256sum -c -
fi
echo "$sum  player/$file" | sha256sum -c -
7z x -y -oplayer/mpv "player/$file" > /dev/null
cp player/mpv/mpv.exe "$out/"

# mpv does not start without the Vulkan loader. A graphics driver usually
# installs it, but not always, so the official one goes along.
if curl -fsSL -o player/vulkan.zip https://sdk.lunarg.com/sdk/download/latest/windows/vulkan-runtime-components.zip; then
  7z e -y -oplayer/vulkan player/vulkan.zip -r 'x64/vulkan-1.dll' '*/x64/vulkan-1.dll' > /dev/null
  cp player/vulkan/vulkan-1.dll "$out/"
else
  echo "LunarG is not reachable, using the loader that comes with Chrome"
  cp "$(ls -d /c/Program\ Files/Google/Chrome/Application/*/vulkan-1.dll | tail -1)" "$out/"
fi
# Some graphics cards need a separate shader compiler.
cp "$(find player/mpv -iname 'd3dcompiler_4*.dll' | head -1)" "$out/" 2> /dev/null || cp /c/Windows/System32/d3dcompiler_47.dll "$out/"
ls -la "$out"
