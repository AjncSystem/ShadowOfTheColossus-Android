# Registro geral do port Android

Resumo de **tudo o que foi feito até 01/12/2026**, para não nos perdermos. O diário detalhado,
com horários, medições e capturas, fica em [RELATORIO.md](RELATORIO.md). A base de conhecimento
dos releases do PC fica em [BASE-RELEASES-PC.md](BASE-RELEASES-PC.md).
**Atualize este arquivo quando algo mudar de estado** (feito, descartado, decidido).

> **Áreas de trabalho (desde 03/12):** [areas/README.md](areas/README.md) — processamento, fps, resolução, fsr, memória e outros, cada uma com o seu documento; a sessão principal encaminha e publica.
>
> **Relatório consolidado mais recente:** [RELATORIO-ESTADO-2026-12-01.md](RELATORIO-ESTADO-2026-12-01.md) — tudo o que foi feito, testado e o estado atual (fim de 01/12).

---

## 1. Onde estamos

| | |
|---|---|
| Versão publicada | **v0.82.1** (Latest), 23/12/2026: https://github.com/AjncSystem/ShadowOfTheColossus-Android/releases/tag/v0.82.1 |
| Commit | tag `v0.82.1` no `main` |
| Sessão longa | v0.82.1: usuário jogou 71 min sem fechar (24/12, Média/540p); padrão ~2 h em atividade sem fechar. Memória ainda sobe devagar |
| Aparelho de teste | AYN Odin 3 (Snapdragon 8 Elite, Adreno 830, 12 GB), **modo de desempenho padrão** |
| FPS | jogando: **26–27 na torre, 30 no mundo aberto** (leitura direta das arenas, 01/12) |
| Memória | alvo de 6 GB (média ~5 GB, picos de até 7,0 GB nas trocas de área); 4 × 45 min limpas com textura Média e 540p; opções padrão sem rodada longa; SIGSEGV ainda possível |
| Imagem | sem pontos coloridos e sem fachada manchada |
| Instalação | APK único: instalar, escolher a pasta do jogo, tocar em JOGAR |
| Idiomas | launcher e menu do jogo em pt, en, es, zh, ko, ru |

### Releases publicados

| Versão | Data | O que trouxe |
|---|---|---|
| v0.77.0 / v0.77.1 | 28/11 | base anterior (runtime do SotC-PC 0.77) |
| v0.78 | 01/12 | runtime do PC 0.78, FPS ~20→~26, pontos/fachada corrigidos, minimizar sem fechar, interface nova, "só escolher a pasta", README em inglês |
| v0.78.1 | 01/12 | idioma do launcher (pt/en), como no PC |
| v0.78.2 | 01/12 | seis idiomas no launcher e no menu do jogo; fonte CJK do menu |
| v0.78.3 | 01/12 | FPS na torre 19,0 → ~23 (cópias da fila 2 assíncronas, trava mais leve nas marcas da GPU) |
| v0.78.4 | 01/12 | visual do Daedalus (cartões no launcher; menu do jogo com seções, lista de escolhas, letras grandes e rolagem) com as nossas cores; atualização automática pelo launcher |
| v0.78.5 | 01/12 | jogo em português (o código 15 era norueguês; migra sozinho); pede a permissão de arquivos com mensagem |
| v0.78.6 | 01/12 | launcher com arte (título na barra lateral, ruínas de fundo) e painéis semitransparentes |
| v0.78.7 | 01/12 | leitura direta das arenas: mundo aberto 30 FPS, torre 26–27 (jogando) |
| v0.78.8 | 01/12 | −14% de CPU (sem giro nas travas); grama do menu aplicada; sem modo PS4 Pro |
| v0.78.9 | 01/12 | vazamento #219 corrigido; perfil de memória econômico no padrão; leitores de memória e motivo do fechamento; APK 18,2 → 11,6 MB |

---

## 2. O que foi feito, por área

### 2.1 Imagem (defeitos gráficos)
- **Pontos coloridos nas rochas e fachada do Santuário manchada**: a causa era a **importação das
  arenas** do cache de buffers para a memória do jogo. Agora ela fica **desligada por padrão**
  (`SOTC_ARENA_IMPORT=1` liga). Commit `3b168c0`.
