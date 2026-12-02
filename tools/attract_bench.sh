#!/usr/bin/env bash
# attract_bench.sh <minutes> [extra env...]: Android version of the PC's sotc_bench_attract.sh.
# The intro film is skipped by holding X; on the title screen, with no input, the game plays its
# attract demo: Agro and Wander ride across the map on the same route every time. Every 30 s
# prints the game's RAM (RSS + swap) and FPS; says when the game closes (low memory killer).
# Screenshots every 2 min go to $SHOTS (default: the system temp folder).
#
#   bash tools/attract_bench.sh 20 SOTC_CP_FREE_TASKS=1
set -u
A="${ADB:-/e/Hokkaido Fork/android-sdk/platform-tools/adb.exe}"
P=io.github.ajncsystem.sotc
MIN="${1:-10}"; shift || true
PAD=/data/user/0/$P/files/pad.txt
ENV="SOTC_FPS=1 BB_PAD_FILE=$PAD${*:+ $*}"
SHOTS="${SHOTS:-${TMP:-/tmp}/attract}"; mkdir -p "$SHOTS"

prefs() { MSYS_NO_PATHCONV=1 "$A" shell "run-as $P sed -i $1 shared_prefs/sotc_launcher.xml"; }
prefs "'s#<string name=\"extra_env\">[^<]*</string>#<string name=\"extra_env\">$ENV</string>#; s#<boolean name=\"skip_film\" value=\"true\" />#<boolean name=\"skip_film\" value=\"false\" />#'"
"$A" shell am force-stop $P; "$A" logcat -c
MSYS_NO_PATHCONV=1 "$A" shell "run-as $P sh -c ': > $PAD'"
"$A" shell am start -n $P/.LauncherActivity --ez autostart true >/dev/null
# The intro film is skipped by holding X (from 15 s to 30 s); released before the title screen,
# where X would start the game.
sleep 15; MSYS_NO_PATHCONV=1 "$A" shell "run-as $P sh -c 'echo cross > $PAD'"
sleep 15; MSYS_NO_PATHCONV=1 "$A" shell "run-as $P sh -c ': > $PAD'"
t=30
while [ $t -lt $((MIN * 60)) ]; do
  sleep 30; t=$((t + 30))
  "$A" shell input keyevent KEYCODE_WAKEUP  # the screen must stay on (it went dark mid-run)
  pid=$("$A" shell pidof $P:game | tr -d '\r')
  if [ -z "$pid" ]; then
    echo "[$ENV] ${t}s: GAME GONE"; "$A" logcat -d | grep -i "lowmemorykiller\|Fatal\|SotC-RT" | tail -4; break
  fi
  m=$(MSYS_NO_PATHCONV=1 "$A" shell cat /proc/$pid/status | awk '/VmRSS/{r=$2}/VmSwap/{s=$2}END{printf "rss %d swap %d MB", r/1024, s/1024}')
  avail=$("$A" shell cat /proc/meminfo | awk '/MemAvailable/{printf "%d", $2/1024}')
  f=$("$A" logcat -d -s SotC-RT | grep "SOTC FPS" | tail -1 | awk '{for(i=1;i<=NF;i++)if($i=="FPS")print $(i+1)}')
  echo "[$ENV] ${t}s: $m, free $avail MB, fps ${f:-?}"
  [ $((t % 120)) -eq 0 ] && "$A" exec-out screencap -p > "$SHOTS/attract_${t}s.png"
done
prefs "'s#<string name=\"extra_env\">[^<]*</string>#<string name=\"extra_env\">SOTC_FPS=1</string>#; s#<boolean name=\"skip_film\" value=\"false\" />#<boolean name=\"skip_film\" value=\"true\" />#'"
"$A" shell am force-stop $P
