# Quedas por falta de memória — tudo o que sabemos (01/12/2026)

Documento de trabalho para chegar a uma solução. Junta o que foi **medido**, o que foi
**descartado** (com o motivo) e os **caminhos que sobram**. O diário com horários fica em
[RELATORIO.md](RELATORIO.md); o resumo geral em [REGISTRO.md](REGISTRO.md).

Aparelho de todas as medições: AYN Odin 3 (Snapdragon 8 Elite, Adreno 830, **12 GB**, 10,9 GB
utilizáveis), modo de desempenho padrão, jogo CUSA08809 1.01, v0.78.8/v0.78.9.

---

## 1. O que é a queda

- **Não é erro do jogo.** É o *low memory killer* do Android (`lmkd`) matando o processo `:game`
  com SIGKILL: `Kill 'io.github.ajncsystem.sotc:game' ... reason: min watermark is breached and swap
  is low`. O Android registra como `ApplicationExitInfo` motivo 3 (`LOW_MEMORY`).
- Por ser SIGKILL, **o log do jogo não mostra nada**: a última linha é normal e depois acaba.
- O "swap is low" **não é o swap cheio**: o `lmkd` estima o swap livre pela RAM livre (taxa de
  compressão). 5 s antes de uma morte havia 6,7 GB de swap livre e 0,47 GB de RAM livre.
- Antes de matar o jogo, o sistema mata outros apps (teclado, launcher, gms, Shizuku).
- Acontece principalmente nas **trocas de área** (ex.: entrada da floresta) e na **torre central**
  (os pontos mais pesados do jogo, segundo o usuário).
- Depois de uma morte por memória o Odin já travou uma vez (o adb parou de responder; foi preciso
  reiniciar).

## 2. Para onde vai a memória (medido)

Demonstração da tela de título, configuração padrão (`/proc/<pid>/smaps`, contadores do kgsl e o
leitor `SotC-Mem`):

| Parte | Tamanho | Pode ir para o swap? |
|---|---|---|
| Memória do próprio jogo (o "PS4"), `memfd:bb-guest-memory` | **~5,7 GB** (3,4 RAM + 2,3 swap) | **sim** (o Android comprime) |
| Cópia dos buffers do jogo na GPU (arenas do cache de buffers) | **~2,0–2,8 GB** em ~1.700 arenas, quase todas de 2 MB | **não** (memória do driver kgsl) |
| Texturas e alvos de render (VMA + imagens) | ~1,3–1,6 GB | não |
| Heap do port (scudo) | ~0,4 GB + 0,5 swap | sim |
| FEX (JIT), framework, outros | ~0,1 GB | — |

Contadores do kgsl do processo (~5 min): total 4,38 GB (pico 4,87), mapeado na CPU 3,03 GB, só GPU
1,35 GB.

**Ponto-chave:** ~4–4,5 GB do jogo são memória da GPU, que **não pode ir para o swap**. A memória do
próprio jogo pode, e o Android já manda 2,3 GB dela para o swap. A pressão vem da parte fixa.

## 3. Como medir

- `tools/attract_bench.sh <min> [env]`: segura X para pular o filme e deixa a demonstração da tela de
  título rodar sozinha (Agro e Wander pelo mapa, mesma rota, com trocas de área). A cada 30 s: RAM e
  swap do jogo, memória livre do aparelho e FPS. Capturas a cada 2 min.
- Leitor no jogo: tag `SotC-Mem` / `files/memlog.txt`, a cada 5 s.
- Launcher: mostra o motivo do último fechamento (`ApplicationExitInfo`) e a última leitura.
- Contar as mortes pelo log do `lmkd` **e** pela troca de processo (o jogo reabre sozinho e o log do
  sistema rola rápido).
- Uma rodada de 15 min tem muita variação: 0 ou 1 queda na mesma configuração. Comparar só com
  várias rodadas.

## 4. Resultados por configuração (15 min cada)

| Configuração | Quedas | Livre típica | FPS |
|---|---|---|---|
| v0.78.8 (com o vazamento) | 2 | 0,3–1,0 GB | 29–30 |
| + correção do vazamento #219 | 0, 1, 0 (três rodadas) | 0,45–0,6 GB | 29–30 |
| + perfil médio (GC 45%, cache 1024 MB) | 1 | 0,3–0,5 GB | 27–30 |
| **+ perfil econômico (GC 35%, cache 512 MB) = padrão v0.78.9** | 0 e 1 (duas rodadas) | **0,6–1,2 GB** | 29–30 |

## 5. O que já foi feito (no padrão)

| Mudança | Efeito | Versão |
|---|---|---|
| Vazamento #219 corrigido (`SOTC_CP_FREE_TASKS=1`) | menos quedas | v0.78.9 |
| Perfil econômico no padrão | +~0,3 GB livres | v0.78.9 |
| Leitores (`SotC-Mem`, motivo do fechamento) | diagnóstico | v0.78.9 |
| Despejo das arenas próprias (`SOTC_NONSPARSE_EVICT`) | segura o cache | antes |
| `SOTC_IMAGE_DEDICATED`, `SOTC_RELEASE_DEFER` (do PC) | menos memória de vídeo presa | antes |
| Texturas no perfil leve (`SOTC_LOD_LEVEL=2`, sem staging na VRAM) | — | antes |

## 6. Descartado (não repetir) e por quê

| Tentativa | Por que não serve |
|---|---|
| Limpeza mais agressiva do cache (512 MB, 10 s, passos 128 MB) | Solta, mas o jogo volta a usar (3,1 GB soltos, 2,4 GB religados em 11 min); o cache fica em ~2,5 GB de dados **em uso** |
| Hipótese "arenas grandes não devolvem memória" | Falsa: a limpeza soltou 1.139 MB e as arenas devolvidas somaram 1.410 MB; quase todas têm 2 MB |
| Hipótese "explosão de alocação antes da morte" | Falsa: o "swap is low" é estimado pela RAM; o log não mostra alocação grande |
| Perfil médio | menos folga que o normal; caiu aos 13,5 min |
| **Importação da memória do jogo no Vulkan** (`SOTC_ARENA_IMPORT=1`) — tira a cópia | 1) corrompia a memória do jogo quando ele remapeia páginas (pontos coloridos, "Shader binary info not found", ponteiro nulo em `BPE JobWorkerTh`); 2) com a espera da GPU antes do desmapeamento (`SOTC_IMPORT_UNMAP_WAIT`) a corrupção sumiu por 6 min, mas a GPU travou (device lost) na entrada da floresta; 3) **não economiza**: as páginas importadas ficam presas e não vão mais para o swap — RAM do jogo 6,0–7,7 GB e memória livre igual. Blocos de 2 MB: RAM ~5,7 GB, mas só parte do cache importada; livre igual |
| `SOTC_PC_MEMORY=0` (30/11) | sem ganho |
| "Modo leve" de texturas | não muda a memória |
| Aviso de remapeamento no `MAP_FIXED` sozinho (42d1636, 30/11) | manchou a fachada; hoje só liga com a importação |

## 6b. Medição segundo a segundo de um fechamento (01/12, 21:32)

Leitor a cada 1 s (`SOTC_MEMWATCH_MS=1000`), demonstração. Memória total da GPU do processo (kgsl
`kernel`, não vai para o swap): 2,8 GB (1 min) → 3,7 (2 min) → 3,9–4,5 (5–11 min) → 4,7 (13 min) →
**4,9 → 5,2 GB em 2 s** na troca de área aos 13 min 41 s, memória livre **0,00 GB**; morto aos
13 min 55 s. A RAM normal do jogo cai (vai para o swap); **quem cresce é a GPU**, muito acima do
orçamento de vídeo (3,3 GB). Neste caso o jogo estava marcado como segundo plano
(`oom_score_adj 700`; a tela tinha apagado).

## 6c. Comparação com o Daedalus AOT v0.2.0 (erickmendes22), mesma demonstração

Processo do jogo `sotc-probe` ~5,1–5,4 GB, GPU 2,9 → 3,5 GB. **Caiu aos ~80 s** da saída do título,
entrando na demonstração: "Game stopped (139)" = SIGSEGV do próprio jogo (não foi o
lowmemorykiller), com o sistema já matando outros apps por pressão. Também fecha, e mais cedo.

## 6d. Importação exata por arena (`SOTC_ARENA_IMPORT_EXACT=1`, com `SOTC_ARENA_IMPORT=1`)

