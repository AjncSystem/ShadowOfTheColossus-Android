// SPDX-License-Identifier: GPL-2.0-or-later
#include <sys/uio.h>
#include <unistd.h>
#include "bbport_write_log.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#ifdef _WIN32
#include <windows.h>
#undef near
#else
#include <ucontext.h>
#include <unistd.h>
#endif
#if defined(__x86_64__) || defined(_M_X64)  // sotc-android: x86 intrinsics
#include <x86intrin.h>
#endif

namespace BbWriteLog {
namespace {
struct Entry {
    std::uint64_t address, size, first, tsc;
    std::uint32_t source, tid;
};
constexpr std::size_t Size = 1 << 18;  // sotc-android: 12 MiB (was 48); the RAM budget is tight
std::array<Entry, Size> ring;
std::atomic<std::uint64_t> head{0};
// Writes that contained the suspicious qword (see Note), with the exact address.
std::array<Entry, 256> hits;
std::atomic<std::uint64_t> hits_head{0};
constexpr std::uint64_t Pattern = 0x0000005300000000ull;

void Push(std::array<Entry, Size>& r, std::atomic<std::uint64_t>& h, const Entry& e) {
    r[h.fetch_add(1, std::memory_order_relaxed) % r.size()] = e;
}
}  // namespace

void Record(std::uint64_t address, const void* data, std::uint64_t size, Source source);
void DumpNear(const std::uint64_t* regs);
int Mode();

namespace {
std::array<Entry, Size> marks;
std::atomic<std::uint64_t> marks_head{0};
}  // namespace

void Mark(std::uint64_t address, std::uint64_t size, std::uint32_t source, std::uint64_t extra) {
    static thread_local const std::uint32_t tid = static_cast<std::uint32_t>(gettid());
    // The same buffers are bound again every frame: a repeat only refreshes the time of its entry,
    // so the ring reaches further back (it kept 1.5 s without this).
    static thread_local std::array<std::uint64_t, 8192> recent{};  // ring index + 1
    const std::uint64_t key = (address ^ (size << 20) ^ source ^ extra) * 0x9e3779b97f4a7c15ull;
    std::uint64_t& slot = recent[key >> 51];
    if (slot && marks_head.load(std::memory_order_relaxed) - (slot - 1) < Size) {
        Entry& e = marks[(slot - 1) % Size];
        if (e.address == address && e.size == size && e.source == source && e.first == extra &&
            e.tid == tid) {
            e.tsc = __rdtsc();
            return;
        }
    }
    const std::uint64_t at = marks_head.fetch_add(1, std::memory_order_relaxed);
    marks[at % Size] = Entry{address, size, extra, __rdtsc(), source, tid};
    slot = at + 1;
}

int Mode() {
    static const int mode = [] {
        const char* env = std::getenv("BB_WRITE_LOG");
        return env ? std::atoi(env) : 0;
    }();
    return mode;
}

bool Enabled() {
    return Mode() == 1;
}

void NoteIntent(std::uint64_t address, const void* data, std::uint64_t size, Source source) {
    if (Mode() == 2) {
        Record(address, data, size, source);
    }
}

void Note(std::uint64_t address, const void* data, std::uint64_t size, Source source) {
    if (Enabled()) {
        Record(address, data, size, source);
    }
}

void Record(std::uint64_t address, const void* data, std::uint64_t size, Source source) {
    // Per-source totals every 10 s (which kind of write runs when the guest's data breaks).
    static std::atomic<std::uint64_t> counts[32], byte_totals[32], last_report{0};
    const std::uint32_t slot = source < 32 ? source : 31;
    counts[slot].fetch_add(1, std::memory_order_relaxed);
    byte_totals[slot].fetch_add(size, std::memory_order_relaxed);
    const std::uint64_t tsc_now = __rdtsc();
    std::uint64_t prev = last_report.load(std::memory_order_relaxed);
    if (tsc_now - prev > 30'000'000'000ull && last_report.compare_exchange_strong(prev, tsc_now)) {
        std::string line = "Write log totals:";
        for (std::uint32_t i = 0; i < 32; ++i) {
            if (const std::uint64_t c = counts[i].exchange(0)) {
                line += " src" + std::to_string(i) + "=" + std::to_string(c) + "/" +
                        std::to_string(byte_totals[i].exchange(0) >> 10) + "KiB";
            }
        }
        std::fprintf(stderr, "%s\n", line.c_str());
    }
    static thread_local const std::uint32_t tid = static_cast<std::uint32_t>(gettid());
    Entry e{address, size, 0, __rdtsc(), source, tid};
    std::memcpy(&e.first, data, size < 8 ? size : 8);
    Push(ring, head, e);
    // Only small writes are scanned: scanning downloads of megabytes delays them enough to hide
    // the race this log is for.
    if (size > 64) {
        return;
    }
    const auto* bytes = static_cast<const unsigned char*>(data);
    for (std::uint64_t at = (8 - (address & 7)) & 7; at + 8 <= size; at += 8) {
        std::uint64_t v;
        std::memcpy(&v, bytes + at, 8);
        if (v == Pattern) {
            Entry hit = e;
            hit.address = address + at;
            hit.first = v;
            hits[hits_head.fetch_add(1, std::memory_order_relaxed) % hits.size()] = hit;
        }
    }
}
}  // namespace BbWriteLog

