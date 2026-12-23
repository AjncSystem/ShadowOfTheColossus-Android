# Área: Outros (launcher, idiomas, controles, som, atualização, publicação)

**Estado (03/12/2026):** v0.78.9 publicada (Latest). APK único de 11,6 MB.

## Launcher

- Páginas: Jogar, Jogo e saves, Imagem e FPS, Controles e som, Driver de vídeo, Avançado.
- Visual com cartões semitransparentes sobre a arte; título na barra lateral.
- "Só escolher a pasta": o app prepara a imagem do jogo (`boot-linked.bin`) no próprio aparelho.
- Modos de jogo: Normal (PS4 puro) e Personalizado (sem modo PS4 Pro no Android).
- Mostra o motivo do último fechamento do jogo (desde a v0.78.9).

### 23/12/2026 — textura Média no menu do jogo (branch `claude/area-outros-trofeus-sair`)

- Problema: com Média no launcher, o menu mostrava "Alta". Ele deduzia o nível pela proteção de memória do jogo
  (`SOTC_LOD_POOL_LOW`), não pela escolha; Máxima do launcher também aparecia como "Alta".
- Além disso, trocar Alta/Máxima no menu **mantinha o mip antigo** (`SOTC_LOD_LEVEL` era lido uma vez) e Máxima desligava a proteção.
- Agora: Desligada, Média, Alta, Máxima na gaveta e no menu completo, com o mip mudando na hora (perfil leve: 3, 2, 1).
  O launcher passa `SOTC_TEXTURE_LEVEL` e `SOTC_LOD_LEVELS`; o jogador não digita nada.
- **Mudança de comportamento:** Máxima pelo menu fica igual à do launcher: mip mais fino, com a proteção ligada.
- Odin: abriu em Média (mip 3); Alta → mip 2, Máxima → 1, Média → 3 na hora. Alta e Média escolhidas no menu apareceram
  no launcher depois de sair. Seis idiomas conferidos. Saves idênticos. Sem variável que desligue.
- Não testado: rodada longa e memória em Máxima; diferença de imagem e FPS entre os níveis; Desligada.
- Compilar neste PC: a restrição de núcleos só vale se o daemon certo parar. `gradlew --stop` precisa de
  `GRADLE_USER_HOME='E:\Hokkaido Fork\gradle-home'` (a pasta do `build.ps1`); sem isso o daemon antigo segue em todos
  os núcleos e o clang trava. Conferir `ProcessorAffinity` do java: `FFFFF0FF`. Do zero (685 objetos), passou de primeira.
- Capturas: `outros-capturas/texturas-media-*.png`.

### 23/12/2026 — Troféus e "Sair do jogo" (branch `claude/area-outros-trofeus-sair`, da v0.80)

