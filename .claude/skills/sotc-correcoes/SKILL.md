---
name: sotc-correcoes
description: Catálogo de correções e melhorias do SotC-Android (o que foi feito, a variável que desliga, o resultado medido e o que foi descartado). Use antes de propor ou testar qualquer correção (quedas, memória, SIGSEGV, FPS, imagem, launcher) e atualize-o a cada correção ou teste concluído.
---

# Correções e melhorias do SotC-Android

Leia antes de propor uma correção, para não repetir o que já foi tentado. **Toda correção ou teste
concluído entra aqui** (data, o que mudou, a variável que desliga, o resultado medido, o commit).
Detalhes completos: `docs/MEMORIA-QUEDAS.md`, `docs/RELATORIO.md`, `docs/REGISTRO.md`, `docs/areas/`.

## Como testar (padrão)

- Aparelho: AYN Odin 3, modo de desempenho padrão (nunca o máximo).
- Demonstração do cavalo: `tools/attract_bench.sh <min> [VAR=valor ...]` (segura X para pular a
  intro). Checagem antes de publicar: `tools/checagem.sh <apk debug> <min> <pasta>`.
- Cadeado do Odin: `bash tools/odin_lock.sh pegar|soltar|estado`.
- Como o jogo saiu: `adb shell dumpsys activity exit-info io.github.ajncsystem.sotc` — conte só o
  processo `:game`; `LOW_MEMORY` com importance=400 é o launcher, não o jogo. `SIGNALED status=11`
  é SIGSEGV (nem sempre deixa "Fatal signal" no logcat).
- Relatório de queda em arquivo: `adb exec-out run-as io.github.ajncsystem.sotc cat files/crash_last.txt`.
- Memória a cada N ms: `SOTC_MEMWATCH_MS`; arquivo `files/memlog.txt` / `memlog_prev.txt`.

## Ligadas por padrão (publicadas)

| Desde | Correção | Desliga | Resultado |
|---|---|---|---|
| v0.79 | Guarda do heap BPE no Android | `SOTC_HEAP_GUARD=0` | parte do pacote que levou 3/3 rodadas a 30 min |
| v0.79 | Páginas de arena de 1 MiB (eram 2) | `BB_NONSPARSE_ARENA_MB=2` | idem |
| v0.79 | Compactação de arenas <30% | `SOTC_ARENA_COMPACT_PCT=0` | idem; desligar não muda as quedas |
| v0.79 | Teto de staging grande (256 MB) | `SOTC_STAGING_LARGE_CAP_MB=0` | tira o pico de 0,5–0,9 GB em 1 s |
| v0.79 | Relatório de crash (logcat + `crash_last.txt`) | `SOTC_CRASH_REPORT=0` | grava thread, registradores, pilha, maps |
| v0.79.1 | Leitura de volta que pula páginas escritas pelo jogo | `SOTC_RB_SAFE=0` | reduziu o SIGSEGV, mas **não acabou** (voltou em 18:32 de 17/12) |
| — | Memória fria do guest | `SOTC_GUEST_COLD_MB=0` | **precisa ficar ligada**: sem ela morre por memória aos ~26 min |
| v0.82.1 | Limite de RAM volta a funcionar no APK release (`/proc/self/pagemap` negado, errno 13; `PR_SET_DUMPABLE` durante o open) | `SOTC_RAM_BUDGET_MB=0` | RSS aos 50 s 5,19 -> 1,21 GB no release. **Validar versão sempre com o APK release** e a linha "SOTC RAM: budget 6144" no log. Partida real do usuário (24/12): 71 min sem fechar; média 5,13 GB, máx. 6,59, livre mín. 0,49 |
| v0.82 | Saída automática pela tela (maior 16:9, teto 1440p) e 1440p na lista | escolher um tamanho fixo, ou `SOTC_OUTPUT_RES` | 7 saídas a 30 FPS no Odin; outras telas só simuladas |
| v0.81 | Troféus (cartão no canto superior direito, aba, som) | `SOTC_TROPHIES=0` | conferido no Odin com troféus de teste (`SOTC_TROPHY_TEST=5,20@30`); FPS sem A/B |
| idem | "Sair do jogo" na gaveta, espera o save e volta ao launcher | — | EXIT_SELF, launcher vivo ou morto |
| idem | Fontes zh/ko ao trocar o idioma dentro do jogo | — | antes apareciam '�' |
| branch `claude/area-outros-trofeus-sair` (23/12, não publicado) | Menu do jogo mostra e troca a textura Média; o mip muda na hora | — | mips 3/2/1 no log do Odin; Máxima sem rodada longa |
| launcher | Textura "Média (mais leve)" = LOD 3 no perfil leve | escolher Alta | 30 min sem queda, imagem certa; não muda a memória de forma medível |

