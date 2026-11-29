<p align="center">
  <img src="assets/logo.png" alt="Shadow of the Colossus — Android" width="160">
</p>

# ShadowOfTheColossus-Android

Port do [Shadow of the Colossus — PC](https://github.com/AjncSystem/ShadowOfTheColossus-PC)
(PS4 CUSA08809/CUSA08034) para Android ARM64. Aparelho de referência: AYN Odin 3 (Snapdragon 8
Elite, Adreno 830). Arquitetura, medições e histórico em [docs/PLANO.md](docs/PLANO.md).

**Estado (v0.77): jogável no Odin 3.** O jogo roda pelo runtime e pela biblioteca de vídeo do
SotC-PC 0.77 sobre o FEXCore, com o Turnip (Mesa) próprio do port: 29–30 FPS no campo do Santuário
em 540p interno com o aparelho frio (26–28 com ele quente), com a imagem do PS4 (bloom, blur e TAA
desligados por padrão; dá para ligar no launcher). Meta: 30 FPS estável, com o limite hoje do
lado da CPU do emulador (a thread de desenho), não da GPU. O processo do jogo usa ~7,8 GB de RAM
no Odin 3 (11,4 GB): o consumo acompanha a RAM do aparelho (veja **Imagem e FPS**). Outros
aparelhos Adreno 8xx devem funcionar, mas só o Odin 3 foi testado.

**Memória do PC no Turnip (v0.77+, ligada por padrão):** `SOTC_PC_MEMORY=1` (padrão; `extra_env` pode
sobrescrever) ativa o caminho nativo do Turnip via KGSL user-address import
(`patches/turnip/sotc_guest_import.py`), que importa a memória do convidado (memfd
`bb-guest-memory`) em chunks de 64 MiB (`SOTC_PC_MEMORY_CHUNK_MB`) sob demanda. O log mostra
`SOTC PC memory: 6080 MiB ... 95 chunks ... chunk 0 in 15.6 ms`. Tanto o caminho `SOTC_TEX_DIRECT`
quanto as arenas do cache de buffers usam o import: cada arena é um buffer ligado dentro do chunk
importado (`MemoryType::Imported`), então a GPU lê e escreve as páginas do jogo no lugar — sem o
espelho de ~3 GB de memória de vídeo e RAM que derrubava o FPS depois de ~5 minutos e fazia o kernel
matar o processo. `SOTC_ARENA_IMPORT=0` desliga só as arenas importadas (voltam a ter memória
própria); se o driver recusar um bind, a arena cai para memória própria na hora. O caminho antigo
via `adrenotools_import_user_mem` **só funciona no driver Qualcomm do sistema, que não roda este
jogo** (falha no primeiro shader de compute).

## Instalar

1. Baixe o APK da [última release](https://github.com/AjncSystem/ShadowOfTheColossus-Android/releases)
   e instale. (A partir da release assinada com o keystore próprio, quem instalou a versão
   anterior precisa desinstalar antes: a assinatura mudou.)
2. Copie o **seu** dump do jogo (pasta `CUSA08809` ou `CUSA08034` com `eboot.bin` e `sce_module/`)
   para o aparelho, por exemplo em `PlayStation 4/Shadow Of The Colossus/CUSA08809` no cartão SD
   ou no armazenamento interno.
3. Abra o app, escolha a pasta do jogo em **Jogo e saves**, toque em **PREPARAR AGORA** — o app gera
   o `boot-linked.bin` + `content.bin` **no próprio aparelho** (30–60 s, sem PC) — e depois toque em
   **JOGAR**. Dentro do jogo, o **menu rápido** (a gaveta lateral, como a do emulador Eden) abre com
   um arrasto da borda esquerda da tela, com a alça dourada na borda ou com **L3 + R3** no controle.

> **Som (opcional):** para ter áudio, copie `libSceUlt.sprx` e `libSceNgs2.sprx` do **seu próprio
> console PS4** (estão em `/system/exe`) para uma pasta no aparelho e escolha essa pasta em
> **Jogo e saves → Módulos do sistema (áudio)** antes de preparar. Sem eles o jogo roda, mas fica
> mudo. Esses arquivos nunca vêm no APK.

## Launcher

O app abre num launcher, como o do SotC-PC, feito para o controle do Odin 3 (direcional, A
confirma, B volta):

- **Jogar**: verifica a permissão, o jogo, a imagem preparada e o driver; escolhe o modo
  (Normal, Pro, Extremo, Personalizado); botão JOGAR.
- **Jogo e saves**: pasta do jogo (seletor de pastas ou busca automática em `PlayStation 4`),
  pasta `out` (opcional, se quiser usar a imagem gerada no PC), módulos do sistema para áudio
  (`libSceUlt.sprx` + `libSceNgs2.sprx` do próprio console), nome do jogador e idioma.
- **Imagem e FPS**: 30/60/ilimitado e FPS dinâmico, PS4 Pro, texturas, filtro 16x, FSR 1, nitidez,
  memória de vídeo, apresentação, mostrar FPS, efeitos (vinheta, névoa, SSAO, motion blur),
  pular logos e filme. O **uso de memória de vídeo** é automático por padrão: o nível acompanha a
  RAM do aparelho (econômico abaixo de 6 GB, médio abaixo de 9 GB, padrão acima disso) e, num
  aparelho com menos de 9 GB, o nível escolhido à mão é limitado ao automático.
- **Controles e som**: vibração, volume e canais.
- **Driver de vídeo**: os pacotes adrenotools embutidos, em `Download` (até três pastas abaixo) e
  em `files/drivers`; importar um `.zip`; opções `TU_DEBUG` do Turnip.
- **Avançado**: cvars do motor, variáveis de ambiente, leituras da GPU, TSO do FEX, autoteste,
  menu de depuração, limpar o cache de shaders e o relatório da última sessão.

As escolhas viram o ambiente do jogo (`SOTC_MODES`, `SOTC_CVARS`, `SOTC_FPS_*`, `SOTC_LOD_*`,
`BB_FSR1`...), como no PC. Os patches do `scripts/sotc_modes.py` (fps60game, grassbuf, af16,
correção do alocador de páginas) e a linha de comando do motor são aplicados na memória ao
carregar. O jogo roda num processo próprio (`:game`): fechar o jogo libera toda a memória dele.

## Menu rápido (gaveta lateral)

Um painel que desliza da borda esquerda, acessível por toque (arraste da borda / toque na alça
dourada) ou com **L3 + R3** no controle. As opções aplicam **ao vivo** durante o jogo:

- **FPS**: 30 / 60 / Ilimitado
- **Monitor de FPS**: Mostrado / Escondido (a barra de desempenho do Android)
- **Ampliação**: FSR 1 / Bilinear
- **Nitidez (RCAS)**: Alta / Média / Baixa / Desligada
- **Texturas**: Desligada / Alta / Máxima
- **Ritmo dos quadros**: Vblank / Suave
- **Sombras distantes**: Desligado / Ligado
- **Menu completo**: Abre o menu ImGui de tela cheia (navegável por toque)

As escolhas são salvas no `files/launcher_settings.json` e voltam no próximo lançamento. A dica
`L3 + R3 abre e fecha · toque fora fecha` aparece no rodapé da gaveta.

## Testar no aparelho

1. O jogo (o **seu** dump, `CUSA08809` ou `CUSA08034`, com `sce_sys/param.sfo` e `sce_module/`) fica
   onde está, por exemplo `SD/PlayStation 4/Shadow Of The Colossus/CUSA08809`. Uma atualização em
   `CUSA08809-patch`, ao lado, é aplicada por cima. Escolha a pasta em **Jogo e saves**.
2. O launcher pede "Acesso a todos os arquivos" para ler o jogo fora da pasta do app.
3. Toque em **PREPARAR AGORA**: o app lê o `eboot.bin` e os módulos PRX (`sce_module/`), resolve
   os imports e aplica as ~714 mil relocações, gerando `boot-linked.bin` + `content.bin` na pasta
   do app (`Android/data/io.github.ajncsystem.sotc/files/game/`). O resultado sai byte-a-byte
   igual ao gerado pelo SotC-PC no PC.

Se preferir usar a imagem gerada no PC (SotC-PC), copie-a para qualquer pasta e escolha em
**Jogo e saves**, ou para a pasta do app:

```powershell
adb push "E:\GAMES\Shadow Of The Colossus\SotC-PC\out\boot-linked.bin" /sdcard/Android/data/io.github.ajncsystem.sotc/files/game/boot-linked.bin
```

```powershell
adb push "E:\GAMES\Shadow Of The Colossus\SotC-PC\out\content.bin" /sdcard/Android/data/io.github.ajncsystem.sotc/files/game/content.bin
```

O resultado vai para o logcat (tags `SotC` e `SotC-RT`) e para `files/m3-report.txt` (botão
"Ver o relatório da última sessão" no launcher).

Duas ferramentas medem o aparelho: `tools/bench.ps1` (a taxa de quadros) e `tools/mem_probe.ps1`
(a taxa de quadros **e** a memória do processo do jogo, com uma captura da tela no fim). As duas
usam o mesmo começo de partida e não medem com o aparelho quente (o `mem_probe.ps1` recusa começar
acima de 60 °C: o Odin chega a 73 °C com três partidas seguidas).

Este projeto não contém o jogo, firmware nem chaves da Sony.
## Compilar

Clone com os submódulos de que o build precisa (não use `--recursive`: o FEX traz binários de
teste que o build não usa):

```powershell
git clone https://github.com/AjncSystem/ShadowOfTheColossus-Android.git
```

```powershell
git submodule update --init
```

```powershell
git -C externals/FEX submodule update --init --depth 1 External/unordered_dense External/rpmalloc External/xxhash External/fmt External/range-v3 Source/Common/cpp-optparse
```

```powershell
git -C externals/libadrenotools submodule update --init; git -C externals/zydis submodule update --init
```

Requisitos: Android SDK com NDK 28.2.13676358 e CMake 3.31.5, JDK 17+.
O `build.ps1` usa por padrão o SDK e o cache do Gradle em `E:\Hokkaido Fork`
(`ANDROID_HOME`, `GRADLE_USER_HOME` e `JAVA_HOME` mudam isso).

```powershell
.\build.ps1            # app\build\outputs\apk\debug\app-debug.apk
.\build.ps1 -Install   # instala no aparelho, abre e segue o logcat (tag SotC)
```

Antes de compilar, o `build.ps1` confere o SDK, o NDK, o JDK, o `glslangValidator`, o Python, o
`gzip`, os submódulos e o keystore de release; `.\build.ps1 -PreflightOnly` roda só essa
conferência, sem construir.

### Testes e estilo

Os testes de host cobrem o que nenhum compilador confere: o leitor da imagem de boot (ele mapeia
os dados do jogo no processo), as tabelas de patches de modo (endereços e bytes escritos à mão) e
as duas tabelas de NID -> símbolo:

```powershell
.\build.ps1 -Tests      # ou: .\tools\run_tests.ps1
```

O `run_tests.ps1` usa o CMake local; sem CMake no Windows, ele compila dentro do WSL (é onde
esta máquina tem o g++). O CI roda a mesma suíte (`ctest`).

O estilo do código próprio segue o `.clang-format` da raiz:

```powershell
.\tools\format.ps1           # formata o código próprio
.\tools\format.ps1 -Check    # só avisa o que está fora do estilo (o CI roda este)
```

As árvores de terceiros (`gpu/shadps4`, `gpu/third_party` e o runtime que vem do SotC-PC) ficam
de fora: formatá-las só enterraria as mudanças locais.

### Assinatura de release

O APK publicado é assinado com um keystore próprio, criado uma vez:

```powershell
python3 tools\make_release_keystore.py
```

O script gera `release.keystore` e `keystore.properties` (os dois fora do Git) com uma senha
aleatória, e o `build.ps1 -Release` passa a usá-los. **Guarde os dois arquivos em outro lugar:**
sem o keystore, o Android recusa qualquer atualização do app já instalado (a assinatura precisa
ser a mesma) e o jogo volta a exigir instalação do zero. A impressão digital do certificado
aparece em `gradlew :app:signingReport`.

O APK de debug não precisa de nada disso.

Dependências em `externals/`: SDL 3.4.20, libadrenotools e FEX (revisão
`f2b679f6028ce1c38875233aecfcf5d3f8ebecec`, com os submódulos `External/unordered_dense`,
`rpmalloc`, `xxhash`, `fmt`, `range-v3` e `Source/Common/cpp-optparse`). O `build.ps1` aplica
os patches de `patches/fex/` e precisa do `gzip` do Git for Windows e de um `python3` no PATH.

A biblioteca de vídeo (`app/src/main/cpp/gpu/`, do SotC-PC) também usa `externals/ext-boost`,
`externals/zydis` (v4.1.1), `externals/Vulkan-Headers` (v1.4.363), `externals/VulkanMemoryAllocator`
(v3.4.0) e `externals/robin-map` (v1.4.1), as versões com que o SotC-PC compila, e o
`glslangValidator` do MSYS2 CLANG64 para os shaders do host (`I:\msys64\clang64\bin`, ou
`SOTC_GLSLANG_DIR`). O runtime usa `externals/third_party/LibAtrac9`.

## Driver de vídeo

O APK embute os pacotes adrenotools que estiverem em `drivers/*.zip`. O padrão é
`drivers/Turnip_R3_barycentric_SotC.zip`: o Turnip de StevenMXZ (Mesa `main` + patches do Adreno
8xx) com `VK_KHR_fragment_shader_barycentric` e bits exatos por vértice (`patches/turnip/README.md`
diz como gerar). Com ele o port dispensa o geometry shader das baricêntricas: 26–28 FPS no Odin 3
contra 20–21 (`SOTC_TU_KHR_BARYCENTRIC=0` volta ao geometry shader). O Turnip Gen8 V38
(`drivers/Turnip_Gen8_V38.zip`) continua escolhível; ele não tem a extensão e usa o geometry shader. Os pacotes não estão no git: gere ou copie o seu para `drivers/` antes de
compilar; sem o padrão o app usa o driver Qualcomm do sistema. Outros pacotes (.zip com `meta.json`) aparecem na
página **Driver de vídeo** do launcher quando estão em `Download` ou são importados por ela.

## Licença

GPL-2.0-or-later (como o SotC-PC). SDL3: zlib. libadrenotools: BSD-2-Clause. Turnip/Mesa: MIT.
