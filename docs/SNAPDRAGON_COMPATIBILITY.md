# Snapdragon / Adreno Compatibility Matrix for SotC-Android

## Overview

This document tracks compatibility across Snapdragon SoCs for the SotC-Android port. The port relies on:
- **Turnip (Mesa freedreno)** — Vulkan driver for Adreno
- **VK_EXT_external_memory_host** via KGSL user-address import — guest memory mapping (all generations)
- **VK_KHR_fragment_shader_barycentric** — eliminates geometry shader (~20% GPU time, Adreno 830+ only)

---

## Adreno Generations & Snapdragon Mapping

| Adreno | Snapdragon SoCs | Mesa Support | KGSL Import | Barycentric | Status |
|--------|-----------------|--------------|-------------|-------------|--------|
| **Adreno 640** | 845 | ✅ | ✅ | ❌ | Untested |
| **Adreno 650** | 855, 855+, 765, 765G, 768G | ✅ | ✅ | ❌ | Untested |
| **Adreno 660** | 865, 865+, 870 | ✅ | ✅ | ❌ | Untested |
| **Adreno 642L** | 778G, 780G, 782G | ✅ | ✅ | ❌ | Untested |
| **Adreno 730** | 8 Gen 1, 8+ Gen 1 | ✅ | ✅ | ❌ | Untested |
| **Adreno 740** | 7 Gen 1 | ✅ | ✅ | ❌ | Untested |
| **Adreno 735/745** | 7+ Gen 2 | ✅ | ✅ | ❌ | Untested |
| **Adreno 740** | 8 Gen 2 | ✅ | ✅ | ❌ | Untested |
| **Adreno 750** | 8 Gen 2 (leading), 8 Gen 3 | ✅ | ✅ | ❌ | **Target: Pixel 9, Galaxy S24** |
| **Adreno 830** | 8 Elite (Gen 4) | ✅ | ✅ | ✅ | **Reference: AYN Odin 3** |

---

## Feature Support by Generation

### VK_EXT_external_memory_host (Guest Memory Import)
**All generations** — This is a KGSL kernel driver feature, not GPU hardware. The patch `sotc_guest_import.py` implements it via `IOCTL_KGSL_GPUOBJ_IMPORT` with `KGSL_USER_MEM_TYPE_ADDR`. Works on any device with a KGSL kernel that supports user-address import (Android 12+ kernels generally do).