- Polígonos chapados piscando: `WRITE_DATA` volta a avançar a época do fence (`148e80c`).
- DrawReplay (do PC 0.78) quebrava a imagem no Adreno. Foi consertado: o teste de "mudou?" passou
  para o `ExecuteBackOp` (`81c02b7`), e agora ele fica **ligado**.

### 2.2 Memória (fechamento do jogo)
- **Despejo das arenas próprias**: arenas de 512 MiB, liberadas depois de 10 s sem uso, em passos
  de 128 MiB (`SOTC_NONSPARSE_EVICT`, ligado; `c932842`).
- **Orçamento de memória de vídeo**: 30% da RAM (`SOTC_VRAM_BUDGET_MB`; `551d566`, `df2b179`).
- Uso de memória de vídeo automático pela RAM do aparelho (econômico, médio, padrão).
- **Meta de 8 GB não alcançada**: a memória do próprio jogo é de ~6 GB e não dá para cortar.

### 2.3 FPS (de ~20,5 para ~26,5 no campo)
O gargalo é a **CPU da thread de desenho** (~36 ms por quadro), não a GPU.

| Mudança | Ganho | Commit |
|---|---|---|
| Menos despertares do gravador (`SOTC_REC_WAKE_EVERY`, 8 com ≤8 núcleos) | ~+3 FPS | `3193f35` |
| Alvo de drenagem do processador de comandos (`drain_target`, folga de 1/8 da fila) | menos syscalls | `09f1daa` |
| Envio a cada 64 desenhos no Adreno (`SOTC_FLUSH_EVERY`) | menos espera | `31249c5` |
| **Segunda fila da GPU no Turnip** para as cópias de leitura (`SOTC_RB_QUEUE2`) | ~+1,5 FPS | `4d96d97` |
| Dica de desempenho do Android (ADPF) para as threads do jogo, alvo 33 ms (`SOTC_PERF_HINT`) | ajuda o governador | `38c8953` |
| DrawReplay ligado | menos trabalho por quadro | `81c02b7` |
| Cópias da fila 2 assíncronas (`SOTC_RB_Q2_ASYNC`) | torre 19,0 → 22,0 FPS | `17ea40e` |
| Trava `pthread_rwlock` nas marcas da GPU + memo do `write_ticks` | torre 22,0 → 22,8 FPS | `3dc92d4` |
| **Leitura direta das arenas** (memória unificada, `SOTC_RB_DIRECT`) | medição automática 25,0 → 29,9 FPS; jogando: torre 26–27, mundo aberto 30 | `2834d8d` |

### 2.4 Driver de vídeo (Turnip próprio)
- Turnip R3 com `VK_KHR_fragment_shader_barycentric` e **segunda fila gráfica** (v3), em
  `drivers/Turnip_R3_barycentric_SotC.zip` (fora do git, embutido no APK).
- O patch fica em `patches/turnip/sotc_second_queue.py`; o README de `patches/turnip/` explica como
  compilar o driver no WSL Debian.

### 2.5 Android
- **Minimizar não fecha mais o jogo** (`c0bca40`): a swapchain marca a superfície como perdida e a
  recria quando a janela volta.
- **Preparação automática**: ao escolher a pasta ou tocar em JOGAR, o app gera o `boot-linked.bin`
  no próprio aparelho e abre o jogo (`889b15e`). O botão "PREPARAR AGORA" saiu da página Jogar.

### 2.6 Interface
- No jogo: alça lateral transparente, gaveta de **ajustes rápidos** (L3 + R3 ou arrastar da borda
  esquerda), barra de desempenho com tempo de jogo e versão, **controles na tela** que somem com um
  controle físico ligado, e editor de posição dos controles (`78afb42`).
- **Idiomas como no port do PC** (`f130d93`):
  - launcher em pt, en, es, zh, ko e ru, pelas classes `L.java` e `LT.java`;
  - opção "Idioma do launcher" (Automático = idioma do aparelho), mostrada na primeira tela e em
    Jogo e saves;
  - o idioma vai ao jogo por `SOTC_UI_LANG`;
  - menu do jogo: a tabela `bbport_menu_text.inc` (do PC) ganhou os 37 textos do Android;
  - chinês e coreano usam fontes geradas por `tools/make_menu_cjk_fonts.py` (subconjuntos da Noto
    Sans CJK, licença OFL), em `app/src/main/assets/fonts/`. A Noto do sistema usa contornos CFF2,
    que o ImGui não lê.

