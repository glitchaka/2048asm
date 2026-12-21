#!/usr/bin/env bash
set -euo pipefail
export SDL_AUDIODRIVER=dummy
export SDL_VIDEODRIVER=x11
export XDG_DATA_HOME="$(mktemp -d)"
./gel-merge-linux &
pid=$!
trap 'kill "$pid" 2>/dev/null || true; rm -rf "$XDG_DATA_HOME"' EXIT
wid=""
for i in $(seq 1 100); do
  wid="$(xdotool search --onlyvisible --pid "$pid" 2>/dev/null | head -n1 || true)"
  [ -n "$wid" ] && break
  sleep 0.1
done
test -n "$wid"
xdotool windowfocus --sync "$wid"
sleep 1
xdotool mousemove --window "$wid" 240 190
xdotool keydown Shift_L click 1 keyup Shift_L
xdotool type --delay 100 test
sleep 2
xdotool key 1
sleep 3
xdotool key 2
sleep 5
xdotool key Escape
sleep 1
csv="$XDG_DATA_HOME/ButtClapDev/GelMerge/stress.csv"
test -s "$csv"
awk -F, 'NR>1 && $2==2 && $7>0 {fill=1} NR>1 && $2==3 && $4>0 {ramp=1} END {exit !(fill && ramp)}' "$csv"
# Back in normal menu, Escape exits.
xdotool key Escape
for i in $(seq 1 40); do
  if ! kill -0 "$pid" 2>/dev/null; then wait "$pid"; exit 0; fi
  sleep 0.1
done
exit 1