**Requirement**: `SOTC_PC_MEMORY=1` + buffer cache linked to import (see Roadmap item #1).

### VK_KHR_fragment_shader_barycentric (Geometry Shader Elimination)
**Adreno 830 (8 Elite) only** — Hardware support for per-vertex attribute interpolation in fragment shader. The patch `sotc_barycentric.py` exposes this in Turnip.

**Impact**: ~20% GPU time reduction (geometry shader → barycentric). Without it, geometry shader runs on all other Adreno.

**Workaround for older Adreno**: Accept geometry shader cost (~31 ms → ~25 ms GPU with barycentric). Still playable at 30 FPS if CPU fast paths land.

---

## Build Strategy: Multi-Target Turnip

Since we can't dynamically detect GPU at runtime and load different Turnip builds (libadrenotools loads one `libturnip.so`), we need **separate APK variants** or a **fat Turnip build** with runtime feature detection.

### Option A: Fat Turnip Build (Recommended)
Build Turnip with **both** patches applied. At runtime:
- `vkGetPhysicalDeviceFeatures2` → check `fragmentShaderBarycentric`
- If supported → use barycentric path (no geometry shader)
- If not → fall back to geometry shader path

**Pros**: Single APK, works everywhere
**Cons**: Slightly larger binary, geometry shader code still compiled in

### Option B: Per-Generation APK Variants
Build separate `libturnip.so` per Adreno generation, select at install time via Play Feature Delivery or multiple APKs.

**Pros**: Optimal binary size per device
**Cons**: Complex distribution, Play Console setup

### Option C: Runtime Turnip Selection (libadrenotools)
Modify libadrenotools to detect Adreno generation and load matching `libturnip_<gen>.so`.

**Pros**: Single APK, optimal per device
**Cons**: Requires libadrenotools changes, multiple .so files in APK

---

## Recommended Approach: Fat Turnip + Runtime Detection

### 1. Apply Both Patches to Mesa Main
```bash
# In Mesa source root
python3 patches/turnip/sotc_guest_import.py
python3 patches/turnip/sotc_barycentric.py
```

### 2. Add Runtime Feature Detection in shadPS4
In `video_core/renderer_vulkan/vk_instance.cpp` or similar:
```cpp
bool has_barycentric = false;
VkPhysicalDeviceFeatures2 features2{};
features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
VkPhysicalDeviceFragmentShaderBarycentricFeaturesKHR bary{};
bary.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADER_BARYCENTRIC_FEATURES_KHR;
features2.pNext = &bary;
vkGetPhysicalDeviceFeatures2(phys_dev, &features2);
has_barycentric = bary.fragmentShaderBarycentric;
```

### 3. Conditional Pipeline Creation
- If `has_barycentric` → create pipelines without geometry shader, use barycentric interpolation
- Else → use existing geometry shader pipelines

---

## Firebase Test Lab Target Devices

| Device | Model | Adreno | Android | API | Status |
|--------|-------|--------|---------|-----|--------|
| **Pixel 9** | cheetah | 750 | 15 | 35 | Configured in CI |
| **Galaxy S24** | cm3q | 750 | 15 | 35 | Configured in CI |
| **Pixel 8** | shiba | 740 | 14 | 34 | Add if needed |
| **Galaxy S23** | dm3q | 740 | 14 | 34 | Add if needed |
| **OnePlus 12** | — | 750 | 14 | 34 | Add if needed |
| **Xiaomi 14** | — | 750 | 14 | 34 | Add if needed |

**Note**: Adreno 750 (8 Gen 2/3) does NOT have barycentric hardware. Tests will run with geometry shader fallback. This is valuable for measuring baseline performance.

---

## Memory Considerations by Device RAM

| Device RAM | Expected RSS (Import ON, Cache Linked) | Expected RSS (Import OFF) | Viable? |
|------------|----------------------------------------|---------------------------|---------|
| 12 GB (Odin 3) | ~5.5 GB | ~7.8 GB | ✅ Comfortable |
| 8 GB (S24, Pixel 9) | ~5.5 GB | ~7.8 GB | ⚠️ Tight (needs cache link) |
| 6 GB | ~5.5 GB | ~7.8 GB | ❌ Likely LMK |
| 4 GB | — | — | ❌ Not viable |

**Action**: Complete Roadmap item #1 (buffer cache → import link) before targeting 8 GB devices.

---

## Thermal & Performance Targets

| Adreno | GPU Time (Barycentric) | GPU Time (Geometry Shader) | CPU Draw Thread Target | Thermal Throttle Risk |
|--------|------------------------|----------------------------|------------------------|----------------------|
| 830 | ~8 ms | ~13 ms | ≤27 ms | Low (8 Elite efficient) |
| 750 | N/A | ~15-18 ms | ≤27 ms | Medium |
| 740 | N/A | ~18-22 ms | ≤27 ms | Medium-High |
| 660 | N/A | ~22-28 ms | ≤27 ms | High |
| 650 | N/A | ~25-32 ms | ≤27 ms | High |

**Key insight**: CPU fast paths (Roadmap item #2) are **critical** for all non-830 devices. The draw thread must stay ≤27 ms for 30 FPS.

---

## Next Steps

### Immediate (This Week)
1. [ ] Build fat Turnip with both patches applied
2. [ ] Add runtime barycentric detection in shadPS4
3. [ ] Test on Odin 3 (Adreno 830) with barycentric ON/OFF to measure delta
4. [ ] Configure GCP secrets for Firebase Test Lab (Pixel 9, S24)

### Short Term (Q1 2027)
1. [ ] Complete buffer cache → import link (Roadmap #1) — enables 8 GB devices
2. [ ] Implement CPU fast paths (Roadmap #2) — enables 30 FPS thermal stability
3. [ ] Run Firebase Test Lab on Pixel 9 + S24 (Adreno 750 baseline)
4. [ ] Document Adreno 750 performance numbers

### Medium Term (Q2 2027)
1. [ ] Test on Adreno 740/730 devices (community reports)
2. [ ] Profile memory on 6 GB devices with economic profile
3. [ ] Consider per-generation APK variants if fat binary too large

---

## Community Testing Program

Since we only have Odin 3 (Adreno 830), we need community help for other devices:

### How to Contribute
1. Install debug APK from GitHub Releases
2. Run with `SOTC_PC_MEMORY=1 SOTC_GPU_TIMES=1`
3. Play for 10+ minutes, note:
   - FPS (stable 30? drops?)
   - Temperature (°C)
   - RAM usage (from drawer menu or `adb shell dumpsys meminfo`)
   - Any crashes (logcat `SotC-RT:V`)
4. Open GitHub Issue with device model, Adreno, Android version, findings

### Issue Template
```markdown
**Device**: [e.g., Galaxy S24, Snapdragon 8 Gen 3]
**Adreno**: [e.g., 750]
**Android**: [e.g., 15, API 35]
**RAM**: [e.g., 8 GB]
**Settings**: Resolution, FPS cap, FSR, etc.
**FPS**: [e.g., 28-30 stable, drops to 22 in fights]
**Temp**: [e.g., 45°C after 10 min]
**RSS**: [e.g., 5.2 GB]
**Crashes**: [e.g., none / crash on load / crash after 5 min]
**Logcat**: [attach relevant lines]
```

---

## References

- [Mesa freedreno Adreno support matrix](https://docs.mesa3d.org/drivers/freedreno.html)
- [KGSL user-address import](https://github.com/StevenMXZ/Adreno-Tools-Drivers)
- [VK_KHR_fragment_shader_barycentric spec](https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VK_KHR_fragment_shader_barycentric.html)
- [SotC-Android Roadmap](ROADMAP.md)
- [Firebase Test Lab Setup](FIREBASE_TESTLAB_SETUP.md)