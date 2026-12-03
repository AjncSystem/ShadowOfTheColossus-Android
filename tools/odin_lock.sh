#!/usr/bin/env bash
# odin_lock.sh pegar <área> | soltar | estado | forcar-soltar
# Cadeado do aparelho de teste (um Odin só para todas as sessões de área). Fica no próprio
# aparelho (/data/local/tmp/sotc_odin_lock, criado com mkdir, que é atômico), então vale entre
# sessões em pastas/worktrees diferentes. Um cadeado com mais de 3 h é considerado abandonado.
set -u
A="${ADB:-/e/Hokkaido Fork/android-sdk/platform-tools/adb.exe}"
D=/data/local/tmp/sotc_odin_lock
STALE_S=$((3 * 3600))
sh() { MSYS_NO_PATHCONV=1 timeout 20 "$A" shell "$1" 2>/dev/null | tr -d '\r'; }

if [ "$(timeout 15 "$A" get-state 2>/dev/null | tr -d '\r')" != "device" ]; then
  echo "Odin não conectado (adb não vê o aparelho)"; exit 3
fi

estado() {
  local info
  info=$(sh "cat $D/info 2>/dev/null")
  if [ -z "$info" ] && [ "$(sh "[ -d $D ] && echo sim")" != "sim" ]; then echo "livre"; return 1; fi
  echo "ocupado: ${info:-(sem informação)}"
  return 0
}

case "${1:-estado}" in
  pegar)
    area="${2:?uso: odin_lock.sh pegar <área>}"
    now=$(sh "date +%s")
    if [ "$(sh "mkdir $D 2>/dev/null && echo ok")" = "ok" ]; then
      sh "echo '$area desde $(date '+%d/%m %H:%M') ($now)' > $D/info" >/dev/null
      echo "pegou o Odin para: $area"; exit 0
    fi
    since=$(sh "cat $D/info 2>/dev/null" | sed -n 's/.*(\([0-9]*\)).*/\1/p')
    if [ -n "$since" ] && [ $((now - since)) -gt $STALE_S ]; then
      echo "cadeado abandonado (mais de 3 h): $(sh "cat $D/info")"; sh "rm -rf $D" >/dev/null
      exec "$0" pegar "$area"
    fi
    echo "Odin OCUPADO: $(sh "cat $D/info 2>/dev/null")"; exit 1 ;;
  soltar)
    sh "rm -rf $D" >/dev/null; echo "Odin livre" ;;
  forcar-soltar)
    echo "soltando à força: $(sh "cat $D/info 2>/dev/null")"; sh "rm -rf $D" >/dev/null ;;
  estado)
    estado ;;
  *)
    echo "uso: odin_lock.sh pegar <área> | soltar | estado | forcar-soltar"; exit 2 ;;
esac
