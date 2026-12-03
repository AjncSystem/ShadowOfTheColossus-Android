# Área: FPS (medições e desempenho)

**Estado (03/12/2026):** **30 FPS no mundo aberto** (o limite do jogo); **26–27 jogando na frente do
Santuário** (cena mais pesada); teste automático com a câmera parada no Santuário: 29,9.

## Como medir

- **Teste automático parado:** `am start ... --ez autostart true`, média das linhas `SOTC FPS` com
  t ≥ 60 s, câmera parada no Santuário (save padrão).
- **Demonstração em movimento:** `tools/attract_bench.sh <min> [env]` (pula a intro segurando X; o
  Agro percorre o mapa, mesma rota; inclui trocas de área).
- **Travadas:** `tools/stutter_ab.sh <min> "<env A>" "<env B>"` (quadros > 50 ms, pior quadro, FPS).
- Quando a diferença é grande, uma rodada basta (decisão do usuário); diferença pequena, repetir.

## Histórico (Santuário, câmera parada, modo padrão)

| Mudança | FPS |
|---|---|
| v0.77 | ~19–20 |
| Gravador, drenagem, envio a cada 64 desenhos | ~+3 |
| Segunda fila da GPU no Turnip (`SOTC_RB_QUEUE2`) | ~+1,5 |
| Cópias da 2ª fila assíncronas (`SOTC_RB_Q2_ASYNC`) | 19,0 → 22,0 |
| `pthread_rwlock` nas marcas | 22,0 → 22,8 |
| **Leitura direta da memória unificada** (`SOTC_RB_DIRECT`) | 25,0 → **29,9** |

## Testado e descartado

| Tentativa | Resultado |
|---|---|
| Envio menos frequente (`SOTC_FLUSH_US=1000`) | 18,6 contra 22,5 |
| Carência de faltas maior (`SOTC_FAULT_GRACE_US=40000`) | 23,3 contra 25,9 |
| Buffers pequenos sem rastreio (`SOTC_STREAM_THRESHOLD`) | sem ganho |
| Leituras empurradas após o culling (`SOTC_RB_PUSH`) | sem ganho |
| Turnip `sysmem` / `gmem` forçados | 24,3 / 18,9 contra ~25 |
| Mapa de visibilidade direto (`SOTC_VIS_DIRECT`) | −4 FPS |
| `RB_AHEAD` | sem ganho |
| Bit 60 `DrawFixedCostOpt` | sem ganho |

## Próximos

- Santuário de 26–27 para 30 jogando: a sobra é a thread de desenho (ver [processamento.md](processamento.md)).
- Turnip com baricêntricas nativas no Adreno 830 (ROADMAP item 3): +5–7 FPS esperados na GPU.
