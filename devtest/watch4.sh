#!/bin/bash
# Teste 540p + PREIMPORT (config do roadmap que deu 30 FPS em 28/11): ~5 min de amostras.
ADB='E:/Hokkaido Fork/android-sdk/platform-tools/adb.exe'
D='/e/SotC-Android/devtest'
S="$D/watch4.txt"
: > "$S"
# prefs 540p + preimport via extra_env (XML pronto, sem sed)
B64=$(base64 -w0 "$D/sotc_launcher_540_pre.xml")
"$ADB" -s 4f6cb7c9 shell "run-as io.github.ajncsystem.sotc sh -c 'echo $B64 | base64 -d > shared_prefs/sotc_launcher.xml'"
"$ADB" -s 4f6cb7c9 shell "run-as io.github.ajncsystem.sotc cat shared_prefs/sotc_launcher.xml" >> "$S" 2>&1
"$ADB" -s 4f6cb7c9 shell "am force-stop io.github.ajncsystem.sotc; logcat -c; am start -n io.github.ajncsystem.sotc/.LauncherActivity --ez autostart true" >> "$S" 2>&1
for i in 1 2 3 4 5; do
  sleep 60
  pid=$("$ADB" -s 4f6cb7c9 shell "ps -A -o PID,NAME | grep sotc:game | awk '{print \$1}'" | head -1)
  {
    echo "=== t=${i}min pid=${pid:-MORTO} ==="
    if [ -n "$pid" ]; then
      "$ADB" -s 4f6cb7c9 shell "dumpsys meminfo $pid" 2>/dev/null | grep -a 'TOTAL' | head -1
    fi
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'SOTC SCREEN FPS' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'arena guest' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'retired imported' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'Buffer cache:' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT 2>/dev/null | grep -a 'SOTC output' | tail -1
    "$ADB" -s 4f6cb7c9 logcat -d 2>/dev/null | grep -a -i 'SIGSEGV\|has died\|F DEBUG' | tail -1
  } >> "$S" 2>&1
done
# screenshot seguro em binario via exec-out
"$ADB" -s 4f6cb7c9 exec-out screencap -p > "$D/sotc_screen4.png"
"$ADB" -s 4f6cb7c9 logcat -d -s SotC-RT > "$D/logcat_sotcrt_run4.txt" 2>/dev/null
"$ADB" -s 4f6cb7c9 logcat -d > "$D/logcat_full_run4.txt" 2>/dev/null
p=$("$ADB" -s 4f6cb7c9 shell "ps -A -o PID,NAME | grep sotc:game | awk '{print \$1}'" | head -1)
echo "=== final pid=${p:-MORTO} ===" >> "$S"
if [ -n "$p" ]; then "$ADB" -s 4f6cb7c9 shell "dumpsys meminfo $p" 2>/dev/null | grep -a 'TOTAL' | head -1 >> "$S"; fi
echo -n "LMK lines: " >> "$S"; grep -a -i -c 'lowmemorykiller\|am_low_memory' "$D/logcat_full_run4.txt" >> "$S" 2>/dev/null || echo 0 >> "$S"
echo DONE >> "$S"