extern "C" void bbgpu_dump_guest_writes(void* ucontext) {
    using namespace BbWriteLog;
    if (Mode() == 0) {
        return;
    }
#ifdef _WIN32
    // The loader passes EXCEPTION_POINTERS (see signal_context.cpp).
    const CONTEXT* c = static_cast<const EXCEPTION_POINTERS*>(ucontext)->ContextRecord;
    const std::uint64_t regs[] = {c->Rax, c->Rbx, c->Rcx, c->Rdx, c->Rsi, c->Rdi, c->R14, c->R15};
#elif defined(SOTC_ANDROID)
    // sotc-android: the game's registers live in the FEX thread state, not in this ARM64 frame.
    (void)ucontext;
    const std::uint64_t regs[8] = {};
#else
    const auto* uc = static_cast<const ucontext_t*>(ucontext);
    const auto* g = uc->uc_mcontext.gregs;
    const std::uint64_t regs[] = {std::uint64_t(g[REG_RAX]), std::uint64_t(g[REG_RBX]), std::uint64_t(g[REG_RCX]),
                                  std::uint64_t(g[REG_RDX]), std::uint64_t(g[REG_RSI]), std::uint64_t(g[REG_RDI]),
                                  std::uint64_t(g[REG_R14]), std::uint64_t(g[REG_R15])};
#endif
    DumpNear(regs);
}

