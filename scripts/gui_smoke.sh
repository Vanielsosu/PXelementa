#!/usr/bin/env bash
# Headless GUI smoke test: starts Xvfb, opens a 32x32 canvas, paints with the
# pencil, saves a TGA project and exports a PNG, then writes screenshots.
#
# Requirements: Xvfb, xdotool, ffmpeg (Arch: xorg-server-xvfb xdotool ffmpeg).
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build}"
OUT_DIR="${OUT_DIR:-$ROOT/docs/screenshots}"
DISPLAY_NUM="${GUI_DISPLAY:-121}"
SCREEN="${GUI_SCREEN:-1400x900x24}"
WORK="$BUILD_DIR/gui-smoke"
mkdir -p "$OUT_DIR" "$WORK"

export GDK_BACKEND=x11
export GSETTINGS_BACKEND=memory
export XDG_CONFIG_HOME="$WORK/xdg-config"
export XDG_CACHE_HOME="$WORK/xdg-cache"
export PXELEMENTA_CONFIG="$WORK/settings.json"
export PXELEMENTA_SETTINGS="$BUILD_DIR/settings/pxelementa-settings"
export PXELEMENTA_OUTPUT_DIR="$WORK/output"
mkdir -p "$XDG_CONFIG_HOME" "$XDG_CACHE_HOME" "$PXELEMENTA_OUTPUT_DIR"

Xvfb ":$DISPLAY_NUM" -screen 0 "$SCREEN" -nolisten tcp >"$WORK/xvfb.log" 2>&1 &
XVFB_PID=$!
cleanup() {
    kill "$APP_PID" 2>/dev/null || true
    kill "$XVFB_PID" 2>/dev/null || true
}
trap cleanup EXIT
sleep 1

DISPLAY=":$DISPLAY_NUM" "$BUILD_DIR/pxelementa" --new 32 >"$WORK/editor.log" 2>&1 &
APP_PID=$!
sleep 2

shot() {
    DISPLAY=":$DISPLAY_NUM" ffmpeg -loglevel error -f x11grab \
        -video_size "${SCREEN%x*}" -i ":$DISPLAY_NUM" -frames:v 1 -y "$1"
}

# Select a warm palette colour (row 2, column 3 of the PICO-8 grid), paint a
# short diagonal stroke, then screenshot.
DISPLAY=":$DISPLAY_NUM" xdotool mousemove 101 439 click 1
for i in $(seq 0 11); do
    DISPLAY=":$DISPLAY_NUM" xdotool mousemove $((640 + i * 9)) $((320 + i * 9)) click 1
done
sleep 0.5
shot "$WORK/painted.png"
cp "$WORK/painted.png" "$OUT_DIR/editor-painted.png"

# Regression guard for the old Ctrl+Z crash: undo, draw again, undo, redo,
# then undo again. The editor must stay alive.
DISPLAY=":$DISPLAY_NUM" xdotool key ctrl+z
sleep 0.3
DISPLAY=":$DISPLAY_NUM" xdotool mousemove 800 500 click 1
sleep 0.2
DISPLAY=":$DISPLAY_NUM" xdotool key ctrl+z
sleep 0.3
DISPLAY=":$DISPLAY_NUM" xdotool key ctrl+shift+z
sleep 0.3
DISPLAY=":$DISPLAY_NUM" xdotool key ctrl+z
sleep 0.3
kill -0 "$APP_PID" 2>/dev/null || { echo "error: editor crashed during undo/redo" >&2; exit 1; }

# Ctrl+S opens the save dialog; Ctrl+L types an absolute path.
DISPLAY=":$DISPLAY_NUM" xdotool key ctrl+s
sleep 1
DISPLAY=":$DISPLAY_NUM" xdotool key ctrl+l
sleep 0.3
DISPLAY=":$DISPLAY_NUM" xdotool type --delay 10 "$WORK/stroke.tga"
DISPLAY=":$DISPLAY_NUM" xdotool key Return
sleep 0.8
DISPLAY=":$DISPLAY_NUM" xdotool key Return
sleep 1

# Ctrl+E exports a PNG next to the project.
DISPLAY=":$DISPLAY_NUM" xdotool key ctrl+e
sleep 1
DISPLAY=":$DISPLAY_NUM" xdotool key ctrl+l
sleep 0.3
DISPLAY=":$DISPLAY_NUM" xdotool type --delay 10 "$WORK/stroke.png"
DISPLAY=":$DISPLAY_NUM" xdotool key Return
sleep 0.8
DISPLAY=":$DISPLAY_NUM" xdotool key Return
sleep 1

shot "$WORK/final.png"
cp "$WORK/final.png" "$OUT_DIR/editor-final.png"
[[ -d "$WORK/output" ]] || { echo "error: output folder was not created" >&2; exit 1; }
rmdir "$PXELEMENTA_OUTPUT_DIR" 2>/dev/null || true
[[ -s "$WORK/stroke.tga" ]] || { echo "error: TGA was not written" >&2; exit 1; }
[[ -s "$WORK/stroke.png" ]] || { echo "error: PNG was not written" >&2; exit 1; }
echo "ok: $WORK/stroke.tga and $WORK/stroke.png"
