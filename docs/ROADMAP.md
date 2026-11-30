# SotC-Android — Roadmap

## Status Atual (28/11/2026)

| Pilar | Status | Detalhes |
|-------|--------|----------|
| **Engineering/Release** | ✅ **CI funcional** | GitHub Actions: Host tests + Build APK (arm64-v8a) passam. Format check advisory (Win/Linux clang-format diff). Firebase Test Lab configurado (precisa secrets GCP). |
| **Desempenho (30 FPS)** | 🟡 **Parcial** | 26–30 FPS no Odin 3 frio (960x540, Turnip nativo com baricêntricas). Queda para 24–28 FPS a 70 °C. GPU ~13 ms/frame, CPU thread de desenho ~33 ms (gargalo). |
| **Estabilidade** | 🟡 **Parcial** | 4 min sem queda de GPU (arenas com memória própria). Surface lost corrigido. Ainda: jogo fecha no carregamento ~1/3 das partidas. |
| **Memória (8 GB)** | 🔴 **Não atingido** | 7,8 GB RSS no Odin 3 (12 GB). Duplicação ~2,3 GB (arenas espelhadas). Caminho Turnip nativo implementado mas **não ligado ao cache de buffers**. |
| **Compatibilidade** | 🟡 **Parcial** | Firebase Test Lab pronto para Pixel 9 (Adreno 750) e Galaxy S24 (Adreno 750). Precisa secrets GCP no GitHub. |

---

## Próximos Passos Prioritários

### 1. Ligar cache de buffers ao import Turnip (elimina ~2,3 GB)
**Arquivos:** `app/src/main/cpp/gpu/shadps4/video_core/buffer_cache/buffer_cache.cpp` (GetBackedArena, EnsureResident), `sotc_guest_memory.cpp`
- `GetBackedArena`: em vez de `MemoryType::Backed`, usar `SotcGuestMemory::GetBuffer` para o range do convidado
- `EnsureResident`: bindar os blocos no chunk importado correspondente (VAddr → backing via runtime)
- **Ganho esperado:** RSS ~5,5 GB → cabe em 8 GB com folga, 6 GB apertado

### 2. Fast paths de CPU do port AOT (resolve CPU 76%, GPU 1%, 70 °C)
**Arquivos:** `gpu/shim/stage_*.cpp` (novos), `stage_perf_fastpaths`, `stage_sotc_stage_spec_cpu`, `stage_sotc_flatbuf_reuse`, `stage_sotc_reg_snapshot`, `stage_sotc_rt_memo`
- Atalhos na montagem de comandos (binds, draws, dispatches)
- Memo de resolução de buffers (como `FindMemo` das texturas)
- `SOTC_DEPTH_FAST`, `SOTC_GBUFFER_FAST`
- **Meta:** thread de desenho ≤ 27 ms/frame para 30 FPS estável térmico

### 3. Turnip nativo com `VK_KHR_fragment_shader_barycentric` no Adreno 830
**Arquivo:** `patches/turnip/sotc_barycentric.py` (já implementa a extensão, mas o Adreno 830 não a habilita)
- Build do Turnip próprio (Mesa main + patches 8xx) com a extensão exposta no Adreno
- Elimina geometry shader (~20% do tempo de GPU, ~31 ms → ~25 ms)
- **Ganho esperado:** +5–7 FPS, GPU 13 ms → ~8 ms

### 4. Correções de estabilidade restantes
- Crash no carregamento (~1/3): capturar log com `bench.ps1`, investigar `VK_ERROR_DEVICE_LOST` ou OOM
- Low memory killer em aparelhos < 9 GB: perfil econômico mais agressivo, eviction de arena ociosa

### 5. Menu in-game (já funcional ✅)
- **Drawer lateral esquerdo** (estilo Eden): `SOTC_DRAWER=1` por padrão
- **FPS monitor** (barra topo): `SOTC_PERF_BAR=1` por padrão
- Opções: FPS (30/60/Unlimited), FPS monitor (Hidden/Shown), Upscaling (FSR 1/Bilinear), Sharpening (RCAS High/Med/Low/Off), Texturas (Off/High/Max), Frame pacing (Vblank/Smooth), Far shadows (Off/On), Full menu
- Acesso: swipe da borda esquerda, tap no handle, ou L3+R3 no gamepad
- Handle mais largo (32dp) com ícone hamburger + seta