namespace BbWriteLog {
void DumpNear(const std::uint64_t* regs) {
    const char* names[] = {"rax", "rbx", "rcx", "rdx", "rsi", "rdi", "r14", "r15"};
#ifdef SOTC_ANDROID
    const double tick_hz = [] {
        std::uint64_t f = 0;
        asm volatile("mrs %0, cntfrq_el0" : "=r"(f));
        return f ? double(f) : 19.2e6;
    }();
#else
    const double tick_hz = 3.0e9;
#endif
    for (int i = 0; i < 8; ++i) {
        std::fprintf(stderr, "Write log: %s=%#llx\n", names[i], (unsigned long long)regs[i]);
    }
    const char* sources[] = {"backing", "WriteData", "fence", "EOP (decoded)", "WriteData (decoded)", "EOS (decoded)"};
    const std::uint64_t now = __rdtsc();
    const auto print = [&](const Entry& e, const char* what) {
        std::fprintf(stderr, "Write log: %s %s %#llx +%llu first %#llx tid %u, %.3f s before the fault\n", what,
                     e.source < 6     ? sources[e.source]
                     : e.source == 11 ? "buffer readback"
                     : e.source == 12 ? "fence/label"
                     : e.source == 13 ? "image download"
                     : e.source == 20 ? "replace from CPU"
                                      : "backing (other)",
                     (unsigned long long)e.address, (unsigned long long)e.size, (unsigned long long)e.first, e.tid,
                     double(now - e.tsc) / tick_hz);
    };
    const std::uint64_t nh = hits_head.load();
    for (std::uint64_t i = nh > hits.size() ? nh - hits.size() : 0; i < nh; ++i) {
        print(hits[i % hits.size()], "pattern");
    }
    // The block the guest read (rax) and all logged writes into it or its neighbours.
    const std::uint64_t block = regs[0];
    for (std::uint64_t at = block - 0x30; block > 0x10000 && at < block + 0x60; at += 8) {
        std::uint64_t value = 0;
        // sotc: read through process_vm_readv: rax may hold any value (a non-canonical one
        // faulted inside the crash report on 17 Dec and lost the rest of it).
        struct iovec local{&value, 8}, remote{reinterpret_cast<void*>(at), 8};
        if (process_vm_readv(getpid(), &local, 1, &remote, 1, 0) != 8) {
            continue;
        }
        std::fprintf(stderr, "Write log: [%#llx] = %#llx\n", (unsigned long long)at, (unsigned long long)value);
    }
    {
        const std::uint64_t n = head.load();
        int shown = 0;
        for (std::uint64_t i = n; i-- > (n > Size ? n - Size : 0) && shown < 200;) {
            const Entry& e = ring[i % Size];
            if (e.address + e.size > block - 0x30 && e.address < block + 0x60) {
                print(e, "in block");
                ++shown;
            }
        }
        shown = 0;
        for (std::uint64_t i = n; i-- > (n > Size ? n - Size : 0) && shown < 40;) {
            const Entry& e = ring[i % Size];
            if ((e.first & 0xffffffffull) == 0x53 || (e.first >> 32) == 0x53) {
                print(e, "value 0x53");
                ++shown;
            }
        }
    }
    // sotc-android: the writes that landed on the object behind each register (0x40 before to 0x6c0
    // after), newest first. "near" below stops at 64 entries, which nearby fences can fill.
    for (int k = 0; k < 8; ++k) {
        const std::uint64_t r = regs[k];
        if (r < 0x10000 || r >> 47) {
            continue;
        }
        const std::uint64_t total = head.load();
        int found = 0;
        for (std::uint64_t i = total; i-- > (total > Size ? total - Size : 0) && found < 32;) {
            const Entry& e = ring[i % Size];
            if (e.address < r + 0x6c0 && e.address + e.size > r - 0x40) {
                print(e, names[k]);
                ++found;
            }
        }
        const std::uint64_t noted = marks_head.load();
        found = 0;
        for (std::uint64_t i = noted; i-- > (noted > Size ? noted - Size : 0) && found < 24;) {
            const Entry& e = marks[i % Size];
            if (e.address < r + 0x6c0 && e.address + e.size > r - 0x40) {
                const char* what = e.source == 4   ? "WriteData"
                                   : e.source == 5 ? "constant dump"
                                   : e.source == 6 ? "readback request"
                                   : e.source == 7 ? "bound for GPU write"
                                   : e.source == 8 ? "GPU write"
                                   : e.source == 9 ? "CPU write/invalidate"
                                                   : "other";
                std::fprintf(stderr, "Write log: %s mark %s (%u) %#llx +%llu extra %#llx tid %u, %.3f s before the fault\n",
                             names[k], what, e.source, (unsigned long long)e.address,
                             (unsigned long long)e.size, (unsigned long long)e.first, e.tid,
                             double(now - e.tsc) / tick_hz);
                ++found;
            }
        }
    }
    // Writes that cover the chunk header the guest read (rax..rax+0x40) or the registers.
    const std::uint64_t n = head.load();
    int shown = 0;
    for (std::uint64_t i = n; i-- > (n > Size ? n - Size : 0) && shown < 64;) {
        const Entry& e = ring[i % Size];
        bool near = false;
        for (int k = 0; k < 8; ++k) { const std::uint64_t r = regs[k];
            near |= r + 0x1000 > e.address && r < e.address + e.size + 0x1000;
        }
        if (near) {
            print(e, "near");
            ++shown;
        }
    }
    // How far back each ring reaches: nothing found is only meaningful inside that time.
    const auto reach = [&](const std::array<Entry, Size>& r, std::uint64_t count) {
        return count ? double(now - r[count > Size ? count % Size : 0].tsc) / tick_hz : 0.0;
    };
    const std::uint64_t noted = marks_head.load();
    std::fprintf(stderr, "Write log: %llu writes logged (last %.1f s kept), %llu marks (at least the last %.1f s kept)\n",
                 (unsigned long long)n, reach(ring, n), (unsigned long long)noted, reach(marks, noted));
}
}  // namespace BbWriteLog

// sotc-android: the crash report (guest_cpu.cpp, SOTC_CRASH_REPORT) passes the game's registers
// from the FEX state: rax, rbx, rcx, rdx, rsi, rdi, r14, r15. Needs BB_WRITE_LOG=1.
extern "C" void bbgpu_dump_guest_writes_regs(const std::uint64_t* regs) {
    if (BbWriteLog::Mode() == 0) {
        return;
    }
    BbWriteLog::DumpNear(regs);
}
