# Área: FSR e imagem (upscaler, nitidez, defeitos gráficos)

**Estado (03/12/2026):** **FSR 1** ligado por padrão (`BB_FSR1=1`) com **nitidez RCAS**
(`BB_RCAS=1`, atenuação 250 = "Médio"). Imagem limpa: sem pontos coloridos, fachada, grama e cavalo
corretos (capturas de 01/12).

## Opções disponíveis

- Launcher (Imagem e FPS) e menu rápido do jogo: Upscaling FSR 1 / bilinear; Nitidez alta / média /
  baixa / desligada. Mudam ao vivo no menu do jogo.
- O Android não tem FSR 3/4, DLSS nem geração de quadros (só no PC).

## Defeitos gráficos corrigidos

| Defeito | Causa | Correção |
|---|---|---|
| Pontos coloridos nas rochas, fachada do Santuário manchada | importação das arenas na memória do jogo | desligada por padrão (`3b168c0`) |
| Polígonos chapados piscando | `WRITE_DATA` não avançava a época do fence | `148e80c` |
| DrawReplay quebrava a imagem no Adreno | teste de "mudou?" no lugar errado | `81c02b7` |
| Grama sumindo / cavalo em pedaços (só com `SOTC_ARENA_IMPORT_EXACT`) | GPU lendo/escrevendo direto na memória do jogo | experimento desligado (ver [memoria.md](memoria.md)) |

## Como conferir imagem

- Capturas pelo adb (`adb exec-out screencap -p`) na **mesma cena** antes e depois; a demonstração
  (`tools/attract_bench.sh`) passa pelas rochas e pelo Santuário e tira capturas a cada 2 min.
- F9 recarrega texturas: se a mancha some, é textura velha; se não, é shader/geometria.

## Ainda não medido (a fazer nesta área)

- Custo do FSR 1 + RCAS em ms de GPU, e A/B de FPS com bilinear.
- Comparação visual dos níveis de nitidez (capturas lado a lado).
- Bordas serrilhadas com o TAA desligado (`SOTC_TAA_OFF=1` no padrão Android).
