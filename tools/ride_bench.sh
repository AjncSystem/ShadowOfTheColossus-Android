#!/usr/bin/env bash
# ride_bench.sh [laps] [extra env...]: Android port of the PC's tools/sotc_ride_bench.py.
# Wander is carried along a fixed ~5.8 km loop through the Forbidden Land (shrine, east, north,
# south-west, south, shrine) by the engine's setPlayerPos console command, 80 m above the ground,
# 2.5 m a step (~15 m/s, gallop speed): every run streams the same areas in the same order, with
# no pad input and no horse AI to drift. One lap takes ~280 s. Prints, every 30 s, the game's
# RAM (RSS + swap) and FPS, and whether the low memory killer closed it.
#
#   bash tools/ride_bench.sh 4 SOTC_CP_FREE_TASKS=1
set -u
A="${ADB:-/e/Hokkaido Fork/android-sdk/platform-tools/adb.exe}"
P=io.github.ajncsystem.sotc
LAPS="${1:-1}"; shift || true
ENV="SOTC_FPS=1 $*"
PLAN=route_ride.txt

pref() { MSYS_NO_PATHCONV=1 "$A" shell run-as $P sed -i "'s#<string name=\"$1\">[^<]*</string>#<string name=\"$1\">$2</string>#'" shared_prefs/sotc_launcher.xml; }
GAME=$(MSYS_NO_PATHCONV=1 "$A" shell run-as $P cat shared_prefs/sotc_launcher.xml | sed -n 's#.*<string name="game_dir">\([^<]*\)</string>.*#\1#p' | tr -d '\r')
OLD_CVARS=$(MSYS_NO_PATHCONV=1 "$A" shell run-as $P cat shared_prefs/sotc_launcher.xml | sed -n 's#.*<string name="engine_cvars">\([^<]*\)</string>.*#\1#p' | tr -d '\r')

# The plan (the engine loads it from app0, the game folder).
TMP=$(mktemp)
python - "$LAPS" > "$TMP" <<'EOF'
import math, sys
laps = int(sys.argv[1])
W = [(298, -198), (1387, -324), (294, 296), (-831, -996), (269, -909), (298, -198)]
SHRINE = 'setPlayerPos 298 -6 -198'
out = ['*stage "Ride"', 'waitForGameToStart', 'wait 8', SHRINE, 'wait 10', 'printPlayerPos']
for _ in range(laps):
    for (ax, az), (bx, bz) in zip(W, W[1:]):
        n = max(1, round(math.hypot(bx - ax, bz - az) / 2.5))
        for i in range(n):
            out += [f'setPlayerPos {ax + (bx - ax) * i / n:.1f} 80 {az + (bz - az) * i / n:.1f}', 'wait 0.1']
out += [SHRINE, 'wait 3', 'printPlayerPos', '*endstage']
print('\n'.join(out))
EOF
MSYS_NO_PATHCONV=1 "$A" push "$TMP" "$GAME/$PLAN" >/dev/null && rm -f "$TMP"

pref extra_env "$ENV"
pref engine_cvars "RetailBuild=0 automate_loadfile($PLAN) automate_go"
"$A" shell am force-stop $P; "$A" logcat -c
"$A" shell am start -n $P/.LauncherActivity --ez autostart true >/dev/null
end=$(( LAPS * 300 + 90 )); t=0
while [ $t -lt $end ]; do
  sleep 30; t=$((t + 30))
  pid=$("$A" shell pidof $P:game | tr -d '\r')
  if [ -z "$pid" ]; then
    echo "[$ENV] ${t}s: GAME GONE"; "$A" logcat -d | grep -i "lowmemorykiller\|SotC-RT" | tail -4; break
  fi
  m=$(MSYS_NO_PATHCONV=1 "$A" shell cat /proc/$pid/status | awk '/VmRSS/{r=$2}/VmSwap/{s=$2}END{printf "rss %d swap %d MB", r/1024, s/1024}')
  f=$("$A" logcat -d -s SotC-RT | grep "SOTC FPS" | tail -1 | awk '{for(i=1;i<=NF;i++)if($i=="FPS")print $(i+1)}')
  echo "[$ENV] ${t}s: $m fps $f"
done
pref extra_env "SOTC_FPS=1"
pref engine_cvars "$OLD_CVARS"
"$A" shell am force-stop $P
