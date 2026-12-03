# Área: Resolução

**Estado (03/12/2026):** o jogo renderiza internamente em **960×540** (`SOTC_RENDER=960x540`) e sai em
**1920×1080** (`SOTC_OUTPUT_RES`) com FSR 1 + nitidez. Na tela do Odin (1080p) é o que está publicado.

## O que se sabe

- A resolução **não é o gargalo de FPS**: o limite é a CPU da thread de desenho (ver
  [processamento.md](processamento.md)); a GPU fica ~80% ocupada.
- Os alvos de render em 540p são pequenos; não são o que pesa na memória (ver [memoria.md](memoria.md)).
- O port do Daedalus oferece 720p / 540p / 360p internos.

## Testado

| Teste | Resultado |
|---|---|
| Resolução e qualidade de textura como gargalo (30/11) | não são o gargalo |
| Daedalus a 720p interno, mesma cena | 12–16 FPS (o nosso ~23 na época) |

## Ainda não medido (a fazer nesta área)

- A/B de 720p interno contra 540p: FPS no Santuário e no mundo aberto, uso de GPU e memória.
- 1080p interno (sem upscaler): custo real na GPU do Adreno 830.
- Saída em resoluções de outros aparelhos (telas 1440p, 2400×1080) e proporções diferentes de 16:9.
- Opção de resolução no launcher e no menu do jogo, com aviso de custo.
