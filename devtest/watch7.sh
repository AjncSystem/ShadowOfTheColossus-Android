#!/bin/bash
# watch7: igual a run 6 (SOTC_PC_MEMORY=0) + SOTC_DRAW_SPLIT=1 para ver para onde vai o tempo
# da thread de desenho (CPU vs esperas de GPU) e uploads de textura. 4 min.
ADB='E:/Hokkaido Fork/android-sdk/platform-tools/adb.exe'
D='/e/SotC-Android/devtest'
S="$D/watch7.txt"
: > "$S"
B64=$(base64 -w0 "$D/sotc_launcher_540_split.xml")
"$ADB" -s 4f6cb7c9 shell "run-as io.github.ajncsystem.sotc sh -c 'echo $B64 | base64 -d > shared_prefs/sotc_launcher.xml'"
"$ADB" -s 4f6cb7c9 shell "am force-stop io.github.ajncsystem.sotc; logcat -c; am start -n io.github.ajncsystem.sotc/.LauncherActivity --ez autostart true" >> "$S" 2>&1
for i in 1 2 3 4; do
  sleep 60
  pid=$("$ADB" -s 4f6cb7c9 shell "ps -A -o PID,NAME | grep sotc:game | awk '{print \$1}'" | head -1)
  {
    echo "=== t=${i}min pid=${pid:-MORTO} ==="
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'PERF' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'threads per frame' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'DRAW SPLIT per frame' | tail -1 | cut -c1-600
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'SOTC SCREEN FPS' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d 2>/dev/null | grep -a -E 'exited cleanly|STOP:|Heap 0 \(video\)|F DEBUG' | tail -2
  } >> "$S" 2>&1
done
"$ADB" -s 4f6cb7c9 exec-out screencap -p > "$D/sotc_screen7.png"
"$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT > "$D/logcat_sotcrt_run7.txt" 2>/dev/null
"$ADB" -s 4f6cb7c9 logcat -d > "$D/logcat_full_run7.txt" 2>/dev/null
echo -n "exited cleanly: " >> "$S"; grep -a -c 'exited cleanly' "$D/logcat_full_run7.txt" >> "$S"
echo -n "FPS medio (PERF): " >> "$S"; grep -a 'PERF' "$D/logcat_sotcrt_run7.txt" | grep -a -oE '[0-9]+(\.[0-9]+)? FPS' | awk '{s+=$1; n++} END {if(n) printf "%.1f (n=%d)\n", s/n, n; else print "n/a"}' >> "$S"
echo DONE >> "$S"
