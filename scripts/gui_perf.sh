#!/usr/bin/env bash
# GUI stress test: create many tabs, paint random strokes, measure responsiveness
# and memory.  Runs headless on Xvfb.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build}"
BIN="${BIN:-$BUILD_DIR/pxelementa}"
TABS="${TABS:-20}"
STROKES="${STROKES:-40}"
DISPLAY_NUM="${GUI_DISPLAY:-$(shuf -i 240-320 -n 1)}"
D=":$DISPLAY_NUM"

if [[ ! -x "$BIN" ]]; then
    echo "error: $BIN not built; run ./build.sh first" >&2
    exit 1
fi

WORK="$BUILD_DIR/gui-perf"
rm -rf "$WORK"
mkdir -p "$WORK/config" "$WORK/output" "$WORK/cache" "$WORK/runtime"
chmod 700 "$WORK/runtime"

export GDK_BACKEND=x11
export GSETTINGS_BACKEND=memory
export XDG_CONFIG_HOME="$WORK/config"
export XDG_CACHE_HOME="$WORK/cache"
export XDG_RUNTIME_DIR="$WORK/runtime"
export TMPDIR="$WORK"
export PXELEMENTA_CONFIG="$WORK/settings.json"
export PXELEMENTA_OUTPUT_DIR="$WORK/output"

cleanup() {
    if [[ -n "${APP_PID:-}" ]] && kill -0 "$APP_PID" 2>/dev/null; then
        kill "$APP_PID" 2>/dev/null || true
        wait "$APP_PID" 2>/dev/null || true
    fi
    if [[ -n "${XVFB_PID:-}" ]] && kill -0 "$XVFB_PID" 2>/dev/null; then
        kill "$XVFB_PID" 2>/dev/null || true
        wait "$XVFB_PID" 2>/dev/null || true
    fi
}
trap cleanup EXIT

Xvfb "$D" -screen 0 1400x900x24 -nolisten tcp >"$WORK/xvfb.log" 2>&1 &
XVFB_PID=$!
sleep 2
if ! DISPLAY="$D" xdpyinfo >/dev/null 2>&1; then
    echo "error: Xvfb failed" >&2
    exit 1
fi

DISPLAY="$D" "$BIN" --new 32 >"$WORK/editor.log" 2>&1 &
APP_PID=$!
sleep 2

now_ns() { date +%s%N; }
tab_start=$(now_ns)
for _ in $(seq 1 "$TABS"); do
    DISPLAY="$D" xdotool key ctrl+n
    sleep 0.18
    DISPLAY="$D" xdotool key Return
    sleep 0.22
done
tab_end=$(now_ns)
tab_ms=$(( (tab_end - tab_start) / 1000000 ))

draw_start=$(now_ns)
for i in $(seq 1 "$STROKES"); do
    x=$((500 + RANDOM % 420))
    y=$((300 + RANDOM % 300))
    dx=$((RANDOM % 60 - 30))
    dy=$((RANDOM % 60 - 30))
    DISPLAY="$D" xdotool mousemove "$x" "$y" mousedown 1 \
        mousemove $((x + dx)) $((y + dy)) mouseup 1
    if (( i % 10 == 0 )); then
        DISPLAY="$D" xdotool key ctrl+z
    fi
done
draw_end=$(now_ns)
draw_ms=$(( (draw_end - draw_start) / 1000000 ))

sleep 0.5
if ! kill -0 "$APP_PID" 2>/dev/null; then
    echo "FAIL: editor exited during stress test" >&2
    tail -5 "$WORK/editor.log" >&2 || true
    exit 1
fi
rss_kb=$(awk '/VmRSS/ {print $2}' "/proc/$APP_PID/status" 2>/dev/null || echo "?")
DISPLAY="$D" ffmpeg -loglevel error -f x11grab -video_size 1400x900 \
    -i "$D" -frames:v 1 -y "$WORK/gui-perf.png"

echo "gui_perf: $TABS tabs in ${tab_ms} ms ($(( tab_ms / (TABS + 1) )) ms/tab)"
echo "gui_perf: $STROKES random strokes + $(( STROKES / 10 )) undos in ${draw_ms} ms"
echo "gui_perf: RSS ${rss_kb} kB, screenshot $WORK/gui-perf.png"

if (( tab_ms > 30000 )); then
    echo "FAIL: tab creation too slow" >&2
    exit 1
fi
if (( draw_ms > 30000 )); then
    echo "FAIL: painting too slow" >&2
    exit 1
fi
echo "ok: GUI stress test passed"
