# Área: Processamento (CPU, threads, calor)

**Estado (03/12/2026):** o quadro é limitado pela **CPU da thread de desenho** (GpuDraw ~75% de um
núcleo, ~27–36 ms por quadro), não pela GPU. Odin 3 sempre no **modo de desempenho padrão** (CPU ~2,2
GHz; o usuário não quer o modo máximo, por calor).

## CPU por thread (01/12, demonstração)

| Thread | CPU |
|---|---|
| GpuDraw (desenho) | ~75% |
| GpuComm (processador de comandos) | ~65% |
| GpuReco (gravador) | ~48% |
| sndx_out_thread (mixer de som do jogo, via FEX) | ~37% |
| 4 × JobWorker do jogo | ~30–36% cada |

## Feito

| Mudança | Efeito | Commit / variável |
|---|---|---|
| Menos despertares do gravador | ~+3 FPS | `3193f35`, `SOTC_REC_WAKE_EVERY` |
| Alvo de drenagem do processador de comandos | menos syscalls | `09f1daa` |
| Dica de desempenho do Android (ADPF), alvo 33 ms | clocks estáveis | `38c8953`, `SOTC_PERF_HINT` |
| Trava `pthread_rwlock` nas marcas da GPU | +0,8 FPS | `3dc92d4` |
| `isb` tirado do relógio `cntvct` | medição correta | — |
| Sem giro nas travas | CPU 5,60 → 4,82 núcleos (−14%), mesmo FPS | `8019312`, `SOTC_MUTEX_SPIN_US=0` |

## Testado e descartado

| Tentativa | Resultado |
|---|---|
| Afinidade de threads a núcleos | pior |
| `-ftls-model=initial-exec` | o Android recusa carregar a biblioteca |
| Gravador gira 300 µs antes de dormir (`SOTC_REC_SPIN_US`) | ruído (+0,7 / −0,04) |
| Acordar o gravador a cada 32 (`SOTC_REC_WAKE_EVERY=32`) | ruído |
| `mprotect` nos envios de buffer | sem ganho |
| userfaultfd write-protect | indisponível no kernel 6.6 |
| Port AOT (Daedalus v0.2.0) | 12–16 FPS contra ~23 no nosso: o AOT não é o caminho |

## Próximos

- Som do jogo (`sndx_out_thread`, 37% sem giro): o maior consumidor que sobra fora do desenho.
- Atalhos de CPU do port AOT (ROADMAP item 2), meta: thread de desenho ≤ 27 ms.

## Ferramentas

- `tools/cpu_ab.sh`-style: CPU do processo por `/proc/<pid>/stat` (ver RELATORIO 01/12).
- Perfil por linha: `simpleperf record -t <tid GpuDraw> -g` + `llvm-addr2line` (ver REGISTRO §6).