### 2.7 Documentação e publicação
- README todo em inglês, com capturas em `docs/images/` (jogo, gaveta e launcher em inglês).
- `docs/BASE-RELEASES-PC.md`: o que cada release do PC corrigiu, organizado por sintoma.
- Releases assinados com o keystore próprio (`.\build.ps1 -Release`).

---

## 3. Tentado e descartado (não repetir)

| Tentativa | Resultado |
|---|---|
| Aviso de desmapeamento no MAP_FIXED (`42d1636`) | não tirou os pontos e manchou a fachada; revertido (`ccc841b`) |
| Importação de arenas com limpeza de cache (`SOTC_IMPORT_FLUSH`) | pontos voltaram |
| `SOTC_PC_MEMORY=0` (sem nenhuma importação) | sem ganho de memória |
| "Modo leve" (nível de textura para economizar memória) | não muda a memória |
| `SOTC_VIS_DIRECT` | −4 FPS |
| `RB_AHEAD` (leituras antecipadas) | sem ganho |
| Grama: sombra, esmaecimento, distância | ganho pequeno; a variação era a câmera |
| Resolução e qualidade de textura | não é o gargalo |
| Afinidade das threads a núcleos | piora |
| `mprotect` nos envios de buffer (via FaultGrace) | sem ganho |
| `-ftls-model=initial-exec` | o Android recusa carregar a biblioteca |
| Giro de espera menor (`SOTC_WAIT_SPIN_US`, `SOTC_MUTEX_SPIN_US=0`) | economiza CPU, FPS igual, mais quedas no carregamento |
| `SOTC_RB_HOT=0`, `SOTC_POOL_RESERVE=0`, bissecção das chaves de otimização | pontos continuavam (a causa era a importação das arenas) |
| Modo de desempenho máximo do Odin | o usuário recusou: esquenta demais |
| Fonte CJK do sistema direto no ImGui | falha (CFF2); trocada por fonte própria |
| Comparação com o Daedalus AOT v0.2.0 (compila o código do jogo para ARM64) | 12–16 FPS contra ~23 no nosso, mesma cena e resolução: AOT não é o caminho para o FPS |
| Bit 60 `DrawFixedCostOpt` ligado (pular trabalho fixo do desenho) | 22,7 contra 23,1 FPS: sem ganho |
| Carência de faltas com janela de quadro (`SOTC_FAULT_GRACE_US=40000`, 256 páginas) | 22,3 contra 22,6 FPS: sem ganho |
| `SOTC_FLUSH_US=1000` (envios menos frequentes) | 18,6 contra 22,5 FPS: muito pior |
| `SOTC_REC_SPIN_US=300` (gravador gira antes de dormir) | duas duplas: +0,7 e −0,04 FPS: ruído |
| `SOTC_REC_WAKE_EVERY=32` (acordar o gravador menos) | duas duplas: +0,85 e −0,08 FPS: ruído |
| userfaultfd write-protect no lugar do `mprotect` | kernel 6.6 do Odin recusa o modo WP (EINVAL): indisponível |
| `SOTC_STREAM_THRESHOLD` 16/64 KB (copiar buffers pequenos sem vigia) | 25,3/24,4 contra 25,9 FPS; proteções iguais (são buffers grandes) |
| `SOTC_RB_PUSH=1` (copiar de volta logo após o culling) | 24,96 contra 25,90 FPS; proteções iguais |
| Turnip `TU_DEBUG=sysmem` / `gmem` forçados | 24,3 / 18,9 contra ~25 FPS: o automático é o melhor |

---

## 4. Decisões do usuário (valem sempre)

