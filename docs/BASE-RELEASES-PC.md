# Base de conhecimento: releases do port de PC

Fonte: as notas dos 29 releases de <https://github.com/AjncSystem/ShadowOfTheColossus-PC/releases>
(v0.58 de 19/10/2026 até v0.78 de 26/11/2026), lidas em 30/11/2026. O código do PC está em
`I:\EMULADORES\Playstation 4\SotC-PC`. O Android foi copiado dele no commit `aaf95c0` (24/11, entre
a 0.77 e a 0.78).

Organizado por **sintoma**, para achar a correção a partir do que se vê na tela ou no log. A coluna
"Android" diz se a correção está no código daqui (conferido com `grep` da variável em
`app/src/main/cpp`, em 30/11/2026).

**O Android só tem o modo PS4 normal**: nada do modo PS4 Pro, DLSS, FSR 3/4, geração de quadros
ou HDR se aplica.

---

## 1. Texturas com lixo colorido, mosaico, manchas, blocos

| Sintoma no PC | Causa achada | Correção (versão) | Variável | Android |
|---|---|---|---|---|
| Pedras e chão com manchas coloridas e listradas depois de carregar save/área; quedas "do nada" `0x49500` | Leituras "quentes" da GPU escreviam por especulação em memória que o jogo já tinha reaproveitado | Desligadas na 0.60.6; voltaram com checagem tardia (por página) na 0.60.6-C1/0.72 | `SOTC_RB_HOT` | Sim (ligado, com a checagem). **Testado `=0` em 30/11: as manchas do Android continuam** |
| Mosaico colorido depois de carregar save; quedas na Time Attack (5º colosso) | O pool de páginas de 64 KiB do jogo liberava a mesma página física duas vezes (T38) | 0.71: rastrear o último endereço de cada página física | `SOTC_POOL_OWNER` | Sim |
| Lixo colorido depois dos carregamentos; queda `0x1a371` | Contador de páginas livres do alocador do jogo descolava do mapa real | 0.60.6-C1: patch do alocador (tabnul, PR #288) **e** reserva de texturas em 0 | patch `POOL_FIX` (eboot `0x41a321`); `texturePoolReserveSystemMemMiBs=0` | Patch: sim (`kPoolFix`, sempre ligado). Reserva 0: só com `SOTC_POOL_RESERVE=0` (no PC vinha com o modo Pro). **Testado em 30/11: manchas continuam** |
| Blocos ciano nas pedras, flores piscando | A proteção de LOD trocava o nível das texturas a cada 1–2 s com a memória de páginas baixa; cada troca descartava mips em uso | 0.60.4: histerese (baixa < 8% livre, volta > 16%) | `SOTC_LOD_POOL_LOW` | Sim |
| Mais lixo colorido | PR #219 (vazamento de memória de ~60 MB/min) | 0.60.6: deixada desligada | — | (verificar) |
| Texturas esticadas/borradas e piscando no final do jogo; queda entre o final e a intro | O jogo devolve memória de textura ainda em uso; outra textura ocupa e o port recarrega por cima | 0.72.2: segura o que foi enviado por 400 quadros | `SOTC_POOL_FREEZE` | Sim |
| Mosaico na Time Attack | A proteção acima segurava texturas velhas onde a arena carrega novas | 0.73: o carregamento libera a proteção | — | (vem junto) |
| Pontos pretos no chão de areia | Reutilização de binds (PR #232) | 0.60.6 desligada; 0.60.6-C1 religada com correção; 0.78 revisão completa | `SOTC_FAST_BIND` | Sim, com a revisão da 0.78 (porte em 30/11). **Manchas continuam** |
| Texturas pretas temporárias | Orçamento de envio de texturas por quadro (32 MB) | 0.70 | `SOTC_UPLOAD_BUDGET_MB=0` desliga | Sim |
| Texturas pequenas velhas ou com manchas coloridas | Conferia só os primeiros 8x8 pixels | 0.71: confere a textura inteira | — | (verificar) |
| Lixo colorido nas copas das árvores distantes; água sem ondas | `S_WQM_B64` tratado como nada | Expansão da máscara para quads | `SOTC_WQM_COPY` | Sim |
| Grama com lixo colorido perto da cascata | Streaming nível 3 liberava mips ainda usados | Streaming de texturas desligado (0.0.10) | — | (histórico) |

**Lição da 0.60.6**: "com a PR #219 o ruído aparecia muito mais": mudanças de memória/liberação
mexem na frequência do lixo colorido. Medir antes e depois de cada mudança.

## 2. Cores erradas em shaders (não é textura velha: F9 não limpa)

| Sintoma | Causa | Correção | Variável | Android |
|---|---|---|---|---|
| Magenta/verde/azul/branco em personagens, névoa, fumaça, partículas (AMD GCN, 64 lanes) | Compute shader lia uma lane que não existe em hardware de 64 lanes | 0.74.2 (#411) | `SOTC_WAVE64_ABSENT_LANES` | Sim (o Adreno usa o caminho de 64) |
| Verde/rosa na névoa, no Wander e no Agro (AMD) | Tamanho de subgrupo não fixado nos shaders | 0.57: caminho de 32 com barreiras de LDS | `SOTC_AMD64_LDS` | Sim (Adreno no caminho de 64 com barreiras) |
| Grade de linhas tracejadas no céu (AMD) | Shuffle de subgrupo em pixels auxiliares fora do triângulo | 0.76.1: operações de quad | `SOTC_QUAD_SWIZZLE` | Sim |
| Sombras suaves/AO do Wander piscando (AMD) | Endereço errado das cápsulas dos personagens | 0.77 (#461) | — | Sim (vk_pipeline_serialization) |
| Poeira dos passos piscando branca (AMD Vega/GCN integrada) | Em investigação no PC | Testes | `SOTC_NAN_GUARD=1`, `SOTC_FORMAT_LOG`, `SOTC_AMD_AS_NV` | Sim (variáveis) |
| Vermelho/verde nas sombras com brilho alto | Curva de gama | 0.76 (#427) | — | (verificar) |
| Superfícies sem textura/chapadas (GTX 10xx) | Sem baricêntricas no fragment | 0.60: geometry shader | — | Sim (Turnip também não tem; já portado) |
| Decalques pintando a caixa inteira por cima | Faltavam testes de profundidade antecipados | 0.60.6-C1 | — | (verificar log `SOTC early fragment tests: on`) |

## 3. Quedas do jogo

| Endereço / sintoma | Causa | Correção | Variável | Android |
|---|---|---|---|---|
| `0x564d24`, **a mais frequente, 30–40 s depois de carregar um save** | Objeto do jogo achado zerado | 0.73: pula o objeto nulo (tratador de faltas do probe.c), mais redes de segurança | `SOTC_FIX_NULL_OBJECTS` | **Não**: o Android não tem o tratador de faltas do jogo. Candidato às quedas no carregamento (SIGSEGV em `BPE JobWorkerTh`) |
| `0x499cc` (alocador, ao salvar o perfil) | Links da lista já zerados | 0.78 (#464): trata como fora da lista | — | **Não** (mesmo motivo) |
| `0x1a371`, `0x49500` (final, carregar saves) | GPU devolvendo dados velhos para memória liberada; heaps do mundo sem proteção | 0.59/0.60.3: guarda do heap cobre todos os reservatórios | — | (verificar) |
| `0x49800` (raro, depois de carregar) | Atalhos da guarda deixavam a GPU escrever em bloco recém-liberado | 0.70: atalhos desligados; 0.72 religados; 0.73 desligados de novo (estragavam o final) | `SOTC_GUARD_STALE`, `SOTC_GUARD_USER_POINTER` | Sim (variáveis) |
| Queda silenciosa na guarda do heap | Campos lidos por vista protegida | 0.74.2 (#409): lê pela vista de apoio | — | (verificar) |
| `0xf42ce0` / cair pelo chão (Intel) | Listas de funções substituídas em vez de somadas | 0.76.2 | — | Não se aplica (FEX) |
| Pipeline recusado pelo driver fecha o jogo (AMD RX 6000) | Variante de shader com binding a menos; bytes num depth de outro formato | 0.74.2: pula os desenhos e loga `SOTC PIPELINE FAILED` | — | (verificar) |
| Sem memória de vídeo para buffer | — | 0.78 (#293): tenta sem memória dedicada e depois em RAM | — | (verificar) |
| Thread que o sistema recusa criar | `std::system_error` não tratado | 0.78: relatório na thread do flip, comparação inline | — | (verificar) |
| "GPU hook queue overflow" (congela) | — | 0.58 | — | (verificar) |
| Imagem congelada com FPS correndo | Fila de compute presa numa escrita sem fim | 0.73 | — | (verificar) |
| `EnsureResident: Assertion Failed` (pouca VRAM) | — | 0.58: blocos de 64 MB, devolução da memória parada | — | No Adreno as arenas são de memória própria |

**No Android, a GPU travando** (`Vulkan device lost`, `RBBM: GPC error` no kgsl) não tem paralelo no PC:
é do Turnip/Adreno. Ver `PLANO.md` (24/11) e `RELATORIO.md` (30/11).

## 4. FPS e travadas

| O que | Ganho no PC | Versão | Variável | Android |
|---|---|---|---|---|
| DrawReplay: desenhos iguais sem hash da chave nem cópia do shader data | −1,2 ms/quadro na thread de desenho, +2,7 FPS no templo | 0.78 | `SOTC_DRAWREPLAY` (bit 41) | Portado em 30/11, **desligado: quebra a imagem no Adreno** |
| Atalhos da thread de desenho (Lukto02): reusar alvo de render, passe e estado | 83,0 → 85,4 FPS no demo | 0.74 | bits 59/60 (`DrawFixedCostOpt`, `GcLruAdvance`) | No código; **59 e 60 desligados por padrão** (como no PC #308) |
| Threads da GPU em núcleos próprios (SMT) | +6–11% | 0.78 | `SOTC_PIN` | Não (Odin 3 sem SMT) |
| Leituras rápidas da GPU | +25% no santuário | 0.72 | `SOTC_RB_HOT` | Sim |
| Leituras em janelas de 64 KB | +2,7% no templo | 0.60.3 | — | Sim |
| Proteção da memória não refeita a cada quadro | +6% no templo | 0.60 | — | (verificar) |
| Barreira GENERAL uma vez por fence; depth read-only | mais FPS no santuário | 0.60.6-C2 | `SOTC_GENERAL_SYNC`, `SOTC_DEPTH_RO` | Sim (`SOTC_GENERAL_SYNC=0` trava o carregamento no Android) |
| Preparação dos desenhos em thread própria, tradução de shaders em paralelo | demo 63 → 65–67 | 0.59 | — | Sim |
| Mutex do jogo gira 20 µs antes de dormir | menos gargalo de CPU | 0.71 | `SOTC_MUTEX_SPIN_US` | Sim (20 µs; `=0` não deu FPS no Odin 3) |
| Build ThinLTO + PGO | igual ou melhor que o fork do Oussama | 0.73 | — | ThinLTO sim; PGO não |
| LOD feedback com early-Z | custava 7 FPS | 0.70 | `SOTC_LOD_FEEDBACK` | Sim |
| Troca de área: travas de tabela, remapeamentos, buscas de região | 534 ms → 58–75 ms | 0.70 | `SOTC_LOCK_WAKE`, `SOTC_REGION_FAST`, `SOTC_PROTECT_FAST`, `SOTC_WRITE_FAST`, ... | Sim (os que conferi) |
| Staging mantido (128 MB RAM / 64 MB VRAM) | sem trava de 95 ms | 0.72 | `SOTC_STAGING_KEEP_MB` | Sim |
| Cópias grandes mapeadas de uma vez | 59 mil → 6,5 mil faltas | 0.72 | `SOTC_COPY_PREFETCH` | Sim |
| Texturas juntadas pela GPU (24 GB+ de RAM) | 7–9 → 1 quadro lento por entrada de área | 0.77 | `SOTC_TEX_GATHER` | Sim (o aparelho tem 12 GB) |
| Compute shaders traduzidos antes | menos travadas | 0.77 | `SOTC_COMPUTE_PREFETCH` | Sim |
| FPS dinâmico | menos oscilação | 0.73/0.77 | — | (verificar) |
| Leitura antecipada dos .psarc | só em HD | 0.77 | `SOTC_PREFETCH` | Não (armazenamento interno) |

## 5. Ferramentas de diagnóstico do PC

- F9: recarregar texturas (se as manchas somem, é textura velha; se não, é shader/geometria).
- `SOTC_RB_AGE=1`: quais instruções do jogo esperam leituras da GPU e qual shader escreveu a página.
- `SOTC_POOL_FREE_TRACE=1`, `SOTC_WRITE_TRACE=1`, `SOTC_ALIAS_LOG=1`, `SOTC_VIEW_CHECK=1` (0.71).
- `SOTC_DRAW_SPLIT=1` com o contador de FPS: onde a thread de desenho gasta tempo (0.70).
- `SOTC_SLOW_OPS`, `SOTC_FORMAT_LOG`, `SOTC_NAN_GUARD`, `SOTC_FAST_BIND_VERIFY`, `SOTC_DRAWREPLAY_VERIFY`.
- `BB_TOGGLE_FILE`: arquivo relido a cada 250 ms com a máscara de otimizações desligadas; serve para
  bissecção ao vivo.
- Vigia de travamento: pilhas das threads no log depois de 15 s sem quadro (0.60.5).
- Validação do Vulkan achou as quedas de pipeline da AMD (0.74.2).

## 6. Lições registradas no PC

- Antes de supor regressão, trocar pelo executável anterior e comparar.
- Lixo colorido quase sempre veio de **memória do jogo reaproveitada** enquanto a GPU (ou o port)
  ainda usava a versão antiga: leituras especulativas, páginas liberadas duas vezes, texturas
  devolvidas em uso, mips liberados em uso.
- Cores aleatórias em placas de 64 lanes vieram de **operações de subgrupo** (lane inexistente,
  shuffle em pixel auxiliar, barreiras de LDS).
- Testar a mesma rota com o cache de shaders vazio nos dois lados ao comparar FPS.