Cada arena importa só as próprias páginas (`SotcGuestMemory::ImportExact`) e as solta ao ser
destruída; ao ser aposentada, tira seus trechos do registro de residentes (sem isso: assert "A
resident block of a merged arena lies in no arena" aos ~9 s).
- **Memória:** GPU 2,38 GB aos 2 min (vs ~3,7 sem importação); VRAM 2,4 GB no Santuário (vs 3,3–3,4);
  cache próprio 0,57–0,76 GB (vs 1,2+). RAM do jogo 6,8–7,5 GB (páginas presas); memória livre
  parecida (0,74–1,03 GB) no começo.
- **Liberando a memória importada:** a GPU travou aos 2 min 18 s (`vk_semaphore.cpp:166 Refresh`,
  device lost), com 0,9 GB livres (não foi memória).
- **Sem liberar (`SOTC_IMPORT_EXACT_KEEP=1`, teste):** sem travamento até 4 min, mas **a grama sumiu**
  e o cavalo ficou estranho (usuário; captura). Conteúdo velho/fora de sincronia em arenas importadas,
  provavelmente nas que a GPU **escreve** (a grama é gerada por shaders de computação a cada quadro).
- Conclusão: importar buffers que a GPU escreve não funciona como está. Próximo: importar só o que
  a GPU **apenas lê** (vértices/índices/constantes) e manter cópia própria para o que ela escreve.

## 6e. Importação só de leitura (`SOTC_IMPORT_READONLY`, padrão com a exata)

Faixas que a GPU escreve (`ObtainBuffer` com `is_written`) são lembradas e a arena importada delas
volta para memória própria; o resto fica importado.
- Grama de volta, 30 FPS, GPU ~3,0 GB aos 3–7 min (vs ~4–4,5 sem importação), ~1 GB livre.
- **Device lost aos 7 min 42 s** (`vk_scheduler.cpp:605 QueueSubmit`), com 0,83 GB livres.
- Só leitura + sem liberar (`SOTC_IMPORT_EXACT_KEEP=1`): **device lost em < 1 min**. Liberar não é a
  única causa: todos os travamentos vêm depois de aposentar arenas importadas no meio do jogo.
- Só leitura sem DrawReplay (bit 41 via `BB_TOGGLE_FILE`) e sem FastBind (`SOTC_FAST_BIND=0`):
  16–25 FPS e **o cavalo virou pedaços pretos** (usuário; captura). Dados que a CPU do jogo muda a cada
  quadro (pose do cavalo, como a grama) chegam errados à GPU quando ela lê direto da memória do jogo.
- **Conclusão do dia:** a importação, em todas as formas (blocos, exata, só leitura), quebra a
  coerência entre o que o jogo escreve e o que a GPU lê; o rastreio de páginas do cache supõe uma
  cópia. Tirar a cópia exige reescrever essa sincronização — trabalho grande e incerto.

## 6f. Teto rígido da GPU + memória fria (ligados por padrão, 01/12 noite)

- **Teto rígido** (`SOTC_GPU_HARD_CAP_MB`, padrão 35% da RAM ≈ 3,9 GB no Odin; 0 desliga):
  `MaybeEvictCold` lê a memória total da GPU do processo (kgsl `kernel`); acima do teto, limpa a cada
  0,5 s, arenas paradas há 2 s, 256 MB por passada. Sozinho: o jogo **caiu aos 74 s** com a GPU em
  3,48 GB — quem explodiu foi a **RAM do jogo** (+2 GB em 14 s no carregamento da demonstração),
  rápido demais para o swap.
- **Memória fria** (`SOTC_GUEST_COLD_MB`, padrão 1536; 0 desliga; `SOTC_GUEST_COLD_MODE=pageout`):
  thread no runtime; com menos de 1,5 GB livres, `madvise(MADV_COLD)` na memória do jogo a cada 2 s
  (~80–120 ms, fora das threads do jogo), para o kernel mandar as páginas paradas para o swap antes.
- **Juntos, demonstração:** passou do pico inicial; **12 min 46 s sem queda** (o fim foi o script),
  28–30 FPS, 0,5–1,0 GB livres; GPU 3,7–4,3 GB (sem teto ia a 5,2); memória fria 320 vezes; teto
  agindo algumas vezes por minuto. Confirmação de 25 min em andamento.

## 6g. Resultados do teto + memória fria e o que derruba agora

| Rodada (demonstração) | Queda | Causa no segundo da queda |
|---|---|---|
| teto 3,9 GB + fria (25 min) | **18 min 36 s** | GPU +0,45 GB em 1 s (4,56 → 5,01) numa troca de área |
| teto 3,4 GB + fria | **15 min 21 s** | GPU +0,67 GB em 1 s (4,13 → 4,80) |
| teto 3,9 GB + fria + passos de 32 MB + staging exato (`SOTC_STAGING_LARGE_POW2=0`) | **75 s** | GPU +0,9 GB em 1 s (3,11 → 3,98) na entrada da demonstração |
| teto 3,9 GB sozinho | 74 s | RAM do jogo +2 GB em 14 s na entrada da demonstração |

- O piso real da GPU na demonstração é ~4,2–4,3 GB: cache de buffers ~2,5 GB **em uso** (soltou 4,6 GB
  e religou 3,7 GB) + VMA 1,8–2,0 GB (texturas 0,75–1,0; ~0,4 de fragmentação; o resto alvos e buffers
  temporários). Teto abaixo disso só faz girar.
- **Quem derruba é o salto de 0,5–0,9 GB em 1 s** numa troca de área. No log da queda de 15 min:
  `SOTC ALLOC ... staging-block 4 (64 MiB), staging-large 4 (512 MiB, 317 ms)`: buffers temporários de
  envio de texturas (cada textura de 50–70 MB de uma área nova pede o seu, 64–128 MiB; o código do PC
  já descrevia isso). No modo de pressão a limpeza pedia buffers de 256 MB — corrigido (passos ≤ 32 MB).
- Próximo: **enviar texturas grandes em pedaços** por um buffer temporário fixo e pequeno (ex.: 16 MB),
  para o salto de 0,5–0,9 GB não existir; e soltar logo os buffers temporários grandes.

## 6h. Travadas causadas pelas proteções e o ajuste (01/12, fim do dia)

- O usuário viu travadas (linha de FPS pulsando) com o teto + memória fria ligados. Causas: memória
  fria a cada 2 s sobre os 4+ GB inteiros (80–120 ms por vez) e o teto limpando a cada 0,5 s dados
  usados há 2 s (4,6 GB soltos, 3,7 GB religados).
- Ajuste (compilado, **não medido**): memória fria só com < 640 MB livres, no máximo a cada 10 s, em
  pedaços de 64 MiB com pausa de 2 ms; teto limpa a cada 2 s, dados parados há 5 s, passos ≤ 32 MB.
- `tools/stutter_ab.sh <min> "<env A>" "<env B>"`: quadros > 50 ms, pior quadro e FPS médio por
  configuração (das linhas `SOTC FRAMES`). A medição A/B foi interrompida (pausa do dia).
- **Estado do Odin:** APK de teste com as proteções no código, mas **desligadas** em `extra_env`
  (`SOTC_GPU_HARD_CAP_MB=0 SOTC_GUEST_COLD_MB=0`); o usuário confirmou: sem travadas.

**Para retomar:** (1) medir as travadas das proteções ajustadas com `stutter_ab.sh`; (2) enviar
texturas grandes em pedaços por um buffer temporário pequeno (o salto de 0,5–0,9 GB em 1 s nas trocas
de área é o que derruba agora); (3) confirmação de 25 min na demonstração.

## 7. O que ainda não sabemos

1. **Quanto dos ~2,5 GB do cache é realmente necessário ao mesmo tempo.** O jogo religa o que foi
   solto, mas não sabemos se é tudo dentro do mesmo quadro ou ao longo de minutos.
2. **Qual é o pico na troca de área**: quanto o cache e as texturas sobem em poucos segundos. O
   leitor mede a cada 5 s; a morte acontece entre duas leituras.
3. Se o pico vem do cache de buffers, das texturas (VMA) ou da memória do jogo.
4. Se o **cache de arquivos do jogo** (o page cache do Android lendo o `content.bin`, ~13 GB) compete
   com o jogo na troca de área.

## 8. Caminhos possíveis (do mais provável para o menos)

1. **Medir o pico da troca de área** com o leitor a cada 0,5 s só durante as trocas (ou disparado
   pelo próprio cache quando cria muitas arenas de uma vez), separando cache, texturas e jogo. Sem
   isso, qualquer correção é chute.
2. **Achatar o pico em vez de reduzir a média:** na troca de área, despejar antes de criar (abrir
   espaço *antes* de carregar a área nova), ou limitar quanta arena nova pode nascer por segundo.
3. **Texturas:** o VMA estava em 1,58 GB, acima do orçamento de vídeo (4,4/3,3 GB). Um teto real
   (não só um alvo do GC) para imagens poderia dar ~0,5 GB na hora do pico.
4. **Cópia dos buffers só onde a GPU escreve:** buffers que a GPU só **lê** poderiam ser lidos direto
   da memória do jogo (memória unificada do Adreno), sem a arena própria; a cópia ficaria só para o
   que a GPU escreve. Precisa resolver a coerência que travou a importação, mas só para leitura.
5. **Pedir ao Android mais memória para o jogo**: não há API para isso; o `oom_score_adj` já é 0
   (primeiro plano).
6. Aceitar o limite no Odin (12 GB) e documentar: quedas raras, principalmente nas trocas de área.

**Próximo passo recomendado:** o caminho 1 (medir o pico), porque decide entre os caminhos 2, 3 e 4.

## 6i. Teto dos buffers temporários grandes de envio (09/12)

- **Mudança** (`SOTC_STAGING_LARGE_CAP_MB`, padrão 256 no Android, 0 desliga): os buffers
  temporários grandes (não diferidos) de um tipo de memória não passam de 256 MiB somados. Acima
  disso, o pedido **espera a GPU terminar** com um buffer que sirva e o reaproveita (ou solta os
  parados para abrir espaço) em vez de alocar um novo. Em vez de "enviar em pedaços" (que exigiria
  reescrever o envio + destile do texture cache), o efeito é o mesmo para a memória: no máximo
  256 MiB de buffers temporários por tipo, e o salto de 0,5–0,9 GB não pode vir daí. Custo: uma
  espera da GPU nas trocas de área (medir travadas). Log: `SOTC staging cap: wait #N ...`.
- Ferramenta nova: `tools/long_run.sh <min> <pasta> [env]` — demonstração gravando o logcat inteiro
  (main+system+crash) em arquivo durante a rodada, para não perder o tombstone de uma queda.
- **Rodada 1 (base: APK v0.78.9 do Odin, `SOTC_GPU_HARD_CAP_MB=0 SOTC_GUEST_COLD_MB=0`), 09/12 13:33:**
  **duas quedas por memória**, nenhum SIGSEGV: (1) aos **75 s** (pico de entrada da demonstração,
  lmkd "min watermark is breached and swap is low", RSS 6,7 GB); o jogo reabriu sozinho e (2) caiu
  de novo **12 min 48 s** depois (lmkd "device is not responding", RSS 2,6 GB + 1,15 GB de swap;
  0,54 GB livres aos 10 min). O script só viu a segunda (a primeira foi entre duas leituras): contar
  pelas linhas `Kill 'io.github.ajncsystem.sotc:game'` do logcat gravado.
  O jogo reabriu uma terceira vez e o usuário o fechou (exit-info "REMOVE TASK").
  (Aviso: o `attract_bench.sh` foi editado durante a rodada e o bash quebrou no fim — não editar
  scripts em uso.)
- **Rodada 2 (teto 256 MiB + proteções desligadas), 09/12 13:57:** passou do pico dos 75 s **sem
  morrer** (a base morreu ali); 6 esperas do teto nos primeiros 2 min (reuso de 128 MiB para 85 MiB),
  lentidão inicial era compilação de shaders (cache do APK novo). 5 min: 30 FPS, 1,08 GB livres.
  Aos **6 min 10 s: SIGSEGV em `BPE JobWorkerTh`** (a família antiga), tombstone salvo; o Android
  reabriu o jogo em 3 s. Essa abertura morreu por memória **16 min 5 s** depois (lmkd "min
  watermark… swap is low"): GPU 4,5–4,7 GB, 0,33–0,55 GB livres, **nenhuma espera do teto perto da
  morte** — quem derrubou foi o crescimento lento da GPU (cache), não o salto dos temporários. A
  terceira abertura passou de novo do pico de entrada e chegou ao fim (35 min) com 30 FPS, 0,7–1,1 GB
  livres. Teto: 26 esperas na rodada toda.
- **Leitura:** o teto dos temporários elimina o salto da entrada (2 de 2 passagens sem morte, contra
  1 morte em 1 na base), sem custo visível de FPS. Sozinho não basta: sem o teto da GPU/memória fria
  a GPU sobe a ~4,7 GB em 15 min e o lmkd mata. Próximo: teto dos temporários **+** proteções ligadas.

## 6j. A queda por SIGSEGV (`BPE JobWorkerTh`), analisada (09/12)

- Tombstone: um só quadro, em `[anon:FEXMemJIT]` (código do jogo traduzido). Pelo mapa de
  registradores do FEX (rax x4, rcx x7, rdx x5, rbx x6, rsp x8, rbp x9, rsi x10, rdi x11, r8–r13
  x12–x17, r14 x19, r15 x29): **rax = 0x3f000000_ba09b22b e rdx = 0xbce67de3_3f7fe226 são floats**
  (0x3f000000 = 0,5); rbx = 0x12e69e4420 e r15 = rbx+8. O jogo leu 16 bytes de um objeto esperando
  ponteiros e achou dados de vértice/constantes: **memória do jogo sobrescrita**, não um bug de
  ponteiro nulo do jogo.
- O objeto fica em 0x12e6800000–0x12e6a00000, uma faixa que o cache de buffers da GPU tinha usado
  como buffer (arena criada às 13:58:23, 5 min antes). Hipótese principal: uma **cópia de volta da
  GPU (readback, ~1.000/s, "dirty retries 845, requeued 800")** chegando atrasada e escrevendo dados
  velhos da GPU em memória que o jogo já tinha reaproveitado para objetos. Não provada.
- Diagnóstico novo (`SOTC_CRASH_REPORT`, padrão ligado): no SIGSEGV não tratado, linhas
  `SOTC CRASH` com os registradores do jogo, 64 qwords da pilha do jogo e a memória em volta de
  rbx/r15/rbp (lida com `process_vm_readv`, sem risco de nova falha).

## 6k. Rodada 3: teto dos temporários + proteções ligadas (padrão do código), 09/12 14:49

- Interrompida aos ~11 min com **duas mortes por memória** (pior que a rodada 2):
  1. **2 min 28 s:** 0,99 GB livres 3 s antes; no último segundo o **cache de buffers criou 73
     arenas (+296 MiB)** numa carga de área (o teto tinha acabado de soltar 100 MiB de arenas frias,
     que voltaram). Outro tipo de salto, não os temporários de textura.
  2. **8 min 34 s** após reabrir: GPU **4,4 GB (acima do teto de 3,9)** e a memória do jogo voltando
     do swap (3,2 → 3,5 GB em 4 s), 0,24 GB livres.
- Curva com as proteções: GPU oscila 3,1–3,9 GB (sem elas sobe a 4,7 GB em 15 min). Partes: arenas
  ~2,1–2,3 GB; blocos do VMA 1,3–1,65 GB (~0,3 GB vazios, fragmentação); texturas 0,3 → 0,85 GB;
  VRAM contada pelo port 3,7–3,9 GB contra orçamento de 3,3 GB.
- A sessão do usuário logo antes (Time Attack, save do PC) também terminou em LOW_MEMORY (pss 4,8 GB).

## 6l. Conclusão do dia (09/12) e próximos

| Rodada (demonstração) | Mortes | Quando / causa |
|---|---|---|
| 1 base (v0.78.9, proteções off) | 2 | 75 s (pico de entrada); +12 min 48 s |
| 2 teto temporários, proteções off | 1 mem + 1 SIGSEGV em 35 min | SIGSEGV 6 min 10 s; mem +16 min (GPU 4,7 GB) |
| 3 teto temporários + proteções on | 2 em 11 min | rajada de arenas +296 MiB/s; GPU 4,4 GB acima do teto |

- **O teto dos temporários** (`SOTC_STAGING_LARGE_CAP_MB=256`) tira o salto de 0,5–0,9 GB da
  entrada (passou do pico 3 de 3 vezes, contra 1 morte em 1 na base), sem custo de FPS (30). Seguro
  para integrar.
- **O problema de fundo é o tamanho fixo:** GPU 3,1–4,7 GB + jogo 3,5–6 GB num aparelho de 12 GB
  deixa 0,3–1,3 GB de folga; qualquer rajada de 0,3–0,5 GB em 1–2 s (arenas, texturas ou o jogo
  voltando do swap) mata. O teto da GPU reage depois (passadas a cada 2 s), não antes.
- Variação entre rodadas é grande: uma rodada não decide nada; comparar 3+.
- **Próximos caminhos:** (a) teto **preventivo** do cache de buffers: limitar quantas arenas novas
  nascem por segundo / despejar antes de criar (achatar a rajada), (b) reduzir o piso das arenas
  (~2,2 GB de dados "em uso"), (c) desfragmentar/encolher os blocos do VMA (~0,3 GB vazios), (d)
  achar a função do jogo no SIGSEGV com `SOTC_CRASH_REPORT` e testar a hipótese do readback atrasado.

### 6m. 09/12 — páginas de 1 MiB + compactação; SIGSEGV com relatório

- Preenchimento das arenas (dados residentes / memória das arenas), demo do cavalo:
  - páginas de 2 MiB: 549/1208 MiB (45%) aos ~2,5 min;
  - 1 MiB (`BB_NONSPARSE_ARENA_MB=1`): 548/975 aos ~1,5 min, mas 608/1682 (36%) aos 5 min;
  - 1 MiB + compactação (`SOTC_ARENA_COMPACT_PCT=30`): 655/1320 (50%) aos 5 min, 650/2029 aos 12 min,
    674/2250 aos 16 min. Arenas de uma página com pouco dado em uso seguem segurando memória
    (próximo teste: `BB_NONSPARSE_ARENA_KB=512`, commit 6e9d4d3).
- FPS 30 o tempo todo, nenhum quadro > 50 ms (pior 41,8 ms). Livre: 1,0 GB aos 5 min, 0,59 GB aos 20 min.
- **Primeira rodada sem morte por memória até 21 min**; morreu aos 21 min por **SIGSEGV em BPE JobWorkerTh**
  (addr 0x10; rbx = rsi = 0x11a82b0e00, objeto zerado). Esse endereço fica na faixa
  0x11a8200000-0x11a8300000, que teve arena criada às 15:55:04 e **recriada às 16:01:23**
  (despejada e refeita) — a corrupção cai em memória do buffer cache.
- **Achado:** no Android `runtime_sotc_heap()` e `runtime_sotc_heap_table()` são stubs que
  retornam 0 (`gpu/android_stubs.cpp`). No PC, probe.c acha o heap BPE com um int3 em eboot+0x495e0
  (#146) e o `ApplyDownloads` protege os metadados do heap contra readbacks atrasados. **No Android
  essa proteção está desligada**: é a causa provável dos SIGSEGV de sessão longa (mesmo padrão do
  #146 no PC). Próximo passo: portar a escolha do heap (gancho no guest via FEX, ou ler a tabela
  image+0x2dfaab0 direto) para ligar a guarda.
- Rodada 2 (mesma config): morte por lmkd "device is not responding" (thrashing) às 16:32, ~18 min,
  depois de FPS mínimo 24 aos 10 min. A compactação sozinha não segura a sessão longa.

### 6n. 16/12 — guarda do heap BPE no Android + teto de arenas (e548783)

- O app tinha sido desinstalado no Odin; restaurado (game_dir no SD, imagem preparada pelo
  launcher, saves de E:\TESTE\backup_save_odin_09-12).
- A guarda liga: "SOTC heap guard: BPE heap 0x11456bfd20 (600 MiB) from the heap table".
- Rodada 1 (`BB_NONSPARSE_ARENA_MB=1`, teto 1792 MiB): com os saves restaurados o bench entrou
  direto no jogo salvo (pátio com o cavalo, não a demo). Aos 90 s: RSS 5,5 GB, RAM do aparelho
  9,8/10,9 GB, FPS mínimo 9 no carregamento e depois 25-29. O teto de arenas disparou aos 90 s
  (1.828 MiB em 974 arenas) e **o aparelho congelou por inteiro às 17:48:26** (adb shell e
  `adb reboot` sem resposta; lmkd já tinha matado o launcher e o Shizuku). Precisa reiniciar na mão.
- Suspeita: despejo forçado pelo teto no pico de entrada (leituras de comparação em staging)
  somado ao pico de RAM do próprio jogo. Próximo: teto só depois do carregamento / sem forçar
  arenas de uma página, e repetir com a guarda sozinha (`SOTC_ARENA_MAX_MB=0`) para separar.
- Teto revisto (447fbe5): só depois de 240 s (`SOTC_ARENA_MAX_DELAY_S`) e fora de pressão de memória.
- Série "guarda sozinha" (`SOTC_ARENA_MAX_MB=0`, páginas 1 MiB), 16/12 17:59: aos 90 s 30 FPS,
  RSS 5,2 GB, 1,8 GB livres. Às 18:00:55 o app foi fechado pelo sistema como "USER REQUESTED /
  REMOVE TASK" (tirado dos recentes; não foi queda do jogo). Série parada a pedido do usuário;
  nada medido ainda sobre a guarda em sessão longa.

### 6o. 16/12 — série A: guarda do heap BPE sozinha (7860c05, v0.78.10 + memória)

Env: `BB_NONSPARSE_ARENA_MB=1 SOTC_ARENA_MAX_MB=0 SOTC_GPU_HARD_CAP_MB=0 SOTC_GUEST_COLD_MB=0`,
demo do cavalo (conferida por captura: cavalo, fachada, grama certos), render 1280x720.
- **Rodada 1: 30 min completos, sem queda do jogo e sem SIGSEGV** (primeira vez). Só o processo do
  launcher (adj 900) foi morto pelo lmkd aos 90 s; o fim foi o force-stop do script.
  90 s: 6,3 GB RSS, 0,87 GB livres, mínimo 14 FPS na entrada; 10 min: 29,6 FPS; 20 min: 26,5 FPS,
  0,42 GB livres; 30 min: 30 FPS, 0,87 GB livres. GPU máx. 4,78 GB. Arenas no fim: 874 MiB de dados
  em 2.384 MiB (19.519 arenas). Soma de quadros > 50 ms nas janelas: 542.
- **Rodada 2: 30 min a 30 FPS sem queda**; SIGSEGV em BPE JobWorkerTh aos ~30,5 min (19:32:05,
  addr 0xc4, guest rsi 0 / r10 0 — ponteiro nulo, não o objeto zerado de antes), pouco antes do
  force-stop do script. Livre nos últimos 5 min: 0,35-0,40 GB. A guarda vê readbacks no heap
  ("heap 39" num segundo) mas o SIGSEGV continua — não é só o heap guardado.
- **Rodada 3: 30 min sem queda**, 29,9 FPS no fim, 0,65 GB livres; mínimo 26 FPS só nos primeiros 10 min.
- **Série A: 3 de 3 rodadas chegaram aos 30 min** (antes: mortes aos 75 s, 4-16 min, 21 min).
  Um SIGSEGV logo depois dos 30 min (rodada 2). Memória livre no pior ponto: 0,35-0,42 GB.

### 6p. 16/12 — série B (teto após 240 s, 447fbe5)

- Rodada 1: 30 min sem queda (30 FPS de 10 min em diante; 23,6 aos 90 s); rodada 2: 30 min sem queda
  (29,2-30 FPS; 0,39 GB livres no fim). GPU máx. 4,93 GB; arenas 2.368 MiB (771 MiB de dados, 16.123).
- Rodada 3: o jogo sumiu antes de 60 s ("GAME GONE", log para no boot às 21:05:03; durante a pausa
  do limite de uso). Sem SIGSEGV nem kill do lmkd registrados.
- **O teto não agiu nenhuma vez** ("ARENA CAP" 0): exigia memória livre acima do limiar de
  folga (1536 MiB), que nunca acontece nessa fase. A série B mediu, na prática, o mesmo que a A.
  Correção: o teto passa a valer também com pouca memória livre (só depois de 240 s).
- Série B2 (teto valendo também com pouca memória, 36b… após 240 s): o teto age (26 "ARENA CAP" em
  10 min; arenas presas em 1.786 MiB, mas 42.925 arenas). FPS 30, poucos quadros > 50 ms (pior 88 ms).
  **Rodada 1: SIGSEGV aos ~11 min (22:44:22) na thread `main`**, addr 0xfffffffffffff8 (ponteiro
  nulo − 8; guest rax/rbx/rcx 0). Tipo novo (não BPE JobWorkerTh). Suspeita: a compactação forçada
  despeja dados ainda em uso e algo volta errado ao guest. A série A (sem teto) não teve isso.
- Rodada 1 (relançada pelo script): morta pelo lmkd aos ~4,5 min com **RSS 7,4 GB** ("min watermark,
  swap is low"). Série B2 parada: com o teto valendo, 1 SIGSEGV + 1 morte em ~16 min, contra 3/3
  rodadas de 30 min da série A. **Conclusão: o teto piora; fica desligado por padrão
  (`SOTC_ARENA_MAX_MB=0`).** A configuração boa é a da série A: guarda do heap BPE +
  `BB_NONSPARSE_ARENA_MB=1` + compactação 30%.
- Odin devolvido: extra_env `SOTC_FPS=1`, pular filme ligado, cadeado solto.

## 6q. Coleta de texturas pela memória livre (17/12, v0.79 + SOTC_TEX_FREE_MB=1024, versionCode 90)

Motivo: queda real da v0.79 (16/12 23:53, 1310 s): LOW_MEMORY num pico de ~0,5 GB na troca de área,
com 919 imagens em cache (738 MB) — o coletor de texturas só olhava o orçamento da GPU.
Mudança: com MemAvailable < SOTC_TEX_FREE_MB (padrão 1024; 0 desliga) o coletor solta imagens paradas
há SOTC_TEX_FREE_TICKS (padrão 240) ticks, sem leitura de volta, e limpa o stash.
Demonstração do cavalo, 3 × 30 min (long_run.sh, sem env extra):

| rodada | fim | mín. livre (t>240 s) | pior queda em 5 s | GPU máx | FPS médio >10 min | s com mín <25 |
|---|---|---|---|---|---|---|
| 1 | 30 min, sem queda | 0,28 GB (1370 s) | 0,79 GB (1370 s) | 4,58 GB | 29,5 | 48 |
| 2 | 30 min, sem queda | 0,23 GB (465 s) | 0,68 GB (1370 s) | 4,54 GB | 29,4 | 42 |
| 3 | 30 min, sem queda | 0,11 GB (1110 s) | 0,81 GB (1370 s) | 4,67 GB | 29,2 | 65 |

Resultado: 3/3 sem queda, mas **a folga não melhorou** (série A: mín. 0,35–0,42 GB). O cache de
texturas seguiu em 650–800 MB: a coleta solta imagens pequenas (17–48/s) e as grandes continuam
(em uso ou tiled/GPU). O pico está sempre em ~1370 s (mesmo ponto da queda real, 1310 s), de 0,7–0,8 GB.
Não resolve; fica no branch, desligável. Próximos caminhos: medir o que cresce no pico de 1370 s
(arenas novas × imagens × staging) e reservar/soltar antes dele; ou baixar SOTC_EVICT/compactação
só nesse pico.

## 6r. O pico da troca de área, segundo a segundo (17/12; SOTC_REPORT_MS=1000, SOTC_MEMWATCH_MS=1000)

Rodada A (detector desligado, 25 min, sem queda), pico em t=642–657 s (o tempo do pico varia por rodada: 658 s na A, 721 s na B e ~1370 s com o relatório a 5 s):
- t=642: 1º sinal — staging-large 256 MiB + 76 imagens novas: GPU +0,42 GB (livre 1,51 → 1,14 GB).
- t=643–656: RSS do jogo sobe devagar 4,66 → 5,64 GB (+1 GB em 14 s, ~70 MB/s); o GC solta imagens e a memória livre fica em ~1,2 GB.
- t=656 → 657, **num único segundo**: 1050 arenas novas (335 MiB), 849 imagens novas (cache 416 → 672 MB), staging-block 64 MiB: GPU 3,23 → 4,04 GB, livre 1,22 → 0,41 GB.
- Antes do salto: arenas 1626 MiB com só 628 MiB residentes (~1 GB de fragmentação); depois, 2262 com 976.

Tentativa — detector de carga (`SOTC_LOAD_RSS_MB`, compacta arenas <`SOTC_LOAD_COMPACT_PCT`=50% por 15 s):
| rodada | detector | resultado | mín. livre | pior queda 5 s | FPS >10 min |
|---|---|---|---|---|---|
| A | desligado | 25 min sem queda | 0,13 GB | 0,91 GB | 29,2 |
| B | salto 200 MB entre leituras | SIGSEGV BPE JobWorkerTh (0x10) aos 22 min | 0,21 GB | 0,80 GB | 29,3 |
| C | +400 MB em 10 s | SIGSEGV BPE JobWorkerTh (0x1f0) aos ~10 min; reaberto, 15 min sem queda | 0,21 GB | 0,67 GB | 29,6 |

O detector dispara só ~3 s antes do salto das arenas (C: 10:02:43,9 × salto 10:02:46,5): não dá tempo
de compactar; diferenças dentro do ruído. **Desligado por padrão** (0). O SIGSEGV em BPE JobWorkerTh
(ponteiro nulo, endereço pequeno) apareceu em 2 das 3 rodadas de hoje — já existia (série A, 30,5 min),
sem relação clara de tempo com o detector; segue em aberto.
Ideias do shadPS4 (#3396 GC parte 2): nosso GC nunca solta imagens tiled escritas pela GPU ("kept tiled"
1–9 mil; texture_cache.cpp, "Can't download non-linear"); trazer o download por tiling.comp (+#5473, #5820)
seria o caminho para soltar texturas grandes antes do pico.

### 6s. Registro de escritas da GPU (BB_WRITE_LOG=1), 3 x 30 min, 17/12

| Rodada | Resultado |
|---|---|
| 1 | SIGSEGV 0x10 em BPE JobWorkerTh aos ~22 min (função de liberar do heap, retorno 0x6004968e) |
| 2 | 30 min sem queda (fps 27-30; o lmkd matou só o processo do launcher, pid diferente do jogo) |
| 3 | 30 min sem queda |

Na queda da rodada 1 o registro mostrou uma **leitura de volta de buffer (fonte 11) de 23 628 bytes em
0x13266f9a80, 0,36 s antes da queda**, na mesma região do heap do jogo: o cabeçalho de bloco que estava
na memória perto de rbx aponta para 0x13266f9a70, 16 bytes antes do início dessa escrita. A escrita não
cobre o endereço exato de rbx (termina em 0x13266ff6cc, rbx = 0x1326700020), então é forte indício mas
não prova: uma leitura de volta atrasada cai sobre memória que o jogo já liberou e reusou.
Caminho: não escrever de volta páginas que a CPU escreveu depois do pedido (como SOTC_GC_SAFE_WRITE
faz para imagens), também para a leitura de volta de buffers.

### 6t. GC parte 2 (SOTC_GC_TILED=1, com SOTC_GC_SAFE_WRITE ligado), 3 x 30 min, 17/12

| Rodada | Resultado | Livre mín. (amostras 30 s) | FPS médio | Tiled coletadas | Escrita pulada (CPU antes) |
|---|---|---|---|---|---|
| 1 | 30 min sem queda | 0,35 GB | 29,0 | 505 | 22 MB |
| 2 | 30 min sem queda | 0,28 GB | 29,0 | 548 | 28 MB |
| 3 | 30 min sem queda | 0,34 GB | 29,4 | 581 | 17 MB |

Capturas a cada 4,5 min (20): texturas certas, nenhuma corrompida depois de carregamento.
A coleta de imagens tiled funciona e não quebra a imagem, mas a memória livre mínima ficou igual
à série A (0,35-0,42): ela libera pouco no pico. Sem queda nas 3, mas a série sem ela também passa
de 30 min na maioria das vezes, então não prova ganho. Fica desligada por padrão (SOTC_GC_TILED=0).

### 6u. SOTC_RB_SAFE=1 (leitura de volta de buffer não escreve páginas que a CPU escreveu), 3 x 30 min, 17/12

| Rodada | Resultado | Livre mín. | FPS médio |
|---|---|---|---|
| 1 | 30 min sem queda | 0,13 GB | 29,3 |
| 2 | morto pelo lmkd (LOW_MEMORY) aos ~22 min; nenhum SIGSEGV | 0,20 GB | 29,4 |
| 3 | 30 min sem queda | 0,44 GB | 29,3 |

Nenhum SIGSEGV em 3 rodadas (antes: 1 em 3 na série 6s e 2 em 3 na série 6r); a queda da
rodada 2 é a de memória, outro problema. FPS igual. Ainda é pouco para provar (o SIGSEGV vem em
~1 de cada 2-3 rodadas), mas vai na direção certa e não piorou nada. Candidato a ligar por padrão
depois de mais rodadas.

Textura (17/12): o launcher no Android usa o perfil de VRAM light, em que "Alta" já passa
SOTC_LOD_LEVEL=2; a rodada com 2 (30 min sem queda, livre mín. 0,33 GB, 29,5 FPS) é igual à de
sempre. O nível 3 não serve (grama com lixo, sotc_lod_stats.h). A rodada com 1 mede quanto o light economiza.

Rodada SOTC_LOD_LEVEL=1 (Alta sem o perfil light, sem SOTC_RB_SAFE), 30 min, 17/12: livre mín.
0,44 GB, RSS máx. 6,9 GB (com 2: 0,33 GB e 6,8 GB), FPS 28,8 (com 2: 29,5). Sem diferença de memória
medível numa rodada. Mas teve **2 SIGSEGV em BPE JobWorkerTh** (16:46 e 16:50, o script reabriu o
jogo), contra nenhum nas 3 rodadas com SOTC_RB_SAFE=1: mais um sinal a favor do SOTC_RB_SAFE.

### 6v. SIGSEGV voltou com SOTC_RB_SAFE ligado (v0.79.1, 17/12 18:32), 17/12

Jogando (usuário), ~15 min, APP CRASH(NATIVE) status 11, 0,56 GB livres (não foi memória). O
logcat rolou e o relatório se perdeu.
- Commit 0f2333a: o relatório de crash (SOTC_CRASH_REPORT) agora grava também em
  files/crash_last.txt: hora, thread, registradores, pilha do guest, memória perto dos registradores
  e, com BB_WRITE_LOG=1, as escritas da GPU perto deles. Ler com `adb exec-out run-as
  io.github.ajncsystem.sotc cat files/crash_last.txt`.
- Revisão dos caminhos que escrevem na memória do jogo (TryWriteBacking):
  - leitura de volta de buffers, com o guarda do heap incluído: passa pelo SOTC_RB_SAFE;
  - download de imagens da GC (assíncrono, e o tiled): passa pelo SOTC_GC_SAFE_WRITE;
  - download síncrono de imagens (ProcessDownloadImages; só com leitura de volta de imagens
    lineares, normalmente desligada): não passava; agora passa também (SOTC_GC_SAFE_WRITE=0 volta);
  - pacotes da GPU (WriteData, EOP, ReleaseMem, CopyData, fonte 2): escrevem no endereço que o
    jogo pediu, é a semântica do PS4;
  - escrita da CPU repassada (fonte 10): é a escrita do próprio jogo.
  - Arenas importadas (a GPU escrevendo direto na memória do jogo): desligadas (SOTC_ARENA_IMPORT).
  O SOTC_RB_SAFE só protege páginas que o jogo escreveu depois do pedido; uma leitura de volta que
  chega antes de o jogo reusar a página ainda é escrita (e o jogo a sobrescreve depois, o que é
  certo). Sobra: escrita atrasada em memória que o jogo já liberou e ainda não reescreveu, mas que
  o alocador lê (cabeçalho de bloco livre). Próximo crash com BB_WRITE_LOG dirá se ainda é isso.

### 6w. Perfil "Estável" (modo agressivo), 17/12

Variáveis: SOTC_RB_SAFE=1 SOTC_GC_SAFE_WRITE=1 SOTC_RB_AHEAD=0 SOTC_RB_ASYNC=0 SOTC_RB_DIRECT=0
SOTC_RB_EARLY=0 SOTC_RB_PART=0 SOTC_RB_NARROW=0 SOTC_RB_STREAM=0 SOTC_RB_REQUEUE=0 SOTC_RB_PUSH=0
SOTC_RB_GROUP=0 SOTC_DMA_INCR=0 SOTC_DMA_MERGE=0 SOTC_DMA_OVERLAP=0 SOTC_DMA_SYNC_SKIP=0
SOTC_INDIRECT_DIRECT=0 SOTC_TEX_DIRECT=0 SOTC_VIS_DIRECT=0 SOTC_RENDER=960x540
SOTC_STAGING_LARGE_CAP_MB=128 SOTC_ARENA_EVICT_MB=256 SOTC_ARENA_EVICT_IDLE_S=5
SOTC_ARENA_COMPACT_PCT=50 SOTC_VRAM_GC_PERCENT=25 SOTC_TEX_FREE_MB=1536 SOTC_LOAD_RSS_MB=300.

| Rodada (45 min) | Resultado | Livre mín. | FPS médio após 10 min |
|---|---|---|---|
| 1 | morto pelo lmkd (LOW_MEMORY) aos ~34 min | 0,26 GB | 23,1 |
| 2 | 45 min sem queda | 0,14 GB | 22,7 |

Nenhum SIGSEGV; a memória continua derrubando. Custo: ~7 FPS (30 → 23).
Correção: SOTC_LOD_LEVEL=3 vale no Odin (a principal testou 17/12, grama certa; o comentário era do
PC de outubro). Versão 2 do perfil: LOD 3, staging 64 MB, SOTC_TEX_FREE_MB=2048 com 120 ticks,
SOTC_ARENA_EVICT_MB=128, SOTC_ARENA_COMPACT_PCT=70.

Estável v2 (LOD 3, staging 64 MB, TEX_FREE 2048/120, ARENA_EVICT 128, COMPACT 70), 2 x 45 min:
rodada 1 morta pelo lmkd aos ~40 min (RSS do jogo 7,1 GB na morte, swap livre 0,33 GB; livre mín.
0,34 GB, FPS 23,7); rodada 2 45 min sem queda (livre mín. 0,41 GB, FPS 23,6). Nenhum SIGSEGV
nas 4 rodadas do Estável. As variáveis sobem o mínimo, mas não seguram o pico da troca de área;
próximo passo em código: teto rígido no crescimento durante a carga.
Fora do jogo (pico): o launcher 45 MB (não vale encerrar); WhatsApp 223 MB, YouTube 179 MB
evitáveis (o lmkd os mata antes, mas ocupam swap).

**Correção 6w (pelo exit-info, 17/12):** a rodada 1 do Estável v2 NÃO foi memória: SIGSEGV às 22:14
(~37 min, BPE JobWorkerTh, addr 0x6edac4aff0 = memória do host, fora do guest; host pc 73da4fb1a8,
lr 73da4f9ea8). O LOW_MEMORY das 22:17 é do processo reaberto. Estável: 1 SIGSEGV + 1 queda de
memória em 4 rodadas; não resolve. Lição: contar mortes pelo exit-info do :game, não pelo grep
"Fatal signal" (este crash não deixou a linha). O relatório caiu no meio ao ler a memória em
rax inválido; corrigido em 9f0fc4f, que também inclui dladdr do pc/lr, /proc/self/maps e pilha do host.
**Corrigido em 22/12 (7k):** 0x6edac4aff0 é a página de guarda da pilha call/return do FEX.

### 6x. SIGSEGV pego com o relatório completo (17/12 ~23:41, padrão v0.79.1 + BB_WRITE_LOG)

Relatório em docs/crash_2026-12-17_2341.txt. Mesmo crash das 22:14 (Estável v2), registradores
iguais (rbx 0x80d30000, rcx 1, rdx 0x20, rsi 0xe, rdi 1, r9 0x200000, r10 0x400): caminho fixo.
pc no JIT (código do jogo), endereço inválido fora da memória do jogo (0x6f3360cff0 / 0x6edac4aff0).
rax muda a cada execução e se repete na pilha (canário ou semente). Retornos no eboot:
0x60885722, 0x608888bf, 0x6087ee67, 0x600938a9, 0x600128ff, 0x600939a4, 0x600c29a7 (outra cadeia,
não a do free do heap 0x6004968e). O registro de escritas não mostra escrita da GPU perto:
a hipótese da leitura de volta não vale para este. Próximo: desmontar o eboot nesses endereços.
Teto rígido (SOTC_LOAD_CAP_MB, de65dd9) em teste 2 x 45 min com 800.
**Corrigido em 22/12 (7k):** o endereço é a página de guarda da pilha call/return do FEX, não um ponteiro do jogo.

### 6y. Teto rígido 450 MB + pilha do host 16 MB, 2 x 45 min (18/12)

- Rodada 1: 45 min sem queda; livre mín. 0,10 GB; FPS 27,7.
- Rodada 2: SIGSEGV aos ~41 min (01:34), outro tipo: endereço 0xfffffffffffff8 (nulo - 8), retornos
  no eboot 0x60048d70 / 0x60047eed (perto do free do heap, como o 6s), rbx = rax = 0
  (docs/crash_2026-12-18_0134.txt). O processo reaberto morreu por LOW_MEMORY 4 min depois.
- Pilha de 16 MB não resolveu, e este crash nem é do tipo ...ff0. O teto (SOTC_LOAD_CAP_MB=450)
  quase não agiu: 984 acionamentos e só 2 esperas (800 ms). Com 800 MB ele trava o jogo (17 FPS);
  sozinho não segura a memória.
- Existem pelo menos dois SIGSEGV: (1) ...ff0 no FEX (~~tabela L2 desmapeada~~: errado,
  é a guarda da pilha call/return, corrigido em 22/12, ver 7k); (2) cabeçalho de bloco do heap
  do jogo zerado. Relatório 7a491a1: mapeamentos em volta do buraco, rip e L1 do FEX. Caçada em curso.

### 6z. Anel de mapas + A/B compactação/memória fria (18/12/2026, commit a66448e)
- Novo: `SOTC_VM_LOG` (padrão ligado, `=0` desliga) — anel de 65 mil chamadas munmap/madvise/mremap/mprotect do libmain (nosso código + FEX, via `--wrap`; driver Vulkan fora). No crash, `crash_last.txt` lista as que cobrem o endereço da falha e os registradores, com o chamador resolvido. FPS sem diferença visível (29–30).
- A/B 45 min cada, demo do cavalo, `BB_WRITE_LOG=1`:
  - c1 `SOTC_ARENA_COMPACT_PCT=0`: sem SIGSEGV; :game morto por LOW_MEMORY aos ~44 min.
  - f1 `SOTC_GUEST_COLD_MB=0`: sem SIGSEGV; swap fica em 21 MB e o :game cai por LOW_MEMORY aos ~26 min (e de novo nas reaberturas). **Memória fria é necessária — não desligar.**
  - c2 `SOTC_ARENA_COMPACT_PCT=0`: sem SIGSEGV; LOW_MEMORY ~33 min.
  - f2: perdida (adb travou ~5 h); interrompida.
- Nenhum SIGSEGV em 3 rodadas → o anel ainda não pegou um crash. Compactação 0 não ajuda a memória (morre igual por LMK).

### 7a. Caçada longa com o anel VM_LOG (18/12/2026, APK a66448e, perfil padrão)
- 6 × 45 min (4,5 h), demo do cavalo, `BB_WRITE_LOG=1`, captura a cada 30 s: **nenhum SIGSEGV**. Mortes do :game por LOW_MEMORY em 4 das 6 rodadas (h_3–h_6). FPS 25,7–30.
- O anel não teve crash para mostrar. SIGSEGV ficou raro com o padrão atual (antes: 1 a cada ~2–3 rodadas); a queda dominante agora é memória.

### 7b. GC de textura mais cedo + Textura Média (18/12/2026, sem build)
- `SOTC_VRAM_GC_PERCENT=40 SOTC_LOD_LEVEL=3`, 3 × 45 min: mortes por memória 2/3 (base 7a: 4/6), memória livre mínima 223–310 MB (base 169–395), FPS médio 29,1–29,5.
- **Sem efeito**: as texturas não são o que cresce. Na morte, o buffer cache (arenas) tem ~1,9 GB e há ~380 MB de folga em blocos VMA; o RSS do processo passa de 5,5 GB.

### 7c. Compactação de arenas com pouca memória (18/12/2026, commit f36ea83)
- `SOTC_LOWFREE_COMPACT_PCT=60` (padrão 0): abaixo da folga (`SOTC_EVICT_FREE_MB`, 1536), esvazia arenas até 60% de ocupação.
- 3 × 45 min: mortes por memória 1/3 (base 7a 4/6; 7b 2/3), memória livre mínima 202–291 MB, FPS médio 29,2–29,4 (sem custo visível).
- Inconclusivo: 1/3 contra 4/6 pode ser sorte com 3 rodadas; o livre mínimo não subiu. Precisa de mais rodadas antes de virar padrão.

### 7d. Noite com compactação 60 + teto de arenas 1100 (19/12/2026)
- Noite (`SOTC_LOWFREE_COMPACT_PCT=60`, adb caiu às 19:51 e o app foi reaberto sozinho): várias mortes LOW_MEMORY do :game (06:06, 06:10, 06:15, 06:50, 06:54, 07:38, 07:43…), ~30–45 min cada. Não resolve.
- `SOTC_ARENA_MAX_MB=1100 SOTC_LOWFREE_COMPACT_PCT=60`, 1 × 45 min: **reprovado** — livre mínimo 28 MB, 1 morte LOW_MEMORY, FPS médio 28,5. Não segui para mais 2.
- Distância de visão / resolução de sombras: são do próprio jogo; não há variável nossa para isso.

### 7e. Onde está a RAM do :game (smaps a cada 30 s) e memória fria em pageout (19/12/2026)
- Rodada padrão (1 morte LOW_MEMORY), RSS+swap por grupo, início → ~27 min: memória do jogo (memfd bb-guest-memory) 3,0 → **6,8 GB** (3,3 RAM + 3,5 swap); heap nativo (scudo) 1,06 → 1,18; driver GPU (kgsl) 0,30 → 0,61; FEX/libmain + resto ~0,17. Livre 2,1 → 0,25 GB no mínimo.
- O maior item é a RAM do PS4 emulada: o jogo reserva o bloco e vai tocando mais páginas; quem segura é a memória fria (swap).
- `SOTC_GUEST_COLD_MODE=pageout`, 1 × 45 min: 0 mortes, livre mínimo 378 MB (base 339), FPS 29,2 (base 29,3). Diferença pequena; não chega a 1 GB livre.

### 7f. Heap BPE: tamanho e espaço livre (19/12/2026, commit da medição SOTC HEAP FREE)
- Liberação de memória direta/flexível do jogo já devolve as páginas (fallocate PUNCH_HOLE) — não há vazamento nosso aí.
- O heap BPE tem **600 MiB** no total: mesmo todo livre, não explica a subida de 3,0 → 6,8 GB da RAM emulada. Descartar blocos livres dele não foi implementado (risco de cabeçalho zerado e ganho máximo pequeno).
- **Achado:** a guarda do heap (`SOTC_HEAP_GUARD`) percorre 0 nós no Android ("0 free blocks from 0 visits" em todas as rodadas): a árvore de livres não é lida (raiz em heap+0x80 não bate ou a leitura de fora da memória do jogo falha). Ou seja, a guarda está ligada mas não protege nada.

### 7g. RAM do jogo por mapeamento + teste com TUDO ligado (19/12/2026, commit 4d63272)
- **Correção da medição 7e:** os 6,8 GB eram contados em dobro. O memfd do jogo aparece nos mapeamentos do PS4 e na nossa visão única (backing view); página tocada pelos dois conta duas vezes no smaps. Páginas reais: ~3,2–3,5 GB, estáveis a partir de ~6 min.
- **Tudo ligado** (`SOTC_LOD_LEVEL=3 SOTC_VRAM_GC_PERCENT=40 SOTC_LOWFREE_COMPACT_PCT=60 SOTC_ARENA_COMPACT_PCT=60 SOTC_STAGING_LARGE_CAP_MB=128 SOTC_GUEST_COLD_MODE=pageout SOTC_GUEST_COLD_MB=2048 SOTC_GUEST_COLD_EVERY_S=3 SOTC_RENDER_RES=960x540 SOTC_RB_SAFE=1`, apps de terceiros fechados), 2 × 45 min:
  | rodada | mortes por memória | SIGSEGV | livre mín. | FPS médio |
  |---|---|---|---|---|
  | 1 | 0 | 1 (aos ~32 min) | 339 MB | 29,2 |
  | 2 | 0 | 0 | 345 MB | 28,9 |
- O lmkd matou **211 outros processos** (launcher3 113×, fota 26×, teclado 16×…) para manter o jogo; o jogo nunca foi morto por memória. Jogo: PSS médio 6,3 GB (máx 8,1); outros processos ~1,3 GB.
- **SIGSEGV 13:14 (novo tipo):** BPE JobWorkerTh, endereço lixo 0xe4bb15bb8de767 (rax c0e4bb15bb8de75f, ponteiro corrompido). O anel VM_LOG pegou, 0,089 s antes, `runtime_memory_gpu_protect` de **duas threads** (20356 e 20252) mudando a proteção das páginas 0x10d4977000–0x10d4979000 (NONE → READ → RW), exatamente onde apontam rdi/r12/r13/r14 (0x10d49778a0, 0x10d4977860, 0x10d4977d90). **Corrigido em 7h:** não é corrida de proteção; 20356 é thread do jogo (Shadow Game Upd) e 20252 é a nossa de desenho.
- Guarda do heap: a raiz lida em heap+0x80 é 0x611c0000 (endereço do eboot, fora da faixa de ponteiros do heap) → 0 nós; o layout do heap no Android não é o que a guarda supõe.
- Gráficos: `docs/graficos/tudo_rodada1.png`, `tudo_rodada2.png`, `tudo_processos_eventos.png`.

### 7h. A "corrida de proteção" não se sustenta; defeito real na leitura direta após fusão de arenas (21/12/2026)
- **Estado + mprotect já estão na mesma seção crítica:** `ChangeRegionState`/`ForEachModifiedRange` mudam os bits e chamam `UpdatePageWatchersForRegion` com a trava da região presa. Nada a corrigir ali; a proximidade de 0,09 s não prova corrida.
- **O que a queda mostra:** o jogo percorria uma lista (rip em 0x605fc040) e o primeiro ponteiro, lido em 0x10d4977d98, era lixo. As linhas perto de rbx, antes chamadas de lixo, são um vetor legítimo (ponteiro + posição). A origem do valor ruim não está provada.
- **Defeito encontrado por leitura do código:** `MigrateBackedArenas` só grava a cópia para a arena nova; `write_ticks` continua com a escrita antiga. O caminho rápido (`SOTC_RB_DIRECT` e segunda fila) concluía que a GPU já tinha terminado e levava para a memória do jogo os bytes da arena nova antes da cópia. `SOTC_RB_DIRECT_VERIFY` não vê isso: compara duas leituras da mesma arena. Fusões na rodada de 19/12: ~5 por minuto.
- **Não explica com certeza a queda das 13:14:** a arena daquela página é de 13:10:29 e não há fusão dela registrada depois.
- **Correção:** `SOTC_RB_MERGE_SAFE` (ligada; `0` desliga): leitura que toca fusão ainda não executada vai pela fila gráfica, atrás da cópia. Log `SOTC RB MERGE`. Teste forçado: `SOTC_RB_MERGE_TEST=<n>`.
- **Teste forçado (`SOTC_RB_MERGE_TEST=20`, 5 min cada):** com `SAFE=0`, 1.100 leituras antes da cópia, 8,0 MB aplicados, dos quais 4,7 MB ainda diferentes da arena de origem; FPS final 28,9. Com `SAFE=1`, 1.200 leituras desviadas para a fila gráfica, nenhuma aplicada antes da cópia; FPS final 30,0. Nenhum sinal de queda nas duas. O teste não provoca o SIGSEGV; prova só que bytes errados chegavam à memória do jogo.
- **Tudo ligado + correção, 2 × 45 min (21/12, commit fc5500a), modo demo:**
  | rodada | mortes por memória | SIGSEGV | livre mín. | FPS médio | leituras antes da cópia (sem forçar) |
  |---|---|---|---|---|---|
  | 1 | 0 | 0 | 340 MB | 29,0 | 0 |
  | 2 | 0 | 0 | 355 MB | 29,1 | 4 (0,69 MB, 0,32 MB ainda sem a cópia) |
- Igual à 7g em FPS e memória livre. O lmkd matou o processo do launcher do app (não o `:game`) uma vez em cada rodada. Imagem: 8 capturas por rodada, sem defeito visível.
- **O defeito existe sem forçar, mas é raro.** A 7g teve 1 SIGSEGV em 2 rodadas; 0 em 2 agora não prova que ele acabou.

### 7i. Conjunto mínimo: uma opção desligada por rodada de 45 min (começou 21/12/2026, em andamento)
- Eliminação acumulada a partir do "tudo ligado" (7g), com `SOTC_RB_SAFE=1 SOTC_RB_MERGE_SAFE=1` fixas. Passa com 0 mortes por memória do `:game` e livre mín. >= 300 MB; queda de outro tipo repete a rodada.
  | opção desligada | mortes por memória | SIGSEGV | livre mín. | FPS médio | resultado |
  |---|---|---|---|---|---|
  | `SOTC_RENDER_RES=960x540` | 0 | 1 (aos ~14 min) | 362 MB | 29,1 | repetir |
  | `SOTC_RENDER_RES=960x540` (2ª) | 0 | 0 | 448 MB | 29,1 | passa: fica desligada |
  | `SOTC_LOD_LEVEL=3` (960x540 já fora) | 1 (`:game` às 00:32:05, ~25 min) | 0 | 356 MB | 29,3 | falha: volta a ficar ligada |
  | `SOTC_VRAM_GC_PERCENT=40` (volta ao padrão do app; 960x540 já fora) | 0 | 0 | 376 MB | 29,3 | passa: fica desligada |
  | `SOTC_LOWFREE_COMPACT_PCT=60` (960x540 e GC 40 já fora) | 0 | 0 | 464 MB | 29,3 | passa: fica desligada |
  | `SOTC_ARENA_COMPACT_PCT=60` (volta ao padrão 30; as três acima já fora) | 0 | 0 | 501 MB | 29,2 | passa: fica desligada |
  | `SOTC_STAGING_LARGE_CAP_MB=128` (volta ao padrão 256; as quatro acima já fora) | 0 | 1 (03:55:04, ~44 min) | 272 MB (abaixo do limite) | 29,2 | repetir |
  | `SOTC_STAGING_LARGE_CAP_MB=128` (2ª) | 0 | 0 | 380 MB | 29,3 | passa por pouco: fica desligada, a confirmar |
  | `SOTC_GUEST_COLD_EVERY_S=3` (volta ao padrão 10; as cinco acima já fora) | 0 | 1 (05:16:30, ~33 min) | 382 MB | 29,2 | repetir |
  | `SOTC_GUEST_COLD_EVERY_S=3` (2ª) | 0 | 0 | 242 MB (abaixo do limite) | 28,8 | falha pela folga, sem morte: volta a ficar ligada |
  | `SOTC_GUEST_COLD_MODE=pageout` (volta ao padrão MADV_COLD; `EVERY_S=3` ligada, as cinco primeiras fora, menos LOD) | 4 (`:game` às 06:28:12, 06:32:52, 06:37:32 e 06:42:12) | 1 (06:23:30, ~8 min) | 243 MB nas amostras | 29,5 (com reaberturas) | falha: volta a ficar ligada |
  | `SOTC_GUEST_COLD_MB=2048` (volta ao padrão do app; `EVERY_S=3` e `pageout` ligadas) | 0 | 0 | 222 MB (abaixo do limite) | 28,4 | falha pela folga, sem morte: volta a ficar ligada |
  | confirmação 1: só `SOTC_LOD_LEVEL=3 SOTC_GUEST_COLD_EVERY_S=3 SOTC_GUEST_COLD_MODE=pageout SOTC_GUEST_COLD_MB=2048` | 0 | 0 | 450 MB | 29,1 | passa |
  | confirmação 2: o mesmo conjunto | 1 (`:game` às 09:09:45, ~35 min) | 0 | 401 MB nas amostras | 29,3 | **falha: o conjunto de quatro não basta** |
  | as quatro + `SOTC_STAGING_LARGE_CAP_MB=128` (1ª) | 0 | 0 | 330 MB | 28,7 | passa; a 2ª rodada ficou para depois (nova meta de 6 GB, 7j) |

- **Morte da confirmação 2:** pico rápido, não crescimento lento. Livre 0,49 -> 0,41 GB com a GPU em 4,24 -> 4,46 GB em 5 s, e o lmkd matou ~4 s depois; rss 4,3 GB e swap 0,97 GB, sem o sintoma da rodada sem `pageout`. As amostras de 30 s não pegam esse pico.
- **Próximo teste (22/12, em andamento):** religar uma opção por vez, começando por `SOTC_STAGING_LARGE_CAP_MB=128` (a duvidosa), até um conjunto passar 2 × 45 min.
- Imagem: capturas de todas as rodadas olhadas em tamanho reduzido (4 por rodada na eliminação, 8 nas confirmações), sem defeito visível.
- **O SIGSEGV voltou com `SOTC_RB_MERGE_SAFE=1` (21/12 22:48:31):** a correção da 7h não acaba com ele. BPE JobWorkerTh, ponteiro lixo 0x420c97ddbe03486d (rbx); o jogo estava destruindo um vetor de objetos de 0x48 bytes (laço em 0x60a70110, elemento em 0x12d3488398). Mesmo tipo da queda de 19/12 13:14, em outro ponto do código do jogo.
- Diferença: desta vez o anel VM_LOG (65.536 chamadas, uns 6 s na média da sessão) não listou nenhuma mudança de proteção nos endereços dos registradores. A última leitura desviada pela 7h foi 64 s antes, em outra faixa (0x12ee900000). A origem do lixo continua desconhecida.
- **Pista forte (SIGSEGV de 22/12 03:55:04, igual ao de 19/12 13:14):** as duas quedas passam pela mesma função do jogo (0x60564ce0, chamada em 0x60566791 quando `[obj] == -1`), que percorre uma lista de entidades e busca o objeto de cada uma. Em 19/12 o ponteiro lido era lixo; em 22/12 a busca devolveu 0 e o jogo leu 0x1f0. Nas duas, a entidade (r13 = 0x10d4977860 e 0x125ff5ed80) está em páginas que passaram por NONE -> READ (leitura de volta da GPU) **0,089 s e 0,095 s antes**, e a página vizinha recebeu escrita do jogo logo depois.
- **Em 22/12 o cabeçalho da entidade estava zerado:** a busca (0x60660fc0) lê o tipo em [entidade+0xc] e só devolve 0 por tipo inválido; rcx = 0xf7 na queda corresponde a byte de tipo 0 (0 + 0xf7). O estrago está na própria entidade, no bloco de páginas que tinha acabado de ser lido de volta. Em 19/12 o tipo estava certo (objeto = entidade + 0x40) e o lixo estava mais adiante.
- **Hipótese (não provada):** a leitura de volta cobre a página inteira e devolve à entidade bytes velhos da arena, porque dados do jogo e dados escritos pela GPU dividem o mesmo bloco de páginas. A queda de 21/12 22:48 não mostrou esse sinal e pode ser outro tipo.
- Dados guardados: `col/queda_224831` e `col/queda_035504` (pasta de trabalho da sessão).
- **Terceira queda na mesma função (22/12 05:16:30, BPE JobWorkerTh):** pilha com 0x60564d41 e 0x60566796; entidade r13 = 0x10c3900670, objeto = entidade + 0x40 e ponteiro lixo 0x411cc08341e45da8 (dois floats, ~9,8 e ~28,5). A página 0x10c3900000 ficou sem acesso (extra 0) 0,119 s antes e voltou a leitura (extra 0x1) **0,038 s antes** da queda. Em volta da entidade há dados com cara de floats. Já são 3 das 4 quedas analisadas com esse sinal; a causa continua hipótese. Dados: `col/queda_051630`.
- **Sem `pageout` o jogo morre em ~4,5 min depois de cada reabertura (22/12):** as 4 mortes vieram em sequência, sempre com a memória do jogo quase toda na RAM (rss 6,5 GB, swap 0,02 GB). O MADV_COLD roda e devolve 0, mas quase nada vai para o swap até a falta de memória chegar; o lmkd cita "min watermark is breached and swap is low". As opções eram as mesmas nas 6 aberturas (conferido no log). A 1ª abertura, com 0,6 GB em swap aos 3 min, não morreu por memória até o SIGSEGV.
- **SIGSEGV de 22/12 06:23:30:** BPE JobWorkerTh, leitura de 0x30 com ponteiro nulo (rdi 0), pilha com 0x60a67715 e 0x60495d4c: outra função. A página do objeto (0x12c2f41000) foi liberada para escrita pela própria thread 0,044 s antes, sem leitura de volta recente (a última mudança para leitura foi 4,3 s antes). Dados: `col/queda_062330`. Placar: 3 das 5 quedas analisadas na função 0x60564ce0 com leitura de volta recente.

### 7j. Meta nova: no máximo 6 GB de RAM física, picos incluídos (22/12/2026, em andamento)
- **Medida (`SOTC_RAM_LOG=1`, 1 vez por segundo):** páginas do memfd na RAM (mincore) + GPU (kgsl `kernel`) + RssAnon + RssFile. O RSS não serve: conta duas vezes a memória do jogo, mapeada em dois endereços. Aos ~28 min o total real era ~5,1 GB (soma bruta 6,3); no começo da demonstração chega a **8,7 GB** (jogo 3,5 + GPU 3,1 + heap 1,3).
- **A memória fria nunca alcançou as páginas do jogo mapeadas duas vezes:** MADV_COLD/PAGEOUT pulam página sem entrada na vista usada ou com mais de um mapeamento. Prova no Odin (kernel 6.6, 16 MB): 0 de 4096 páginas saíram; soltando antes a outra vista, 4096 de 4096, e voltaram certas.
- **Swap do Odin:** zram de 6,0 GB (lzo-rle, ~1,65:1: 5,0 GB ocupam 3,1 GB de RAM) + `/data/swap.img` de 4 GB (prioridade 0, sem uso). Não são ~8 GB de zram. Cada GB tirado da RAM devolve só ~0,4 GB ao aparelho.
- **Tamanho da página de arena** (8 min por tamanho, 1 rodada cada, LOD 3 + staging 128 + memória fria; médias após ~100 s):
  | página | em uso / reservado | GPU média (máx.) MB | RAM média (máx.) MB | FPS | >50 ms / 5 s | pior ms | vivas | fusões | mortes |
  |---|---|---|---|---|---|---|---|---|---|
  | 1024 KiB | 868 / 1736 (50%) | 3459 (4120) | 7239 (8283) | 28,3 | 6,1 | 470 | 724 | 40 | 0 |
  | 512 KiB | 988 / 1547 (64%) | 3059 (3743) | 7794 (8606) | 28,7 | 4,6 | 565 | 718 | 75 | 1 por memória (10:23:42) |
  | 256 KiB | 944 / 1407 (67%) | 2946 (3609) | 7789 (8381) | 28,7 | 5,0 | 525 | 751 | 1270 | 0 |
  | 128 KiB | 919 / 1283 (72%) | 2865 (3696) | 7852 (8393) | 28,6 | 5,2 | 376 | 833 | 2249 | 0 |
  | 64 KiB | 859 / 1177 (73%) | 2783 (3528) | 7790 (8511) | 29,0 | 4,5 | 227 | 800 | 1924 | 0 |
- **`SOTC_RAM_BUDGET_MB=6144` + arena 256 KiB (1ª versão), 8 min:** RAM média 5395 MB, 3 s acima de 6 GB (pico 7036 na carga aos 81 s), 0 quedas, mas FPS 25,7 e pior quadro 1,7 s: tirava páginas em uso (16 GB para o swap em 4 min).
- **Heap nativo (heapprofd na abertura, 1151 MB vivos aos 71 s):** cache de shaders: 252 MB dos arquivos lidos na abertura e guardados de propósito, ~190 MB em módulos do driver, ~130 MB em `LoadPipelineStage`; ~100 MB em mutex por página (`PageManager`); 58 MB em buffers de leitura de 2 threads.
- **Orçamento de 6144 MB, arena de 64 KiB, heap nativo menor** (8 min, 1 rodada cada; "varredura" = soltar as entradas de página para ver o que é usado):
  | rodada | RAM média (máx.) MB | s acima de 6 GB | FPS | >50 ms / 5 s | pior ms | quedas |
  |---|---|---|---|---|---|---|
  | sem orçamento (h64) | 7620 (8259) | todos após 60 s | 28,9 | 4,7 | 557 | 0 |
  | tira cedo, 1536 MB antes, idade 8 (p64) | 4710 (6180) | 1 | 25,7 | 9,4 | 1228 | 1 SIGSEGV (11:09:04, ponteiro nulo + 0x10, retorno 0x6004968e; ponto novo) |
  | 900 MB antes, idade 15 (e9) | 5096 (6514) | 3 | 27,3 | 8,9 | 472 | 0 |
  | varredura a cada 10 s, margem 250 (c8) | 5251 (6415) | 8 | 27,1 | 8,5 | 786 | 0 |
  | orçamento de 12 GB: só a varredura, nada tirado (v99) | 7611 (8431) | todos após 60 s | 27,8 | 9,3 | 207 | 0 |
- **Quem custa FPS é a varredura, não o swap:** sem tirar nada ela já dobra os quadros acima de 50 ms (1 rodada). Em teste: recuo por bloco de 64 KiB (`SOTC_RAM_BACKOFF`, padrão 16) e reação em 250 ms nas cargas.
- **Só soltar os arquivos de shader e os buffers de leitura não basta:** heap nativo ainda ~1,07 GB na RAM sem orçamento. Desligam com `SOTC_SHADER_PREFETCH_KEEP=1` e `SOTC_BOUNCE_KEEP=1`.
- **Temperatura (22/12 12:10):** depois de horas de rodadas seguidas o Odin estava a 52-55 °C por fora (sensor `skin`), estado térmico 3 ("severo", a partir de 50 °C), sem a frequência da CPU cair (2,2 GHz). Daqui em diante cada rodada começa com 42 °C ou menos (~6 min parado), com a temperatura registrada a cada 20 s, e o jogo é fechado se o estado passar de 3. As comparações de FPS das duas tabelas acima (arenas e orçamento) foram feitas sem esse controle: valem para RAM, ficam em aberto para FPS.
- **Controles a frio** (início 41,9-42,0 °C, fim 54-56 °C, 8 min, arena 64 KiB):
  | rodada | FPS | >50 ms / 5 s | 1% low | RAM média (máx.) MB |
  |---|---|---|---|---|
  | sem orçamento, 1ª (k0) | 28,9 | 4,6 | 14,1 | 7439 (8142) |
  | orçamento de 12 GB sem varredura (kns) | 29,1 | 3,7 | 15,9 | 7723 (8423) |
  | orçamento de 12 GB com varredura e recuo (k99) | 27,6 | 8,4 | 11,0 | 7906 (8401) |
  | sem orçamento, 2ª (k1) | 28,9 | 4,7 | 14,3 | 7401 (8037) |
  | sem orçamento, a quente, 52-56 °C (kq) | 28,4 | 5,4 | 13,7 | 7733 (8525) |
- **Confirmado: a varredura custa ~1,4 FPS e dobra os quadros lentos; o calor pesa ~0,5 FPS.** O recuo por bloco não resolveu (5 vezes menos páginas soltas, mesmo FPS). O tempo a mais nos quadros lentos é a GPU parada esperando o jogo (80 contra 39-48 ms por 5 s).
- **Recuo + reação em 250 ms** (sem controle de temperatura): 6144 MB: média 5096, pico 6681, 1 s acima, 26,8 FPS; tirando 1300 MB antes: 4763, 6653, 1 s, 26,6 FPS. O pico que sobra é a 1ª carga do cenário (~70 s).
- **Em teste:** varredura por amostra (1 página por bloco de 64 KiB em uso; o bloco inteiro só depois de 2 ciclos parado). `SOTC_RAM_SCAN_DROP=0` só lê as tabelas, para medir.
- **Varredura por amostra, a frio (8 min; início 42 °C, fim 55-57 °C):**
  | rodada | RAM média (máx.) MB | FPS | >50 ms / 5 s | quedas |
  |---|---|---|---|---|
  | 12 GB, por amostra (s99) | 7954 (8487) | 27,8 | 8,4 | 0 |
  | 12 GB, só lê as tabelas (r0) | 7902 (8633) | 28,8 | 4,9 | 1 SIGSEGV (13:49:12, sem soltar nem tirar página alguma; retorno 0x60048f74, mesma região do de 11:09) |
  | 6144 MB, por amostra (s6) | 5193 (6612), 4 s acima | 26,7 | 8,3 | 0 |
- **Contadores por thread (2 min, orçamento de 12 GB, nada tirado por nós):** soltando páginas, 295 faltas *maiores* por segundo (volta do swap); só lendo, 1 por segundo. FPS 27,2 contra 28,8. ~~O swap seria a causa~~: refutado pelas duas rodadas seguintes.
- **Mais folga não devolve FPS** (a frio, varredura por amostra): 7168 MB (x7): média 5775, pico 7473, 27,3 FPS, 7,5 quadros > 50 ms / 5 s, fechada aos 5 min 49 s por chegar a 60,17 °C; 6144 MB tirando 300 MB antes, margem 250 (x6): média 5447, pico 6380, 6 s acima, 27,4 FPS, 7,7. 0 quedas nas duas.
- **CAUSA DO CUSTO: a contagem do medidor (`mincore` da memória do jogo inteira, 60-105 ms por segundo), não a varredura.** Modos alternados a cada 40 s e 37 s dentro da mesma rodada (2 × 8 min a frio, 12 GB, nada tirado; as duas rodadas concordam):
  | modo | FPS | >50 ms / 5 s |
  |---|---|---|
  | nada | 29,9 | 0,2 |
  | só conta | 28,4 | 5,6 |
  | conta + lê as tabelas | 28,2 | 6,6 |
  | conta + solta as vistas do jogo | 29,0 | 4,6 |
  | conta + solta a vista do host | 28,4 | 6,1 |
  | **lê e solta as duas, sem contar** | **29,8** | **0,3** |

  Consequência: toda rodada desta seção com `SOTC_RAM_LOG=1`, controles incluídos, pagou essa contagem; os FPS das tabelas acima servem só para comparar entre si, e as conclusões "a varredura custa FPS" ficam anuladas. Correção: a memória do jogo passa a sair do `Shmem` de `/proc/meminfo` menos o que não é nosso, conferido por contagem espaçada a cada 2 min; `SOTC_RAM_COUNT=1` volta à contagem por segundo.
- **Medidor barato:** o `Shmem` inclui a memória da GPU (kgsl), que precisa ser descontada; depois disso a estimativa bate com a contagem completa (diferença de 0-8 MB em 6 conferências). Uma rodada sem o desconto foi anulada.
- **6 GB valendo, a frio, medidor barato, `SOTC_STAGING_RING_PACK=1`, arena 64 KiB (8 min cada, 0 mortes, 0 SIGSEGV):**
  | rodada | RAM média (máx.) MB | s acima de 6 GB | FPS | >50 ms / 5 s | 1% low | pior ms |
  |---|---|---|---|---|---|---|
  | 6144 MB, 900 antes, idade 15 (n6) | 5097 (6667) | 3 | 28,6 | 1,9 | 19,3 | 1665 (na 1ª carga) |
  | sem orçamento (n0) | 7343 (8393) | todos após 60 s | 29,7 | 0,4 | 23,2 | 561 |
- **Laço encontrado em n6:** ~50 MB que o kernel não deixa sair (provavelmente presos pela importação da GPU) eram pedidos 4 vezes por segundo, ~190 ms cada. Agora o bloco que fica volta a contar como em uso.
- **Folga de 1400 MB antes da carga** (6144 MB, a frio, 8 min cada, 0 mortes, 0 SIGSEGV):
  | rodada | RAM média (máx.) MB | s acima de 6 GB | FPS | >50 ms / 5 s | pior ms |
  |---|---|---|---|---|---|
  | parado há 8 ciclos (~32 s) (g8) | 4647 (6039) | 0 | 28,9 | 1,1 | 1382 |
  | parado há 15 ciclos (~60 s) (g15) | 4961 (6777; GPU sozinha 3713) | 3 | 27,6 | 3,4 | 1147 |
  | 8 ciclos + emergência só pelo uso real (j1) | 4667 (6069) | 0 | 28,6 | 1,6 | 1110 |
  | idem (j2) | 4692 (6021) | 0 | 28,4 | 1,8 | 1239 |
- 1400 MB e 8 ciclos viraram o padrão (`SOTC_RAM_EARLY_MB`, `SOTC_RAM_EARLY_AGE`). A emergência só pelo uso real não tirou as travadas.
- **Travadas de 0,5-1,4 s:** coincidem com saídas de 200-600 MB. Suspeita: cada MADV_PAGEOUT de até 16 MB segura a trava de memória do processo. Em teste: fatias de 256 KB com pausa (`SOTC_RAM_SLICE_KB`; 16384 = como antes).
- **Fatias de 256 KB confirmadas contra as travadas longas** (8 min cada, a frio, 0 mortes, 0 SIGSEGV). Mediana do pior quadro nos intervalos de 5 s em que saíram 300 MB ou mais: 807 e 609 ms antes (j1, j2), 122 e 90 ms depois (f1, f2).
  | rodada | RAM média (máx.) MB | s acima de 6 GB | FPS | >50 ms / 5 s | pior ms |
  |---|---|---|---|---|---|
  | f1 | 4730 (6073) | 0 | 28,8 | 3,8 | 726 |
  | f2 | 4875 (6264) | 4 | 27,7 | 5,6 | 1117 |
- **Preço das fatias:** mais quadros entre 50 e 150 ms. Suspeita: cada passada reconferia (mincore) quase toda a memória já retirada, 100-230 ms por passada, várias vezes por segundo. Em teste: marcar o bloco que já saiu até o próximo uso e espaçar o pedido do que não sai (2 a 128 ciclos).
- **Sem reconferir o que já saiu** (325cf78; 8 min cada, a frio, 0 mortes, 0 SIGSEGV). As passadas caíram de 92-130 para ~50 ms por segundo.
  | rodada | RAM média (máx.) MB | s acima de 6 GB | FPS | >50 ms / 5 s | 1% low | pior ms (fora do 2º minuto) |
  |---|---|---|---|---|---|---|
  | h1 | 4817 (6136) | 0 | 28,9 | 2,8 | 20,1 | 816 (357) |
  | h2 | 4695 (6028) | 0 | 29,3 | 1,8 | 22,2 | 777 (303) |
  | sem orçamento (n0, para comparar) | 7089 (8393) | todos após 60 s | 29,7 | 0,4 | 23,2 | 561 (283) |
- **Validação longa, 1ª tentativa** (3725097, folga de 1500 MB, trava de calor): **não passou.**
  | rodada | duração | RAM média (máx.) MB | s acima de 6 GB | FPS | >50 ms / 5 s | máx. °C | fim |
  |---|---|---|---|---|---|---|---|
  | v1 | 1851 s | 4912 (6654) | 28, em 5 momentos | 29,1 | 2,5 | 55,3 | SIGSEGV ...ff0 (23:10:41), 1,1 GB livres: ver 7k |
  | v2 | 322 s (parada para testar a correção) | 4835 (6322) | 5 | 28,9 | 3,3 | 53,8 | sem queda |
- **Por que passou de 6 GB:** numa troca de área a memória do jogo sobe ~1,3 GB em 12 s, cada página usada uma vez; com 1 olhada a cada 4 s nenhuma chegava a contar como parada antes de a GPU subir +0,5 GB em 1-2 s ("out 0" por até 11 s). Em teste: 600 MB acima da marca antecipada (`SOTC_RAM_FAST_MB`, `0` desliga), olha a cada 1 s e tira o que ficou 4 olhadas parado.
- **Validação longa, 2ª tentativa** (bd20371, com `SOTC_RAM_FAST_MB=600` e a correção do ...ff0; folga de 1500 MB; início ~41 °C): **não passou.** Capturas conferidas (w1 aos 25 e 35 min, w2 aos 25 min): imagem normal.
  | rodada | duração | RAM média (máx.) MB | s acima de 6 GB | FPS | >50 ms / 5 s | pior ms | máx. °C | fim |
  |---|---|---|---|---|---|---|---|---|
  | w1 | 2632 s medidos (45 min) | 4868 (6727) | 13, em 7 momentos | 29,0 | 2,6 | 1025 | 54,3 | até o fim, sem queda do jogo |
  | w2 | 1661 s medidos | 4895 (6473) | 6, em 4 momentos | 29,1 | 2,4 | 960 | 52,5 | SIGSEGV 0xc4 (00:41:25), 1,1 GB livres |
- **O que melhorou e o que falta:** o tempo acima de 6 GB caiu de 28 s em 31 min (v1) para 19 s em 72 min (w1 + w2), mas o pico não caiu (6654 antes, 6727 e 6473 agora). Nos picos a GPU sozinha tem 3,5-4,0 GB e o jogo 1,7-2,3 GB. A média da GPU sobe com o tempo (2,8 GB no começo, ~3,4 GB depois de 15 min): reduzi-la é o próximo caminho.
- **O Android fechou o launcher por falta de memória** na w1 (23:36:07, LOW_MEMORY, processo `io.github.ajncsystem.sotc`, em segundo plano), no mesmo segundo em que o jogo passou de 6 GB. O jogo (`:game`) não foi fechado.
- **SIGSEGV da w2:** BPE JobWorkerTh, leitura em 0xc4, rsi 0 e r10 0, retorno 0x600fb34e. Mesmo endereço e mesmos registradores zerados da queda aos ~30,5 min de 16/12 (6o, rodada 2), de antes do orçamento existir; por isso o orçamento não é necessário para ela acontecer. Causa desconhecida. A página do objeto (0x1144fdb000) teve a proteção trocada por duas threads 0,039 s antes, como na queda de 13:14 (novo tipo).
- **Análise do 0xc4 da w2 (23/12): memória do objeto sobrescrita, não um ponteiro nulo simples.** O jogo percorre um mapa de bits de objetos ativos (0x600fb2d0, até 65536; índice 0x77c) e chama 0x600f9c40 com o objeto 0x1144fdb180. A função lê do objeto a lista (+0x578), o destino (+0x478, +0x470, +0x580) e o total (+0x5b4) e copia 32 bytes de cada item + 0xc4. No lugar da lista havia 0x3d4ccccd (0,05 em float) e o destino calculado, 0x443a5a5f4261dcf1, também parece dois floats (745,4 e 56,5). O item lido nesse endereço falso deu 0; daí 0 + 0xc4.
- Esses campos ficam na página 0x1144fdb000, a mesma que a proteção da GPU trocou (leitura e sem acesso, por duas threads) 0,039 s antes. É a família da 6j (dados de vértice no lugar do objeto). Duas hipóteses, nenhuma provada: (a) dados da GPU escritos em memória já reaproveitada; (b) objeto liberado e ainda marcado como ativo, por ordem de memória entre threads (`SOTC_FEX_VECTOR_TSO`, `SOTC_FEX_MEMCPY_TSO`, em teste).
- **Próximo diagnóstico:** gravar no relatório de queda a memória em volta de rdi e r14 (hoje só rbx/r15/rbp) e as últimas escritas da GPU nessa página. Não entra durante as rodadas do TSO.
- **TSO nas cópias vetoriais e no memcpy (23/12, 45fa4e8; `SOTC_FEX_VECTOR_TSO=1`, `SOTC_FEX_MEMCPY_TSO=1`, desligadas por padrão): sem custo medível.** 1 rodada de 8 min, mesma configuração de w1/w2, início a 35,9 °C (w1/w2: ~41 °C), máx. 52,3 °C. Nos primeiros 8 min: 28,8 FPS e 258 quadros > 50 ms, contra 28,9 e 257 (w1), 28,9 e 238 (w2). RAM máx. 6527 MB, 4 s acima de 6 GB. 0 quedas, 0 estouros ...ff0, imagem normal em 2 capturas.
- **Rodadas longas com o TSO (23/12, 00:57-10:14): 4 × 45 min completas sem SIGSEGV; a 5ª perdeu o monitoramento.** Início a 39,6-41,5 °C.
  | rodada | medido | RAM média (máx.) MB | s acima de 6 GB | FPS | >50 ms / 5 s | pior ms | máx. °C |
  |---|---|---|---|---|---|---|---|
  | tl1 | 2614 s | 4929 (6644) | 23 | 28,9 | 2,7 | 1068 | 55,1 |
  | tl2 | 2613 s | 4998 (6677) | 23 | 28,9 | 2,7 | 1299 | 52,3 |
  | tl3 | 2625 s | 4936 (6967) | 20 | 29,0 | 2,5 | 1184 | 50,3 |
  | tl4 | 2596 s | 4976 (6813) | 28 | 28,9 | 2,8 | 1195 | 52,5 |
  | tl5 (parcial) | 877 s | 4621 (6305) | 2 | 29,3 | 1,9 | 615 | 53,0 (com lacuna) |
- **tl5:** o PC suspendeu por inatividade das 04:21 às 09:44; log, temperatura e trava de calor pararam. O mesmo processo do jogo seguiu vivo por 6 h 05 min, sem queda, até o force-stop das 10:14; nas capturas de 09:44 a 10:12 estava na tela de título. Não se sabe quanto da demonstração rodou no intervalo: não conta como rodada longa. Próxima vez: manter o PC acordado.
- **Conclusão: a hipótese do TSO segue de pé, sem prova.** 4 rodadas limpas são menos que as 6 × 45 min limpas de 18/12 sem o TSO. 0 linhas "SOTC CALLRET reset" nas 5. O jogo não morreu por memória; o Android fechou o launcher em segundo plano em 3 das 5 (02:01, 03:31, 04:29). Imagem normal em tl2 (35 min) e tl4 (40 min; 22 FPS nesse instante, no deserto).
- **Diagnóstico ampliado (23/12):** o relatório de queda (`crash_last.txt` e log) grava ~1,7 KB a partir de cada registrador que aponta para memória (`SOTC_CRASH_OBJECTS=0` desliga). Com `BB_WRITE_LOG=1`, também as últimas escritas da GPU sobre esses objetos, os WriteData, os pedidos de leitura de volta e os buffers entregues à GPU para escrita (com o hash do programa), e quantos segundos cada anel alcança. Anéis: 2 × 12 MB (antes 1 × 48 MB).
- **Teste com queda provocada** (`SOTC_CRASH_TEST_S=85`): relatório completo; escritas até 31,9 s antes, buffers até pelo menos 6,4 s. A 1ª tentativa (aos 120 s) foi cortada pelo force-stop do script 22 ms depois.
- **Ressalva sobre 18/12:** as 6 × 45 min limpas rodaram com `BB_WRITE_LOG=1`, que muda o ritmo das escritas da GPU; as rodadas w1/w2 e tl1-tl5 (22-23/12) não. A comparação entre elas é menos direta. Custo do registro (1 × 8 min, com TSO, início 41,8 °C): 28,5 FPS e 313 quadros > 50 ms, contra 28,6-29,0 e 218-279 nos primeiros 8 min das 5 rodadas só com TSO; máx. 57,8 °C, RAM máx. 6088 MB, imagem normal em 1 captura. As rodadas de 45 min com os dois ligados foram canceladas antes de o jogo abrir (preparo da v0.80); voltam depois da publicação.
- **Padrões da v0.80 (23/12, pedido da sessão principal):** ligados no código, para valer sem variável nenhuma.
  | padrão novo | antes | desliga / volta |
  |---|---|---|
  | `SOTC_FEX_VECTOR_TSO=1` | 0 | `=0` |
  | `SOTC_FEX_MEMCPY_TSO=1` | 0 | `=0` |
  | `SOTC_RAM_BUDGET_MB=6144` (tira a memória fria, `SOTC_GUEST_COLD_MB`) | 0 | `=0` |
  | `SOTC_RAM_EARLY_MB=1500` | 1400 | `=1400` |
  | `SOTC_RAM_FAST_MB=600` | 600 | `=0` |
  | `BB_NONSPARSE_ARENA_KB=64` (só Adreno) | páginas de 1 MiB | `=0` |
  | `SOTC_STAGING_RING_PACK=1` | 0 | `=0` |
  | `SOTC_STAGING_LARGE_CAP_MB=128` | 256 | `=256` |
- **Conferido no Odin sem variável extra (11:28, 75 s de jogo, 1 captura):** o log mostra os valores acima (TSO 1/1/1, arenas de 64 KiB, orçamento 6144/1500/600, pack 1, teto 128); sem sinal fatal.
- **Diferença para tl1-tl4 que continua:** `SOTC_LOD_LEVEL`. Os testes forçaram 3; o launcher passa 2 no perfil leve com textura Alta (1 com Máxima). Com LOD 2 o orçamento de 6 GB **não foi validado em rodada longa**. Os testes também usaram a resolução salva no Odin, 960x540 com saída 1280x720; o padrão do app é 1280x720 com saída 1920x1080, que gasta mais memória de vídeo.
- **Limite conhecido:** 6 GB é alvo, não teto rígido: em tl1-tl4 o pico foi de 6644 a 6967 MB, com 20-28 s acima em 45 min. O valor é fixo para qualquer aparelho; só foi testado no Odin 3 (12 GB).

### 7k. SIGSEGV ...ff0: estouro da pilha call/return do FEX (22/12/2026)

- **Causa (achada pela sessão principal):** o FEX guarda, por thread, uma pilha de 4 MiB com a previsão dos retornos (registrador x25) e uma página de guarda de cada lado. Chamadas e retornos do jogo nem sempre se casam; o ponteiro anda até bater na guarda. No Linux o próprio FEX trata esse sinal (`HandleSegfault`) e segue; o port não tratava e o jogo fechava. A explicação antiga (tabela L2 de blocos desmapeada; 6w, 6x, 6y) estava errada.
- **Correção (efc5d85):** `ResetCallRetStack` em `guest_cpu.cpp` devolve o ponteiro a base + 1/4 e repete a instrução. `SOTC_CALLRET_RESET=0` desliga. Cada recuperação aparece no log (tag SotC): "SOTC CALLRET reset n (overflow|underflow)".
- **Teste forçado** (`SOTC_CALLRET_TEST=1`, ~1 min cada, 1 rodada): sem a correção fechou na abertura, SEGV_ACCERR em 0x75cc5e9ff0; com ela, 14 estouros recuperados em ~3,5 s, em threads diferentes, e nenhum sinal fatal.
- **Em rodada longa (w1 e w2, 72 min medidos, sem forçar):** nenhuma linha "SOTC CALLRET reset" e nenhum ...ff0. O estouro não aconteceu nessas rodadas; a correção segue provada só pelo teste forçado.
- **Casos atribuídos:** 17/12 22:14, 17/12 23:41 e 22/12 23:10. **Não explica** os SIGSEGV em 0xfffffffffffff8, nulo + 0x10 e ponteiros corrompidos: continuam abertos.
- **À parte (para a área fps):** as JobWorker gastam ~122% de CPU dentro do kernel mesmo sem a varredura (110% em código do jogo).
- **Staging:** os blocos do anel eram usados em rodízio, então nenhum ficava 300 quadros parado para ser liberado. Em teste: `SOTC_STAGING_RING_PACK=1`, `SOTC_STAGING_RING_CAP_MB` e a linha "SOTC STAGING" no log. Além disso, 128 MB fixos no `stream_buffer`.

## 7z. 23/12/2026 — o limite de 6 GB não valia no APK publicado

v0.80 a v0.82 (release): open de `/proc/self/pagemap` dava EACCES e o orçamento se desligava; só o debug o usava. As medições longas anteriores valem para o debug. Corrigido na v0.82.1; ver RELATORIO.md de 23/12.

24/12, v0.82.1 release: usuário jogou 71 min sem fechar (média 5,13 GB, livre mín. 0,49); padrão ~2 h em atividade sem fechar (livre mín. 0,36). Ver RELATORIO.md de 28/12.
