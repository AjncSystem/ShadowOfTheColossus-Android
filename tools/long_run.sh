#!/usr/bin/env bash
# long_run.sh <minutos> <pasta de saída> [env...]: uma rodada da demonstração (attract_bench.sh)
# gravando, durante a rodada, o logcat inteiro (main+system+crash) em <pasta>/logcat.txt, para não
# perder o tombstone de uma queda (o log do aparelho rola rápido). No fim: resumo da queda (sinal,
# pilha), saída do exit-info do processo do jogo e as linhas de memória/FPS do script.
#   bash tools/long_run.sh 35 /tmp/rodada1 SOTC_STAGING_LARGE_CAP_MB=256
set -u
A="${ADB:-/e/Hokkaido Fork/android-sdk/platform-tools/adb.exe}"
P=io.github.ajncsystem.sotc
MIN="$1"; OUT="$2"; shift 2
mkdir -p "$OUT"
"$A" logcat -b crash -c 2>/dev/null
# attract_bench.sh limpa o log no início; o leitor começa logo depois, em segundo plano.
( sleep 8;"$A" logcat -b main -b system -b crash -v time > "$OUT/logcat.txt" ) &
LP=$!
bash "$(dirname "$0")/attract_bench.sh" "$MIN" "$@" 2>&1 | tee "$OUT/bench.txt"
kill $LP 2>/dev/null; sleep 1
"$A" logcat -b crash -d > "$OUT/crash.txt" 2>/dev/null
"$A" shell dumpsys activity exit-info $P | grep -A3 "sotc:game" | head -8 > "$OUT/exitinfo.txt"
grep -n "Fatal signal\|backtrace\|  #[0-9][0-9] pc\|Abort message\|lowmemorykiller.*sotc\|SOTC staging cap\|device lost\|DeviceLost" \
  "$OUT/logcat.txt" | head -80 > "$OUT/resumo.txt"
echo "--- resumo ($OUT) ---"; cat "$OUT/resumo.txt" | head -40; cat "$OUT/exitinfo.txt"
