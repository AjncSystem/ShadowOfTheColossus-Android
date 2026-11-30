# Relatório de trabalho

Leia antes de começar; atualize a cada passo (regra em `CLAUDE.md`). Relatório anterior de FPS:
`FPS-2026-11-29.md`.

## 30/11/2026 — branch `fix/arena-import-crash-memoria`

### Feito
| Commit | O quê | Verificado |
|---|---|---|
| `ebb63f9` | `prepare_jni.cpp`: `#include <vector>`, formato de log 64-bit, tratamento JNI do erro | compila |
| `5e8e5a2` | 38 arquivos que só tinham mudado de fim de linha voltaram ao CRLF do `main` (diff do branch: ~10,6 mil → ~3,8 mil linhas) | — |
| `148e80c` | `WRITE_DATA` volta a avançar a época do fence por padrão (`SOTC_WRITE_FENCE_EPOCH=0` desliga) | no aparelho: acabou o pisca de polígonos chapados |
| (amend) | `texture_cache`: `SOTC_GC_SUBTRACT_IMPORTED=0` para teste A/B; `vk_rasterizer.cpp` com os fins de linha do `main` | — |
| `a6bfe63` | carência de faltas (`SOTC_FAULT_GRACE`) **desligada por padrão**; `=1` liga | com `SOTC_FAULT_GRACE=0` no aparelho: fachada limpa em 2 capturas de frente, 20–23 FPS. **O default novo ainda não foi compilado/testado** (build interrompido) |
| `ae0be34` | reverte `2642d59` (passe leve do GC), que não liberava nada | — |

### Tentado e descartado (fachada do Santuário manchada)
- **Causa no branch, não no `main`**: no build do `main` a fachada fica limpa.
- `SOTC_GENERAL_SYNC=0`: jogo trava no carregamento. Teste inútil.
- `SOTC_GC_SUBTRACT_IMPORTED=0`: fachada limpa, mas VRAM vai a 6,9 GB e o jogo fecha (código 23).
  A conta antiga só escondia o defeito com as limpezas de emergência.
- `SOTC_RT_STASH=0` (estoque de imagens): continua manchada.
- Passe leve do GC (`2642d59`): libera 0 imagens (todas em uso); revertido.
- "Recarregar texturas" (F9 / menu Debug) **faz as manchas sumirem**: a textura estava velha em
  relação à memória do jogo. Isso levou à carência de faltas.

### Medições
- Base de FPS do branch (só `SOTC_FPS=1`): 21–23 FPS, ~6000 cmds/frame.
- O jogo trava ao carregar o campo em ~1 de 3 sessões (SIGSEGV em `BPE JobWorkerTh`), problema antigo.

### Falta
1. Compilar e instalar `a6bfe63` e confirmar a fachada limpa **sem** variável de ambiente;
   ver se a carência desligada aumenta os travamentos no carregamento (foi criada contra eles).
2. FPS: começar pelo `ObtainBuffer` (~6 ms/quadro), ver `FPS-2026-11-29.md` §5.
3. Launcher no aparelho está com `extra_env = SOTC_FPS=1 SOTC_FAULT_GRACE=0` (tirar o segundo).
4. `externals/FEX` tem alteração local não commitada (do usuário; não mexer).
