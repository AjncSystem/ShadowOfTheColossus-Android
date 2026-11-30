#!/bin/bash
# watch8: APK novo (a8c0576 + dc138a2), 540p, import ligado (default), SOTC_FPS=1 + DRAW_SPLIT=1.
# Mede FPS, mortes, VRAM e o split da thread de desenho. 6 min.
ADB='E:/Hokkaido Fork/android-sdk/platform-tools/adb.exe'
D='/e/SotC-Android/devtest'
S="$D/watch8.txt"
: > "$S"
B64=$(base64 -w0 "$D/sotc_launcher_540_final.xml")
"$ADB" -s 4f6cb7c9 shell "run-as io.github.ajncsystem.sotc sh -c 'echo $B64 | base64 -d > shared_prefs/sotc_launcher.xml'"
"$ADB" -s 4f6cb7c9 shell "run-as io.github.ajncsystem.sotc cat shared_prefs/sotc_launcher.xml" >> "$S" 2>&1
"$ADB" -s 4f6cb7c9 shell "am force-stop io.github.ajncsystem.sotc; logcat -c; am start -n io.github.ajncsystem.sotc/.LauncherActivity --ez autostart true" >> "$S" 2>&1
for i in 1 2 3 4 5 6; do
  sleep 60
  pid=$("$ADB" -s 4f6cb7c9 shell "ps -A -o PID,NAME | grep sotc:game | awk '{print \$1}'" | head -1)
  {
    echo "=== t=${i}min pid=${pid:-MORTO} ==="
    if [ -n "$pid" ]; then
      "$ADB" -s 4f6cb7c9 shell "dumpsys meminfo $pid" 2>/dev/null | grep -a 'TOTAL' | head -1
    fi
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'PERF' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'SOTC SCREEN FPS' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'PC memory' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'SOTC VRAM' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'threads per frame' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d 2>/dev/null | grep -a -E 'Heap 0 \(video\)|exited cleanly|STOP:|has died.*sotc|SIGSEGV|F DEBUG' | tail -2
  } >> "$S" 2>&1
done
"$ADB" -s 4f6cb7c9 exec-out screencap -p > "$D/sotc_screen8.png"
"$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT > "$D/logcat_sotcrt_run8.txt" 2>/dev/null
"$ADB" -s 4f6cb7c9 logcat -d > "$D/logcat_full_run8.txt" 2>/dev/null
p=$("$ADB" -s 4f6cb7c9 shell "ps -A -o PID,NAME | grep sotc:game | awk '{print \$1}'" | head -1)
echo "=== final pid=${p:-MORTO} ===" >> "$S"
echo -n "pids distintos no log: " >> "$S"; grep -a -o 'Start proc [0-9]*:io.github.ajncsystem.sotc:game' "$D/logcat_full_run8.txt" | grep -a -o '[0-9]*' | sort -u | wc -l >> "$S"
echo -n "exited cleanly: " >> "$S"; grep -a -c 'exited cleanly' "$D/logcat_full_run8.txt" >> "$S"
echo -n "Heap video critical: " >> "$S"; grep -a -c 'Heap 0 (video)' "$D/logcat_full_run8.txt" >> "$S"
echo -n "STOP lines: " >> "$S"; grep -a -c 'STOP:' "$D/logcat_full_run8.txt" >> "$S"
echo -n "FPS medio (PERF): " >> "$S"; grep -a 'PERF' "$D/logcat_sotcrt_run8.txt" | grep -a -oE '[0-9]+(\.[0-9]+)? FPS' | awk '{s+=$1; n++} END {if(n) printf "%.1f (n=%d)\n", s/n, n; else print "n/a"}' >> "$S"
echo -n "FPS medio (SCREEN): " >> "$S"; grep -a 'SOTC SCREEN FPS' "$D/logcat_sotcrt_run8.txt" | grep -a -oE 'now [0-9]+' | awk '{s+=$2; n++} END {if(n) printf "%.1f (n=%d)\n", s/n, n; else print "n/a"}' >> "$S"
echo DONE >> "$S"
