// SPDX-License-Identifier: GPL-2.0-or-later
// sotc: settings the in-game menu changes while playing (bbport_overlay.cpp, "Quick settings").
// -1: the value from the environment at start (the launcher's choice); else the menu's.
#pragma once

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace SotcLive {

/// High quality textures: how many reports a texture bank stays sampled (SOTC_LOD_LINGER).
inline std::atomic<int> lod_linger{-1};

/// Upscaler: 1 FSR 1, 0 bilinear (BB_FSR1). RCAS sharpening: attenuation in thousandths (0 high,
/// 250 medium, 600 low), -2 off (BB_RCAS=0). -1: the launcher's at start.
inline std::atomic<int> fsr1{-1};
inline std::atomic<int> rcas{-1};

/// Far sun shadow cascades drawn on alternate frames (SOTC_SHADOW_REUSE): 0 off, 1 on.
inline std::atomic<int> shadow_reuse{-1};

/// Grass multipliers (SOTC_GRASS): grass distance, grass height, weed distance, weed height,
/// grass detail. Below 0: the environment's.
inline std::atomic<float> grass[5]{-1.f, -1.f, -1.f, -1.f, -1.f};

/// Texture level: 0 off, 1 medium, 2 high, 3 maximum (the launcher's order). -1: the launcher's.
inline std::atomic<int> texture_level{-1};

/// The finest mip a texture level asks for: SOTC_LOD_LEVELS=<medium>,<high>,<maximum>, from the
/// launcher (it depends on the device's profile). Without it: the light profile's.
inline int TextureMip(int level) {
    static const auto mips = [] {
        struct { int v[3] = {3, 2, 1}; } m;
        int a, b, c;
        const char* e = std::getenv("SOTC_LOD_LEVELS");
        if (e && std::sscanf(e, "%d,%d,%d", &a, &b, &c) == 3) {
            m.v[0] = a & 0xf, m.v[1] = b & 0xf, m.v[2] = c & 0xf;
        }
        return m;
    }();
    return mips.v[level <= 1 ? 0 : level == 2 ? 1 : 2];
}

/// The texture level in use: the in-game menu's, else the launcher's (SOTC_TEXTURE_LEVEL).
inline int TextureLevel() {
    static const int start = [] {
        const char* linger = std::getenv("SOTC_LOD_LINGER");
        if (!linger || std::atoi(linger) <= 0) {
            return 0;
        }
        const char* v = std::getenv("SOTC_TEXTURE_LEVEL");
        return !v ? 2 : !std::strcmp(v, "medium") ? 1 : !std::strcmp(v, "max") ? 3 : 2;
    }();
    const int live = texture_level.load(std::memory_order_relaxed);
    return live >= 0 ? live : start;
}

} // namespace SotcLive
