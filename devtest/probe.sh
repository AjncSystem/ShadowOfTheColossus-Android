#!/usr/bin/env bash
# Device probe: state of the app, its preferences and the last log lines.
ADB="/e/Hokkaido Fork/android-sdk/platform-tools/adb.exe"
PKG=io.github.ajncsystem.sotc

echo "=== adb devices ==="
"$ADB" devices

echo "=== package ==="
"$ADB" shell "dumpsys package $PKG | grep -E 'versionName|lastUpdateTime'" 2>&1 | head -5

echo "=== running? ==="
"$ADB" shell "pidof $PKG" 2>&1 | head -3

echo "=== shared_prefs files ==="
"$ADB" shell "run-as $PKG ls shared_prefs/" 2>&1 | head -5

echo "=== preferences ==="
"$ADB" shell "run-as $PKG cat shared_prefs/$PKG\\_preferences.xml" 2>&1 | head -60

echo "=== data dirs ==="
"$ADB" shell "ls /sdcard/Android/data/$PKG/files/" 2>&1 | head -10

echo "=== thermals ==="
"$ADB" shell "dumpsys thermalservice | head -12" 2>&1 | head -14
