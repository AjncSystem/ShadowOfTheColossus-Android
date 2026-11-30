#!/usr/bin/env bash
# Runs the game until one session reaches the gameplay scene (thousands of commands per frame)
# and keeps that log. The game crashes on load, loses the surface or is killed by the low memory
# killer in some sessions, so this retries.
# Usage: bash devtest/reach.sh [seconds-per-attempt] [attempts] [extra_env]
set -u
ADB="/e/Hokkaido Fork/android-sdk/platform-tools/adb.exe"
PKG=io.github.ajncsystem.sotc
PREFS=sotc_launcher.xml
SECS="${1:-150}"
ATTEMPTS="${2:-6}"
EXTRA="${3:-SOTC_FPS=1 SOTC_DRAW_SPLIT=1 SOTC_VIS_DIRECT=1 SOTC_VIS_DIRECT_ORDER=1}"
TMP="E:/SotC-Android/devtest/tmp"
mkdir -p "$TMP"

set_env() {
    "$ADB" shell "am force-stop $PKG" >/dev/null 2>&1
    "$ADB" shell "run-as $PKG cat shared_prefs/$PREFS" > "$TMP/prefs.xml" 2>/dev/null
    if [ "$(wc -c < "$TMP/prefs.xml")" -lt 50 ]; then echo "ABORT: prefs empty"; exit 1; fi
    python3 - "$1" "$TMP/prefs.xml" > "$TMP/prefs_new.xml" <<'PY'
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
    "$ADB" shell "run-as $PKG sh -c 'cat > shared_prefs/$PREFS'" < "$TMP/prefs_new.xml" 2>/dev/null
}

for attempt in $(seq 1 "$ATTEMPTS"); do
    echo "=== attempt $attempt ==="
    set_env "$EXTRA"
    # The screen has to be awake and without the shade on top, or the game never gets its surface.
    "$ADB" shell "input keyevent KEYCODE_WAKEUP" >/dev/null 2>&1
    "$ADB" shell "input keyevent KEYCODE_BACK" >/dev/null 2>&1
    "$ADB" shell "wm dismiss-keyguard" >/dev/null 2>&1
    "$ADB" logcat -c >/dev/null 2>&1
    "$ADB" shell "am start -n $PKG/.LauncherActivity --ez autostart true" >/dev/null 2>&1
    sleep "$SECS"
    out="E:/SotC-Android/devtest/reach_$(date +%H%M%S).txt"
    "$ADB" logcat -d -v time > "$out" 2>/dev/null
    best=$(grep -oE "SOTC FPS [0-9.]+ at [0-9]+s; [0-9]+ cmds/frame" "$out" |
           awk '{cmds=$6+0; fps=$3+0; if (cmds>max) {max=cmds; bf=fps}} END {print max"|"bf}')
    started=$(grep -c "SotC-Android M0 starting" "$out")
    echo "attempt $attempt: best=${best:-none} cmds/frame|fps | boot lines=$started | $out"
    if [ -n "$best" ] && [ "${best%%|*}" -gt 1000 ] 2>/dev/null; then
        echo "GAMEPLAY REACHED"
        echo "$out" > "$TMP/reached.txt"
        break
    fi
done
