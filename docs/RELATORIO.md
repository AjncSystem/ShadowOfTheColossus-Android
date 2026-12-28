# Relatório de trabalho

Leia antes de começar; atualize a cada passo (regra em `CLAUDE.md`). **Resumo geral de tudo o que foi
feito, decisões e o que falta: [REGISTRO.md](REGISTRO.md).** Relatório anterior de FPS:
`FPS-2026-11-29.md`.

## 28/12/2026 — v0.82.1: usuário jogou 71 min sem fechar (24/12)

- **Partida real do usuário** (24/12, até 10:42; APK release, Média/540p/saída 720p): **71 min, saída normal** (EXIT_SELF), sem LOW_MEMORY no jogo. A v0.82 tinha fechado com ~45 min.
- Memória (memlog do aparelho, 854 amostras de 5 s): RAM+GPU média 5,13 GB, máx. 6,59; 19 amostras (2%) acima de 6 GB; GPU máx. 4,08; livre mín. 0,49 GB.
- Média por 15 min: 4,45 → 5,04 → 5,29 → 5,33 → 5,66 GB (os últimos 11 min). **Ainda sobe**; acompanhar em sessões de 2 h ou mais.
- O Android fechou o processo do launcher (em segundo plano) por falta de memória às 09:54; o jogo seguiu. Margem ainda curta.
- **Sessão anterior (24/12, padrão Alta/720p/1080p, 5h22):** memória variando (jogo em atividade) nas primeiras ~2 h, sem fechar: média de 4,84 a 5,59 GB, estável perto de 5,5 a partir dos 45 min; máx. 6,86; GPU máx. 4,59; livre mín. 0,36 GB. As ~3h20 seguintes foram o menu parado e **não contam** como teste.
- FPS e temperatura da partida: não medidos (a gravação do logcat no PC parou às 05:13, antes de o jogo abrir).

## 23/12/2026 — queda do usuário na v0.82: o limite de RAM estava DESLIGADO no APK publicado

- 19:24, ~45 min de jogo, LOW_MEMORY, RSS 7,2 GB. `memlog`: RSS 6,8 GB com swap 0,03 GB desde os 4 min.
- **Causa:** o APK release roda "não-dumpable": `/proc/self/pagemap` é do root e o open dá EACCES. O log dizia "SOTC RAM: budget off,
  setup failed (pagemap -1, errno 13)". Além disso a memória fria também não rodava. Vale para **v0.80, v0.81 e v0.82**.
- **Erro de método:** todas as rodadas longas foram com o APK debug (`run-as`); o release só foi aberto por ~50 s, sem conferir essa linha.
- **Correção (v0.82.1, versionCode 95):** `PR_SET_DUMPABLE` só durante o open; se falhar, a memória fria assume.
- Conferido no release, no templo/abertura: RSS aos 50 s 5,19 -> 1,21 GB (swap 0,03 -> 0,74), 30 FPS. Publicada em 23/12.
- **Rodada 1 no release, opções do usuário (Média, 540p, 720p), demonstração: 61 min sem fechar**, pele máx. 57 °C. Até os 32 min:
  RAM+GPU média 4,78 GB, máx. 6,39, livre mín. 0,67 GB, 28,7 FPS. O logcat parou de gravar aos 32 min (causa não vista); capturas a
  cada 5 min mostram a mesma sessão até o fim, VRAM 3,1-3,6 GB. Falta: repetição.
- **Rodada 2 no release, opções padrão (Alta, 720p, saída 1080p): ~57 min sem fechar**; o usuário pegou o aparelho e o teste foi
  parado. Pele máx. 57 °C; RAM+GPU média 5,21 GB, máx. 6,57 (24 de 667 amostras acima de 6); GPU máx. 4,29; livre mín. 0,38 GB; 27,9 FPS.
  Às 00:29 o Android matou o processo do launcher (em segundo plano) por falta de memória: a folga ainda é curta.
- **Regra nova:** rodada longa que valida versão é com o APK release, e o log precisa ter "SOTC RAM: budget 6144".

## 23/12/2026 — v0.82 publicada (resolução de saída automática)

- Junta 638c92e; versionCode 94. APK release conferido no Odin com as opções do usuário (720p): 29-30 FPS. Automática conferida
  no APK de teste: detectou e usou 1920x1080. SHA-256 `c61b385251111e03f48ebb672069c6cf82e47ecd482c9147da73c0785e41ef1d`.
- A queda a ~13 FPS entre 30 e 35 s é do carregamento: igual em Automática e 720p (uma rodada de 75 s cada; depois ~29 FPS). Pele a 60-61 °C.
- **Armadilha de teste:** o launcher relê `files/launcher_settings.json`; trocar só o `sotc_launcher.xml` não vale para `output_res`,
  `textures` etc. Trocar os dois. O script do teste da noite foi corrigido (usaria as opções do usuário, não as padrão).
- Pontos escuros na escada do templo: já apareciam na v0.81 com textura Média; causa não investigada.
- Sem rodada longa e sem outro aparelho real.

## 23/12/2026 — área outros: resolução de saída automática (branch, não publicado)

- "Automática — L × A" no launcher e no menu: maior 16:9 que cabe na tela, teto 1440p; padrão só para quem nunca escolheu.
- 13 telas de celulares e tablets simuladas no Odin: 30 FPS em todas as saídas, 1440p com +6% de GPU sobre 720p. Imagem, barras, toque
  e menus conferidos em 20:9, 16:10 e 4:3 com `wm size` (voltou ao original). Tabela e o que falta em `areas/resolucao.md`.
- Odin devolvido com a v0.81, 720p do usuário e saves idênticos.

## 23/12/2026 — v0.81 publicada (troféus, "Sair do jogo", nível de textura no menu)

- Junta 3e4e99d e b2d54fe; versionCode 93. APK release conferido no Odin (~55 s): 30 FPS, menu com "Texturas: Média", saída
  EXIT_SELF de volta ao launcher. Sem rodada longa; memória e quedas como na v0.80.
- Compilada com o daemon do Gradle em FFFFF0FF (conferido) e sem erro novo do processador no Windows.
- **Correção:** o `gradlew --stop` de mais cedo não parou o daemon (faltava `GRADLE_USER_HOME`). Não está provado, então, que
  aquela 1ª compilação sem falha e a da v0.80 de conferência rodaram só nos núcleos bons. A `libmain.so` igual em duas
  compilações separadas continua sendo bom sinal de que a v0.80 está íntegra.

## 23/12/2026 — área outros: textura Média no menu do jogo (branch, não publicado)

- O menu mostrava "Alta" com Média no launcher, e trocar o nível no menu não mudava o mip. Corrigido: quatro níveis, mudando na hora
  (mips 3/2/1 no log), gravados para o launcher. Seis idiomas conferidos no Odin.
- Falta: rodada longa em Máxima. `gradlew --stop` só para o daemon certo com o `GRADLE_USER_HOME` do `build.ps1`. Detalhes em `areas/outros.md`.

## 23/12/2026 — integração dos troféus e "Sair do jogo"; PC de compilação instável

- Branch `claude/area-outros-trofeus-sair` (3e4e99d) junto na principal. Não publicado.
- Odin (APK debug, 1 abertura de 90 s cada, Santuário, 45-90 s): 29,4 FPS com troféus, 29,3 com `SOTC_TROPHIES=0`.
  Cartão, aba e "Sair do jogo" conferidos por captura; saída = EXIT_SELF e volta ao launcher. Odin devolvido à v0.80.
- Falha achada: o menu do jogo mostra "Texturas: Alta" quando o launcher está em Média (não conhece o nível). Com a área outros.
- **PC (i9-13900K):** 8 compilações seguidas falharam com erros aleatórios do clang. Windows: WHEA 19 "Internal parity error"
  nos APIC 41 e 33 (núcleos P 5 e 4), telas azuis em 13-14/12. Sem os processadores lógicos 8-11 passou de primeira.
  **Regra:** `gradlew --stop` e, no PowerShell, `ProcessorAffinity=[IntPtr]([int64]4294963455)` antes de compilar.
- v0.80 recompilada nos núcleos bons: `libmain.so` idêntica byte a byte à publicada. Só `libsotc_prepare.so` difere: a opção
  `SOTC_LTO` era declarada depois do uso, e a primeira configuração saía sem LTO. Ordem corrigida no CMakeLists.

## 23/12/2026 — área outros: troféus e "Sair do jogo" (branch, não publicado)

- Pedido do usuário: conquistas como no SotC-PC e "Sair do jogo" no menu. Feito no branch `claude/area-outros-trofeus-sair`.
- `SOTC_TROPHIES=0` desliga os troféus. Cartão no canto superior direito, a pedido do usuário (no centro, ele não gostou).
- Odin: cartão, aba, troféus mantidos após reabrir, pt/zh/ko/ru, saída por toque e controle com launcher vivo e morto: certos; saves idênticos.
- Corrigido: '�' ao trocar para chinês/coreano dentro do jogo.
- Falta: troféu ganho jogando, som de ouvido, saída durante save real, A/B de FPS e `tools/checagem.sh`. Detalhes em `areas/outros.md`.

## 23/12/2026 — v0.80: integração, checagem e publicação

- Branch da área de memória junto (b403c83), versão 0.80 (versionCode 92), APK debug instalado no Odin.
- Checagem com as opções padrão do app (textura Alta, 720p, saída 1080p), 2 rodadas; nenhuma chegou aos 45 min:
  as duas foram fechadas pela trava de calor (60 °C) aos ~5 min, à tarde. Sem SIGSEGV e sem morte por memória.
  - 1ª: início a ~52 °C; Santuário 26,7 FPS, demonstração 29,0 FPS; RAM (rss+swap+gpu, a cada 5 s) média 4,9 GB, máx. 5,8 GB.
  - 2ª: início a 40 °C; 27,7 FPS, pior quadro 340 ms; RAM média 5,0 GB, máx. 6,3 GB.
- **As opções padrão do app continuam sem rodada longa.** As 4 × 45 min limpas foram com textura Média e 540p.
- Publicada a pedido do usuário ("Publicar agora"), com essa lacuna escrita nas notas e no README. APK release conferido no Odin: abriu, 30 FPS com as opções do usuário.
- Armadilha: `dumpsys thermalservice` traz 2 leituras de skin; a primeira ("Cached") pode estar velha. Usar a última
  linha `Temperature{...mName=skin` (seção "Current temperatures from HAL"). Custou 30 min de espera à toa.

## 22/12/2026 — área memória: meta de 6 GB e SIGSEGV ...ff0 (em validação, não publicado)

- `SOTC_RAM_BUDGET_MB=6144` (desligado por padrão): em 2 × 8 min a frio, máximo 6136/6028 MB e 28,9/29,3 FPS
  (sem orçamento 8393 MB e 29,7), sem quedas (325cf78). O que custava FPS era a contagem de RAM por segundo.
- Rodada longa: 31 min, máximo 6654 MB, 28 s acima do limite, fechou por SIGSEGV ...ff0. **Meta ainda não cumprida.**
- SIGSEGV ...ff0: estouro da pilha call/return do FEX, tratado em efc5d85 (`SOTC_CALLRET_RESET=0` desliga).
  Teste forçado: fecha sem a correção, segue com ela. Outros SIGSEGV continuam abertos.
- 2 × 45 min com as duas correções (bd20371): 1ª até o fim, 29,0 FPS, máximo 6727 MB, 13 s acima; 2ª fechou aos ~28 min
  por SIGSEGV 0xc4 (o mesmo tipo de 16/12), 29,1 FPS, máximo 6473 MB, 6 s acima. Nenhum estouro ...ff0 em 72 min.
  O jogo não morreu por memória; o Android fechou o launcher uma vez (23:36:07). **A meta de 6 GB continua não cumprida.**
- Falta: baixar o pico da GPU (3,5-4,0 GB) e achar a causa do SIGSEGV 0xc4. Detalhes em `MEMORIA-QUEDAS.md`, 7j e 7k.
- 23/12: o SIGSEGV 0xc4 é um objeto do jogo sobrescrito por floats. Em teste: TSO vetorial e memcpy do FEX (45fa4e8),
  sem custo medível em 8 min (28,8 FPS contra 28,9). 4 × 45 min sem SIGSEGV, 28,9-29,0 FPS, RAM máx. 6967 MB; não prova
  (18/12: 6 × 45 min limpas sem ele). A 5ª perdeu o monitoramento: o PC suspendeu das 04:21 às 09:44.
- 23/12: padrões da v0.80 ligados no código (TSO vetorial/memcpy, orçamento de 6 GB, arenas de 64 KiB, staging compacto e teto 128 MB);
  conferidos no Odin sem variável. LOD 2 do launcher e resolução padrão do app não passaram por rodada longa. Lista em `MEMORIA-QUEDAS.md`, 7j.
- 23/12: relatório de queda grava o objeto inteiro e, com `BB_WRITE_LOG=1`, as escritas da GPU sobre ele.

## 17/12/2026 — textura Média (nível 3) e SIGSEGV às 18:32

