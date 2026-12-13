#!/usr/bin/env bash
# Build the headless Kronk 7" UI and save screenshots (PNG) to ./shots/.
#   ./render-shots.sh
set -euo pipefail
cd "$(dirname "$0")"
BIN=~/.local/share/uv/tools/esphome-device-builder/bin
OUT="$PWD/shots"
"$BIN/esphome" compile kronk-7in-shots.yaml > .shots-compile.log 2>&1 \
  || { tr '\r' '\n' < .shots-compile.log | grep -vE 'glyphs|\\\\u0|and 1 more' | tail -20; exit 1; }
rm -rf "$OUT"; mkdir -p "$OUT"
ESPHOME_SNAPSHOT_DIR="$OUT" SDL_VIDEODRIVER=dummy timeout 30 \
  ./.esphome/build/kronk-7in-shots/.pioenvs/kronk-7in-shots/program > "$OUT/run.log" 2>&1 || true
for f in "$OUT"/*.bmp; do
  "$BIN/python" -I -c 'import sys; from PIL import Image; Image.open(sys.argv[1]).save(sys.argv[1][:-4] + ".png")' "$f"
  rm "$f"
done
ls "$OUT"/*.png
