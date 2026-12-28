<p align="center">
  <img src="assets/title.jpg" alt="Shadow of the Colossus — Android" width="100%">
</p>

# Shadow of the Colossus — Android

An Android ARM64 port of [Shadow of the Colossus — PC](https://github.com/AjncSystem/ShadowOfTheColossus-PC)
(the PS4 remake, CUSA08809 / CUSA08034).

**One APK, nothing else to install.** Install the APK, pick your game folder, and tap **PLAY**.
The app builds the game image on the device the first time (no PC needed) and starts the game.

<p align="center">
  <img src="docs/images/gameplay2.jpg" alt="Open world at 30 FPS on the AYN Odin 3 (v0.78.9)" width="100%">
</p>

> **Status (v0.82.1):** playable on the AYN Odin 3 (Snapdragon 8 Elite, Adreno 830, 12 GB) in its
> **default** performance mode (no maximum mode needed):
>
> - **30 FPS** in the open world (the game's own cap);
> - **26–27 FPS** while playing in front of the Shrine of Worship, the heaviest scene;
> - long sessions: the 6 GB memory limit works in the published APK **since v0.82.1** (in v0.80–v0.82 it was off by
>   mistake: please update). With Medium textures at 540p, a real 71-minute play session and
>   a 61-minute demo run had no closing. With the default settings (High, 720p) one session stayed active for about
>   2 hours. Free memory still gets low (0.36 GB at worst), so a closing is still possible: save often.
>
> Other Adreno 8xx devices should work but have not been tested. Please report what you see!

## Screenshots

| In game: on-screen controls and performance bar | Quick menu (side drawer) |
|---|---|
| ![Gameplay](docs/images/gameplay.jpg) | ![Quick menu](docs/images/quick-menu.jpg) |

| Trophy card | Trophies tab | Quit game |
|---|---|---|
| ![Trophy card](docs/images/trophy-card.jpg) | ![Trophies tab](docs/images/trophies-tab.jpg) | ![Quit game](docs/images/quit-game.jpg) |

| Automatic output on a 20:9 phone, a 16:10 tablet and a 4:3 tablet (simulated on the Odin 3) |
|---|
| ![Screens](docs/images/screens.jpg) |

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

1. Download the APK from the [latest release](https://github.com/AjncSystem/ShadowOfTheColossus-Android/releases) and install it.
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
- **Textures**: off / medium / high / max
- **Frame pacing**: vblank / smooth
- **Far shadows**: on / off
- **Touch controls**: automatic (hidden when a physical controller is connected), on, off
- **Controls layout**: edit the position and size of each on-screen button
- **Full menu**: the full settings menu

### Other

- **Automatic output resolution**: the largest 16:9 picture that fits the screen, up to 2560×1440, never stretched or
  cropped (black bars on other shapes). 720p, 1080p and 1440p can also be chosen by hand. Tested on simulated screens only.
- **Trophies**, as in the PC port: a card with icon and sound when you earn one, and a **Trophies** tab in the in-game
  menu with progress and dates. They stay on the device (no PlayStation Network) and count from v0.81 on.
- **Quit game**, last row of the side drawer: asks first, waits for a save in progress and returns to the launcher.
- Minimizing the app no longer closes the game: it picks up where it was when you come back.
- The game runs in its own process; closing it frees all its memory.

- If Android closes the game (for example because the device ran out of memory), the launcher shows
  why when you come back, with the game's memory a few seconds before.

## Known issues

- **Memory:** since v0.82.1 the port aims at 6 GB of RAM (game, its swap and GPU memory) and goes above it for a few
  seconds at area changes (highest measured: 7.0 GB). Before, it peaked at about 8.4 GB. See [Memory](#memory) below.
- **Crashes:** a SIGSEGV in the game's job threads is still possible in long sessions. v0.80 fixes one cause
  and has a probable fix for the others.
- **Heat:** with the default settings the Odin 3 reached 60 °C in about 5 minutes on a warm afternoon. Medium
  textures, 540p render and 720p output run cooler.
- **FPS:** 26–27 in front of the Shrine of Worship; 30 elsewhere.
- Rare GPU hang (`Vulkan device lost`) in long sessions.

## Development history

Everything below was measured on the **AYN Odin 3** (Snapdragon 8 Elite, Adreno 830, 12 GB RAM) in its
**default performance mode** (CPU capped at ~2.2 GHz; the maximum mode is not used, it runs too hot),
with the bundled Turnip driver and the Europe game (CUSA08809, 1.01 with update). The day-by-day work
log, with every measurement, is in Portuguese in [docs/RELATORIO.md](docs/RELATORIO.md); the summary
is in [docs/REGISTRO.md](docs/REGISTRO.md).

### Releases

| Version | Date | What changed |
|---|---|---|
| v0.77 – v0.77.1 | 25–28 Nov 2026 | First public builds, on the SotC-PC 0.77 runtime |
| v0.78 | 1 Dec | SotC-PC 0.78 runtime; FPS ~20 → ~26; colored dots on rocks and the stained Shrine facade fixed; minimizing no longer closes the game; new in-game UI; "pick the folder and play" (the image is built on the device) |
| v0.78.1 | 1 Dec | Launcher in English and Portuguese, as in the PC port |
| v0.78.2 | 1 Dec | Six languages (pt, en, es, zh, ko, ru) in the launcher and the in-game menu; CJK menu font |
| v0.78.3 | 1 Dec | ~20% more FPS at the Shrine (19.0 → ~23): asynchronous second-queue copies, lighter GPU-mark lock |
| v0.78.4 | 1 Dec | New look (cards, sections, large fonts, scrolling menu); automatic updates in the launcher |
| v0.78.5 | 1 Dec | Game in Portuguese (language 15 was Norwegian); file-permission prompt |
| v0.78.6 | 1 Dec | Launcher artwork, translucent panels |
| v0.78.7 | 1 Dec | Direct reads of GPU results from unified memory: open world 30 FPS, Shrine 26–27 |
| v0.78.8 | 1 Dec | −14% CPU at the same FPS (no lock spinning); in-game grass options applied; PS4 Pro modes removed |
| v0.78.9 | 1 Dec | Memory leak fixed (PC PR #219); more memory headroom by default; game-exit reason and memory readers; APK 18.2 → 11.6 MB |
| v0.78.10 | 16 Dec | PLAY button on top, new icon, launcher settings that stick |
| v0.79 | 17 Dec | Far fewer closings in long sessions (smaller buffer arenas, heap guard) |
| v0.79.1 | 17 Dec | Safe buffer readbacks (fixes one source of job-thread crashes) |
| v0.80 | 23 Dec | 6 GB memory target; FEX call/return overflow fixed; ordered vector and `memcpy` copies; Medium textures |
| v0.81 | 23 Dec | Trophies (from SotC-PC) with card, sound and tab; "Quit game" in the in-game menu; texture level fixed in the in-game menu, with Medium |
| v0.82 | 23 Dec | Automatic output resolution from the device's screen (phones and tablets of any shape), 1440p output |
| **v0.82.1** | 23 Dec | Fix: the 6 GB memory limit was off in the published v0.80–v0.82; it now works in the release APK |

### Performance

The frame is limited by the CPU of the draw thread (the GPU is ~80% busy), not by the GPU.

| Change | Result (Shrine, camera still, default mode) |
|---|---|
| Starting point (v0.77) | ~19–20 FPS |
| Fewer recorder wake-ups, command-processor drain target, submit every 64 draws on Adreno | ~+3 FPS |
| Second GPU queue in our Turnip build for read-back copies (`SOTC_RB_QUEUE2`) | ~+1.5 FPS |
| Android performance hint (ADPF) for the game threads | steadier clocks |
| DrawReplay (from SotC-PC 0.78) fixed for Adreno and on | less work per frame |
| Asynchronous second-queue copies (`SOTC_RB_Q2_ASYNC`) | 19.0 → 22.0 |
| `pthread_rwlock` for the GPU-modified marks | 22.0 → 22.8 |
| **Direct reads of finished GPU results** from unified memory (`SOTC_RB_DIRECT`; 267,216 copies verified byte by byte) | 25.0 → **29.9** (automatic test); played: open world 30, Shrine 26–27 |
| No lock spinning (`SOTC_MUTEX_SPIN_US=0`) | same FPS, game CPU 5.60 → 4.82 cores (−14%) |

Tried and **not** kept (measured, A/B on the same scene): recorder wake-ups every 32 (noise), recorder
spin 300 µs (noise), submitting less often (18.6 vs 22.5, worse), longer fault grace (23.3 vs 25.9),
small buffers copied without page tracking (no gain), pushing read-backs after culling (no gain), forced
Turnip `sysmem`/`gmem` rendering (24.3 / 18.9 vs ~25), thread affinity (worse), userfaultfd
write-protect (not available on the 6.6 kernel), visibility map written in place (`SOTC_VIS_DIRECT`, −4
FPS), an ahead-of-time port of the game code (Daedalus AOT: 12–16 FPS vs ~23 here, same scene).

### Memory

Breakdown measured before v0.80 on the device (attract demo, default settings): the PS4 game's own memory ~5.7 GB
(3.4 GB in RAM, 2.3 GB compressed in swap), the GPU's copy of the game's buffers ~2.5–2.8 GB, textures
~1.3 GB, the port itself (heap, FEX) ~0.5 GB. When free memory drops under ~0.5 GB Android's low memory
killer ends the game (SIGKILL: the game cannot log it).

**Benchmark:** `tools/attract_bench.sh <minutes> [env]` holds X to skip the intro film and lets the title
screen's attract demo run (Agro and Wander across the map, same route every time), logging RAM, swap,
free memory and FPS every 30 s. The game's memory reader (`SotC-Mem` in logcat, `files/memlog.txt`) and
the launcher's exit reason (Android's `ApplicationExitInfo`) tell when and why the game ended.

15-minute runs of the attract demo:

| Configuration | Closed by Android | Free memory (typical) | FPS |
|---|---|---|---|
| v0.78.8 (leak present) | 2 times | 0.3–1.0 GB | 29–30 |
| + leak fix (PC PR #219) | 0–1 per run | 0.45–0.6 GB | 29–30 |
| + "medium" memory profile | 1 (13.5 min) | 0.3–0.5 GB | 27–30 |
| **+ "economical" profile = v0.78.9 default** | 0 and 1 in two runs | **0.6–1.2 GB** | 29–30 |

What changed in v0.78.9 and why:

- **Leak fix (PC PR #219, `SOTC_CP_FREE_TASKS=1`):** the frames of nested command-buffer tasks were never
  freed (~60 MB/min on the PC). The PC turned the fix off in 0.60.6 suspecting it of colored garbage; its
  own later investigation (T31) found the cause elsewhere (hot read-backs, off here) and cleared it.
- **More headroom:** the normal memory profile now uses the economical texture-collection threshold
  (35% instead of 60%) and buffer-cache limits. Textures look the same in screenshots of the same route.

Tried for memory and **not** kept:

- Stricter buffer-cache eviction alone: it frees memory but the game binds it again (3.1 GB evicted,
  2.4 GB rebound in 11 min); the cache stays at ~2.5–2.8 GB of data in use.
- Importing the game's memory into Vulkan instead of a GPU copy (`SOTC_ARENA_IMPORT=1`, off): it removes
  the copy, but pinned pages can no longer go to swap, so free memory ended the same (0.7–1.1 GB); it
  also corrupted game memory when the game remapped pages under in-flight GPU work. A GPU wait before
  each unmap (`SOTC_IMPORT_UNMAP_WAIT`) removed the corruption, but a GPU hang remained at area changes.
  Kept in the code, off by default.

### Image fixes

- Colored dots on rocks and a stained Shrine facade: caused by the imported buffer arenas; off by default.
- Flat polygons flashing: `WRITE_DATA` advances the fence epoch again.
- DrawReplay broke the image on Adreno until its "changed?" test moved to `ExecuteBackOp`.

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