- Nível 3 (8 min, `SOTC_LOD_LEVEL=3`): grama e pedras certas; o aviso de "grama com lixo" era do PC de outubro (antes do PR #288). Comentário corrigido em `sotc_lod_stats.h`.
- Launcher: opção "Média (mais leve)" (commit 38e565c; perfil leve → nível 3). Teste de 30 min na demonstração com a Média escolhida no launcher: sem queda, 29,3 FPS médio, mínimo 0,30 GB livre, 15 capturas certas. A memória não muda de forma medível frente à Alta.
- Rodada de ~61 min sem queda (13:28–14:29, área de memória): textura Alta, 0.79 (versionCode 90), RB_SAFE e GC2 desligados; não medida (adb caiu às 13:37).
- **Atenção:** às 18:32 o jogo caiu por SIGSEGV (status 11, APP CRASH NATIVE) depois de 895 s, com 0,56 GB livres — numa sessão fora dos scripts (18:17–18:32), com APK que já tinha `SOTC_RB_SAFE` ligado. A correção da v0.79.1 não elimina o SIGSEGV em todos os casos; falta o relatório do crash dessa sessão.

## 17/12/2026 — v0.79.1 (correção do SIGSEGV)

- Juntado o branch `claude/area-memoria-7ba157` (fd822b4). `SOTC_RB_SAFE` ligado por padrão (`=0` desliga): 3×30 min sem SIGSEGV (sem ele: 1/3, 2/3 e 2 numa rodada). GC parte 2 (`SOTC_GC_TILED=1`), detector de carga e coleta por memória livre ficam desligados.
- Checagem (APK debug 0.79.1): parado 28,1 FPS; demonstração 15 min sem queda, 27,2 FPS, 6 quadros > 50 ms, pior 717 ms (volta à tela de título), mínimo 0,21 GB livre; 8 capturas certas.
- Release 11,8 MB, SHA-256 916e7056…97ad2. Falta: queda por memória cheia na troca de área.

## 16/12/2026 — v0.79 (fechamentos em sessão longa)

- Integrado o branch `claude/area-memoria-7ba157` (93fbe0c): guarda do heap BPE ligada, compactação das
  arenas (30%), teto dos temporários grandes (256 MB), relatório de SIGSEGV; teto das arenas desligado.
- Arenas de 1 MiB viraram o padrão no Adreno (antes 2), como na série A.
- Série A (área memória): 3 de 3 rodadas de 30 min na demonstração sem morte por memória; 1 SIGSEGV
  aos 30,5 min (BPE JobWorkerTh, ponteiro nulo). Série B (com teto): piorou, teto desligado.
- Checagem (APK de teste 0.79): parado 28,9 FPS; demonstração 15 min 29,7 FPS, sem queda, 12 quadros
  >50 ms, pior 136 ms, menor memória livre 0,59 GB; capturas certas. Release 11,8 MB com os dois drivers,
  SHA-256 `2a73af12…87ab47`.

## 16/12/2026 — v0.78.10 (launcher)

- Integrado o branch `claude/area-outros-jogar-icone`: botão JOGAR no topo, ícone novo (adaptativo),
  opções do launcher que voltavam ao valor antigo (`d50bf73`). Conferido pela área Outros no app oficial.
- Achado no caminho: um worktree novo não tem `drivers/` (fora do git) e gera APK sem Turnip; o jogo
  cai no driver do sistema e fecha ao abrir ("Failed to create compute pipeline"). Aviso no outros.md.
- App de teste `br.com.ia.sotc.android.lite` (commit 68f6efc, 13/12) removido do Odin a pedido do usuário.
- Release 0.78.10: 11,8 MB com os dois drivers; no Odin, instalado por cima, tela de título a 30 FPS
  por 3 min sem fechar. A `checagem.sh` não chega à demonstração com APK release (sem `run-as`):
  corrigir para medir com o APK de teste. SHA-256 `680f546d…506c3`.
- Reclamações no vídeo do usuário sobre "falta o boot-linked.bin": o launcher o cria no aparelho desde
  a v0.78; nota na release; FAQ no README e mensagem melhor no launcher ficaram para depois.

## 04/12/2026 — retorno ao trabalho: estouro de memória (sessão principal)

- Pedido do usuário: analisar o projeto e resolver o estou de memória.
- **Lidos** (regra do projeto): `docs/RELATORIO.md`, `docs/REGISTRO.md`, `docs/areas/README.md`,
  `docs/areas/memoria.md` e `docs/MEMORIA-QUEDAS.md`.
- **Diagnóstico consolidado:** o jogo não trava por erro próprio — é o *lowmemorykiller* do Android
  matando o processo `:game` com SIGKILL (motivo 3 / LOW_MEMORY) em sessões longas, sobretudo nas
  **trocas de área** e na torre central. O que derruba agora é um **salto de 0,5–0,9 GB da memória
  da GPU em 1 s** durante a troca de área, vindo de **buffers temporários de envio de texturas**
  (`staging-large` de 512 MiB, um por textura grande de 50–70 MB da área nova). A memória da GPU
  **não pode ir para o swap**, então o salto estoura a folga e o sistema mata o jogo.
- **Encaminhado para a área de memória** (regra do `CLAUDE.md`), sessão "Área memória: pico de
  staging na troca de área", branch própria `fix/memoria-staging-pedacos`, com o histórico do que já
  foi descartado e o plano: enviar texturas grandes em pedaços por um buffer temporário pequeno e
  fixo; medir as travadas das proteções suavizadas (`SOTC_GPU_HARD_CAP_MB` + `SOTC_GUEST_COLD_MB`)
  com `tools/stutter_ab.sh`; confirmar 15–25 min na demonstração sem queda.
- **Correção de base:** o worktree da área foi cortado do `origin/main` (`1351c5f`), 8 commits atrás
  do HEAD real (`7b11c1d`). Faltavam o **`tools/odin_lock.sh`** (cadeado do aparelho), o
  `tools/checagem.sh`, o `tools/stutter_ab.sh`, o **teto rígido da GPU**, a **memória fria**, as
  **proteções suavizadas** e o **leitor `MemWatch` com intervalo ajustável** — todos alvos da tarefa.
  Avisada a sessão para `git reset --hard 7b11c1d` antes de escrever código.
- Estado do aparelho: Odin 3 conectado (`4f6cb7c9`), modo de desempenho padrão.

## 03/12/2026 — projeto organizado em áreas

- Pedido do usuário: sessões separadas por assunto, com a sessão principal encaminhando os pedidos e
  depois integrando e publicando.
- Criado `docs/areas/` (README com o fluxo + processamento, fps, resolucao, fsr, memoria, outros),
  cada um com estado, feito, descartado e próximos.
- `CLAUDE.md`: seção "Áreas e fluxo de trabalho".
- `tools/odin_lock.sh` (cadeado do aparelho, no próprio Odin em `/data/local/tmp`, atômico, vale
  entre worktrees; abandonado após 3 h) e `tools/checagem.sh` (FPS parado + captura + demonstração
  com quedas, travadas e memória livre; devolve o `extra_env`).
- Sintaxe conferida; o Odin estava desconectado, então os scripts ainda não rodaram no aparelho.

## 01/12/2026 (noite, fim) — quedas por memória: estado para retomar

Tudo detalhado em `docs/MEMORIA-QUEDAS.md` (seções 6b a 6h). Resumo:
- Importação das arenas (blocos, exata, só leitura): corta memória da GPU, mas quebra a imagem
  (grama, cavalo) ou trava a GPU. Desligada.
- Teto rígido da GPU (`SOTC_GPU_HARD_CAP_MB`) + memória fria (`SOTC_GUEST_COLD_MB`): o jogo durou até
  18 min 36 s (antes 9–14), mas causavam travadas; ajustados, ainda não medidos. **Desligados no
  Odin** por `extra_env`; o usuário confirmou que as travadas sumiram.
- O que derruba agora: salto de 0,5–0,9 GB da GPU em 1 s nas trocas de área, dos buffers temporários
  de envio de texturas (`staging-large 4 (512 MiB)`). Próximo: enviar texturas em pedaços.
- Comparação: o Daedalus AOT v0.2.0 caiu aos ~80 s da demonstração com SIGSEGV (erro 139).

## 01/12/2026 (noite) — documento das quedas por memória

- Teste da hipótese "arenas grandes não devolvem memória" (5 min de demonstração): a limpeza soltou
  1.139 MB e as arenas devolvidas somaram 1.410 MB; 457 de ~500 arenas criadas têm 2 MB. **Falsa.**
- Criado `docs/MEMORIA-QUEDAS.md` com tudo o que sabemos sobre as quedas por memória, o que foi
  descartado e os caminhos que sobram (próximo: medir o pico na troca de área).

## 01/12/2026 (noite) — v0.78.9

- APK de release sem os drivers que sobraram em `drivers/` (`*_patched.so/.zip`, nunca usados; já
  estavam na v0.78.8): `app/build.gradle` copia só os `.zip` para `build/generated/driver_assets`.
  APK 18,2 → **11,6 MB**. (`ignoreAssetsPattern` não funcionou.)
- Release 0.78.9 no Odin: abre a 30,0 FPS (85–90 s), 1,03 GB livres, fachada limpa (captura).
- README da main reescrito com o histórico: releases, FPS, memória (benchmark e tabelas), defeitos de
  imagem, o que foi testado e não ficou. SHA-256 `628f3396…0dad7`.

## 01/12/2026 (tarde) — leitores de memória e a causa das quedas

- **#219 ligada por padrão** (`SOTC_CP_FREE_TASKS=1` no launcher; `=0` em extra_env desliga).
- **Leitor no jogo** (`MemWatch.java`, tag `SotC-Mem`, `files/memlog.txt`): a cada 5 s RSS/swap do
  jogo, memória da GPU (kgsl `gpumem_mapped`), memória livre e swap do aparelho, PSI.
- **Leitor no launcher**: ao voltar, `getHistoricalProcessExitReasons` dá o motivo do fim do
  processo `:game` e mostra uma janela ("O Android fechou o jogo por falta de memória" + última
  linha do leitor). Na 1ª abertura listou 4 mortes anteriores com motivo 3 (LOW_MEMORY).
- O log do jogo não mostra nada porque a morte é SIGKILL do lowmemorykiller (não dá para capturar).
- Depois de uma morte por memória o Odin travou o adb (nem `echo`); o usuário reiniciou.
- **kgsl do jogo** (demonstração, ~5 min): total 4,38 GB (pico 4,87): mapeada 3,03 GB + só GPU 1,35 GB.
- **Rodadas de 15 min na demonstração:**
  | Config | Quedas | Livre mín. | Cache de buffers |
  |---|---|---|---|
  | padrão + #219 (1ª rodada) | 1 (aos 85 s) | 0,17 GB | — |
  | padrão + #219 (com leitores) | 0 | ~0,45 GB | ~2,6 GB |
  | + `ARENA_EVICT_MB=512 IDLE_S=10 STEP_MB=128` | 0 | ~0,53 GB | 2,0–2,76 GB |
  A limpeza agressiva libera (727 MiB em 47 passadas) mas o jogo volta a usar (287 MiB
  religados): o cache fica em ~2,5 GB de dados em uso. Não resolve.
- **Causa de fundo:** os buffers do jogo existem em duas cópias (memória do jogo + arenas da GPU,
  ~2,5 GB). Jogo ~4,5 GB + arenas ~2,5 + imagens ~1,3 + sistema passa dos 11 GB do Odin. A importação
  antiga (`SOTC_ARENA_IMPORT`) não economizava (prendia a memória) e dava pontos. Caminho do
  ROADMAP item 1: ligar o cache de buffers à memória do jogo alocada pela GPU (`sotc_guest_memory`).
- **Reteste da importação (`SOTC_ARENA_IMPORT=1`) medindo a memória livre** (o PSS de 30/11 contava
  as páginas importadas duas vezes: como mmap do processo e como memória da GPU). Aos 55 s: 215 arenas
  importadas, cache próprio 750 MiB (vs 1,18 GB), GPU mapeada 1,05 GB (vs 1,33), RSS 5,76 GB (páginas
  presas), memória livre 2,13 GB (parecida). **Aos ~100 s o jogo caiu sozinho**: `SearchBinaryInfo:
  Unreachable code! Shader binary info not found` — o código de um shader na memória do jogo virou
  lixo. Com a importação a GPU escreve direto nas páginas do jogo: algo escreveu onde não devia (mesma
  família dos pontos coloridos). Suspeita: arenas importadas presas a páginas físicas que o jogo já
  remapeou (só a 1ª página da arena é conferida, `runtime_memory_backing_pointer(arena->cpu_addr)`).
- **Reconferência de todas as páginas** (`SOTC_IMPORT_RECHECK`, ligada com a importação;
  `runtime_memory_region_unchanged` exporta o registro de faixas alteradas do mapa de memória): aos
  25 s achou **1 arena importada remapeada** (guest 0x107ea00000, 2 MiB) — a suspeita existe. Mas aos
  ~35 s o jogo caiu com SIGSEGV em `BPE JobWorkerTh` (endereço 0x8: ponteiro nulo do jogo, a mesma
  assinatura da "queda no carregamento" antiga). A reconferência acha a arena tarde demais (a GPU já
  escreveu) ou há outro caminho de escrita. A importação continua inutilizável.
- **Perfis de memória na demonstração (15 min cada):**
  | Perfil | Quedas | Livre típica | FPS |
  |---|---|---|---|
  | normal (GC 60%, cache 1536 MB) | 1 em 3 rodadas | 0,45–0,6 GB | 29–30 |
  | médio (45%, 1024 MB) | 1 (~13,5 min) | 0,3–0,5 GB | 27–30 |
  | econômico (35%, 512 MB, 15 s, 32 MB) | 0 | 0,6–0,9 GB | 29–30 |
  Texturas iguais nas capturas. **Econômico virou o padrão do perfil normal.** Rodada de confirmação
  sem variáveis: 0,6–1,2 GB livres, 30 FPS, mas **morto aos ~11 min** (LOW_MEMORY; 5 s antes: 0,47
  GB livres). O cache gira (soltou 3,1 GB e religou 2,4 GB) e fica em ~2,8 GB: o teto não segura.
- O "swap is low" do lmkd não é swap cheio: o lmkd estima o swap livre pela RAM livre (taxa de
  compressão); 5 s antes o swap tinha 6,7 GB livres. A causa é RAM.
- Memória do processo por mapeamento (smaps, médio aos 6 min): memória do jogo `bb-guest-memory`
  3,37 GB + 2,35 GB no swap; heap do port 0,39 + 0,53; kgsl 0,44; FEX ~0,1.
- **Conclusão:** perfis ajudam pouco; a folga real só vem de tirar a cópia dos buffers (~2,5–2,8 GB).
- **Espera da GPU no desmapeamento (`SOTC_IMPORT_UNMAP_WAIT`, com `SOTC_ARENA_IMPORT=1`):**
  `Rasterizer::UnmapMemory` agora espera a GPU terminar o trabalho já enfileirado quando o trecho
  toca uma arena importada (o cache guarda as faixas importadas, `ImportedOverlaps`), como o
  `SOTC_VIS_DIRECT` já fazia; e o `place()` com `MAP_FIXED` volta a avisar a GPU (hunk do 42d1636).
  Resultado: **~6 min sem queda e sem pontos** (antes caía em 35–100 s), 32 esperas, 30 FPS,
  memória de vídeo 3,1 GB (vs 4,4). Mas: RAM do jogo **6,0–7,7 GB** (vs ~4,5: a importação prende
  blocos de 64 MB inteiros), memória livre igual (0,63–0,89 GB); e aos ~6 min **device lost**
  (`GetRenderFrame` esperando um quadro), logo depois de várias arenas importadas aposentadas por
  remapeamento. O driver não deixou registro.
  O usuário viu: caiu na **entrada da floresta** (troca de área; trocas de área e a torre central
  são os pontos mais pesados do jogo).
- **Blocos de importação de 2 MB** (`SOTC_PC_MEMORY_CHUNK_MB=2`, 6 min): sem queda, 30 FPS, RAM do
  jogo ~5,7 GB (vs 6–7,7 com 64 MB), memória livre 0,7–1,1 GB — igual ao perfil econômico sem
  importação. Só 234 arenas importadas; 1,64 GB do cache continua com memória própria (arenas maiores
  que o bloco ou cruzando blocos não cabem). Conflito de fundo: importar prende (e traz para a RAM)
  as páginas do jogo, que hoje o Android pode mandar para o swap (2,35 GB delas estavam no swap);
  blocos grandes prendem demais, blocos pequenos importam pouco. **Ganho líquido de memória: nenhum
  medido.**
- PC, trocas de área: `SOTC_IMAGE_DEDICATED` (até 1,8 GB de vídeo presos; já ligado aqui) e
  `SOTC_RELEASE_DEFER` (cada liberação esperava a GPU, 28–63 vezes por quadro; já ligado). A espera
  nova da importação repete esse padrão: se a importação seguir, agrupar a espera por quadro.

## 01/12/2026 — quedas por memória: pista do PC e benchmark da demonstração

- **Pista no port de PC** (`I:\EMULADORES\Playstation 4\SotC-PC`): vazamento de ~60 MB/min (PR #219:
  quadros das corrotinas dos buffers de comando aninhados nunca liberados; 756 → 1706 MiB em 15 min).
  A correção foi desligada na 0.60.6 por suspeita de lixo colorido (`SOTC_CP_FREE_TASKS=1` liga), mas o
  T31 do PC mostrou depois que a causa do lixo eram as leituras quentes (`SOTC_RB_HOT`), com a #219
  entre os descartados — e ela nunca foi religada. O Android herdou o mesmo código, desligado; aqui
  `SOTC_RB_HOT=0` já é o padrão.
- **Benchmark da demonstração** (`tools/attract_bench.sh <min> [env]`), versão Android do
  `sotc_bench_attract.sh` do PC: segura X (via `BB_PAD_FILE`) dos 15 aos 30 s para pular o filme e,
  parado na tela de título, o jogo roda a demonstração (Agro e Wander galopando pelo mapa, mesma
  rota). Calibração: sem X o filme vai até ~100 s. Imprime RSS, swap, memória livre e FPS a cada
  30 s. Rodada de 2 min: cavalo galopando a 30 FPS (captura). Também ficou pronto
  `tools/ride_bench.sh` (volta do PC por `setPlayerPos`, não testado ainda).
- Observação: na demonstração a memória livre do sistema cai para ~560–600 MB e o Android passa
  páginas do jogo para o swap (RSS 4,9 → 2,0 GB, swap 0,7 GB em 4 min).
- **A/B de 15 min na demonstração (uma rodada cada):**
  - Sem a correção: o lowmemorykiller **matou o jogo 2 vezes** (~520 s e ~860 s; "min watermark is
    breached and swap is low", jogo com 4,5 GB RSS + 0,9 GB swap; antes o sistema já tinha matado
    teclado, launcher, gms). O jogo reabria sozinho.
  - Com `SOTC_CP_FREE_TASKS=1`: **nenhuma queda em 15 min**, 29–30 FPS, mas com aperto (68 MB livres
    aos 780 s, swap 0,6 → 0,88 GB). Ajuda, não resolve sozinha.
  - O resto da memória: cache de buffers ~2,7 GB em ~2.500 arenas e memória de vídeo 4,5 GB contra
    orçamento de 3,3 GB (`SOTC VRAM 4508/3345`).
- Queda do Time Attack do PC (T38, página liberada duas vezes) é outra coisa e já está corrigida
  aqui (`SOTC_POOL_OWNER`); a de agora é morte pelo sistema por falta de RAM.

## 01/12/2026 — pendências: grama e modo PS4 Pro

- **Grama do menu no Android:** o launcher só importava fps/texturas/upscaler; o `SOTC_GRASS` era fixo
  em `1 1 1 1 1` e as sombras/esmaecimento nunca viravam cvar. Agora `Settings.java` importa e exporta
  `grass_shadows/distance/height/weed_distance/weed_height/fade/detail`, monta `SOTC_GRASS` e as cvars
  `r_virtualGeometryNumShadowCascades*=3` e `r_virtualGeometryFadeMultiplier` como o launcher do PC.
  O launcher também importa o arquivo do menu antes de abrir o jogo (no autostart o onResume não
  tinha rodado). **Testado no Odin:** com sombras 3, distância 2, esmaecimento 0,75 o ambiente do jogo
  saiu com as cvars e `SOTC_GRASS=2 1 1 1 1`; jogo carregou e ficou a 30 FPS na torre (captura). Voltei
  para o padrão do PS4.
- **Modo PS4 Pro/Extremo removido** do launcher (lista Normal/Personalizado, `SOTC_NEO=0`, migração) e
  escondido no menu do jogo. Captura do launcher conferida.
- Ajuda desatualizada: já estava resolvida.
- **v0.78.8 publicada (Latest)** com `SOTC_MUTEX_SPIN_US=0`, grama e sem modo Pro. APK release testado no Odin: 30,0 FPS (70–80 s). SHA-256 `b355d8ca…afab3`.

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

### 11:00 — `a6bfe63` compilado e instalado, sem variável (`extra_env = SOTC_FPS=1`)
- Carregou de primeira, 20–22 FPS, ~5300 cmds/frame.
- **Fachada não verificada**: esta sessão começou em outro lugar do campo (penhascos, sem o templo
  à vista). Não dá para mover a câmera pelo adb.
- Nas 2 capturas aparece uma faixa escura reta no céu, por cima dos penhascos da direita
  (polígono chapado). Ainda não se sabe se é defeito ou o horizonte do jogo.

### 11:02 — `a6bfe63` revertido (`6b4362b`)
- Usuário: "essa nova quebrou tudo / o céu está todo ferrado". Na sessão sem carência (default novo)
  o jogo começou nos penhascos, com céu bege lavado e uma faixa escura reta sobre os penhascos.
- Revertido para a carência ligada (como antes). Reinstalado: começou no templo, céu nublado normal,
  fachada limpa nesta captura, 22–24 FPS; usuário confirmou o céu normal (a 1ª tentativa travou no carregamento, a 2ª foi).
- **Não está provado que a carência causou o céu**: o teste das 10:51 com `SOTC_FAULT_GRACE=0` por
  variável teve céu normal no templo. Pode ter sido o ponto de início diferente. E a fachada
  também saiu limpa agora com a carência ligada: as manchas são intermitentes.
- Conclusão provisória: a causa da fachada continua em aberto; "recarregar texturas" limpa as manchas.

### 11:10 — FPS: perfil com simpleperf (thread de desenho, cena do templo, ~23 FPS)
Como medir: `adb shell run-as io.github.ajncsystem.sotc simpleperf record -p <pid :game> -e cpu-clock -f 2000 --duration 15 -o /data/data/io.github.ajncsystem.sotc/perf.data`
(no Git Bash, use `MSYS_NO_PATHCONV=1`), depois `simpleperf report --comms shadPS4:GpuDraw --sort dso,symbol`.
- `GpuDraw` ocupa ~61% de um núcleo; os job workers do jogo, 63% das amostras (vários núcleos).
- No `GpuDraw`: kernel ~13%, `memcpy_nt` 8,4% (uploads), `BindTextures` 4,9%,
  **`tlsdesc_resolver_dynamic` 3,4%** (acesso a `thread_local` pelo modelo dinâmico, espalhado:
  `CheckProducer`, `BindResources`, `ImageViewInfo`, ...), `BindBuffers` 2,1%, `EnsureResident` 1,9%.
- Tentativa 1 (11:12), **descartada**: compilar com `-ftls-model=initial-exec`. O Android recusa
  o dlopen ("TLS symbol in dlopened libmain.so using IE access model"); o jogo nem abre. Revertido
  e reinstalado; carrega normal. Alternativas: trocar só os `thread_local` mais quentes
  (`CheckProducer` etc.) por campos da própria classe/thread.

### 11:15 — FPS: o kernel da thread de desenho
- No perfil com pilhas, ~60% do tempo de kernel do `GpuDraw` são chamadas ao sistema, a maior
  parte `pthread_cond_signal` (acordar outra thread) vinda de `BindResources`, `SubmitExecution`.
- O gravador de comandos (`GpuReco`) não gira antes de dormir em aparelhos com ≤8 núcleos
  (`spin 0 us`), então é acordado a cada lote.
- Teste `SOTC_REC_SPIN_US=100` (só variável): 20,2–22,7 FPS, ~5850 cmds/frame. **Sem ganho** em
  relação à base (21–23 FPS).

### 11:20 — FPS: quem satura a CPU são os trabalhadores do jogo, esperando
- Perfil do processo inteiro: os 4 `BPE JobWorkerTh` (código do jogo) ocupam ~88% de um núcleo
  **cada**; `GpuDraw` ~61%, `GpuComm` ~46%. Nenhuma thread do emulador está saturada.
- Mas os trabalhadores passam o tempo **girando enquanto esperam**: 21% em
  `Vulkan::Semaphore::Wait` (gira até 4 ms esperando a GPU, `marker_spin_us = 4000`), 28% em
  `__aarch64_cas2_acq` via `pthread_mutex_trylock` em `mutex_spin` (`runtime_mutex.c`, gira
  20 µs por mutex disputado, `SOTC_MUTEX_SPIN_US`), 17% no kernel.
- `SOTC_WAIT_SPIN_US=200`: espera da GPU cai de 21% para 3% dos trabalhadores; CPU total do
  processo 55,9 → 49,5 s por 10 s (−11%). FPS 21–23,5 (igual/levemente acima da base).
- `+ SOTC_MUTEX_SPIN_US=0`: CPU total 46,3 s por 10 s (−17% em relação à base); trabalhadores de
  ~3,5 para ~2,4 núcleos. FPS ~22,5, **igual**. (1ª tentativa morreu no carregamento com RAM
  10,6/10,9 GB: o travamento conhecido.)
- **Conclusão**: tirar o giro economiza CPU (calor e bateria), mas **não sobe o FPS**. O quadro
  está limitado por espera (o jogo esperando resultados da GPU, os readbacks), não por falta de
  CPU. O próximo alvo de FPS é a latência dessas esperas (por que o jogo espera a GPU todo quadro).

### 12:20–12:36 — economia de CPU como padrão no código (pedido do usuário)
- Versão 1: `marker_spin_us` 4000 → 200 e `SOTC_MUTEX_SPIN_US` padrão 20 → 0. Resultado: 17–18 FPS.
  **Erro meu**: o teste por variável também ligava 200 µs no giro genérico (`SotcWaitSpinUs`, em
  `vk_scheduler`/`Semaphore::Wait`), cujo padrão no código era 0. Não era o mesmo teste.
- Versão 2: `SotcWaitSpinUs` com padrão 200 também. Resultado: 22–23 FPS (igual à base), mas
  **4 de 6 tentativas morreram no carregamento** (o normal é ~1 em 3). Suspeita: o mutex sem giro
  (o giro foi criado contra filas de espera do jogo). Sem prova.
- Versão 3 (fica): giro da GPU 200 µs (`SotcWaitSpinUs` e `marker_spin_us`); **mutex volta a 20 µs**.
  Carregou de primeira, templo com fachada limpa, 18–19 FPS nesta sessão. As medições entre sessões
  variam muito (17–23 FPS na mesma cena), então 1 sessão não decide. Launcher: `extra_env = SOTC_FPS=1`.

### 13:12 — manchas coloridas (arco-íris) na fenda do paredão
- Usuário mostrou, e minha captura confirmou: fragmentos rosa, verde e amarelo na fenda escura do
  paredão de pedra (campo aberto, perto do Agro), com `99585fe` instalado, 26 FPS.
- Nenhum erro no log `SotC-RT`. Parece a família de "cores lixo" do `PLANO.md` (subgrupos de 64 /
  textura não inicializada); ligação com o giro de espera é improvável (só muda tempo de espera), mas
  **não testado**: não dá para voltar a esse ponto do mapa pelo adb.

### 13:25 — manchas arco-íris: pista do projeto do PC
- O usuário já tinha resolvido no PC. No repositório do PC: issues #276/#287 ("rainbow rocks"),
  causa = leituras "quentes" da GPU (`SOTC_RB_HOT`) gravando por cima de memória que o jogo já
  reaproveitou; corrigido com a checagem tardia em `ApplyDownloads` (o port já tem essa checagem
  e `SOTC_RB_HOT=1` por padrão, igual ao PC).
- `SOTC_WAVE64_ABSENT_LANES` (#411, cores aleatórias em 64 lanes) também já está no port.
- Diferença do Android: arenas com memória própria (não esparsas) no Adreno. Pode ser o que faz a
  checagem tardia não pegar tudo aqui.
- Teste 13:31 com `SOTC_RB_HOT=0`: **manchas continuam** (e aparecem também nas árvores do alto dos paredões). Não é o RB_HOT. Launcher voltou a `SOTC_FPS=1`.
- Também visto: o PC tem `SotcStats::mem_epoch.fetch_add` depois das marcas (revisão do FAST_BIND,
  25/11) que o port não tem. Ainda não avaliado.

### 13:40–14:00 — porte da 0.78 do PC
- Revisão do FAST_BIND (`4f4b806` + `37ce10c` do PC) aplicada sem conflito; FAST_BIND continua
  ligado, agora com as correções. Taxa de queda no carregamento: **4/6 chegaram** (1 morreu, 1
  estourou o tempo), igual à de antes. (Uma 1ª rodada com 4 mortes seguidas foi azar.)
- DrawReplay (`28d8079`): aplicado (um trecho à mão em `vk_pipeline_common.h`; o pino
  `SOTC_DRAWREPLAY` não veio, depende do `9b4022f`). **Ligado, quebrou a imagem**: tela quase toda
  escura com polígono chapado, 7–11 FPS. Fica **desligado por padrão** (bit 41 em
  `runtime_disabled_optimizations`); desligado: templo normal, 19–22 FPS.
- Manchas arco-íris com a revisão do FAST_BIND: **ainda não verificadas** (precisa ir à fenda).
- Falta da 0.78: entender por que o DrawReplay quebra no Adreno; `9b4022f` (CpFastPaths, desligado
  no PC); `13ebd0f` (só a parte das threads; a guarda `0x499cc` precisa do tratador de faltas do
  jogo, que o Android não tem).

### 14:05 — manchas continuam com a revisão do FAST_BIND (usuário, na fenda)
- Próximo: bissecção ao vivo pelas chaves de otimização. Launcher com
  `BB_TOGGLE_FILE=/data/data/io.github.ajncsystem.sotc/files/tog` (relido a cada 250 ms; valor
  padrão 1729385005689339904 = bits 39, 41, 59, 60). Com o usuário parado na fenda, eu ligo bits
  (memos de textura 32/128/1024, 33, 34, 45, 56, 63...) pelo `run-as` e tiro captura de cada um.

### 14:09 — jogo caiu cavalgando (sessão do arquivo de chaves, build 7633a26)
- Não foi memória nem falha do jogo: `Vulkan device lost` às 14:09:20, 111 s de jogo, 24,6 FPS.
- `dmesg` (kgsl): `RBBM: GPC error`, ctx 18, `Fault id:2 and GX is ON`. É o mesmo erro do PLANO.md
  (24/11), que as arenas com memória própria tinham resolvido; ele ainda aparece, mais raro.
- `/sys/class/kgsl/kgsl-3d0/pagefaults`: 21 faltas de página da GPU, todas de **leitura** (desde o
  boot do aparelho, não só deste jogo). A GPU lendo endereço não mapeado também explicaria lixo
  colorido nas texturas. A investigar: ligar o log de faltas do kgsl e ver qual endereço.
- Não dá para dizer se a revisão do FAST_BIND de hoje mudou a frequência: precisa de várias sessões
  longas.

### 14:20 — faltas de página da GPU
- `/sys/class/kgsl/kgsl-3d0/pagefault_procs`: as 21 faltas são **todas do jogo** (`ystem.sotc:game`),
  todas de leitura e de tradução (endereço não mapeado). `gpufault_procs`: 3 falhas de GPU do jogo.
- Sessão parada no templo (65 s): nenhuma falta nova. Acontecem no mundo aberto.
- Sem root (`su` não existe): o detalhe da falta só sai no `dmesg`, que é inundado pelo
  servicemanager. Gravador em segundo plano: `dmesg | grep kgsl` + contador a cada 3 s, e logcat
  `SotC-RT`, no scratchpad (`kgsl.log`, `pf_now.txt`, `sotcrt.log`).

### 14:25 — pontos coloridos: pista nos releases do PC
- Gravador de 14:15–14:24: **nenhuma falta de página nova** com os pontos na tela; as manchas não
  vêm da GPU lendo memória inválida (as quedas por device lost são outra coisa).
- Releases do PC: 0.60.4 ("blocos ciano nas pedras": detalhe das texturas trocando com a reserva de
  páginas baixa) e 0.60.6-C1 (lixo colorido depois de carregar sumiu com a correção do alocador,
  PR #288, + `texturePoolReserveSystemMemMiBs=0`).
- No Android a correção do alocador já está (`kPoolFix`), mas a reserva só ia a 0 no modo PS4 Pro
  ou com `SOTC_POOL_RESERVE=0`. **O Android só tem o modo PS4 normal** (usuário), então a reserva
  ficava ligada sempre. Log: "game page pool 0% free".
- Teste 14:28: `SOTC_POOL_RESERVE=0` (reserva 0 confirmada na linha de comando do jogo): **pontos continuam**.

### 14:35 — bissecção ao vivo pelas chaves (usuário parado diante dos pontos)
- Base (máscara padrão): pontos azul/amarelo-verde nas rochas, 24 FPS.
- Bits 0–30 desligados (todas as otimizações básicas): **pontos iguais**, 20 FPS (chaves aplicadas).
- Mais os bits 32–38, 40, 42–46, 56, 58, 61–63 (thread de desenho, memos de textura/binds):
  **pontos iguais**. Nenhuma otimização é a causa. Com o F9 sem efeito, sobra o shader traduzido ou
  os dados que ele lê.
- `SOTC_NAN_GUARD=1` preparado, mas trocado antes de testar por uma pista melhor:
- Pista (relatório antigo da sessão, `Desktop/SotC-Android relatorio.txt`): o driver padrão é o
  nosso Turnip "R3 + baricêntricas (SotC)", que passa os valores por vértice divididos em metades
  de 16 bits (`ir3_nir_lower_fs_barycentric.c`). Foi esse tipo de erro que deixou o mato riscado e
  as pedras facetadas. Teste 14:46: `SOTC_TU_KHR_BARYCENTRIC=0` (volta ao geometry shader),
  16–17 FPS, caminho confirmado pela queda de FPS. Falta ir até os pontos.
- O jogo aceita botões por `BB_PAD_FILE` (arquivo de texto escrito pelo adb): dá para mover o
  personagem sem o usuário.

### 14:57 — pontos coloridos: o release v0.77.1 não tinha (usuário)
- O usuário confirmou que o v0.77.1 publicado (28/11, `6a2b26a`) não tinha os pontos, só as
  quedas: é regressão deste branch. Commits de código desde então: `e598a72` (arenas importadas na
  memória do jogo; `SOTC_PC_MEMORY=1` por padrão), `a8c0576`, `dc138a2`, `5292bbe`, `148e80c`,
  `99585fe`, `1725ea0`.
- Teste 14:55 com `SOTC_TU_KHR_BARYCENTRIC=0`: o adb caiu (offline, cabo reconectado) e o jogo fechou
  antes de conferir. Fica para depois, se preciso.
- Teste 14:57: `SOTC_PC_MEMORY=0` (sem memória do jogo importada, como no v0.77.1), driver padrão:
  carregou de primeira, 23,9 FPS no templo. Falta ir aos pontos.

### 15:05 — CAUSA dos pontos coloridos achada e corrigida
- `SOTC_PC_MEMORY=0`: o usuário jogou ~10 min **sem nenhum ponto colorido**. Mas o jogo foi morto
  pelo Android aos 604 s (sinal 9, falta de memória): sem importar a memória do jogo, as arenas com
  memória própria chegaram a 3,6 GB (o problema que o `e598a72` resolveu).
- Causa: no runtime, `place()` com `MAP_FIXED` por cima de memória do jogo troca o mapeamento
  (`drop_range`) **sem avisar a GPU do desmapeamento** (só manda `HOOK_MAP`). A arena importada
  ficava presa às páginas físicas antigas e a GPU desenhava a malha velha (polígonos coloridos
  fixos). Com arenas copiadas (v0.77.1) não aparecia, porque a cópia era atualizada pelo rastreio de
  páginas. O PC tem o mesmo código, mas lá as arenas não são importadas.
- Correção (`runtime_memory.c`, `place()`): antes do `drop_range`, manda `HOOK_UNMAP` dos trechos
  mapeados que serão substituídos, como o `unmap_locked`. `SOTC_REMAP_UNMAP_HOOK=0` volta ao antigo.
- Teste 15:10 (sem variável): carregou de primeira, importação ativa (111 arenas importadas), o log
  mostra "retired imported arena ... (its pages were remapped)". Começou no campo perto dos
  paredões: capturas limpas, 22–26 FPS. Falta o usuário conferir os lugares onde havia pontos.

### 15:05–15:25 — a correção do MAP_FIXED não serviu (revertida)
- Commit `42d1636` (avisar a GPU do desmapeamento no `MAP_FIXED`): **errado**. Os pontos voltaram nas
  fendas das rochas (captura 15:22) e a fachada do templo ficou manchada; o F9 não limpou. A versão
  refinada (só quando a página física muda) também manchou. Revertido em `ccc841b`. Eu tinha dito
  cedo demais que estava resolvido.
- O que está provado: `SOTC_PC_MEMORY=0` = sem pontos (10 min), mas o Android mata o jogo por memória
  (arenas próprias chegam a 3,6 GB).
- Teste 15:24: `SOTC_ARENA_IMPORT=0` (só as arenas deixam de ser importadas; a memória do jogo
  continua importada para o resto): templo com **fachada limpa**, 0 arenas importadas, 22 FPS,
  VRAM 4,0 GB. Memória a cada 30 s: arenas com memória própria crescem sem parar
  (3,3–3,4 GB em ~1200 arenas aos 565–615 s, VRAM 5,7 GB, MemAvailable caindo a 3 MB); o
  lowmemorykiller matou o jogo aos 615 s ("low on swap and thrashing"). Mesmo resultado do
  `SOTC_PC_MEMORY=0` (604 s).
- **Conclusão**: arenas importadas = pontos coloridos (causa exata ainda desconhecida); arenas com
  memória própria = sem pontos, mas crescem até o Android matar o jogo em ~10 min (no Adreno o
  despejo de blocos frios está desligado, `MaybeEvictCold` retorna cedo). Provavelmente era a
  "queda" do v0.77.1. Dois caminhos: achar o defeito das arenas importadas, ou limitar a memória
  das arenas próprias (despejo/liberação de arenas frias).

### 15:36 — limitar a memória das arenas próprias (despejo no Adreno)
- Causa do crescimento: no Adreno uma arena de memória própria só era liberada quando fundida; o
  despejo de blocos frios (`MaybeEvictCold`) saía cedo (`non_sparse_arenas`), e desmapear só zerava
  a tabela BDA. O jogo mantém o pool de memória mapeado e reaproveita endereços.
- Mudança (`buffer_cache.cpp`): o despejo roda no Adreno (`SOTC_NONSPARSE_EVICT=0` desliga), mede
  `backed_arena_bytes` contra `SOTC_ARENA_EVICT_MB` (1536 por padrão), e no fim do despejo cada
  arena própria sem nenhuma faixa residente é aposentada (memória liberada por
  `ReleaseRetiredArenas` depois que a GPU passa). O despejo do PC continua: lê de volta, compara com
  a memória do jogo, só solta o que bate; a próxima leitura sobe da memória do jogo.
- Teste em andamento (`SOTC_ARENA_IMPORT=0`): carregou de primeira; captura do campo limpa, 22 FPS.
  Monitor a cada 30 s: arenas entre 2,0 e 2,7 GB (antes 3,4), dezenas de arenas
  aposentadas, mas o lowmemorykiller matou o jogo aos 574 s ("low on swap and thrashing"). O despejo
  não acompanha o ritmo cavalgando.
- Teste 15:48: `SOTC_ARENA_EVICT_MB=1024 SOTC_ARENA_EVICT_IDLE_S=10 SOTC_ARENA_EVICT_STEP_MB=128`
  (mais `SOTC_ARENA_IMPORT=0`): arenas entre 2,0 e 2,8 GB (~3000 arenas), o lowmemorykiller
  matou o jogo aos **764 s** (antes 574 s; sem despejo 615 s). Melhor, mas não resolve: o despejo
  ainda mantém bem mais que o limite (faixas escritas pela GPU, faixas maiores que o passo, arenas
  com alguma faixa residente não são aposentadas).
- Esses valores viraram o padrão no Adreno (no código, ainda sobrescrevíveis pelas variáveis).
  Launcher: `SOTC_FPS=1 SOTC_ARENA_IMPORT=0 BB_TOGGLE_FILE=...`.

### 16:00 — meta nova: caber num celular de 8 GB (pedido do usuário)
- Retrato 1 min depois de entrar no jogo (`dumpsys meminfo`, `SOTC_ARENA_IMPORT=0`): PSS 7,95 GB +
  0,84 GB de swap. Vulkan ("GL mtrack") 3,3 GB + 0,66 GB "Gfx dev"; memória do jogo tocada
  ("Other mmap") 2,7 GB; heap nativo 0,34 GB (+0,74 em swap).
- O orçamento de vídeo era 7,3–7,6 GB: o Adreno é integrado e o Turnip informa a maior parte da RAM
  como heap da GPU; o piso "heap próprio" fazia disso o orçamento.
- Mudança (`vk_instance.cpp`): no Android, orçamento = 30% da RAM do aparelho, mínimo 2 GB
  (`SOTC_VRAM_BUDGET_MB` à mão). Neste aparelho: **3345 MB**. Confirmado no log.
- Mas as texturas são só ~0,85 GB; o resto do Vulkan são buffers (arenas próprias ~2,3 GB em blocos
  VMA, cópias). O coletor de texturas não mexe neles.
- Sessão 16:07–16:28 monitorada (`mem4.log`): **passou de 20 min sem cair** (antes 10–13 min).
  PSS 7,6–8,1 GB + ~0,8 GB de swap; MemAvailable 0,43–0,8 GB; VMA 2,1–2,4 GB; texturas 0,57–0,89
  GB. Ainda longe de um celular de 8 GB (o app teria ~5–5,5 GB).
- Leitura: sem a importação, as arenas duplicam a memória do jogo (2,7 GB + 2,3 GB). Para 8 GB, a
  importação das arenas (sem duplicar) é o caminho de verdade; os pontos coloridos dela precisam
  ser resolvidos.

### 16:35 — o jogo fechou de novo (16:32); limites de RAM apertados
- 16:32:40 o lowmemorykiller matou outros apps (teclado, Shizuku) e, 2 s depois, o jogo: falta de
  memória. Overlay do usuário: RAM 10,4/10,9 GB.
- Teste por variável (`SOTC_ARENA_EVICT_MB=512 SOTC_STAGING_LARGE_KEEP_MB=64 SOTC_STAGING_KEEP_MB=0
  SOTC_VRAM_BUDGET_MB=2500`): VMA 2,3 → 1,65 GB; MemAvailable 0,6–0,8 → 1,25 GB; overlay 9,8/10,9 GB;
  imagem normal, 24 FPS. A memória do jogo ("Other mmap") ficou em ~3,2 GB e as texturas em ~0,85 GB
  (o coletor não libera nada: "GC freed 0").
- Viraram padrão no Android (código): arenas 512 MiB, staging grande ocioso 64 MiB (era 768 com
  ≥12 GB), reserva de staging ocioso 0 (era 128). Orçamento de vídeo continua 30% da RAM.
- Teste 16:45 sem variáveis: MemAvailable 1,13 GB, VMA 1,74 GB. Sessão longa monitorada (`mem5.log`):
  **morreu às 16:59 (~17 min)**. VMA subiu de 1,64 para 2,04 GB mesmo com limite de 512 MiB (o
  despejo não acompanha); swap do jogo 0,85 → 1,33 GB; MemAvailable caiu a 58 MB antes de morrer.
  Apertar limites só adia. Conclusão: sem acabar com a cópia (arenas importadas), não cabe.

### 17:00 — importação das arenas com limpeza de cache (`SOTC_IMPORT_FLUSH`)
- Hipótese: o patch do Turnip importa a memória do jogo pedindo `KGSL_MEMFLAGS_IOCOHERENT`, mas
  marca o bo como `cached_non_coherent`; sem coerência, a GPU leria vértices velhos da RAM.
- Mudança (`buffer_cache.cpp`): `dc cvac` nos trechos que a CPU escreveu antes do uso pela GPU
  (`SynchronizeMemory`) e na criação da arena importada; `dc civac` antes de a CPU ler o que a GPU
  escreveu (`ApplyDownloads`). `SOTC_IMPORT_FLUSH=0` desliga.
- Teste sem variável (importação ligada): 1ª rodada 4/4 mortes no carregamento (SIGSEGV
  `BPE JobWorkerTh` 0xff..f8, a queda conhecida); 2ª rodada carregou de primeira. Templo com
  **fachada limpa**, 405 arenas importadas, 18–20 FPS. Pontos: falta o usuário conferir.
- **Memória não melhorou**: PSS 8,5 GB + 0,6 swap; "Other mmap" 4,25 GB (RSS 6,7 GB). A importação
  prende na RAM os pedaços de 128 MiB da memória do jogo (para a GPU ler), em vez de copiar: troca a
  cópia por memória presa.

### 17:10 — importação das arenas desligada por padrão
- Com a limpeza de cache, o usuário viu **os pontos de volta**: a hipótese de coerência estava errada;
  mudança descartada (não commitada).
- Decisão: `SOTC_ARENA_IMPORT` passa a ser **desligado por padrão** (`=1` liga). Ela causa os pontos
  e a fachada manchada e não economiza memória (prende os pedaços da memória do jogo).
- Teste sem variável: 0 arenas importadas, templo com fachada limpa, 24 FPS; PSS 8,55 GB + 0,7 GB
  de swap, "Other mmap" 3,8 GB, MemAvailable 0,88 GB, overlay 10,0/10,9 GB. A memória continua alta.

### 17:15 — `SOTC_PC_MEMORY=0` (sem nenhuma importação) com os limites novos
- PSS 8,47 GB + 0,81 GB de swap, "Other mmap" 3,5 GB, Vulkan 3,1 GB, MemAvailable 1,0 GB, 22,5 FPS.
  Praticamente igual ao padrão (8,55 GB): a importação das texturas não é o que pesa. Launcher
  voltou ao padrão.
- Onde está a memória, sem gordura óbvia: memória do jogo ~3,5 GB (fixa, do jogo), Vulkan ~3,1 GB
  (buffers ~1,7 GB + texturas ~0,85 GB + ~0,5 GB não contabilizado), heap nativo ~0,5 GB.
  Para caber em 8 GB, o que resta é reduzir conteúdo: nível das texturas, buffers de grama,
  resolução interna.

### 17:20 — "modo leve": nível das texturas não muda a memória
- Mesmo ponto do templo, ~60 s: texturas "Máxima" 8,55 GB; "Alta" 8,53 GB (+0,78 swap); "Desligada"
  8,43 GB (+0,85 swap). Imagens no Vulkan ~0,88–0,91 GB nos três. Diferença desprezível; launcher
  voltou a "max".
- Conclusão desta rodada: a memória é dominada pela memória do próprio jogo (~3,5 GB) e pelo Vulkan
  (~3,1 GB, dos quais ~1,7 GB buffers). Nem importação, nem orçamento, nem nível de textura chegam
  aos 8 GB. Próximos candidatos: tamanho dos blocos VMA / buffers de grama / resolução interna, e
  medir quanto da memória do jogo está realmente em uso.

### 30/11 — interface no jogo: alça, barra de desempenho e controles na tela
- Alça da gaveta (aba à esquerda) bem transparente (fundo alfa 45, barras claras alfa 80); o painel
  da gaveta agora fica preso no topo (as opções leem de cima para baixo).
- Barra de desempenho: a hora do relógio saiu; entrou `JOGO h:mm:ss` (tempo da sessão) e a versão do
  port (`v0.77`, de `SOTC_PORT_VERSION`).
- Controles na tela (`Touch` em `bbport_overlay.cpp`): dois analógicos, direcional, △○✕□, L1/L2/R1/R2,
  L3/R3, Options e Touchpad. O runtime soma o estado ao controle (`bbgpu_touch_pad` em
  `runtime_pad.c`). Somem quando o controle físico está em uso (conectado e com entrada nos últimos
  30 s; `bbgpu_physical_pad`) e voltam com um toque na tela ou se ele sair.
- Gaveta: "Controles na tela" (Automático / Sempre / Desligados) e "Posição dos controles → Editar"
  (arrastar; Salvar / Padrão / Cancelar). Salvo em `touch_controls.txt`, ao lado de
  `launcher_settings.json`.
- Teste no aparelho (19:10–19:14, APK novo): a 1ª abertura caiu no carregamento (SIGABRT em
  `sndx_out_thread`, o launcher reabriu; não é desta mudança). Capturas: barra com `JOGO 0:01:37 | v0.77`;
  alça quase invisível; controles desenhados; arrasto no analógico esquerdo fez o personagem andar;
  gaveta abre do topo com as linhas novas; editor arrasta, "Padrão" volta, "Salvar" grava o arquivo.
- Sumir com o controle físico em uso (modo Automático): **confirmado pelo usuário** no aparelho.

### 19:25 — memória por mapeamento (`/proc/<pid>/smaps`, templo, ~60 s)
- `memfd:bb-guest-memory` (memória do jogo): **2,4 GB na RAM + 4,0 GB no swap** = 6,4 GB.
  `kgsl-3d0` 0,33 GB; heap nativo (scudo) 0,24 GB + 0,87 GB de swap; JIT do FEX ~0,08 GB.
- A área do jogo é 5056 MiB de memória direta (o tamanho do PS4; `BB_DMEM_MB` não está definido) +
  1024 MiB flexível = ~6 GB, e o jogo a usa quase inteira. O runtime já devolve páginas liberadas
  (`direct_release` faz `PUNCH_HOLE`). Não há vazamento: é o uso real do jogo.
- Aparelho: 11,4 GB de RAM + 10 GB de swap (zram). O Android mata o jogo quando o swap acaba.
- **Conclusão**: o jogo precisa de ~6 GB próprios (como no PS4, que tem 8 GB no total) + ~3 GB da
  GPU. Num celular de 8 GB isso só cabe se o zram comprimir boa parte da memória do jogo; não há
  como cortar a memória do jogo sem arriscar quebrá-lo. Os cortes possíveis do lado do emulador
  (arenas, staging, orçamento) já foram feitos.

### 19:40 — FPS rumo a 30: medições
- `SOTC_GPU_TIMES=1` (templo, 720p): GPU ~56 ms de trabalho por quadro (span 72 ms com as esperas) =
  limitado pela GPU (~18–20 FPS). Por passada: G-buffer 1280x720 c7 19,7 ms; fora de passada
  (compute) 15,5; pré-passada de profundidade 12,3; sombra 1024² 4,8. Shader mais caro: grama/terreno
  `0x972ea312` ~10 ms (853 draws indiretos). Para 30 FPS é preciso tirar ~40% da GPU.
- FPS médio (≥40 s): 720p 19,8; 540p 19,7 (**resolução não muda nada**: é geometria, não pixels);
  540p + `SOTC_GRASS=0.5` 24,4. Depois, 720p + grama 0,5: 22,4; 720p + grama 0,3: 22,0.
- As partidas não começam sempre no mesmo lugar (templo x campo), então o FPS entre sessões varia
  ±2–3 FPS: os ganhos de grama ficam dentro do ruído. Comparações confiáveis precisam do mesmo
  ponto (ou do tempo por passada do `SOTC_GPU_TIMES`).
- Launcher voltou ao padrão (sem `SOTC_GRASS`; `render_res` 1280x720).

### 20:10 — FPS: detalhe por shader e `SOTC_VIS_DIRECT`
- Num campo aberto (onde o jogo passou a começar, pelo autosave), o custo da pré-passada e do
  G-buffer está espalhado por dezenas de shaders (o mais caro ~2,5 ms): não há um alvo único.
- A GPU fica ~17 ms por quadro ociosa (10,3 ms entre envios, 6,4 ms dentro dos buffers); antes do
  compute `0xfcd79fd1` são ~5 ms de espera.
- `SOTC_VIS_DIRECT=1` (bitmaps de visibilidade direto na memória do jogo): com o medidor o quadro da
  GPU caiu de ~75 para ~64 ms, mas em A/B de 2 min sem o medidor, alternado, **não ganha FPS**:
  ligado 24,0 / 24,6; desligado 25,5 / 23,2. Fica desligado.
- Base atual nesse campo: ~24 FPS (janelas de 2 min). O ruído entre sessões é de ±1–2 FPS; testes
  de 30 s não servem.

### 20:20 — a espera da GPU: a thread de desenho está ~80% ocupada
- `SOTC_DRAW_SPLIT=1` (campo, ~24 FPS, ~42 ms por quadro), por quadro: thread de desenho ociosa só
  ~8,5 ms; operações ~33 ms (draw 5,8, indirect 14,4, dispatch 11,6, func 0,5, comandos 0,9), das
  quais **binds 19,1 ms** (buffers 9,4 — `ObtainBuffer` 5,6 —, texturas 7,1 — view 2,5, desc 1,4,
  find 1,0). Upload de textura 0. O jogo espera leituras da GPU ~26 ms por quadro.
- Leitura: a GPU fica parada entre envios porque a thread de desenho grava devagar; a thread de
  desenho é o limite, junto com a GPU (~56 ms de trabalho quando medida com timestamps). Para 30 FPS
  (33 ms) a thread de desenho teria de cair uns 8–10 ms.
- Alvos: (1) binds de buffer (`ObtainBuffer` 5,6 ms); (2) DrawReplay (bit 41, portado da 0.78, quebra
  a imagem no Adreno; no PC tirou 1,2 ms/quadro); (3) views de textura (2,5 ms).

### 20:40 — perfil da thread de desenho (simpleperf com pilhas, 8 s, campo)
- Inclusivo: `BindResources` 50%, `ExecuteBackOp` 37%, `DrawIndirect` 34%, `BindBuffers` 26%,
  `DispatchDirect` 21%, **`ObtainBuffer` 19,5%**, `BindTextures` 17%.
- Dentro do `ObtainBuffer`: `SynchronizeMemory` 9,2%, dos quais **`mprotect` 6,1%** (reproteger as
  páginas do jogo depois de cada envio; o `PageManager` já junta páginas vizinhas numa chamada);
  `AddGpuModified` 5,1%; `EnsureResident` 1,6%.
- Fora dele: `pthread_cond_signal` 7,9% (acordar o gravador), `memcpy` 7,1% (cópias de dados de
  shader por operação, o que o DrawReplay evita), `tlsdesc_resolver_dynamic` 3,6%, kernel 10,8%.
- Nenhum item sozinho passa de ~8%: para tirar 8–10 ms (25–30%) da thread de desenho seriam
  precisas várias mudanças somadas. As mais diretas: DrawReplay funcionando no Adreno (memcpy e
  chaves), menos acordadas do gravador (cond_signal), e menos `mprotect` por envio.

### 20:45 — DrawReplay consertado no Adreno
- Ligado **ao vivo** (bit 41 pelo `BB_TOGGLE_FILE`), com e sem `SOTC_DRAWREPLAY_VERIFY=1`: imagem
  correta (verificação: 1.048.576 checagens, 0 diferenças). Só quebrava ligado **desde o boot**.
- Causa: "mudou?" era decidido na captura (`CaptureBackOp`), contra a última operação **capturada**
  com o shader; a chave do rasterizador compara com a última **executada** na thread de desenho. Uma
  operação capturada e executada fora dela (no boot) deixava as duas referências diferentes: um
  desenho com dados novos mantinha a geração e reaproveitava descritores velhos (tela escura).
- Correção (`liverpool.cpp`, `ExecuteBackOp`): "mudou?" decidido na thread de desenho, comparando o
  buffer plano e os user data com o que esse runtime executou por último (`cap_ud` do slot 1). Ainda
  sem cópia (troca + comparação). Bit 41 volta a ligado por padrão (`runtime_memory.c`).
- Teste desde o boot, sem variável: campo com imagem correta, 20–25 FPS.
- A/B entre sessões (2 min): ligado 24,0 / 21,2, desligado 22,9 / 23,9 — dentro do ruído.
- A/B **na mesma sessão** (bit 41 ao vivo, `SOTC_DRAW_SPLIT=1`, 20 s cada, 2 vezes): ligado tira
  ~1 ms da thread de desenho (indiretos 15,1–15,7 → 14,4–14,8 ms; binds 20,8–21,6 → 20,4–20,5 ms) e
  dá ~+0,5 FPS (19,6–20,9 → 20,8–21,3). Pequeno e consistente, como no PC (1,2 ms). Fica ligado.

### 21:10 — `mprotect` nos envios de buffer: sem ganho
- O "hot pages" da máscara (bit 32768) não tem código neste port; o mecanismo equivalente é a
  carência de faltas (`FaultGrace`, região `region_manager.h`): página com 2 faltas em 1–2 ms fica
  sem proteção por 1–2 ms, até 32 páginas por janela.
- Teste (2 sessões, `SOTC_DRAW_SPLIT=1` + simpleperf na thread de desenho): padrão = 31 marcas,
  `mprotect` 3,5%, `ObtainBuffer` 12,5%, binds 21,7 ms, ~20,4 FPS; `SOTC_FAULT_GRACE_US=50000
  SOTC_FAULT_GRACE_PAGES=512` = 1725 marcas, `mprotect` 3,7%, `ObtainBuffer` 14,4%, binds 21,7 ms,
  ~20,5 FPS. **Sem ganho**: o `mprotect` restante vem de outro caminho (proteções de leitura /
  páginas escritas pela GPU), e pesa só ~1 ms. Abandonado; launcher voltou ao padrão.

### 21:30 — menos despertares do gravador: ~+3 FPS
- `pthread_cond_signal` (~8,7% da thread de desenho) vem do `PublishAll` do gravador: com ≤8 núcleos
  o gravador não gira (`spin 0`) e dorme quando esvazia a fila; cada lote de 32 comandos (~200 por
  quadro) virava um `notify_one`.
- Mudança (`vk_recorder.cpp`): `SOTC_REC_WAKE_EVERY=N` acorda o gravador só a cada N lotes publicados
  (o `Kick`, nos envios, sempre acorda; o timeout de 2 ms cobre o resto). Padrão **8 com ≤8 núcleos**,
  1 acima.
- Medido (mesmo campo, `SOTC_DRAW_SPLIT=1`): N=1 binds 20,9–21,9 ms, ~20,5 FPS, `cond_signal` 8,7%;
  N=8 (2 sessões) draw 5,3–5,5 / indiretos 12,5–12,9 / dispatch 10,3–11,2 / binds 18,7–19,0 ms,
  21,6–23,6 FPS, `cond_signal` 2,9%; N=4 parecido; N=32 **pior** (19–20 FPS, binds 22–24 ms: o gravador
  atrasa e a thread de desenho espera por ele).
- Padrão sem variável, 2 min: **23,7 FPS de média** (antes ~20,5 no mesmo lugar); imagem correta.

### 21:50 — despertares do processador de comandos: menos syscalls, FPS igual
- Perfil novo (com o gravador acordando menos): `memcpy` 6,2%, `BindTextures` 5,6%, `tlsdesc` 4,0%,
  `memcmp` 3,1% (a comparação do DrawReplay), `syscall` 9% — metade `pthread_cond_broadcast` do
  `BackLoop` (a thread de desenho acordava o processador de comandos depois de **cada** operação
  enquanto ele esperava fila cheia ou dreno).
- Mudança (`liverpool.cpp/.h`): o processador de comandos grava `drain_target` (o ponto da fila de
  que precisa; na fila cheia, uma folga de 1/8 da fila, `SOTC_BACK_WAKE_SLACK`) e a thread de desenho
  só acorda quando chega lá. O timeout de 1 ms continua.
- Medido: `cond_broadcast` 6,7% → 2,6%, `syscall` 11,2% → 7,1%; FPS 21,7–23,2 → 22,9–23,8; mas a
  média de 2 min sem variável deu 23,5 (antes 23,7): **sem ganho de FPS mensurável**. Mantida (tira
  syscalls, sem custo). O overlay mostra a GPU em ~80%: o limite pode ter voltado a ser a GPU.

### 22:15 — GPU com o código novo e grama em A/B confiável
- `SOTC_GPU_TIMES=1` + `SOTC_DRAW_SPLIT=1`: GPU ~50 ms de trabalho por quadro com os carimbos
  (span 66–67 ms; G-buffer 16,6–17,7, compute 14,7–15,2, pré-passada 10,3–10,7, sombra 4,8–5,1); a
  thread de desenho agora tem ~13 ms ociosa por quadro (antes ~8,5). FPS ~23.
- Grama em A/B de 2 min alternado (sem variável x `SOTC_GRASS=0.5`): 25,3 / 21,8 x 24,0 / 22,4.
  **Sem ganho**, e a mesma configuração variou 3,5 FPS entre rodadas (aquecimento do aparelho?).
- O overlay mostra a GPU em ~78–80%, não 100%: nem a GPU nem a thread de desenho estão saturadas. O
  que limita é a serialização CPU↔GPU: o jogo espera os resultados da GPU (~26 ms de espera de
  leituras por quadro no `DRAW_SPLIT`) e a GPU espera os comandos. Para 30 FPS é preciso quebrar
  essa espera (readbacks), não cortar trabalho.

### 22:30 — readbacks: metade das esperas é por dado já pronto
- `SOTC_DRAW_SPLIT=1`: espera de leituras ~26 ms por quadro [fila 2,3, envio 4,7, GPU 38,9 (várias
  threads ao mesmo tempo), finalização 2,9].
- `SOTC_RB_AGE=1` (janelas de 5 s): "dado pronto" ~1.650–1.890 leituras com ~1,9–2,2 s de espera
  somada; "ainda sendo escrito" ~900–1.060 com ~2,5–3,1 s. Metade espera um dado que a GPU já tinha
  escrito: a cópia entra no fim da fila do quadro.
- `SOTC_RB_AHEAD` (cópia num lote próprio quando a escrita já foi enviada) vem ligado só em
  NVIDIA/AMD; no Adreno estava desligado ("ahead 0").
- A/B de 2 min alternado: `SOTC_RB_AHEAD=1` 21,3 / 25,0 FPS (18–30 leituras "ahead" por janela de
  5 s); `=0` 22,4 / 22,7. **Inconclusivo**: o caminho quase não é usado (~25 de ~1.850 leituras de
  dado pronto por janela). A maioria dos dados "prontos" foi escrita pelo lote **ainda não enviado**
  (`written_by_current`), onde o ahead não se aplica: a GPU nem começou. Imagem correta. Fica como
  estava (desligado no Adreno).

### 22:50 — envio periódico (`SOTC_FLUSH_EVERY`)
- O padrão do código só liga o envio periódico (a cada 256 comandos) em NVIDIA/AMD, mas o launcher
  do Android sempre passa `SOTC_FLUSH_US=250` (`Settings.java:301`), o que o liga com 256: já estava
  ativo.
- A/B 2 min: `=256` 21,9 / 23,1 FPS; `=0` **16,2 / 16,7**. Pesa muito (~−7 FPS sem ele).
- Lotes menores, A/B 2 min alternado (2 rodadas): 256 = 22,0 / 20,8; 128 = 23,7 / 23,8; **64 = 24,3 /
  23,8** (~+2,5 FPS sobre 256). 32 x 64: 32 = 25,4 / 22,0 (instável), 64 = 23,8 / 23,4.
- Mudança (`vk_rasterizer.cpp`): com `SOTC_FLUSH_US` (o launcher sempre passa), o Adreno (Qualcomm
  0x5143) usa lotes de **64** em vez de 256. `SOTC_FLUSH_EVERY=N` continua mandando.
- Padrão sem variável, 2 min: **25,5 FPS de média**, imagem correta (1ª tentativa morreu no
  carregamento, a queda conhecida; a 2ª carregou).

### 23:20 — depois do envio a cada 64: o jogo espera a GPU
- `SOTC_DRAW_SPLIT=1` + `SOTC_RB_AGE=1` (sessão a ~19–20 FPS): thread de desenho **~20 ms ociosa**
  por quadro (ops: draw 5,6, indiretos 10,6, dispatch 13,0, binds 18,9); esperas de leitura 31,3 ms
  [GPU 63,2 somados entre threads]. "Dado pronto" ~2.030 leituras / ~2,3 s; "sendo escrito" ~950 /
  ~4,1 s por janela de 5 s.
- Com envios a cada 64 comandos, a escrita já foi enviada quando o jogo lê: `SOTC_RB_AHEAD` voltaria
  a fazer sentido. A/B de 2 min: ligado 23,2 / 23,8 (12–22 leituras ahead por janela), desligado
  23,9 / 21,5. **Continua quase sem uso e sem ganho**: a condição do ahead (escrita já enviada, sem
  binds pendentes, fila de cull livre) raramente vale. Fica desligado.
- Nota: o padrão (envio a cada 64) deu 23,9 e 21,5 aqui contra 25,5 antes: o ruído entre sessões
  (aquecimento) é de ±2 FPS mesmo em 2 min.

### 23:35 — fila própria para as cópias de leitura: bloqueado pelo driver
- Ideia: mandar as cópias que o jogo espera por uma segunda fila da GPU, sem esperar o resto do
  quadro. A fila extra que existe no código (`SOTC_CULL_QUEUE`) só é compilada em x86.
- Log novo (`vk_instance.cpp`): **"GPU: graphics queue family 0 has 1 queue(s), 2 families"**. O
  Turnip só oferece uma fila gráfica (a outra família é a de memória esparsa). Uma segunda fila
  exigiria mudar o nosso Turnip (o KGSL tem contextos com prioridade), e mesmo assim o Adreno roda
  um anel por vez com preempção: ganho incerto.
- Estado do FPS: ~23–25,5 (ruído de ±2 entre sessões); limite = o jogo esperando resultados da GPU.

### 23:40–00:05 — segunda fila no Turnip para as cópias de leitura
- Driver (`patches/turnip/sotc_second_queue.py`, novo): a família gráfica anuncia **2 filas**, cada
  uma com o seu contexto KGSL (a opção `emulate_second_queue` do Mesa só criava um apelido da
  primeira); a fila de índice 1 é criada com prioridade KGSL 1 (`TU_SOTC_Q1_PRIO`). Compilado no WSL
  (`ninja -C build-android-aarch64`; o `meson install` falha por um problema do Python, desnecessário)
  e empacotado como `drivers/Turnip_R3_barycentric_SotC.zip` **v3** (o v2 guardado no scratchpad).
- Teste só do driver (o emulador ainda com 1 fila): templo com imagem correta, 20,9 FPS (templo é
  mais pesado que o campo); log: "graphics queue family 0 has 2 queue(s)".
- Emulador (`SOTC_RB_QUEUE2=1`): a instância reserva a fila extra (mesmo caminho do
  `cull_queue_index`); o escalonador ganhou `BeginSecondQueue`/`SubmitSecondQueueAndWait` (espera o
  semáforo do quadro no tick da escrita, que já passou); `BeginAsyncReadback` manda pela fila 2, e
  aplica na hora, as leituras cujas páginas foram escritas por lotes já terminados (`write_ticks`
  agora mantido também com essa chave). 1ª versão morreu: `FreeDeferred` exige área "reservada"
  (`Request(..., true)`); corrigido.
- Com a correção: ~2.150 leituras por janela de 5 s pela fila 2 (contador "ahead"), imagem correta,
  26,3–26,6 FPS no fim da sessão.
- A/B de 2 min alternado (janela ≥60 s): desligada 23,9 / 21,9; **ligada 25,4 / 23,1** (+1,2 a +1,5
  FPS nas duas rodadas). Fica **ligada por padrão** (`SOTC_RB_QUEUE2=0` desliga; sem a 2ª fila no
  driver, volta sozinho ao caminho antigo).
- Padrão sem variável, 2 min: **25,3 FPS** de média, ~2.380 leituras por janela pela fila 2,
  imagem correta. O driver v3 precisa ir junto no APK (`drivers/` está no `.gitignore`; como gerar
  em `patches/turnip/README.md`).

### 00:20 — depois da fila 2
- `SOTC_DRAW_SPLIT=1` + `SOTC_RB_AGE=1`: "dado pronto" **6–8 leituras por janela** (eram ~2.000):
  a fila 2 tirou essa espera. Espera total de leituras 9,8 ms por quadro (antes 26–31). "Ainda
  sendo escrito" ~1.050 / ~2 s por janela; os piores (`SOTC RB TOP`) vêm dos computes de
  visibilidade `0xf94d23d4` e `0x2e0f474b`.
- A thread de desenho voltou a ser o limite: ~4 ms ociosa por quadro (binds 19,6 ms).
- `SOTC_VIS_DIRECT` testado de novo (A/B 2 min): ligado 21,8 / 23,4; **desligado 26,9 / 26,8**.
  Piora ~4 FPS: fica desligado. O padrão atual (fila 2 + envio a cada 64) deu 26,8–26,9 aqui.

### 00:45 — perfil da thread de desenho com a fila 2
- simpleperf (8 s, campo): `memcpy` 7,2%, kernel 7,1%, `BindTextures` 5,2%, `memcmp` 3,9%, `tlsdesc`
  3,6%, `AddGpuModified` 3,0%.
- `tlsdesc` espalhado (o maior chamador, `CheckProducer`, é 8,7% dele ≈ 0,3% da thread): não vale.
- `memcpy` espalhado (aplicar leituras na memória do jogo, `DecideRebase`, `SynchronizeMemory`...).
- `memcmp`: 65% atribuído a `BufferCache::CompareEviction` (comparação do despejo de arenas, que
  deveria rodar numa thread própria) e 22% ao `ExecuteBackOp` (comparação do DrawReplay). A/B de 2 min:
  despejo desligado 27,0 / 26,7, ligado 26,2 / 27,3: **sem diferença** (a atribuição era erro de
  símbolo). O despejo fica.

### 01:05 — grama: sombra e esmaecimento (sugestão do usuário)
- O menu do jogo tem "Sombras da grama" e "Esmaecimento da grama", mas **nada no Android aplica**
  esses valores (no PC é o launcher Python que os converte em cvars). No PC, sombras = 
  `r_virtualGeometryNumShadowCascades[_BasePS4|_Perf|_Cinematic]` (só 3/4 eram aplicados; o "1,
  perto" nem isso) e esmaecimento = `r_virtualGeometryFadeMultiplier`.
- Teste pelo campo `engine_cvars` do launcher (vai para `SOTC_CVARS`): base, sombra da grama 1
  cascata, esmaecimento 2, os dois; 2 rodadas de 2 min (aparelho parado):
  base 26,8 / 26,5; sombra 1 cascata 27,3 / 27,0; esmaecimento 2 26,9 / 28,3; os dois 28,4 / 23,6.
  Ganho de ~0,5–1 FPS, dentro do ruído, e o esmaecimento 2 **tira quase toda a grama** (captura: chão
  pelado). A grama não é um consumidor grande de FPS neste aparelho. Launcher voltou ao padrão.
- **Causa do ruído entre sessões** (usuário, 01/12): ele girava a câmera para o horizonte durante
  vários testes; olhando o horizonte o jogo desenha muito mais. Testes de FPS só valem com o aparelho
  parado (o script não mexe na câmera). Os A/B alternados de hoje continuam válidos nas conclusões,
  mas os números absolutos dependem da câmera.

### 01:50 — afinidade das threads: piora
- Núcleos: 0–5 até 3,53 GHz, 6–7 até 4,32 GHz (no jogo todos rodavam em ~2,2 GHz). A thread de
  desenho estava no núcleo 3; um trabalhador do jogo no 6.
- Teste ao vivo (`taskset` pelo `run-as`, mesma sessão, aparelho parado): antes 25,7–27,4 FPS; thread
  de desenho + processador de comandos em 6–7 e trabalhadores em 0–5: 24,1–24,4; depois 22,8–24,2.
  **Piora**: abandonado; afinidade devolvida (`ff`). (1ª tentativa, com um núcleo por thread, o jogo
  fechou; pode ter sido o jogo minimizado, ver abaixo.)

### 02:15 — teto de frequência do aparelho
- Dica de desempenho ADPF (`sotc_perf_hint.h`, novo, chamado em `VideoOutDriver::Flip`): sessão com
  as threads da GPU e os trabalhadores do jogo, alvo 33 ms, tempo real de cada quadro informado.
  `SOTC_PERF_HINT=0` desliga.
- A/B (câmera parada na torre, cena mais pesada que o campo): ligado 19,8, desligado 19,7. **Sem
  efeito**, porque o aparelho tem **teto de frequência**: `scaling_max_freq` 2227 MHz nos núcleos 0–5
  (máx. 3532) e 2246 MHz fixo nos 6–7 (máx. 4320); GPU a 832 de 1100 MHz; `pservice cpugpumode=0`
  (modo de desempenho padrão do Odin). A CPU roda a ~metade do que pode.
- Decisão do usuário: **fica no modo padrão** (o máximo esquenta demais). Otimizações de FPS precisam
  render dentro do teto de ~2,2 GHz.

### 02:40 — jogo fechava ao minimizar: corrigido
- Reproduzido pelo adb (`input keyevent KEYCODE_HOME`): ao minimizar, o Android destrói a superfície
  da janela (`surfaceDestroyed`); o emulador recriava a swapchain nela, recebia
  `ErrorSurfaceLostKHR` e a asserção em `vk_swapchain.cpp` encerrava o processo (código 23).
- Correção (`vk_swapchain.cpp/.h`, `vk_presenter.cpp`, só Android): `Create` marca a superfície como
  perdida em vez da asserção; `EnsureSurface()` (antes de cada apresentação) pula o quadro enquanto
  não há janela nova e, quando o SDL grava a nova `ANativeWindow` (propriedade
  `SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER`, que ele zera no `surfaceDestroyed`), cria uma superfície
  Vulkan nova e a swapchain de novo. O jogo continua rodando minimizado.
- Teste: Home e Recentes (os dois botões do usuário) — o processo continuou vivo; minimizado 30 s e
  de volta pelos Recentes: mesma partida, imagem certa, ~22 FPS, tempo de jogo seguiu contando.

### 01/12/2026 — v0.78: o jogador só escolhe a pasta do jogo

- JOGAR prepara a imagem sozinho (boot-linked.bin) na primeira vez e abre o jogo; escolher a pasta também dispara a preparação.
- Removido o botão PREPARAR AGORA da página Jogar (ficava em cima do JOGAR).
- Teste no Odin (pasta vazia game_teste): 1 toque em JOGAR → preparação em ~1,5 s → processo :game iniciado e jogo carregando. Preferência devolvida ao padrão.
- Versão 0.78 (versionCode 78).

### 01/12/2026 — Publicada a v0.78 (pré-lançamento)

- README reescrito em inglês com 4 capturas (docs/images). APK release 17,6 MB com o Turnip v3 embutido; main avançado (fast-forward) para 442902d; tag v0.78; release marcada como pré-lançamento: https://github.com/AjncSystem/ShadowOfTheColossus-Android/releases/tag/v0.78

### 01/12/2026 — v0.78.1: idioma do launcher e do menu do jogo (como o port do PC)

- Nova opção "Idioma do launcher" (Automático = idioma do aparelho, Português, English), na primeira tela e em Jogo e saves; vai ao jogo por SOTC_UI_LANG (antes fixo em pt).
- Launcher todo traduzido (L.java: L.t(pt,en) e tabela das opções). A gaveta e o menu completo do jogo já eram bilíngues (vindos do PC).
- Conferido no Odin com en: launcher (Play, Game and saves) e gaveta "Quick settings" em inglês. Aparelho devolvido ao Automático.
- README com capturas em inglês; release v0.78.1 publicada como Latest.

### 01/12/2026 — v0.78.2: seis idiomas no launcher e no menu do jogo

- Launcher: pt, en, es, zh, ko, ru (LT.java, 212 textos traduzidos; seletor com Automático + 6). O idioma vai ao jogo por SOTC_UI_LANG.
- Menu do jogo: a tabela bbport_menu_text.inc (vinda do PC) ganhou os 37 textos próprios do Android (gaveta, controles na tela, ajuda).
- Chinês/coreano no menu saíam como '�': a Noto Sans CJK do Android é CFF2 variável, que o stb_truetype do ImGui não lê (log: 'face 2 -> failed'). Solução: tools/make_menu_cjk_fonts.py gera fontes TrueType só com os caracteres do menu (zh 427 car., 109 KB; ko 345 car., 52 KB) em assets/fonts; o launcher copia e passa SOTC_CJK_FONT.
- Conferido no Odin: launcher em zh e ru; gaveta do jogo em zh, ko e ru legíveis. Aparelho devolvido ao Automático.

### 01/12/2026 09:50 — cópias da fila 2 assíncronas (`SOTC_RB_Q2_ASYNC`): 19,0 → 22,0 FPS

- Base (torre, v0.78.2, `SOTC_DRAW_SPLIT=1`): 19,0 FPS; thread de desenho 47,6 ms/quadro; "readbacks begin" 9,8 ms/quadro: a cópia na fila 2 esperava a cerca na própria thread de desenho (~35 cópias/quadro).
- Mudança: a fila 2 ganhou semáforo de linha do tempo e anel de 64 buffers de comando; a cópia é enviada sem esperar e vira uma leitura em voo (`q2`), esperada pela thread do jogo e finalizada pelo caminho normal (sujas, nova tentativa). `SOTC_RB_Q2_ASYNC=0` volta ao antigo.
- Resultado (mesma cena, 1 rodada, diferença grande): **22,0 FPS**; desenho 38,1 ms/quadro; begin 1,4 ms. Imagem limpa na captura.
- Próximo alvo: binds de buffer 13,5 ms (obtain 9,4 ms) e dispatch 14,5 ms.

### 01/12/2026 10:00 — ObtainBuffer: trava e marcas de escrita: 22,0 → 22,8 FPS

- Medição nova `SOTC_OBTAIN_STATS=1` (a cada 5 s). Torre: leituras 401 mil chamadas/s (arena 27,6 + sync 46,2 + marca 15,6 ms/s); escritas 60 mil/s (arena 4,5 + sync 18,6 + **marca 85,4 ms/s**).
- simpleperf com pilhas (thread de desenho, 10 s): 13% no kernel; 96% do `shared_mutex::unlock` vem de `AddGpuModified` (dispatches): o `std::shared_mutex` do libc++ chama `pthread_cond_broadcast` (syscall no Bionic) a cada desbloqueio.
- Mudanças: `gpu_modified_mutex` virou `pthread_rwlock` (mesma interface); `write_ticks` pula a mesma faixa escrita de novo no mesmo tick pelo mesmo programa.
- Resultado: marca das escritas 85 → 63 ms/s (1,42 → 0,96 µs por chamada); **22,8 FPS** média (n=11) contra 22,0.
- Falta no ObtainBuffer: sync das leituras 46 ms/s, arena 28 ms/s, resto da marca 63 ms/s.

### 01/12/2026 10:05 — bit 60 (`DrawFixedCostOpt`) ao vivo: sem ganho

- Perfil depois da trava: tempo próprio espalhado em BindBuffers 9,3%, BindTextures 7,9%, BindResources 7,5%, ObtainBuffer 6,5%, memcpy 5%, kernel 5%.
- A/B ao vivo pelo arquivo de chaves (torre, 30 s por janela): padrão (bit 60 ligado = caminho antigo) 23,17 / 23,02; otimização ativa 22,85 / 22,53. **Fica desligada.**

### 01/12/2026 10:10–10:25 — binds: o que o perfil mostra de verdade

- Perfil por linha (simpleperf do NDK no PC + `libmain.so` não reduzida + `llvm-addr2line`; roteiro em REGISTRO §6). **Com `SOTC_DRAW_SPLIT`/`SOTC_OBTAIN_STATS` ligados, 87–93% do tempo próprio de BindBuffers/BindResources/ObtainBuffer era a leitura do relógio** (`isb; mrs cntvct_el0` em `sotc_android_compat.h`): as medições distorciam o perfil. Sem elas, o perfil é espalhado.
- Correção: tirado o `isb` (as medições ficam mais fiéis; sem efeito no jogo com elas desligadas).
- Perfil real (só `SOTC_FPS=1`): kernel 17,7% da thread de desenho: `mprotect` 6,2% (SynchronizeMemory → UpdatePageWatchersForRegion, 89% vindo de DispatchDirect) e futex/`syscall` 7,5%; memcpy 6,4%; BindTextures 4,8%; tlsdesc 3,5%; memcmp 3,3%.
- Teste: carência de faltas com janela de quadro (`SOTC_FAULT_GRACE_US=40000 SOTC_FAULT_GRACE_PAGES=256`): 22,30 contra 22,58 FPS. **Sem ganho.**

### 01/12/2026 10:30–10:50 — despertares (futex) da thread de desenho

- `pthread_cond_signal` da thread de desenho: 46% de `Scheduler::Flush` → `SubmitExecution` (acordar o gravador), 11% `Pipeline::BindResources`, 9% `BbCopy::Async`, 8% DrawIndirect, 8% BindIndexBuffer.
- `SOTC_FLUSH_US=1000` (envios menos frequentes): **18,6** contra 22,5 FPS. Envio a cada 250 µs é necessário no Adreno.
- `SOTC_REC_SPIN_US=300` (gravador gira antes de dormir): 23,32/22,64 na 1ª dupla, 23,08/23,12 na 2ª: **sem ganho** (ruído).

### 01/12/2026 10:40–10:55 — comparação com o Daedalus AOT (erickmendes22, v0.2.0)

- APK de 82,9 MB: `libbbrecomp.so` (compilador AOT, >70 MB) leva quase todo o tamanho. O nosso (17,7 MB) usa FEX (JIT).
- Instalado no Odin como app separado (`com.sotc.android.daedalus`); usuário autorizou o acesso aos arquivos. Achou a pasta do jogo sozinho; compilação AOT na 1ª abertura ~5 min (`libbbrecomp.so`, ~600 MB); jogo 1.00 sem atualização; processo do jogo ~6,1 GB.
- Cena parecida (frente do Santuário, perto da escadaria), 720p interno nos dois, modo padrão do Odin: **Daedalus 12–16 FPS** (contador deles: 16, 14, 12, 12, 14; GPU ~52%, CPU ~47%) contra **~23 FPS no nosso v0.78.3**.
- Conclusão: o AOT não deixa o jogo mais rápido aqui; o limite é a parte de GPU (thread de desenho), que nos dois é código nativo. Seguir otimizando a thread de desenho.

### 01/12/2026 11:00–11:30 — launcher e menu do jogo no estilo do Daedalus (pedido do usuário)

- Mantidas as nossas opções, funções e cores; só o layout segue o Daedalus.
- Launcher (`7f2513a`): cartões com título dourado em maiúsculas, linhas nome à esquerda / valor (pílula ▾) ou chave à direita, explicações menores; Imagem e FPS e Controles e som divididos em seções (6 idiomas).
- Menu do jogo (`4feb247` + este): gaveta de altura inteira, seções VÍDEO E DESEMPENHO / CONTROLES / MAIS, ícone + nome + valor embaixo; tocar abre a lista de escolhas (bolinhas, Cancelar); controle continua com ◀ ▶. Usuário pediu letras maiores (celular de tela pequena): nome 42, valor 30, lista 38; a gaveta rola com o dedo (barra de rolagem) e acompanha o item no controle.
- Conferido no Odin: gaveta, rolagem até Ajuda, toque em Texturas abre a lista depois de rolar, Cancelar fecha.

### 01/12/2026 11:15–11:35 — atualização automática no launcher (como o PC) e v0.78.4

- `Updater.java`: ao abrir (2 s depois) lê a última release do GitHub; se mais nova e não recusada antes, mostra as novidades com Atualizar / Agora não; baixa o APK com barra de progresso e entrega ao PackageInstaller (o Android pede a confirmação). Ajuda → Atualizações: versão instalada, Procurar atualização, Procurar ao abrir. Permissões novas: INTERNET e REQUEST_INSTALL_PACKAGES; LauncherActivity singleTop (retorno do instalador). 6 idiomas.
- Teste no Odin com o build marcado 0.78.2: aviso da v0.78.3 apareceu sozinho; Android pediu "Permitir desta fonte" (usuário ligou); download 0→100%; "Quer atualizar esse app?"; ATUALIZAR → recusado por assinatura (app instalado é debug), launcher mostrou o motivo. Com APKs da release (mesma assinatura) a instalação passa.
- Launcher: letras ~15% maiores. v0.78.4 publicada (quem tem 0.78.3 instala esta à mão uma vez; depois, pelo launcher).

### 01/12/2026 11:40–12:05 — builds de teste com a chave oficial

- O teste da atualização falhou no Odin com `INSTALL_FAILED_UPDATE_INCOMPATIBLE`: o app instalado era debug (chave de teste) e a release usa a chave oficial.
- `app/build.gradle`: o build debug assina com a chave de release quando `keystore.properties` existe (certificado conferido: debug e release `eb51bb…d1bf`). Assim o Odin aceita as atualizações do GitHub.
- Troca no Odin (exige desinstalar uma vez): backup em `E:\sotc_backup_odin_2026-12-01` (internos 12 MB: shared_prefs, launcher_settings.json, controles; saves 16 arquivos). A cópia do `Android/data` inteiro (1,1 GB, 972 MB de cache de shaders) era lentíssima pela FUSE (~0,5 MB/s): o cache de shaders ficou de fora (refaz sozinho). Desinstalado, instalado o novo, restaurados internos e saves; launcher abriu com os ajustes. Faltou: o usuário liberar de novo a permissão de arquivos (a imagem se regenera ao tocar JOGAR).

### 01/12/2026 12:10 — jogo em norueguês: código de idioma errado

- O usuário via o jogo sempre em norueguês ("Trykk △ eller ✕..."). `Idioma do jogo = Português (Brasil)` mandava `BB_LANGUAGE=15`, que no PS4 é **norueguês** (7 = português, 17 = português do Brasil). Tabela herdada do launcher do PC (mesmo erro lá).
- Teste no Odin: 17 → jogo em inglês (a versão europeia não tem pt-BR); 7 → português ("Definições, Gravação manual...").
- Correção: a lista tem só "Português" (7); quem tinha 15 ou 17 salvo passa para 7 ao abrir (migração testada: 15 → 7, jogo em português).
- Launcher: pede a permissão de arquivos com mensagem ao abrir e ao tocar JOGAR (`d780993`).

### 01/12/2026 12:05 — v0.78.5 publicada e atualização automática testada de ponta a ponta

- Odin com a 0.78.4 (chave oficial): ao abrir, o aviso da v0.78.5 apareceu sozinho (a 1ª abertura, 11 s após publicar, ainda via a API em cache); ATUALIZAR → download → "Quer atualizar esse app?" → ATUALIZAR → **0.78.5 instalada** (lastUpdateTime 12:05:48), saves mantidos. O Android fecha o app depois de atualizar (normal).
- Agora o Odin está com o APK de release (não depurável: `run-as` não funciona até instalar um build de teste por cima, que tem a mesma chave).

### 01/12/2026 12:15–12:40 — FPS: despertares do gravador; pôster no launcher

- Base atual (torre, só `SOTC_FPS=1`, v0.78.5): ~24,2–25,4 FPS.
- `pthread_cond_signal` da thread de desenho vem quase todo de `condition_variable::notify_one` (46% envio → gravador; o resto em binds/draws via o mesmo caminho). No Bionic o signal sempre vai ao kernel.
- `SOTC_REC_WAKE_EVERY=32` (contra 8): 25,01/24,16 e 25,28/25,36 (ordem invertida): **ruído, sem ganho**.
- Launcher: pôster escolhido pelo usuário (236×526, baixa resolução) no topo da barra lateral, inteiro e pequeno (220 dp de altura); versões testadas e descartadas: largura toda (empurrava os botões), fundo da barra, recorte do topo.

### 01/12/2026 12:45 — userfaultfd write-protect no lugar do mprotect: indisponível

- Origem do mprotect da thread de desenho (~6%): 79% `SynchronizeMemory` em DispatchDirect (envio de memória reescrita pela CPU e nova proteção, ~300 vezes/quadro). As cópias de memória (6%) estão espalhadas (nenhuma >~1% da thread).
- Teste nativo no Odin como o app (`run-as`, programa em scratchpad/uffd_test): `mprotect` proteger+desproteger 1 página num mapa de 256 MB = **3,99 µs**; `userfaultfd(UFFD_USER_MODE_ONLY)` abre, mas `UFFDIO_API` com `UFFD_FEATURE_PAGEFAULT_FLAG_WP` dá **EINVAL**: kernel 6.6.87-android15 sem write-protect do userfaultfd em ARM64. **Caminho fechado** neste aparelho.

### 01/12/2026 — v0.78.6: arte no launcher

- Imagens escolhidas pelo usuário: arte do título no topo da barra lateral (`launcher_title.jpg`) e ruínas com o colosso de fundo (`launcher_bg.jpg`, escurecida 50%); cartões, botões e barra lateral semitransparentes. Versões descartadas no caminho: pôster vertical (baixa resolução), faixa no topo do Jogar.

### 01/12/2026 17:30 — proteções de página: contagem (`SOTC_CMD_STATS`)

- Padrão (torre): 25,9 FPS, **380 proteções/quadro** (376 de buffers), **~26 MB protegidos/quadro** (~70 KB cada); carência marcou 32 páginas.
- Carência longa (`SOTC_FAULT_GRACE_US=40000`, 1024 páginas): 23,3 FPS, **508** proteções, 1117 páginas marcadas, 34 MB reenviados: a regra por falta não pega o padrão e piora.
- `SOTC_STREAM_THRESHOLD=16384` / `65536` (buffers pequenos de leitura copiados sem vigia): 25,3 / 24,4 FPS, proteções iguais (392 / 379): os protegidos são buffers grandes.
- Conclusão: as proteções vêm de buffers grandes que a CPU reescreve todo quadro e os dispatches leem. Alavancas por variável esgotadas; um conserto precisa saber quais buffers são (instrumentar por endereço/programa).

### 01/12/2026 17:50 — quem gera as proteções (`SOTC_PROTECT_TOP=1`, novo)

- Instrumentação no vigia de páginas (page_manager.cpp): por região de 64 KB e programa sendo gravado, top 15 a cada 10 s.
- Torre: **~11 mil proteções/s** (~450/quadro), **~10,9 mil lugares diferentes**, ~5 KB cada. O topo é `perms 0` (trancar leitura e escrita) com os programas de computação `0x50784801`, `0x2e0f474b`, `0x4defcf7f`: páginas que um shader acabou de escrever são trancadas para que a leitura do jogo vire falta → leitura da GPU; `perms 3` (destrancar) vem depois, na leitura (programa 1). Não é a CPU reescrevendo buffers: é o mecanismo das leituras da GPU, muito espalhado.
- `SOTC_RB_PUSH=1` (copiar de volta logo após o culling): 24,96 contra 25,90 FPS, proteções iguais (411 contra 401). **Sem ganho.**
- Conclusão: reduzir isso exigiria mudar o modelo das leituras da GPU (por exemplo, não trancar o que o jogo lê todo quadro e copiar sempre), um projeto grande e arriscado para a imagem.

### 01/12/2026 18:10 — GPU: modo de renderização do Turnip

- `TU_DEBUG=nomultipos,sysmem` (tudo direto na memória): 24,34 contra 24,82 FPS. `TU_DEBUG=nomultipos,gmem` (tudo em blocos): **18,94** contra 25,67. A escolha automática por passe já é a melhor.
- Lembrete (22:15 de 30/11): GPU ~80% e thread de desenho ~80%; o limite é a serialização CPU↔GPU (o jogo espera o resultado do culling). Cortar trabalho da GPU sozinho não sobe o FPS.

### 01/12/2026 18:30 — leitura direta das arenas (`SOTC_RB_DIRECT`): **25,0 → 29,9 FPS**

- A espera do jogo pelas leituras (~27 ms/quadro de "GPU") era a latência das ~35 cópias pequenas por quadro na fila 2 (~0,8 ms cada), de dados que a GPU já tinha terminado.
- Tipos de memória do Turnip (log novo): tipo 0 `0x7` (device local + host visible + coherent) é o das arenas; 1 `0xf` (+cached); 2 `0xb`; 3 `0x11`. Memória unificada: a CPU pode ler as arenas.
- Mudança: arenas `Backed` em memória visível ficam mapeadas (buffer.cpp); no caminho "dado já pronto" da leitura, se todas as arenas estão mapeadas e coerentes, aplica direto com memcpy (sem fila 2, sem espera). `SOTC_RB_DIRECT=0` volta ao antigo.
- Segurança: `SOTC_RB_DIRECT_VERIFY=1` compara a leitura direta com a cópia da GPU: **267 mil cópias, 0 diferenças**.
- A/B na torre: **29,91** contra 24,97 FPS; contador do overlay em 30 (verde); imagem limpa na captura. Usuário jogou em movimento no campo: **tudo limpo** (sem pontos nem manchas).
- **Correção do usuário (jogando):** na torre fica em **26–27 FPS**; **30 FPS no mundo aberto** a caminho do 1º colosso. O 29,9 da medição automática é no ponto onde o save começa (câmera parada, de frente para o Santuário, mais longe).

### 01/12/2026 18:40 — torre na vista do usuário (v0.78.6 debug com leitura direta)

- Usuário parou na vista da torre onde via 26–27: log **29,9 FPS** (overlay 29); thread de desenho 27,6 ms/quadro (de 33), CP 17,5 ms, espera de leituras 9,6 ms (antes ~35), GPU 85%. Nessa vista e nesse momento o jogo está no limite de 30.
- A diferença para os 26–27 vistos jogando é provavelmente aquecimento (frequência cai com o tempo), câmera em movimento (carregamento) ou o instante do contador.

### 01/12/2026 18:55 — menos aquecimento: sem giro nas travas do jogo

- CPU do processo do jogo (/proc/<pid>/stat, 30 s, torre, 30 FPS): padrão **5,60 núcleos**, 29,70 FPS; `SOTC_MUTEX_SPIN_US=0` **4,82 núcleos** (−14%), 29,94 FPS; + `SOTC_WAIT_SPIN_US=0` 4,75, 29,83 (quase nada a mais).
- Quedas no carregamento com `SOTC_MUTEX_SPIN_US=0`: **6/6 chegaram ao jogo** (a suspeita de 30/11 não se confirma).
- Adotado: o launcher envia `SOTC_MUTEX_SPIN_US=0` (extra_env sobrescreve). CPU do aparelho a ~78–81 °C jogando; menos giro = menos calor em sessões longas.

- CPU por thread (10 s, torre, sem giro nas travas): GpuDraw 75%, GpuComm 65%, GpuReco 48%, **sndx_out_thread 37%**, 4× JobWorker 29–36%, main 11%. A `sndx_out_thread` é o mixer de som do jogo (x86 via FEX); a saída de áudio do runtime dorme com `clock_nanosleep` (não gira). Sem outro giro à toa para cortar.

### Falta
1. (aberto) Achar a causa da fachada; a carência é suspeita, mas desligá-la coincidiu com o céu quebrado. Confirmar a fachada limpa **sem** variável quando o templo estiver à vista (precisa do usuário
   mover a câmera); acompanhar se a carência desligada aumenta os travamentos no carregamento
   (foi criada contra eles).
2. Ver a faixa escura no céu (11:00).
3. FPS: começar pelo `ObtainBuffer` (~6 ms/quadro), ver `FPS-2026-11-29.md` §5.
4. Mais sessões para confirmar o FPS da versão 3 (giro da GPU 200 µs) contra a base.
5. `externals/FEX` tem alteração local não commitada (do usuário; não mexer).