- **Troféus** (porte do PR #520 do SotC-PC), ligados por padrão; `SOTC_TROPHIES=0` desliga (some a linha e nada é gravado).
  - Registro só por acréscimo em `user/trophies/<TITLE_ID>.txt`, com fsync. Platina automática.
  - Cartão **sempre no canto superior direito** (pedido do usuário; a 1ª versão o punha no centro para não cobrir os
    botões). Fica por cima do R2/R1 na tela por alguns segundos, mas não recebe toque.
  - Aba Troféus no menu (progresso, datas, filtro, som desligado/baixo/médio/alto) e linha na gaveta.
  - Nomes e descrições: `assets/trophy_guide.csv`, escrito pelo projeto em seis idiomas. Ícones: do `trophy00.trp` do
    dump do jogador, nada extraído vai no APK. Arquivo ausente, cifrado ou danificado: o jogo segue sem os ícones.
  - Troféus de saves antigos **não** são preenchidos: só conta o que o jogo desbloquear daqui em diante (igual ao PC).
- **Sair do jogo**, última linha da gaveta: pergunta avisando do progresso não salvo, espera um save em andamento
  (até 30 s; se não terminar, não sai), traz o launcher de volta e encerra o `:game` com `_exit(0)` (EXIT_SELF: sem aviso de queda).
- Corrigido junto: trocar para chinês ou coreano **dentro do jogo** mostrava '�' (já na v0.80: o launcher só passava a
  fonte do idioma dele). Agora passa as duas (`SOTC_CJK_FONT_ZH`, `SOTC_CJK_FONT_KO`), com os caracteres dos troféus.
- `LauncherActivity`: `autostart` só vale na primeira criação (launcher recriado não reabre o jogo sozinho).
- Testes no PC (`tools/test_trophy.sh`, WSL): troféus com ASan/UBSan e espera do save, os dois passam.
- Testes no Odin (release por cima): cartão, aba por toque e por teclas, filtro, troféus mantidos após reabrir (2 → 4 → 6),
  pt/zh/ko/ru, saída por toque e por controle virtual, launcher vivo e morto (reabre), `SOTC_TROPHIES=0`. Saves idênticos.
- **Não testado:** troféu ganho de verdade jogando, platina no aparelho, volume do som de ouvido, saída durante um save
  real no aparelho (só no teste C), es/en no aparelho, custo em FPS (sem A/B), `tools/checagem.sh`.
- Teste: `SOTC_TROPHY_TEST=5,20@30` (ids e segundos) grava em `user/trophies-test`, nunca no registro real. Sobrou essa
  pasta no Odin (~3 MB): é do app e o adb não tem permissão para apagá-la.
- Armadilhas: o clang do NDK travou 2 vezes em `bbport_overlay.cpp` (0x80000003 e 0xC0000374) e compilou na 3ª sem
  mudança. Controle virtual: `adb shell uinput -`; o SDL ignora o primeiro movimento do analógico.
- Capturas: `outros-capturas/trofeu-*.png` e `sair-*.png`.

### 16/12/2026 — botão JOGAR no topo e ícone novo (branch `claude/area-outros-launcher-1899bc`)

- Página Jogar: o botão JOGAR (84 dp, foco inicial) passou para o topo, logo abaixo do título,
  antes das verificações e do "Modo de jogo". Clique igual (pede permissão, prepara sozinho).
- Ícone do app: fonte `app/src/main/res-src/SotC.ico` (256×249). PNGs `ic_launcher` em mdpi…xxxhdpi
  (desenho a 96 % do quadrado) e ícone adaptativo `mipmap-anydpi-v26/ic_launcher.xml`: fundo
  `#0E1114` + `ic_launcher_foreground` (desenho a 52 % de 108 dp; a 62 % o título era cortado pela máscara redonda (prévia local)).
- Arte do título da barra lateral: não mexida.
- Sem variável para desligar (é só interface).
- Primeira conferência (16/12 ~17:58) saiu no app errado: o branch antigo herdava o 68f6efc, que
  troca o applicationId para `br.com.ia.sotc.android.lite`. Refeito no branch
  `claude/area-outros-jogar-icone` (de `fix/arena-import-crash-memoria`, sem o 68f6efc).
- Conferido no Odin (16/12 ~18:05) no app oficial `io.github.ajncsystem.sotc` 0.78.9, release
  assinado instalado por cima (`install -r`): JOGAR no topo em pt e en; ícone novo inteiro na tela
  inicial e na gaveta. Idioma devolvido ao automático. Capturas em `outros-capturas/` nas notas da
  sessão principal.

### 16/12/2026 — opções do launcher não eram salvas (branch `claude/area-outros-jogar-icone`)

- Causa: `onResume` e `startGame` chamam `importMenuSettings` (lê `files/launcher_settings.json`,
  que o menu do jogo usa), mas o launcher só gravava esse arquivo ao abrir o jogo. Uma mudança
  feita no launcher (FPS, texturas, upscaler, nitidez, grama, mostrar FPS, modo de jogo) era
  desfeita pelo arquivo velho ao reabrir o launcher e antes de o jogo começar.
- Reproduzido no Odin (app oficial, 0.78.9 + botão/ícone): 30→60 FPS, fechar e reabrir → 30.
- Correção (`Settings.java`): `put()` e `applyPlayMode()` regravam o JSON na hora; `str()`/`bool()`
  toleram valor de tipo errado (lê como texto, regrava só aquela chave; game_dir e os módulos de
  som ficam). O construtor usa `str()`.
- Conferido: 60 FPS + FPS dinâmico desligado ficaram após fechar e reabrir; no jogo o log
  `game environment` trouxe `SOTC_MODES=fps60game`, `SOTC_FPS_LIMIT=60`, `SOTC_FPS_CAP=off`.
  Modo Normal também ficou salvo. Opções devolvidas ao estado do usuário (Normal, 30 FPS).
- Não deu para ler o `shared_prefs` (app release não é depurável: `run-as` recusa).
- Sem variável para desligar (correção de lógica).

### 16/12/2026 — resolução escolhida no launcher (pedido: "abre com outra resolução")

- Caminho conferido: `render_res` → `SOTC_RENDER` (omitido em 1080p, que é o tamanho nativo do jogo;
  ignorado com `SOTC_NEO=1`), aplicado na memória a cada abertura (`ApplyRenderSize`, não na
  imagem preparada). `render_res` não está no `launcher_settings.json`, então o import não o desfaz.
- No Odin (app oficial, com a correção d50bf73): escolhido 540p → log `SOTC_RENDER=960x540`;
  720p → `SOTC_RENDER=1280x720`. O launcher entrega a escolha certa ao jogo.
- A queda ("Failed to create compute pipeline") era do MEU APK: o worktree não tinha a pasta
  `drivers/` (fora do git), o APK saiu sem o Turnip (6,2 MB) e o jogo caiu no driver do sistema.
  Com os .zip copiados (APK 11,8 MB, os dois em `assets/`): o jogo abre a 30 FPS e o log confirma
  "SOTC output 1280x720 from a 960x540 game image" (540p) e "... from a 1280x720 game image"
  (720p). Resolução devolvida a 720p.
- **AVISO: worktree novo precisa de `cp E:/SotC-Android/drivers/*.zip drivers/` antes de gerar o
  APK** (e `keystore.properties` + `release.keystore` para o release; submódulos com
  `git -c protocol.file.allow=always submodule update --init`). Sem drivers o APK compila, mas o
  jogo fecha ao abrir. Confira com `unzip -l app-release.apk | grep zip`.

## Idiomas

- Seis: pt, en, es, zh, ko, ru, no launcher (`L.java`, `LT.java`) e no menu do jogo
  (`bbport_menu_text.inc`). Fontes CJK próprias (`tools/make_menu_cjk_fonts.py`).
- Idioma do jogo: código 7 = português (15 era norueguês; migra sozinho).

## Controles e menu do jogo

- Controles na tela (somem com controle físico), editor de posição, gaveta de ajustes rápidos (borda
  esquerda ou L3+R3), seções e letras grandes.
- Opções de grama do menu aplicadas no Android (v0.78.8).

## Som

- Precisa de `libSceUlt.sprx` e `libSceNgs2.sprx` do PS4 do próprio jogador (não vêm no APK).

## Atualização e publicação

- O launcher consulta o GitHub ao abrir e instala a versão nova (desde a v0.78.4).
- Release: `.\build.ps1 -Release`, notas em inglês no modelo v0.78.7, SHA-256, `gh release create
  vX ... --latest`. Só os `.zip` de `drivers/` entram no APK.
- README da `main` com histórico, capturas e status.

## Pendências

- Tela que apaga durante o jogo (o `FLAG_KEEP_SCREEN_ON` não segurou numa sessão longa).
- Seção "Build" do README: mover para `docs/BUILD.md` ou recolher (aguardando decisão).
