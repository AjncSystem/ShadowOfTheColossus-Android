#!/usr/bin/env bash
# stutter_ab.sh <minutes> "<env A>" "<env B>" ...: one attract-demo run per configuration
# (tools/attract_bench.sh) and, from the game's "SOTC FRAMES" lines after the first 90 s, the
# frames over 50 ms (visible hitches), the worst frame and the average FPS. Says if the game closed.
set -u
A="${ADB:-/e/Hokkaido Fork/android-sdk/platform-tools/adb.exe}"
MIN="$1"; shift
for e in "$@"; do
  # shellcheck disable=SC2086
  out=$(bash "$(dirname "$0")/attract_bench.sh" "$MIN" $e 2>&1 | grep -c "GAME GONE")
  "$A" logcat -d -s SotC-RT:I > /tmp/stutter_$$.txt
  awk -v env="$e" -v gone="$out" '
    /SOTC FPS/ { for (i=1;i<=NF;i++) { if ($i=="FPS") f=$(i+1); if ($i=="at") { t=$(i+1); sub("s;","",t) } } if (t+0>=90) { fs+=f; fn++ } }
    /SOTC FRAMES/ { if (t+0>=90) { for (i=1;i<=NF;i++) { if ($i==">50") { n=$(i+2); sub(":","",n); h+=n } if ($i=="worst") { w=$(i+1)+0; if (w>wm) wm=w } } } }
    END { printf "[%s] travadas (>50 ms): %d | pior quadro %.0f ms | FPS medio %.1f | jogo caiu: %s\n", env, h, wm, (fn?fs/fn:0), (gone>0?"sim":"nao") }' /tmp/stutter_$$.txt
  rm -f /tmp/stutter_$$.txt
done
