// sotc-android: SOTC_LOAD_CAP_MB (default 0 = off): a hard ceiling for an area change. Before a
// new image or a new own-memory arena is created, if the device's available memory
// (MemAvailable) is under that many MiB: the collectors are asked to free now (the texture
// cache's emergency collection and the buffer cache's cold eviction, both at their next safe
// point), and the GPU thread waits in 10 ms steps while memory stays low, at most
// SOTC_LOAD_CAP_WAIT_MS (default 400) per second, so the kernel reclaims and the deferred
// releases land before the load allocates more. The area change at ~1370 s allocated ~0.8 GB
// in one second (6r); the low-memory killer closed the game there.
#pragma once

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>

namespace SotcLoadCap {

inline unsigned long long CapMb() {
    static const unsigned long long v = [] {
        const char* e = std::getenv("SOTC_LOAD_CAP_MB");
        return e ? std::strtoull(e, nullptr, 10) : 0ull;
    }();
    return v;
}

inline unsigned long long WaitBudgetMs() {
    static const unsigned long long v = [] {
        const char* e = std::getenv("SOTC_LOAD_CAP_WAIT_MS");
        return e ? std::strtoull(e, nullptr, 10) : 400ull;
    }();
    return v;
}

inline std::atomic<bool> evict_now{false};   ///< read by BufferCache::MaybeEvictCold
inline std::atomic<bool> collect_now{false}; ///< read by TextureCache::RunGarbageCollector
inline std::atomic<unsigned long long> waits{0}, waited_ms{0}, triggers{0};

/// MemAvailable in MiB, read at most every 20 ms (0 if unknown).
inline unsigned long long AvailMb(bool fresh = false) {
    using clock = std::chrono::steady_clock;
    static thread_local clock::time_point next{};
    static thread_local unsigned long long last = 0;
    const auto now = clock::now();
    if (!fresh && now < next) {
        return last;
    }
    next = now + std::chrono::milliseconds(20);
    if (FILE* f = std::fopen("/proc/meminfo", "r")) {
        char line[128];
        while (std::fgets(line, sizeof(line), f)) {
            unsigned long long kb = 0;
            if (std::sscanf(line, "MemAvailable: %llu kB", &kb) == 1) {
                last = kb >> 10;
                break;
            }
        }
        std::fclose(f);
    }
    return last;
}

/// Called before a new image or arena. Cheap when the cap is off or memory is fine.
inline void BeforeAllocate() {
    const unsigned long long cap = CapMb();
    if (!cap) {
        return;
    }
    const unsigned long long avail = AvailMb();
    if (!avail || avail >= cap) {
        return;
    }
    triggers.fetch_add(1, std::memory_order_relaxed);
    evict_now.store(true, std::memory_order_relaxed);
    collect_now.store(true, std::memory_order_relaxed);
    using clock = std::chrono::steady_clock;
    static thread_local clock::time_point window_start{};
    static thread_local unsigned long long window_ms = 0;
    const auto now = clock::now();
    if (now - window_start > std::chrono::seconds(1)) {
        window_start = now;
        window_ms = 0;
    }
    const unsigned long long budget = WaitBudgetMs();
    bool counted = false;
    while (window_ms < budget && AvailMb(true) < cap) {
        if (!counted) {
            waits.fetch_add(1, std::memory_order_relaxed);
            counted = true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        window_ms += 10;
        waited_ms.fetch_add(10, std::memory_order_relaxed);
    }
}

} // namespace SotcLoadCap
