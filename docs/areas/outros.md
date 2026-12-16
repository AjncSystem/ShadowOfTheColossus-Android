# Área: Outros (launcher, idiomas, controles, som, atualização, publicação)

**Estado (03/12/2026):** v0.78.9 publicada (Latest). APK único de 11,6 MB.

## Launcher

- Páginas: Jogar, Jogo e saves, Imagem e FPS, Controles e som, Driver de vídeo, Avançado.
- Visual com cartões semitransparentes sobre a arte; título na barra lateral.
- "Só escolher a pasta": o app prepara a imagem do jogo (`boot-linked.bin`) no próprio aparelho.
- Modos de jogo: Normal (PS4 puro) e Personalizado (sem modo PS4 Pro no Android).
- Mostra o motivo do último fechamento do jogo (desde a v0.78.9).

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
