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
  `#0E1114` + `ic_launcher_foreground` (desenho a 62 % de 108 dp, dentro da zona segura de 66 dp).
- Arte do título da barra lateral: não mexida.
- Sem variável para desligar (é só interface). Conferência no Odin: ver abaixo.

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
