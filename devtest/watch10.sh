#!/bin/bash
# watch10: repete a run 9 (VIS_DIRECT) para ver se o crash de carregamento se reproduz.
# Amostra a cada 30 s nos primeiros 3 min (fase de carregamento) e de 1 em 1 min depois.
ADB='E:/Hokkaido Fork/android-sdk/platform-tools/adb.exe'
D='/e/SotC-Android/devtest'
S="$D/watch10.txt"
: > "$S"
B64=$(base64 -w0 "$D/sotc_launcher_540_vis.xml")
"$ADB" -s 4f6cb7c9 shell "run-as io.github.ajncsystem.sotc sh -c 'echo $B64 | base64 -d > shared_prefs/sotc_launcher.xml'"
"$ADB" -s 4f6cb7c9 shell "am force-stop io.github.ajncsystem.sotc; logcat -c; am start -n io.github.ajncsystem.sotc/.LauncherActivity --ez autostart true" >> "$S" 2>&1
for i in $(seq 1 7); do
  sleep 30
  pid=$("$ADB" -s 4f6cb7c9 shell "ps -A -o PID,NAME | grep sotc:game | awk '{print \$1}'" | head -1)
  {
    echo "=== t=$((i*30))s pid=${pid:-MORTO} ==="
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'SOTC FPS ' | tail -1 | cut -c1-160
    "$ADB" -s 4f6cb7c9 logcat -d 2>/dev/null | grep -a -E 'Fatal signal|exited cleanly|STOP:|Heap 0 \(video\)|F DEBUG' | tail -2
  } >> "$S" 2>&1
done
for i in 4 5 6 7 8; do
  sleep 60
  pid=$("$ADB" -s 4f6cb7c9 shell "ps -A -o PID,NAME | grep sotc:game | awk '{print \$1}'" | head -1)
  {
    echo "=== t=$((210+i*60))s pid=${pid:-MORTO} ==="
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'PERF' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'threads per frame' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'SOTC SCREEN FPS' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d 2>/dev/null | grep -a -E 'Fatal signal|exited cleanly|STOP:|Heap 0 \(video\)|F DEBUG' | tail -2
  } >> "$S" 2>&1
done
"$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT > "$D/logcat_sotcrt_run10.txt" 2>/dev/null
"$ADB" -s 4f6cb7c9 logcat -d > "$D/logcat_full_run10.txt" 2>/dev/null
echo -n "pids distintos: " >> "$S"; grep -a -o 'Start proc [0-9]*:io.github.ajncsystem.sotc:game' "$D/logcat_full_run10.txt" | grep -a -o '[0-9]*' | sort -u | wc -l >> "$S"
echo -n "Fatal signal: " >> "$S"; grep -a -c 'Fatal signal' "$D/logcat_full_run10.txt" >> "$S"
echo -n "exited cleanly: " >> "$S"; grep -a -c 'exited cleanly' "$D/logcat_full_run10.txt" >> "$S"
echo -n "FPS medio (SCREEN): " >> "$S"; grep -a 'SOTC SCREEN FPS' "$D/logcat_sotcrt_run10.txt" | grep -a -oE 'now [0-9]+' | awk '{s+=$2; n++} END {if(n) printf "%.1f (n=%d)\n", s/n, n; else print "n/a"}' >> "$S"
echo DONE >> "$S"
