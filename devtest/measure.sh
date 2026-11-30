#!/usr/bin/env bash
# Runs the game on the device with the draw-phase diagnostics and captures the log.
# Usage: bash devtest/measure.sh [seconds] [env-extra] [tag]
set -u
ADB="/e/Hokkaido Fork/android-sdk/platform-tools/adb.exe"
PKG=io.github.ajncsystem.sotc
PREFS=sotc_launcher.xml
SECS="${1:-200}"
EXTRA="${2:-SOTC_FPS=1 SOTC_DRAW_SPLIT=1 SOTC_TICKWATCH=1 SOTC_DRAW_PHASES=1}"
TAG="${3:-run}"
TMP="E:/SotC-Android/devtest/tmp"
mkdir -p "$TMP"
OUT="E:/SotC-Android/devtest/measure_${TAG}_$(date +%H%M%S).txt"

echo "=== stopping app ==="
"$ADB" shell "am force-stop $PKG" >/dev/null 2>&1

echo "=== reading prefs ==="
"$ADB" shell "run-as $PKG cat shared_prefs/$PREFS" > "$TMP/prefs.xml" 2>/dev/null
BYTES=$(wc -c < "$TMP/prefs.xml")
echo "prefs bytes: $BYTES"
if [ "$BYTES" -lt 50 ]; then echo "ABORT: prefs empty"; exit 1; fi

python3 - "$EXTRA" "$TMP/prefs.xml" > "$TMP/prefs_new.xml" <<'PY'
import re, sys
extra, path = sys.argv[1], sys.argv[2]
src = open(path, encoding='utf-8').read()
line = '<string name="extra_env">%s</string>' % extra
if 'name="extra_env"' in src:
    src = re.sub(r'<string name="extra_env">.*?</string>', line, src, count=1, flags=re.S)
else:
    src = src.replace('</map>', line + '</map>')
sys.stdout.write(src)
PY
if [ ! -s "$TMP/prefs_new.xml" ]; then echo "ABORT: patched prefs empty"; exit 1; fi

echo "=== writing prefs back ==="
"$ADB" shell "run-as $PKG sh -c 'cat > shared_prefs/$PREFS'" < "$TMP/prefs_new.xml" 2>/dev/null
CHECK=$("$ADB" shell "run-as $PKG cat shared_prefs/$PREFS" 2>/dev/null | wc -c)
echo "prefs after: $CHECK bytes"
if [ "$CHECK" -lt 50 ]; then echo "ABORT: write failed"; exit 1; fi
"$ADB" shell "run-as $PKG cat shared_prefs/$PREFS" 2>/dev/null | grep -o '<string name="extra_env">[^<]*</string>'

echo "=== launching ==="
"$ADB" shell "am start -n $PKG/.LauncherActivity --ez autostart true" 2>&1 | head -2

echo "=== capturing $SECS s ==="
sleep "$SECS"
"$ADB" logcat -d -v time > "$OUT" 2>/dev/null
echo "log: $OUT ($(wc -l < "$OUT") lines)"

echo "=== summary ==="
grep -E "SOTC (FPS |FRAMES |DRAWPHASE|DRAW SPLIT per frame|threads per frame|GPU BUSY|GPU IDLE BY|FASTBIND|SCREEN FPS)" "$OUT" | tail -45
