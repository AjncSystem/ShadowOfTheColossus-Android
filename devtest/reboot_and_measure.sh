#!/usr/bin/env bash
# Reboots the device (the graphics stack is wedged after the low memory killer), waits for it
# and runs the game until it reaches the gameplay scene.
set -u
ADB="/e/Hokkaido Fork/android-sdk/platform-tools/adb.exe"
PKG=io.github.ajncsystem.sotc

echo "=== rebooting the device ==="
"$ADB" reboot
"$ADB" wait-for-device
for i in $(seq 1 60); do
    boot=$("$ADB" shell "getprop sys.boot_completed" 2>/dev/null | tr -d '\r')
    [ "$boot" = "1" ] && break
    sleep 3
done
echo "device booted (sys.boot_completed=$boot)"
sleep 10
"$ADB" shell "input keyevent KEYCODE_WAKEUP" >/dev/null 2>&1
"$ADB" shell "wm dismiss-keyguard" >/dev/null 2>&1
"$ADB" shell "dumpsys window displays | grep mCurrentFocus"

bash E:/SotC-Android/devtest/reach.sh 140 8 \
    "SOTC_FPS=1 SOTC_DRAW_SPLIT=1 SOTC_VIS_DIRECT=1 SOTC_VIS_DIRECT_ORDER=1"
