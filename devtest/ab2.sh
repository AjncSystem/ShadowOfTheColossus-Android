#!/usr/bin/env bash
# The A/B of the WRITE_DATA fence-epoch change, alternating the two variants so that the
# device temperature drifts the same way for both. One game session per variant.
set -u
ADB="/e/Hokkaido Fork/android-sdk/platform-tools/adb.exe"
PKG=io.github.ajncsystem.sotc
PREFS=sotc_launcher.xml
SECS=140
TMP="E:/SotC-Android/devtest/tmp"
BASE="SOTC_FPS=1 SOTC_DRAW_SPLIT=1 SOTC_VIS_DIRECT=1 SOTC_VIS_DIRECT_ORDER=1"
mkdir -p "$TMP"

temp() {
    "$ADB" shell 'for z in /sys/class/thermal/thermal_zone*; do cat $z/type; cat $z/temp; done' 2>/dev/null |
        awk '/cpu-/ {getline v; if (v+0 > m) m = v+0} END {printf "%.0f", m/1000}'
}

set_env() {
    "$ADB" shell "am force-stop $PKG" >/dev/null 2>&1
    "$ADB" shell "run-as $PKG cat shared_prefs/$PREFS" > "$TMP/prefs.xml" 2>/dev/null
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

run() { # $1 = label, $2 = extra_env
    set_env "$2"
    "$ADB" shell "input keyevent KEYCODE_WAKEUP" >/dev/null 2>&1
    "$ADB" shell "wm dismiss-keyguard" >/dev/null 2>&1
    "$ADB" logcat -c >/dev/null 2>&1
    local t0=$(temp)
    "$ADB" shell "am start -n $PKG/.LauncherActivity --ez autostart true" >/dev/null 2>&1
    sleep "$SECS"
    local out="E:/SotC-Android/devtest/ab_$1_$(date +%H%M%S).txt"
    "$ADB" logcat -d -v time > "$out" 2>/dev/null
    local t1=$(temp)
    # The gameplay samples only: the title screen runs at the 30 FPS cap.
    local stats
    stats=$(grep -oE "SOTC FPS [0-9.]+ at [0-9]+s; [0-9]+ cmds/frame" "$out" |
            awk '$6+0 > 1000 {print $3" "$6}' |
            awk '{f[NR]=$1; c[NR]=$2} END {if (NR==0) {print "none"; exit}
                 for (i=1;i<=NR;i++) for (j=i+1;j<=NR;j++) if (f[j]<f[i]) {t=f[i];f[i]=f[j];f[j]=t}
                 printf "n=%d median=%.1f min=%.1f max=%.1f cmds~%d", NR, f[int((NR+1)/2)], f[1], f[NR], c[int((NR+1)/2)]}')
    echo "$1: $stats | temp ${t0}->${t1} C | $out"
    "$ADB" shell "am force-stop $PKG" >/dev/null 2>&1
    sleep 10
}

for round in 1 2; do
    run "old$round" "$BASE SOTC_WRITE_FENCE_EPOCH=1"
    run "new$round" "$BASE"
done
echo "AB DONE"