- Responder e escrever **em português**; relatório atualizado a cada passo (`CLAUDE.md`).
- Verificar tudo pelo adb, com capturas. Se o log `SotC-RT` ficar 30 s parado, tirar captura.
- Eu mesmo rodo os comandos no launcher (não pedir ao usuário).
- **Odin no modo de desempenho padrão**: o FPS tem que vir de menos trabalho, não de frequência maior.
- **No Android só existe o modo PS4 normal**, sem modo PS4 Pro.
- Nas medições de FPS, o usuário deixa a câmera parada olhando a torre.
- Quando a diferença é grande, uma rodada de teste basta.
- APK completo: o jogador só escolhe a pasta do jogo.
- O idioma segue o port do PC: os seis idiomas no launcher e no menu do jogo.
- Não mexer na alteração local de `externals/FEX`, que é do usuário.
- Não commitar `keystore.properties` nem `release.keystore`.
- Publicar no GitHub só quando o usuário pedir.

---

## 5. O que falta

1. **Fechamento por memória em sessões longas** (principalmente em trocas de área; pior em aparelhos de 8 GB). Mais raro desde a v0.78.9; a folga real exige tirar a cópia dos buffers (a importação foi testada e não economiza; ver RELATORIO 01/12).
2. ~~Opções de grama do menu não aplicadas no Android~~ — **feito 01/12**: o launcher importa as 7 chaves de grama e gera `SOTC_GRASS` e as cvars de sombra/esmaecimento (como no PC).
3. **FPS até 30** dentro do teto do modo padrão; o gargalo é a thread de desenho.
4. Queda ocasional no carregamento (`BPE JobWorkerTh`, cerca de 1 em 3 sessões; problema antigo).
5. `Vulkan device lost` raro (erro GPC do kgsl) em sessões longas.
6. ~~Textos desatualizados na aba Ajuda~~ — já resolvido (conferido 01/12).
7. ~~"Modo PS4 Pro"/"Extremo" no launcher~~ — **feito 01/12**: lista só Normal/Personalizado, `SOTC_NEO=0`, modo salvo pro/extremo vira personalizado; item "neo" escondido no menu do jogo.

---

## 6. Como fazer

| Tarefa | Como |
|---|---|
| Compilar (debug) | `.\build.ps1 -SkipChecks` (se o PowerShell bloquear: `powershell -ExecutionPolicy Bypass -File .\build.ps1 -SkipChecks`) |
| Release assinado | `.\build.ps1 -Release` → `app\build\outputs\apk\release\app-release.apk` |
| adb | `E:\Hokkaido Fork\android-sdk\platform-tools\adb.exe`; no Git Bash use `MSYS_NO_PATHCONV=1` e caminhos `E:/...` |
| Instalar e abrir o jogo direto | `adb install -r <apk>`; `adb shell am start -n io.github.ajncsystem.sotc/.LauncherActivity --ez autostart true` |
| Log e captura | `adb logcat` (tag `SotC-RT`); `adb exec-out screencap -p > captura.png` |
| Mudar opções sem tocar na tela | editar `shared_prefs/sotc_launcher.xml` com `adb shell run-as io.github.ajncsystem.sotc sed -i ...` (`extra_env`, `ui_language`, `prepared_dir`) |
| Medir FPS | média das linhas `SOTC FPS` com t ≥ 60 s, câmera parada na torre (com `SOTC_DRAW_SPLIT` o jogo fica mais lento: use só para ver a divisão) |
| Perfil por linha de código | `simpleperf record -t <tid GpuDraw> -g` no aparelho; no PC: `simpleperf.exe report --sort vaddr_in_file` do NDK + `llvm-addr2line -e libmain.so` (a de `app/build/intermediates/merged_native_libs`) |
| Abrir a gaveta pelo adb | `adb shell input swipe 5 540 500 540 300` |
| Driver Turnip | WSL Debian, `~/turnip/turnip_workdir/mesa`, `ninja -C build-android-aarch64` (o `meson install` falha e não é preciso) |
| Fontes CJK do menu | `python tools/make_menu_cjk_fonts.py <pasta com cjk.ttc>/`, depois de adicionar textos zh/ko ao `bbport_menu_text.inc` |
| Textos do launcher | português e inglês em `L.t("pt", "en")`; es, zh, ko e ru em `LT.java`, pelo texto em português |
| Publicar | `git push origin HEAD HEAD:main`, `git tag vX`, `gh release create vX app-release.apk --latest` |
