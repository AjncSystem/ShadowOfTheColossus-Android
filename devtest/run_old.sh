#!/usr/bin/env bash
# The A/B: the same APK, the old behaviour (SOTC_WRITE_FENCE_EPOCH=1) and the new one.
set -u
cd E:/SotC-Android
NEW_ENV="SOTC_FPS=1 SOTC_DRAW_SPLIT=1 SOTC_VIS_DIRECT=1 SOTC_VIS_DIRECT_ORDER=1"
OLD_ENV="$NEW_ENV SOTC_WRITE_FENCE_EPOCH=1"
bash devtest/reach.sh 140 3 "$OLD_ENV" > devtest/reach_old.log 2>&1
echo "--- old ---"
cat devtest/reach_old.log
