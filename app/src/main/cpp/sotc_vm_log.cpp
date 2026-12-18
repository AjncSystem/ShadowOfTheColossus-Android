// sotc-android: a ring of the memory-map changes made from libmain.so (our code, FEX, the GPU
// emulation): munmap, madvise, mremap, mprotect, via the linker's --wrap. The two SIGSEGVs of
// 17-18 Dec (an unmapped page of FEX's block table; a zeroed header in the game's heap) fit a
// munmap or MADV_DONTNEED at a wrong address. The crash report (guest_cpu.cpp) lists the
// entries that cover the fault address and the registers. SOTC_VM_LOG=0 turns the ring off
// (the calls are always forwarded).
#include <dlfcn.h>
#include <sys/mman.h>
#include <unistd.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

extern "C" {
int __real_munmap(void* addr, size_t len);
int __real_madvise(void* addr, size_t len, int advice);
void* __real_mremap(void* old_addr, size_t old_len, size_t new_len, int flags, ...);
int __real_mprotect(void* addr, size_t len, int prot);
}

namespace {
struct Entry {
    uint64_t addr, len, caller, ns;
    uint32_t tid;
    int32_t op; // 1 munmap, 2 madvise(advice << 8), 3 mremap (new addr in caller2), 4 mprotect
    uint64_t extra;
};
constexpr size_t kSize = 1 << 16;
Entry g_ring[kSize];
std::atomic<uint64_t> g_head{0};

bool Enabled() {
    static const bool on = [] {
        const char* v = std::getenv("SOTC_VM_LOG");
        return !v || v[0] != '0';
    }();
    return on;
}

void Note(int op, const void* addr, size_t len, uint64_t extra, void* caller) {
    if (!Enabled()) return;
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    const uint64_t i = g_head.fetch_add(1, std::memory_order_relaxed);
    Entry& e = g_ring[i & (kSize - 1)];
    e.addr = reinterpret_cast<uint64_t>(addr);
    e.len = len;
    e.caller = reinterpret_cast<uint64_t>(caller);
    e.ns = uint64_t(ts.tv_sec) * 1000000000ull + ts.tv_nsec;
    e.tid = static_cast<uint32_t>(gettid());
    e.op = op;
    e.extra = extra;
}
} // namespace

extern "C" {
int __wrap_munmap(void* addr, size_t len) {
    Note(1, addr, len, 0, __builtin_return_address(0));
    return __real_munmap(addr, len);
}
int __wrap_madvise(void* addr, size_t len, int advice) {
    Note(2, addr, len, static_cast<uint64_t>(advice), __builtin_return_address(0));
    return __real_madvise(addr, len, advice);
}
void* __wrap_mremap(void* old_addr, size_t old_len, size_t new_len, int flags, void* new_addr) {
    void* r = __real_mremap(old_addr, old_len, new_len, flags, new_addr);
    Note(3, old_addr, old_len, reinterpret_cast<uint64_t>(r), __builtin_return_address(0));
    return r;
}
int __wrap_mprotect(void* addr, size_t len, int prot) {
    Note(4, addr, len, static_cast<uint64_t>(prot), __builtin_return_address(0));
    return __real_mprotect(addr, len, prot);
}

// Called from the crash report: writes the entries whose range covers one of the addresses
// (within 64 KiB) to fd, newest first, at most 40.
void sotc_vm_log_dump(int fd, const uint64_t* addrs, int count) {
    if (!Enabled() || fd < 0) return;
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    const uint64_t now = uint64_t(ts.tv_sec) * 1000000000ull + ts.tv_nsec;
    const uint64_t head = g_head.load(std::memory_order_relaxed);
    const uint64_t first = head > kSize ? head - kSize : 0;
    char line[256];
    int n = std::snprintf(line, sizeof(line), "VM log: %llu calls logged\n", (unsigned long long)head);
    (void)!write(fd, line, n);
    int shown = 0;
    for (uint64_t i = head; i-- > first && shown < 40;) {
        const Entry& e = g_ring[i & (kSize - 1)];
        bool hit = false;
        for (int k = 0; k < count; ++k) {
            const uint64_t a = addrs[k];
            hit |= a && a + 0x10000 > e.addr && a < e.addr + e.len + 0x10000;
        }
        if (!hit) continue;
        static const char* ops[] = {"?", "munmap", "madvise", "mremap", "mprotect"};
        Dl_info di{};
        const bool named = dladdr(reinterpret_cast<void*>(e.caller), &di) && di.dli_fname;
        const char* base = named ? std::strrchr(di.dli_fname, '/') : nullptr;
        n = std::snprintf(line, sizeof(line), "VM log: %s %#llx +%#llx extra %#llx caller %s+%#llx (%s) tid %u, %.3f s before\n",
                          ops[e.op & 7], (unsigned long long)e.addr, (unsigned long long)e.len,
                          (unsigned long long)e.extra, named ? (base ? base + 1 : di.dli_fname) : "?",
                          (unsigned long long)(named ? e.caller - (uint64_t)di.dli_fbase : e.caller),
                          named && di.dli_sname ? di.dli_sname : "?", e.tid, double(now - e.ns) / 1e9);
        (void)!write(fd, line, n);
        ++shown;
    }
}
}
