# Área: Memória e estabilidade

**Estado (03/12/2026):** o último grande problema do port. O Android **fecha o jogo por falta de
RAM** (lowmemorykiller, SIGKILL) em sessões longas, principalmente nas **trocas de área** e na torre
central. Mais raro desde a v0.78.9.

**Documento completo da investigação:** [../MEMORIA-QUEDAS.md](../MEMORIA-QUEDAS.md) (seções 1–8, com
todas as medições). Resumo abaixo.

## Para onde vai a memória (demonstração, medido)

| Parte | Tamanho | Vai para o swap? |
|---|---|---|
| Memória do jogo (o "PS4") | ~5,7 GB | sim |
| Cópia dos buffers na GPU (cache) | ~2,5 GB em uso | não |
| Alocador da GPU (texturas, alvos, temporários) | ~1,8–2,0 GB | não |
| O port (heap, FEX) | ~0,5 GB | sim |

## No padrão (publicado)

- Vazamento do PC #219 corrigido (`SOTC_CP_FREE_TASKS=1`), perfil econômico, leitores de memória
  (`SotC-Mem`) e motivo do fechamento no launcher — v0.78.9.

## No código, desligado no Odin

- **Teto rígido da GPU** (`SOTC_GPU_HARD_CAP_MB`) + **memória fria** (`SOTC_GUEST_COLD_MB`): o jogo
  durou até 18 min 36 s (antes 9–14), mas travava; suavizados e **ainda não medidos**.

## Descartado

- Importação da memória do jogo na GPU (4 formas): quebra a imagem ou trava a GPU.
- Limpeza agressiva do cache, perfil médio.

## O que derruba hoje

Salto de **0,5–0,9 GB da GPU em 1 s** nas trocas de área, dos **buffers temporários de envio de
texturas** (`staging-large 4 (512 MiB)`).

## Próximos

1. Medir as travadas das proteções suavizadas (`tools/stutter_ab.sh`).
2. Enviar texturas grandes em pedaços por um buffer temporário pequeno e fixo.
3. Confirmação de 25 min na demonstração.

## Outros problemas de estabilidade

- `Vulkan device lost` raro em sessões longas (erro GPC do kgsl).
- Queda no carregamento (`BPE JobWorkerTh`, antiga; 6 de 6 sessões sem ela em 01/12).
