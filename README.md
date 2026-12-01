<p align="center">
  <img src="assets/logo.png" alt="Shadow of the Colossus — Android" width="160">
</p>

# Shadow of the Colossus — Android

An Android ARM64 port of [Shadow of the Colossus — PC](https://github.com/AjncSystem/ShadowOfTheColossus-PC)
(the PS4 remake, CUSA08809 / CUSA08034).

**One APK, nothing else to install.** Install the APK, pick your game folder, and tap **PLAY**.
The app builds the game image on the device the first time (no PC needed) and starts the game.

<p align="center">
  <img src="docs/images/gameplay2.jpg" alt="Gameplay on the AYN Odin 3" width="100%">
</p>

> **Status (v0.78.5):** playable on the AYN Odin 3 (Snapdragon 8 Elite, Adreno 830).
> About 24–27 FPS in the open field with the device in its default performance mode, target 30 FPS.
> Other Adreno 8xx devices should work but have not been tested. Please report what you see!

## Screenshots

| In game: on-screen controls and performance bar | Quick menu (side drawer) |
|---|---|
| ![Gameplay](docs/images/gameplay.jpg) | ![Quick menu](docs/images/quick-menu.jpg) |

| Launcher |
|---|
| ![Launcher](docs/images/launcher.jpg) |

## Requirements

- An Android device with an **Adreno 8xx GPU** (Snapdragon 8 Elite class). Tested on the AYN Odin 3.
- **Android 12 or newer**, ARM64.
- **12 GB of RAM recommended.** The game process uses about 6 GB; devices with 8 GB may close the game in long sessions.
- **Your own dump** of the PS4 game: the `CUSA08809` (Europe) or `CUSA08034` (USA) folder with `eboot.bin`,
  `sce_module/` and `sce_sys/`. An update in a `CUSA08809-patch` folder next to it is applied on top.

This project does not contain the game, firmware or any Sony keys.

## Install

1. Download `app-release.apk` from the [latest release](https://github.com/AjncSystem/ShadowOfTheColossus-Android/releases) and install it.
   If you installed a build signed with a different key, uninstall it first.
2. Copy your game folder to the device (SD card or internal storage), for example
   `PlayStation 4/Shadow Of The Colossus/CUSA08809`.
3. Open the app, allow **access to all files**, and pick the game folder in **Game and saves**.
   The app can also search the device for it.
4. Tap **PLAY**. The first time, the app prepares the game image (`boot-linked.bin` + `content.bin`)
   on the device, which takes from a few seconds to a minute. Then the game starts.

That's it. The video driver (a custom Turnip build) is included in the APK.

**Updates:** from v0.78.4 on, the launcher checks GitHub at start and offers new versions: tap **Update**, allow
"install unknown apps" for it the first time, and confirm. Saves and settings are kept.

> **Sound (optional):** to get audio, copy `libSceUlt.sprx` and `libSceNgs2.sprx` from **your own PS4**
> (they are in `/system/exe`) to a folder on the device and pick it in
> **Game and saves → System modules (audio)**. Without them the game runs silent.
> These files are never shipped with the APK.

> **Language:** the launcher and the in-game menu follow the device's language: Português, English,
> Español, 简体中文, 한국어 or Русский.
> Change it in **Game and saves → Launcher language**, as in the PC port.

## Features

### Launcher

Built for a gamepad (D-pad to move, A to confirm, B to go back) and for touch.

| Page | What it does |
|---|---|
| **Play** | Checks file access, the game, the prepared image and the driver; game mode; the **PLAY** button. |
| **Game and saves** | Game folder (picker or automatic search), sound modules, player name, game language and launcher language. |
| **Image and FPS** | 30 / 60 / unlimited FPS, textures, 16x filtering, FSR 1, sharpening, video memory, effects (vignette, fog, SSAO, motion blur), skip logos and intro movie. |
| **Controls and sound** | Vibration, volume and channels. |
| **Video driver** | The built-in drivers, or import your own adrenotools `.zip`. |
| **Advanced** | Engine cvars, environment variables, clear the shader cache, last session report. |

### Quick menu (in game)

Swipe from the left edge, tap the small handle on the left edge, or press **L3 + R3** on the controller.
Changes apply live and are saved for the next session.

- **FPS**: 30 / 60 / unlimited
- **FPS monitor**: show or hide the performance bar (FPS, CPU, GPU, RAM, VRAM, battery, play time, version)
- **Upscaling**: FSR 1 / bilinear
- **Sharpening (RCAS)**: high / medium / low / off
- **Textures**: off / high / max
- **Frame pacing**: vblank / smooth
- **Far shadows**: on / off
- **Touch controls**: automatic (hidden when a physical controller is connected), on, off
- **Controls layout**: edit the position and size of each on-screen button
- **Full menu**: the full settings menu

### Other

- Minimizing the app no longer closes the game: it picks up where it was when you come back.
- The game runs in its own process; closing it frees all its memory.

## Known issues

- Long sessions can close the game on devices with less RAM (memory use is about 6 GB).
- The grass options in the full menu (shadows and fade) are not applied on Android yet.
- FPS is below 30 in heavy areas; work in progress.

## Build

Clone with the submodules the build needs (do not use `--recursive`):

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

Requirements: Android SDK with NDK 28.2.13676358 and CMake 3.31.5, JDK 17+, Python 3, `gzip`
(Git for Windows) and `glslangValidator` (MSYS2 CLANG64, or set `SOTC_GLSLANG_DIR`).

```powershell
.\build.ps1            # debug APK: app\build\outputs\apk\debug\app-debug.apk
```

```powershell
.\build.ps1 -Release   # signed release APK (needs release.keystore + keystore.properties)
```

```powershell
.\build.ps1 -Tests     # host tests
```

The video driver packages in `drivers/*.zip` are embedded in the APK; they are not in git.
See [patches/turnip/README.md](patches/turnip/README.md) for how to build the Turnip driver used by the port.
Architecture and measurements: [docs/PLANO.md](docs/PLANO.md). Work log (Portuguese): [docs/RELATORIO.md](docs/RELATORIO.md).

## Credits

- [ShadowOfTheColossus-PC](https://github.com/AjncSystem/ShadowOfTheColossus-PC): the runtime and video library this port is built on.
- [shadPS4](https://github.com/shadps4-emu/shadPS4), [FEX-Emu](https://github.com/FEX-Emu/FEX),
  [Mesa / Turnip](https://gitlab.freedesktop.org/mesa/mesa), Turnip builds by StevenMXZ,
  [libadrenotools](https://github.com/bylaws/libadrenotools), [SDL](https://github.com/libsdl-org/SDL).

## License

GPL-2.0-or-later (like SotC-PC). Menu fonts for Chinese and Korean: subsets of Noto Sans CJK, SIL OFL 1.1. SDL3: zlib. libadrenotools: BSD-2-Clause. Turnip/Mesa: MIT.