---

## Roadmap Detalhado

### Q4 2026 (Dezembro)
| Item | Responsável | Estimativa |
|------|-------------|------------|
| Cache de buffers → import Turnip | Dev | 2–3 dias |
| Fast paths CPU (stage_perf_fastpaths + memo) | Dev | 5–7 dias |
| Turnip próprio com baricêntricas no Adreno 830 | Dev | 3–4 dias |
| Testes térmicos prolongados (1h+) | Dev | Contínuo |

### Q1 2027 (Janeiro–Março)
| Item | Responsável | Estimativa |
|------|-------------|------------|
| Firebase Test Lab: Pixel 9 + Galaxy S24 | Dev | 1 dia (após secrets GCP) |
| Keystore de release + assinatura | Dev | 1 dia |
| Publicação no GitHub (release v0.77) | Dev | 1 dia |
| Perfil econômico para 6–8 GB RAM | Dev | 2–3 dias |
| Correção crash carregamento | Dev | 2–3 dias |

### Q2 2027 (Abril–Junho)
| Item | Responsável | Estimativa |
|------|-------------|------------|
| Preparação de imagem no aparelho (scripts Python) | Dev | 1–2 semanas |
| AOT (bbrecomp) — opcional, ganho marginal se CPU fast paths resolverem | Dev | Pesquisa |
| Suporte a mais jogos (mesmo engine) | Dev | Pesquisa |

---

## Como Testar Localmente

```bash
# Build
.\build.ps1

# Instala e abre com autostart
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb shell am start -n io.github.ajncsystem.sotc/.LauncherActivity --ez autostart true

# Logs do drawer/perf bar
adb logcat -s SotC:V SotC-RT:V | grep -E "drawer|perf|FPS|Overlay"

# Benchmark térmico (precisa aparelho frio < 45°C)
tools/mem_probe.ps1
tools/bench.ps1
```

---

## Variáveis de Ambiente Úteis

| Variável | Padrão | Descrição |
|----------|--------|-----------|
| `SOTC_DRAWER` | `1` | Liga drawer lateral (0 = off) |
| `SOTC_PERF_BAR` | `1` | Liga barra de FPS no topo (0 = off) |
| `SOTC_PC_MEMORY` | `0` | Importa memória do jogo via Turnip (precisa cache ligado) |
| `SOTC_PC_MEMORY_CHUNK_MB` | `64` | Tamanho do chunk de import (1–128, potência de 2) |
| `SOTC_PC_MEMORY_PREIMPORT` | `0` | Pré-importa todos os chunks no boot |
| `SOTC_RENDER` | `1280x720` | Resolução interna (ex: 960x540) |
| `TU_DEBUG` | `nomultipos` | Flags do Turnip |
| `SOTC_FPS_CAP` | `30` | 30, 60, 0=unlimited |
| `SOTC_GPU_TIMES` | `0` | `1` = imprime tempos de GPU por passada |
| `SOTC_WRITE_FENCE_EPOCH` | `0` | `1` = um `WRITE_DATA` também avança o epoch do fence (comportamento antigo: cada uso de uma imagem GENERAL emite barreira) |

---

## Comandos Rápidos (adb shell)

```bash
# Abre drawer (simula L3+R3)
# (precisa injetar no runtime_pad.c via bbgpu_toggle_drawer)

# Liga/desliga perf bar
# (L3+R3 no gamepad ou SOTC_SET_TRIGGER com "fps=30")

# Muda FPS alvo
echo "fps=60" > /sdcard/Download/SOTC_SET_TRIGGER
```

---

## Dependências Externas

| Repo | Versão/Commit | Uso |
|------|---------------|-----|
| FEXCore | `f2b679f` | JIT x86-64→ARM64 |
| shadPS4 | `b4e7ae7` + patches SotC | Núcleo de vídeo (GCN→SPIR-V→Vulkan) |
| Turnip (Mesa) | `main` fdae82f + patches 8xx + `sotc_guest_import.py` + `sotc_barycentric.py` | Driver Vulkan |
| libadrenotools | main | Carrega Turnip do armazenamento do app |
| SDL3 | main | Janela, input, áudio |
| Zydis | 4.1.1 | Decodifica x86 no SRT walker / fault handler |

---

## Licença

GPL-2.0, como o SotC-PC. Nenhum arquivo do jogo, firmware ou chave da Sony entra no repositório.