## Desligadas (experimentais, por variável)

| Item | Liga | Por que ficou desligado |
|---|---|---|
| GC parte 2 (texturas tiled escritas pela GPU, shadPS4 #3396/#5473/#5820) | `SOTC_GC_TILED=1` | 3/3 sem queda e sem textura corrompida, mas não abre memória |
| Coleta de texturas por memória livre | `SOTC_TEX_FREE_MB` | piorou a folga (0,11–0,28 GB) |
| Detector de carga de área | `SOTC_LOAD_RSS_MB` | dispara ~3 s antes do salto: tarde demais |
| Teto rígido na carga | `SOTC_LOAD_CAP_MB` | 800 trava o jogo (17 FPS); 450 quase não age |
| Pilha do host maior | `SOTC_HOST_STACK_MB` | 16 MB não resolve o SIGSEGV |
| Teto de arenas | `SOTC_ARENA_MAX_MB` | piorou (SIGSEGV e morte por memória) |
| GC de textura a 40% + LOD 3 (18/12) | `SOTC_VRAM_GC_PERCENT=40 SOTC_LOD_LEVEL=3` | 2/3 mortes por memória (base 4/6): não muda |
| Compactação com pouca memória (18/12, f36ea83) | `SOTC_LOWFREE_COMPACT_PCT=60` | 1/3 mortes (base 4/6), livre mín. igual, FPS igual: inconclusivo |
| Teto de arenas 1100 + compactação 60 (19/12) | `SOTC_ARENA_MAX_MB=1100 SOTC_LOWFREE_COMPACT_PCT=60` | reprovado: livre mín. 28 MB, 1 morte, 28,5 FPS; noite com 60 sozinho: mortes a cada 30–45 min |
| Memória fria em pageout (19/12) | `SOTC_GUEST_COLD_MODE=pageout` | 1 rodada: 0 mortes, livre mín. 378 MB (base 339), FPS igual: diferença pequena |
| **Orçamento de RAM** (22/12, 325cf78; MEMORIA-QUEDAS 7j) | `SOTC_RAM_BUDGET_MB=0`, `BB_NONSPARSE_ARENA_KB=0`, `SOTC_STAGING_RING_PACK=0`, `SOTC_STAGING_LARGE_CAP_MB=256` desligam (padrão desde a v0.80: 6144, 64, 1, 128) | com o TSO, 4 × 45 min sem queda, pico 6644-6967 MB; **não passou na validação longa** (45 min: máx. 6727 MB, 13 s acima, 29,0 FPS, 0 mortes do jogo; 2ª: máx. 6473, 6 s acima, SIGSEGV 0xc4 aos ~28 min). 2 × 8 min a frio: máx. 6136/6028 MB, média ~4,75 GB, 28,9/29,3 FPS (sem orçamento 8393 MB e 29,7), 0 mortes, 0 SIGSEGV |
| **TSO vetorial e memcpy do FEX** (23/12, 45fa4e8; MEMORIA-QUEDAS 7j) | `SOTC_FEX_VECTOR_TSO=0`, `SOTC_FEX_MEMCPY_TSO=0` desligam (padrão ligadas desde a v0.80) | contra os SIGSEGV de ponteiro nulo/corrompido: 4 × 45 min sem SIGSEGV, 28,9-29,0 FPS, sem custo medível. **Não provado** (em 18/12 houve 6 × 45 min limpas sem ele) |
| **Relatório de queda ampliado** (23/12; MEMORIA-QUEDAS 7j) | `BB_WRITE_LOG=1` (escritas da GPU), `SOTC_CRASH_OBJECTS=0` desliga o objeto, `SOTC_CRASH_TEST_S=<s>` provoca uma queda de teste | testado com queda provocada: objeto inteiro e escritas da GPU no `crash_last.txt`; custo ~0,3 FPS (1 × 8 min) |
| Medidor de RAM | `SOTC_RAM_LOG=1` | `Shmem` menos GPU (kgsl) menos o de outros. **Nunca contar com mincore a cada segundo** (`SOTC_RAM_COUNT=1`): custa 1,5 FPS |
| Saída para o swap em fatias | `SOTC_RAM_SLICE_KB=16384` volta ao antigo | pedidos de 16 MB davam travadas de 0,6-0,8 s; em 256 KB, ~0,1 s |
| Heap nativo menor (22/12) | desligam: `SOTC_SHADER_PREFETCH_KEEP=1`, `SOTC_BOUNCE_KEEP=1` | sozinho não basta: ainda ~1,07 GB sem orçamento |
| Memória fria do jogo (`SOTC_GUEST_COLD_*`) | — | descoberto em 22/12: quase nunca alcança as páginas, que são mapeadas duas vezes; o orçamento substitui |
| Medir FPS a frio | — | começar com `skin` até 42 °C e registrar a temperatura; a quente custa ~0,5 FPS |
| Tudo ligado (19/12, 2×45 min) | ver MEMORIA-QUEDAS 7g | 0 mortes por memória em 2 rodadas (lmkd matou 211 outros processos), livre mín. ~340 MB, FPS 28,9–29,2; 1 SIGSEGV de ponteiro corrompido |
| Perfil "Estável" (19 otimizações de leitura de volta/DMA desligadas, 540p) | ver docs 6w | custa ~7 FPS e não resolve nenhuma das duas quedas |
| Importação de arenas | `SOTC_ARENA_IMPORT` | trava a GPU / some a grama / cavalo preto |
| Leitura direta após fusão de arenas (21/12) | `SOTC_RB_MERGE_SAFE` (ligada; `0` desliga) | a leitura levava ao jogo bytes da arena nova antes da cópia da GPU; teste forçado (`SOTC_RB_MERGE_TEST=20`): 4,7 de 8,0 MB errados sem a correção, 0 aplicados antes da cópia com ela. Tudo ligado 2 × 45 min (fc5500a): 0 mortes por memória, 0 SIGSEGV, FPS 29,0/29,1, livre mín. 340/355 MB; sem forçar ocorreu 0 e 4 vezes. **Não acaba com o SIGSEGV:** voltou em 21/12 22:48 com ela ligada (7i). Ligação com o SIGSEGV de 19/12 não provada (MEMORIA-QUEDAS 7h). A "corrida de mprotect" foi descartada: bits e mprotect já estão sob a mesma trava |
| Diagnóstico | `BB_WRITE_LOG=1`, `SOTC_VM_LOG` (anel de munmap/madvise/mprotect; 18/12: 6×45 min sem SIGSEGV, 4 mortes por memória, a66448e), `SOTC_FEX_SMC`, `SOTC_FEX_MULTIBLOCK=0` | só para caçada |

## O que se sabe das quedas (18/12/2026)

1. **Memória cheia (lmkd):** na troca de área, em 1 s surgem ~1050 arenas (335 MiB) e ~850
   imagens (+280 MB); ~1 GB das arenas é fragmentação. O jogo carrega a área nova antes de soltar a
   velha (RSS até 7 GB). Nenhuma variável segura; o caminho é código.
2. **SIGSEGV, ao menos 2 tipos:** (a) `...ff0`: estouro da pilha call/return do FEX (**não** é a tabela
   L2 desmapeada, como se dizia). Corrigido em 22/12 (efc5d85, `SOTC_CALLRET_RESET=0` desliga); teste
   forçado com `SOTC_CALLRET_TEST=1` passou; em 72 min sem forçar não houve estouro (MEMORIA-QUEDAS 7k);
   (b) ponteiros nulos/corrompidos no heap do jogo (nulo - 8, nulo + 0x10): **aberto**.
   A pilha do host e as leituras de volta da GPU foram descartadas como causa.

## Descartado (não repetir)

- Backport do "infinite stack growth" do FEX-2612: a regressão é de out/2026, posterior ao nosso FEX.
- "Nível 3 de textura estraga a grama": era do PC de outubro, antes do PR #288; no Android está certo.
- Limitar só por variáveis o pico de memória da troca de área.

## Fluxo

Pedido → sessão principal encaminha à área → a área testa no próprio branch e atualiza o documento
→ a principal integra, roda `tools/checagem.sh` e publica com o OK do usuário. Notas de release em
inglês no modelo da v0.78.7.
