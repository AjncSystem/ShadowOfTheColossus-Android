#!/usr/bin/env bash
# A/B of the WRITE_DATA fence-epoch change on the device: the same APK, the old behaviour
# (SOTC_WRITE_FENCE_EPOCH=1) and the new one. Retries while the game crashes on load.
# Usage: bash devtest/ab.sh [seconds] [attempts]
set -u
ADB="/e/Hokkaido Fork/android-sdk/platform-tools/adb.exe"
PKG=io.github.ajncsystem.sotc
PREFS=sotc_launcher.xml
SECS="${1:-200}"
ATTEMPTS="${2:-4}"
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

run_one() { # $1 = extra_env, $2 = tag
    local extra="$1" tag="$2"
    set_env "$extra"
    "$ADB" logcat -c >/dev/null 2>&1
    "$ADB" shell "am start -n $PKG/.LauncherActivity --ez autostart true" >/dev/null 2>&1
    sleep "$SECS"
    local out="E:/SotC-Android/devtest/ab_${tag}_$(date +%H%M%S).txt"
    "$ADB" logcat -d -v time > "$out" 2>/dev/null
    local crash
    crash=$(grep -c "Fatal signal" "$out")
    # The gameplay scene has thousands of commands per frame; the title screen a few hundred.
    # The best sample of the run is the one with the most commands per frame.
    local best
    best=$(grep -oE "SOTC FPS [0-9.]+ at [0-9]+s; [0-9]+ cmds/frame" "$out" |
           awk '{cmds=$5+0; fps=$2+0; if (cmds>max) {max=cmds; bf=fps}} END {print max" cmds/frame, "bf" FPS"}')
    echo "[$tag] $best | crashes=$crash | $out"
    if [ -n "$best" ] && [ "${best%% *}" -gt 1000 ] 2>/dev/null; then
        echo "[$tag] reached the gameplay scene"
        return 0
    fi
    return 1
}

for label in old new; do
    for attempt in $(seq 1 "$ATTEMPTS"); do
        if [ "$label" = "old" ]; then
            EXTRA="SOTC_FPS=1 SOTC_DRAW_SPLIT=1 SOTC_WRITE_FENCE_EPOCH=1"
        else
            EXTRA="SOTC_FPS=1 SOTC_DRAW_SPLIT=1"
        fi
        echo "=== $label attempt $attempt ==="
        if run_one "$EXTRA" "${label}${attempt}"; then
            break
        fi
    done
done
