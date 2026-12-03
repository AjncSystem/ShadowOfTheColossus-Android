#!/usr/bin/env bash
# checagem.sh [apk] [minutos da demonstração, padrão 8] [pasta de saída]
# Bateria de conferência da sessão principal antes de publicar:
#   1. FPS parado (jogo direto, câmera parada no Santuário): média das linhas SOTC FPS de 60 a 100 s
#   2. Imagem: captura aos 100 s (conferir a fachada, a grama e o cavalo)
#   3. Demonstração em movimento (tools/attract_bench.sh): quedas, quadros > 50 ms, pior quadro,
#      FPS médio e a menor memória livre
# Pega o cadeado do Odin (tools/odin_lock.sh) e devolve as configurações do launcher ao fim.
set -u
DIR="$(cd "$(dirname "$0")" && pwd)"
A="${ADB:-/e/Hokkaido Fork/android-sdk/platform-tools/adb.exe}"
P=io.github.ajncsystem.sotc
APK="${1:-$DIR/../app/build/outputs/apk/debug/app-debug.apk}"
MIN="${2:-8}"
OUT="${3:-${TMP:-/tmp}/checagem_$(date +%Y%m%d_%H%M)}"
mkdir -p "$OUT"

bash "$DIR/odin_lock.sh" pegar checagem || exit 1
trap 'bash "$DIR/odin_lock.sh" soltar >/dev/null' EXIT

prefs() { MSYS_NO_PATHCONV=1 timeout 20 "$A" shell "run-as $P cat shared_prefs/sotc_launcher.xml" 2>/dev/null; }
setenv() { MSYS_NO_PATHCONV=1 timeout 20 "$A" shell "run-as $P sed -i 's#<string name=\"extra_env\">[^<]*</string>#<string name=\"extra_env\">$1</string>#' shared_prefs/sotc_launcher.xml"; }
OLD_ENV=$(prefs | sed -n 's#.*<string name="extra_env">\([^<]*\)</string>.*#\1#p')
trap 'setenv "$OLD_ENV"; bash "$DIR/odin_lock.sh" soltar >/dev/null' EXIT

echo "== instalando $(basename "$APK")"
timeout 150 "$A" install -r "$APK" | tail -1
ver=$(timeout 10 "$A" shell dumpsys package $P | sed -n 's/.*versionName=//p' | head -1 | tr -d '\r')
echo "   versão no aparelho: $ver"

echo "== 1. FPS parado (100 s)"
setenv "SOTC_FPS=1"
timeout 10 "$A" shell am force-stop $P; timeout 10 "$A" logcat -c
timeout 10 "$A" shell am start -n $P/.LauncherActivity --ez autostart true >/dev/null
sleep 100
fps=$(timeout 20 "$A" logcat -d -s SotC-RT:I | awk '/SOTC FPS/ { for(i=1;i<=NF;i++){ if($i=="FPS") f=$(i+1); if($i=="at"){t=$(i+1); sub("s;","",t)} } if(t+0>=60){s+=f;n++} } END { if(n) printf "%.1f", s/n; else print "sem leitura" }')
echo "   FPS médio (60–100 s): $fps"
echo "== 2. Imagem"
timeout 30 "$A" exec-out screencap -p > "$OUT/santuario.png"
echo "   captura: $OUT/santuario.png"
alive=$(timeout 10 "$A" shell pidof $P:game | tr -d '\r')
[ -z "$alive" ] && echo "   ATENÇÃO: o jogo não está rodando aos 100 s"
timeout 10 "$A" shell am force-stop $P

echo "== 3. Demonstração em movimento ($MIN min)"
SHOTS="$OUT/demo" bash "$DIR/stutter_ab.sh" "$MIN" "SOTC_MEMWATCH_MS=5000 $OLD_ENV" | sed 's/^/   /'
minfree=$(timeout 20 "$A" logcat -d -s SotC-Mem:I | awk '/t=/ { for(i=1;i<=NF;i++) if($i=="free"){f=$(i+1); if(!m||f<m)m=f} } END { print (m?m" GB":"sem leitura") }')
echo "   menor memória livre: $minfree"
echo "== fim. Capturas em $OUT"
