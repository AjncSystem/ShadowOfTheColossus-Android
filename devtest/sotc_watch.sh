#!/bin/bash
# Coleta amostras de FPS/RSS do jogo no Odin 3 por ~7 min e salva os logs no PC.
ADB='E:/Hokkaido Fork/android-sdk/platform-tools/adb.exe'
D='/e/SotC-Android/devtest'
mkdir -p "$D"
S="$D/samples.txt"
: > "$S"
for i in 1 2 3 4 5 6 7; do
  sleep 60
  pid=$("$ADB" -s 4f6cb7c9 shell ps -A -o PID,NAME 2>/dev/null | grep 'sotc:game' | awk '{print $1}' | head -1)
  {
    echo "=== t=${i}min pid=${pid:-MORTO} ==="
    if [ -n "$pid" ]; then
      "$ADB" -s 4f6cb7c9 shell dumpsys meminfo "$pid" 2>/dev/null | grep -a -E 'TOTAL' | head -2
    fi
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'SOTC SCREEN FPS' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a -E 'PERF|minuto' | tail -2
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'arena guest' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a -i 'memory usage\|memória' | tail -1
  } >> "$S" 2>&1
done
"$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT > "$D/logcat_sotcrt.txt" 2>/dev/null
"$ADB" -s 4f6cb7c9 logcat -d > "$D/logcat_full.txt" 2>/dev/null
"$ADB" -s 4f6cb7c9 pull /data/data/io.github.ajncsystem.sotc/files/user/last_run.log "$D/last_run.log" >/dev/null 2>&1
p=$("$ADB" -s 4f6cb7c9 shell ps -A -o PID,NAME 2>/dev/null | grep 'sotc:game' | awk '{print $1}' | head -1)
echo "=== final pid=${p:-MORTO} ===" >> "$S"
echo -n "LMK/lowmemory lines in full logcat: " >> "$S"
grep -a -i -c 'lowmemorykiller\|am_low_memory' "$D/logcat_full.txt" >> "$S" 2>/dev/null || echo 0 >> "$S"
echo DONE >> "$S"
