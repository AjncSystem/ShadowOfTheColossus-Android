# Área: Resolução

**Estado (03/12/2026):** o jogo renderiza internamente em **960×540** (`SOTC_RENDER=960x540`) e sai em
**1920×1080** (`SOTC_OUTPUT_RES`) com FSR 1 + nitidez. Na tela do Odin (1080p) é o que está publicado.

## Saída automática (23/12/2026, branch `claude/area-outros-saida-automatica`, não publicado)

- Opção **"Automática — L × A"** em Saída, no launcher e no menu do jogo, nos seis idiomas; 1440p entrou na lista manual.
- Usa o maior `Display.Mode` físico da tela padrão, em paisagem, e dela o maior 16:9 que cabe (múltiplos de 32×18), com
  **teto de 2560×1440** (`OutputSize.java`). O jogo continua 16:9: sem esticar nem cortar, com barras. A resolução interna não muda.
- Padrão só para quem nunca escolheu a saída; a escolha salva fica (720p do Odin mantido ao atualizar). A escolha feita no
  menu do jogo agora volta ao launcher (antes se perdia).
- Variáveis: `SOTC_OUTPUT_RES=LxA` nas extras força uma saída; `SOTC_SCREEN=LxA` finge outra tela (teste). Para desligar,
  basta escolher um tamanho fixo.

Medido no Odin 3 (540p interno, texturas Média, 30 FPS, FSR 1; mesma cena parada na frente do Santuário; 30 s, ida e volta).
**O FPS e a memória são do Odin: não valem para outros aparelhos.** Só a tela do Odin (1920×1080) é real; o resto é simulado.
"Barras" = pixels de cada lado, calculadas; as três telas marcadas com ✔ foram conferidas por captura com `wm size`.

| Tela | Tipo | Saída | Barras | FPS (mín.) | VRAM MB | Carga da GPU* |
|---|---|---|---|---|---|---|
| 1920×1080 | Odin 3 (real) | 1920×1080 | nenhuma | 30,0 (30,0) | 2673 | 924 |
| 1600×720 | celular | 1280×720 | 160 esq./dir. | 30,0 (30,0) | 2359–2436 | 912–920 |
| 2340×1080 | celular | 1920×1080 | 210 esq./dir. | igual à 2400×1080 | | |
| 2400×1080 ✔ | celular | 1920×1080 | 240 esq./dir. | 30,0 (30,0) | 2630–2681 | 947–965 |
| 2712×1220 | celular | 2144×1206 | 272 esq./dir. | 30,0 (30,0) | 2642–2650 | 958–965 |
| 3120×1440 | celular | 2560×1440 | 280 esq./dir. | igual à 3200×1440 | | |
| 3200×1440 | celular | 2560×1440 | 320 esq./dir. | 29,9 (29,6) | 2604–2666 | 969–972 |
| 1920×1200 ✔ | tablet | 1920×1080 | 60 cima/baixo | igual à 2400×1080 | | |
| 2000×1200 | tablet | 1984×1116 | 37 cima/baixo | 30,0 (29,9) | 2662–2703 | 944–967 |
| 2560×1600 | tablet | 2560×1440 | 80 cima/baixo | igual à 3200×1440 | | |
| 2800×1840 | tablet | 2560×1440 (teto) | 132 cima/baixo | igual à 3200×1440 | | |
| 2960×1848 | tablet | 2560×1440 (teto) | 91 cima/baixo | igual à 3200×1440 | | |
| 2048×1536 ✔ | 4:3 | 2048×1152 | 192 cima/baixo | 30,0 (29,9) | 2596–2726 | 940–952 |
| 2184×1968 | dobrável | 2176×1224 | 370 cima/baixo | 30,0 (29,9) | 2680–2703 | 939–953 |

\* uso × relógio em MHz (máximo perto de 1100). De 720p a 1440p: cerca de +6% de GPU e +240 MB de VRAM; por isso o teto não baixou de 1440p.

- Conferido por captura em 2400×1080, 1920×1200 (240 dpi) e 2048×1536 (320 dpi): imagem, barras, controles na tela, toque em
  OPTIONS, gaveta, menu completo, cartão de troféu e launcher. O `wm size` é fiel no Odin (a janela muda de verdade).
- Os controles de toque seguem a tela inteira, não a imagem: em 20:9 vários ficam nas barras.
- Não testado: aparelho real que não seja o Odin; instalação nova (o padrão Automática foi conferido só no código); tela
  externa; dobrável abrindo com o jogo rodando; entalhe da câmera; saída 4K; FPS sem o limite de 30; rodada longa.
- Limite da simulação: nas telas maiores que 1080p medidas com `SOTC_SCREEN`, a janela continuou 1080p; falta o custo do
  painel maior.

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
- Saída em aparelhos reais de outras telas (no Odin só foram simuladas, ver "Saída automática").
- Opção de resolução no launcher e no menu do jogo, com aviso de custo.
