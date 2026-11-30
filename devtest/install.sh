#!/usr/bin/env bash
# Installs the freshly built debug APK on the device.
set -eu
ADB="/e/Hokkaido Fork/android-sdk/platform-tools/adb.exe"
APK="E:/SotC-Android/app/build/outputs/apk/debug/app-debug.apk"
ls -la "$APK"
"$ADB" install -r "$APK"
"$ADB" shell "am force-stop io.github.ajncsystem.sotc"
echo "installed"
