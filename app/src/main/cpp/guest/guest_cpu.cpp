// SPDX-License-Identifier: GPL-2.0-or-later
#include <dirent.h>
#include <dlfcn.h>
#include <sys/syscall.h>
#include <ctime>
#include <sys/prctl.h>
#include <fcntl.h>
#include "guest_cpu.h"

#include <FEXCore/Config/Config.h>
#include <FEXCore/Core/Context.h>
#include <FEXCore/Core/CoreState.h>
#include <FEXCore/Core/SignalDelegator.h>
#include <FEXCore/Core/X86Enums.h>
#include <FEXCore/Debug/InternalThreadState.h>
#include <FEXCore/HLE/SyscallHandler.h>
#include <FEXCore/Utils/ArchHelpers/Arm64.h>
#include <FEXCore/Utils/LogManager.h>
#include "Common/Config.h"
#include "Common/HostFeatures.h"

#include <signal.h>
#include <sys/mman.h>
#include <sys/uio.h>
#include <unistd.h>
#include <ucontext.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <limits>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "../log.h"
#include "sotc_guest.h"

namespace sotc::guest {

namespace {

using FEXCore::X86State::REG_R10;
using FEXCore::X86State::REG_R8;
using FEXCore::X86State::REG_R9;
using FEXCore::X86State::REG_RAX;
using FEXCore::X86State::REG_RCX;
using FEXCore::X86State::REG_RDI;
using FEXCore::X86State::REG_RDX;
using FEXCore::X86State::REG_RSI;
using FEXCore::X86State::REG_RSP;

constexpr size_t kPage = 4096;
constexpr size_t kMaxHle = 1 << 16;
constexpr size_t kRedZone = 128;
constexpr size_t kHaltOffset = 16;  // HLT byte in the callback page

// Guest thread currently executing on this host thread (inside Run/Call), for nested calls.
thread_local FEXCore::Core::InternalThreadState* tls_current = nullptr;

// Architectural guest registers, saved around a nested host -> guest call. (CPUState itself is
// not copyable: it also holds FEX bookkeeping such as an atomic signal counter.)
struct SavedRegs {
    using S = FEXCore::Core::CPUState;
    decltype(S::rip) rip;
    decltype(S::gregs) gregs;
    decltype(S::pf_raw) pf_raw;
    decltype(S::af_raw) af_raw;
    decltype(S::flags) flags;
    decltype(S::xmm) xmm;
    decltype(S::avx_high) avx_high;
    decltype(S::mm) mm;
    decltype(S::mxcsr) mxcsr;
    decltype(S::FCW) fcw;
    decltype(S::AbridgedFTW) ftw;
    decltype(S::callret_sp) callret_sp;

    void Save(const S& s) {
        rip = s.rip;
        std::memcpy(gregs, s.gregs, sizeof(gregs));
        pf_raw = s.pf_raw;
        af_raw = s.af_raw;
        std::memcpy(flags, s.flags, sizeof(flags));
        std::memcpy(&xmm, &s.xmm, sizeof(xmm));
        std::memcpy(avx_high, s.avx_high, sizeof(avx_high));
        std::memcpy(mm, s.mm, sizeof(mm));
        mxcsr = s.mxcsr;
        fcw = s.FCW;
        ftw = s.AbridgedFTW;
        callret_sp = s.callret_sp;
    }
    void Restore(S& s) const {
        s.rip = rip;
        std::memcpy(s.gregs, gregs, sizeof(gregs));
        s.pf_raw = pf_raw;
        s.af_raw = af_raw;
        std::memcpy(s.flags, flags, sizeof(flags));
        std::memcpy(&s.xmm, &xmm, sizeof(xmm));
        std::memcpy(s.avx_high, avx_high, sizeof(avx_high));
        std::memcpy(s.mm, mm, sizeof(mm));
        s.mxcsr = mxcsr;
        s.FCW = fcw;
        s.AbridgedFTW = ftw;
        s.callret_sp = callret_sp;
    }
};

void FexLog(LogMan::DebugLevels level, const char* message) {
    const int prio = level <= LogMan::ERROR  ? ANDROID_LOG_ERROR
                     : level == LogMan::INFO ? ANDROID_LOG_INFO
                                             : ANDROID_LOG_DEBUG;
    __android_log_print(prio, "SotC-FEX", "%s", message);
}

void FexThrow(const char* message) {
    __android_log_print(ANDROID_LOG_FATAL, "SotC-FEX", "assert: %s", message);
}

// x86 allows unaligned atomics, and with TSO emulation even plain guest loads/stores become
// ARM64 acquire/release instructions, which fault when unaligned. FEX emulates the access and
// backpatches the JIT code (half-barrier form) from the SIGBUS handler, as FEX's own Linux
// frontend and the Bachata-S4 core do. Other signals go to the previous handler (debuggerd).
struct sigaction g_previous_sigbus;
struct sigaction g_previous_sigsegv;
FEXCore::Context::Context* g_signal_ctx = nullptr;
std::atomic<int (*)(void*, void*)> g_fault_hook{nullptr};

void ChainSignal(const struct sigaction& previous, int sig, siginfo_t* info, void* raw) {
    if (previous.sa_flags & SA_SIGINFO) {
        if (previous.sa_sigaction) previous.sa_sigaction(sig, info, raw);
    } else if (previous.sa_handler == SIG_DFL || previous.sa_handler == SIG_IGN) {
        signal(sig, SIG_DFL);
        raise(sig);
    } else {
        previous.sa_handler(sig);
    }
}

void SigbusHandler(int sig, siginfo_t* info, void* raw) {
    auto* uc = static_cast<ucontext_t*>(raw);
    auto* th = tls_current;
    if (th && g_signal_ctx && info && info->si_code == BUS_ADRALN) {
        const uintptr_t pc = uc->uc_mcontext.pc;
        if (g_signal_ctx->IsAddressInCodeBuffer(th, pc)) {
            const auto adjust = FEXCore::ArchHelpers::Arm64::HandleUnalignedAccess(
                th, FEXCore::ArchHelpers::Arm64::UnalignedHandlerType::HalfBarrier, pc,
                reinterpret_cast<uint64_t*>(uc->uc_mcontext.regs));
            if (adjust) {
                uc->uc_mcontext.pc = pc + *adjust;
                return;
            }
        }
    }
    ChainSignal(g_previous_sigbus, sig, info, raw);
}

// SIGSEGV: the GPU library write/read-protects guest pages it tracks (page_manager.cpp); a fault
// there is handled by unprotecting and re-running the instruction, as SotC-PC's probe.c does.
std::atomic<uint64_t> g_tracked_faults{0};  // SOTC_HLE_STATS: page-tracking faults handled

// sotc-android: SOTC_CRASH_REPORT (default on, =0 off): a SIGSEGV nobody handled is logged with
// the guest's registers (FEX keeps them in fixed host registers: rax x4, rcx x7, rdx x5, rbx x6,
// rsp x8, rbp x9, rsi x10, rdi x11, r8-r13 x12-x17, r14 x19, r15 x29) and the guest stack, so a
// crash in translated code (the tombstone shows one frame in [anon:FEXMemJIT]) can be placed in
// the game: the SIGSEGV after 28 min (06/12) and at 6 min (09/12) read a pointer that held two
// floats. Memory is read with process_vm_readv, which fails instead of faulting.
static bool ReadSelf(uint64_t addr, void* out, size_t size) {
    struct iovec local{out, size}, remote{reinterpret_cast<void*>(addr), size};
    return process_vm_readv(getpid(), &local, 1, &remote, 1, 0) == static_cast<ssize_t>(size);
}

extern "C" __attribute__((weak)) void bbgpu_dump_guest_writes_regs(const uint64_t* regs);
extern "C" __attribute__((weak)) void sotc_vm_log_dump(int fd, const uint64_t* addrs, int count);

// sotc-android: the report also goes to files/crash_last.txt (the logcat rolls over in minutes:
// a crash on 17 Dec was lost). The path is chosen at start-up, outside the signal handler.
static char g_crash_file[512] = "/data/user/0/io.github.ajncsystem.sotc/files/crash_last.txt";
static int g_crash_fd = -1;
__attribute__((constructor)) static void InitCrashFile() {
    if (const char* s = std::getenv("SOTC_LAUNCHER_SETTINGS")) {
        if (const char* slash = std::strrchr(s, '/'); slash && slash - s < 400) {
            std::snprintf(g_crash_file, sizeof(g_crash_file), "%.*s/crash_last.txt",
                          static_cast<int>(slash - s), s);
        }
    }
}
#define CRASH_LOG(...)                                                                     \
    do {                                                                                   \
        LOGE(__VA_ARGS__);                                                                 \
        if (g_crash_fd >= 0) {                                                             \
            char crash_line[768];                                                          \
            const int crash_n = std::snprintf(crash_line, sizeof(crash_line) - 1, __VA_ARGS__); \
            if (crash_n > 0) {                                                             \
                const int crash_len = std::min(crash_n, (int)sizeof(crash_line) - 2);     \
                crash_line[crash_len] = '\n';                                              \
                (void)!write(g_crash_fd, crash_line, crash_len + 1);                       \
            }                                                                              \
        }                                                                                  \
    } while (0)

static void ReportGuestCrash(siginfo_t* info, const mcontext_t& mc) {
    static const bool enabled = [] {
        const char* v = std::getenv("SOTC_CRASH_REPORT");
        return !v || v[0] != '0';
    }();
    static std::atomic<bool> once{false};
    if (!enabled || once.exchange(true)) {
        return;
    }
    g_crash_fd = open(g_crash_file, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    {
        struct timespec ts{};
        clock_gettime(CLOCK_REALTIME, &ts);
        CRASH_LOG("SOTC CRASH time %lld tid %d", (long long)ts.tv_sec, (int)gettid());
        char name[32]{};
        if (prctl(PR_GET_NAME, name) == 0) {
            CRASH_LOG("SOTC CRASH thread %s", name);
        }
    }
    const auto* r = mc.regs;
    CRASH_LOG("SOTC CRASH SIGSEGV addr %p host pc %llx lr %llx", info->si_addr,
         static_cast<unsigned long long>(mc.pc), static_cast<unsigned long long>(r[30]));
    CRASH_LOG("SOTC CRASH guest rax %llx rbx %llx rcx %llx rdx %llx rsi %llx rdi %llx rbp %llx rsp %llx",
         (unsigned long long)r[4], (unsigned long long)r[6], (unsigned long long)r[7],
         (unsigned long long)r[5], (unsigned long long)r[10], (unsigned long long)r[11],
         (unsigned long long)r[9], (unsigned long long)r[8]);
    CRASH_LOG("SOTC CRASH guest r8 %llx r9 %llx r10 %llx r11 %llx r12 %llx r13 %llx r14 %llx r15 %llx",
         (unsigned long long)r[12], (unsigned long long)r[13], (unsigned long long)r[14],
         (unsigned long long)r[15], (unsigned long long)r[16], (unsigned long long)r[17],
         (unsigned long long)r[19], (unsigned long long)r[29]);
    // sotc-android: BB_WRITE_LOG=1: the GPU emulation's writes into guest memory near the
    // registers (which readback or fence wrote over the object the game read).
    if (bbgpu_dump_guest_writes_regs) {
        const uint64_t regs[8] = {r[4], r[6], r[7], r[5], r[10], r[11], r[19], r[29]};
        bbgpu_dump_guest_writes_regs(regs);
        if (g_crash_fd >= 0) {  // again, into the file (it prints to stderr)
            const int saved = dup(2);
            if (saved >= 0 && dup2(g_crash_fd, 2) >= 0) {
                bbgpu_dump_guest_writes_regs(regs);
                dup2(saved, 2);
            }
            if (saved >= 0) close(saved);
        }
    }
    // sotc-android: where the host pc is: module + offset (dladdr), the /proc/self/maps lines of
    // pc, lr and the fault address, and host stack words that point into a loaded module.
    {
        const auto where = [](const char* tag, uint64_t a) {
            Dl_info di{};
            if (a && dladdr(reinterpret_cast<void*>(a), &di) && di.dli_fname) {
                CRASH_LOG("SOTC CRASH %s %llx = %s+%llx (%s+%llx)", tag, (unsigned long long)a,
                          di.dli_fname, (unsigned long long)(a - (uint64_t)di.dli_fbase),
                          di.dli_sname ? di.dli_sname : "?",
                          (unsigned long long)(di.dli_saddr ? a - (uint64_t)di.dli_saddr : 0));
                return true;
            }
            return false;
        };
        if (!where("pc", mc.pc)) CRASH_LOG("SOTC CRASH pc %llx not in a module (JIT?)", (unsigned long long)mc.pc);
        where("lr", r[30]);
        // FEX's frame (x28 = STATE): the guest rip it dispatches and the L1 lookup cache.
        {
            uint64_t rip = 0, l1[2]{};
            const uint64_t frame = r[28];
            if (ReadSelf(frame + offsetof(FEXCore::Core::CpuStateFrame, State.rip), &rip, 8)) {
                CRASH_LOG("SOTC CRASH fex frame %llx guest rip %llx", (unsigned long long)frame, (unsigned long long)rip);
            }
            if (ReadSelf(frame + offsetof(FEXCore::Core::CpuStateFrame, State.L1Pointer), l1, 16)) {
                CRASH_LOG("SOTC CRASH fex L1 pointer %llx mask %llx", (unsigned long long)l1[0], (unsigned long long)l1[1]);
            }
        }
        CRASH_LOG("SOTC CRASH host sp %llx (fault - sp = %lld)", (unsigned long long)mc.sp,
                  (long long)((uint64_t)info->si_addr - mc.sp));
        const uint64_t targets[3] = {mc.pc, r[30], (uint64_t)info->si_addr};
        if (int mfd = open("/proc/self/maps", O_RDONLY | O_CLOEXEC); mfd >= 0) {
            static char buf[4 * 1024 * 1024]; // ~45k arenas: maps is large
            ssize_t len = 0, got;
            while (len < (ssize_t)sizeof(buf) - 1 && (got = read(mfd, buf + len, sizeof(buf) - 1 - len)) > 0) len += got;
            close(mfd);
            buf[len] = 0;
            const uint64_t fault = (uint64_t)info->si_addr;
            const char* prev_line = nullptr;
            unsigned long long prev_hi = 0;
            for (char* line = buf; line && *line;) {
                char* nl = std::strchr(line, '\n');
                if (nl) *nl = 0;
                unsigned long long lo = 0, hi = 0;
                if (std::sscanf(line, "%llx-%llx", &lo, &hi) == 2) {
                    // The mappings around an unmapped fault address (who left the hole).
                    if (prev_line && prev_hi <= fault && fault < lo) {
                        CRASH_LOG("SOTC CRASH hole before: %.200s", prev_line);
                        CRASH_LOG("SOTC CRASH hole after:  %.200s", line);
                    }
                    prev_line = line;
                    prev_hi = hi;
                    for (uint64_t t : targets) {
                        if (t >= lo && t < hi) { CRASH_LOG("SOTC CRASH map %llx in: %.200s", (unsigned long long)t, line); break; }
                    }
                }
                line = nl ? nl + 1 : nullptr;
            }
        }
        uint64_t hstack[128]{};
        if (ReadSelf(mc.sp, hstack, sizeof(hstack))) {
            int shown = 0;
            for (int i = 0; i < 128 && shown < 24; ++i) {
                char tag[24];
                std::snprintf(tag, sizeof(tag), "hstack+%03x", i * 8);
                Dl_info di{};
                if (hstack[i] > 0x10000 && dladdr(reinterpret_cast<void*>(hstack[i]), &di) && di.dli_fname) {
                    where(tag, hstack[i]);
                    ++shown;
                }
            }
        }
    }
    // sotc-android: munmap/madvise/mremap/mprotect calls that cover the fault address or the
    // registers (sotc_vm_log.cpp, SOTC_VM_LOG=0 off).
    if (sotc_vm_log_dump) {
        const uint64_t addrs[] = {(uint64_t)info->si_addr, r[4], r[6], r[7], r[5], r[10], r[11], r[19], r[29], r[9]};
        sotc_vm_log_dump(g_crash_fd, addrs, 10);
        sotc_vm_log_dump(2, addrs, 10);
    }
    // The guest stack: 64 qwords from rsp (return addresses into the game's code show up here).
    uint64_t stack[64]{};
    if (ReadSelf(r[8], stack, sizeof(stack))) {
        for (int i = 0; i < 64; i += 8) {
            CRASH_LOG("SOTC CRASH stack +%03x: %llx %llx %llx %llx %llx %llx %llx %llx", i * 8,
                 (unsigned long long)stack[i], (unsigned long long)stack[i + 1],
                 (unsigned long long)stack[i + 2], (unsigned long long)stack[i + 3],
                 (unsigned long long)stack[i + 4], (unsigned long long)stack[i + 5],
                 (unsigned long long)stack[i + 6], (unsigned long long)stack[i + 7]);
        }
    }
    // The object the pointers came from: 64 bytes before and after each base register.
    for (int reg : {6, 29, 9}) {
        uint64_t mem[16]{};
        if (r[reg] > 0x10000 && ReadSelf(r[reg] - 64, mem, sizeof(mem))) {
            CRASH_LOG("SOTC CRASH mem x%d-64: %llx %llx %llx %llx %llx %llx %llx %llx | %llx %llx %llx %llx "
                 "%llx %llx %llx %llx",
                 reg, (unsigned long long)mem[0], (unsigned long long)mem[1],
                 (unsigned long long)mem[2], (unsigned long long)mem[3], (unsigned long long)mem[4],
                 (unsigned long long)mem[5], (unsigned long long)mem[6], (unsigned long long)mem[7],
                 (unsigned long long)mem[8], (unsigned long long)mem[9], (unsigned long long)mem[10],
                 (unsigned long long)mem[11], (unsigned long long)mem[12],
                 (unsigned long long)mem[13], (unsigned long long)mem[14],
                 (unsigned long long)mem[15]);
        }
    }
    // sotc-android: the whole object behind each pointer register, not only the bytes around it: in
    // the 0xc4 crash (23 Dec) the overwritten fields were 0x470-0x5b8 into the object at rdi.
    // SOTC_CRASH_OBJECTS=0 turns this part off. Lines of zeros are skipped.
    static const bool objects = [] {
        const char* v = std::getenv("SOTC_CRASH_OBJECTS");
        return !v || v[0] != '0';
    }();
    if (objects) {
        constexpr struct { int reg; const char* name; } kRegs[] = {
            {11, "rdi"}, {10, "rsi"}, {6, "rbx"}, {19, "r14"}, {29, "r15"}, {17, "r13"},
            {16, "r12"}, {4, "rax"}, {7, "rcx"}, {5, "rdx"}};
        uint64_t done[10]{};
        int done_count = 0;
        for (const auto& [reg, name] : kRegs) {
            const uint64_t at = r[reg] & ~uint64_t{7};
            if (at < 0x10000 || at >> 47) continue;
            bool seen = false;
            for (int i = 0; i < done_count; ++i) seen |= at >= done[i] && at < done[i] + 0x600;
            if (seen) continue;
            done[done_count++] = at;
            for (uint64_t off = 0; off < 0x700; off += 32) {
                uint64_t q[4]{};
                if (!ReadSelf(at - 0x40 + off, q, sizeof(q)) || !(q[0] | q[1] | q[2] | q[3])) continue;
                CRASH_LOG("SOTC CRASH obj %s%+lld: %016llx %016llx %016llx %016llx", name,
                          (long long)off - 0x40, (unsigned long long)q[0], (unsigned long long)q[1],
                          (unsigned long long)q[2], (unsigned long long)q[3]);
            }
        }
    }
    if (g_crash_fd >= 0) {
        fsync(g_crash_fd);
        close(g_crash_fd);
        g_crash_fd = -1;
    }
}

// sotc-android: FEX keeps a 4 MiB call/return prediction stack per thread, with a guard page on
// each side. Guest calls and returns do not always pair up, so its pointer (x25) drifts until it
// reaches a guard page. That is expected: FEX's own Linux frontend (HandleSegfault in
// SyscallsSMCTracking.cpp) puts the pointer back and retries. Without it the game closed with a
// SIGSEGV at guard page + 0xff0 (17 Dec 22:14 and 23:41, 22 Dec 23:10). The entries are only
// predictions: a wrong one falls back to the block lookup. SOTC_CALLRET_RESET=0 turns this off.
bool g_callret_reset = true;
std::atomic<uint64_t> g_callret_resets{0};

bool ResetCallRetStack(uintptr_t fault, mcontext_t& mc) {
    constexpr size_t kSize = FEXCore::Core::InternalThreadState::CALLRET_STACK_SIZE;
    auto* thread = tls_current;
    if (!g_callret_reset || !thread || !thread->CallRetStackBase) return false;
    const auto base = reinterpret_cast<uintptr_t>(thread->CallRetStackBase);
    const bool below = fault >= base - kPage && fault < base;
    const bool above = fault >= base + kSize && fault < base + kSize + kPage;
    if (!below && !above) return false;
    mc.regs[25] = base + kSize / 4;
    const uint64_t n = g_callret_resets.fetch_add(1, std::memory_order_relaxed) + 1;
    if (n <= 20 || n % 1000 == 0) {
        LOGI("SOTC CALLRET reset %llu (%s) tid %d", static_cast<unsigned long long>(n),
             below ? "overflow" : "underflow", static_cast<int>(gettid()));
    }
    return true;
}

// sotc-android: SOTC_CRASH_TEST_S=<n>: n seconds after start, a SIGSEGV is sent to a job thread of
// the game, to check the crash report without waiting for a real crash.
void StartCrashTest() {
    const char* v = std::getenv("SOTC_CRASH_TEST_S");
    const int seconds = v ? std::atoi(v) : 0;
    if (seconds <= 0) return;
    std::thread([seconds] {
        sleep(seconds);
        DIR* dir = opendir("/proc/self/task");
        if (!dir) return;
        while (const dirent* e = readdir(dir)) {
            const int tid = std::atoi(e->d_name);
            char path[64], name[32]{};
            std::snprintf(path, sizeof(path), "/proc/self/task/%d/comm", tid);
            const int fd = tid > 0 ? open(path, O_RDONLY | O_CLOEXEC) : -1;
            if (fd < 0) continue;
            (void)!read(fd, name, sizeof(name) - 1);
            close(fd);
            if (std::strncmp(name, "BPE JobWorker", 13) == 0) {
                LOGI("SOTC CRASH TEST: SIGSEGV to tid %d", tid);
                syscall(SYS_tgkill, getpid(), tid, SIGSEGV);
                break;
            }
        }
        closedir(dir);
    }).detach();
}

void SigsegvHandler(int sig, siginfo_t* info, void* raw) {
    if (auto* hook = g_fault_hook.load(std::memory_order_acquire); hook && info) {
        if (hook(raw, info->si_addr)) {
            g_tracked_faults.fetch_add(1, std::memory_order_relaxed);
            return;
        }
    }
    // sotc_safe_load32/64 (host_bridge.S): an unmapped guest address reads as zero.
    if (raw) {
        auto& mc = static_cast<ucontext_t*>(raw)->uc_mcontext;
        if (mc.pc == reinterpret_cast<uintptr_t>(&sotc_safe_load64_insn) ||
            mc.pc == reinterpret_cast<uintptr_t>(&sotc_safe_load32_insn)) {
            mc.regs[0] = 0;
            mc.pc += 4;
            return;
        }
        if (info && ResetCallRetStack(reinterpret_cast<uintptr_t>(info->si_addr), mc)) return;
        ReportGuestCrash(info, mc);
    }
    ChainSignal(g_previous_sigsegv, sig, info, raw);
}

class CallbackSignalDelegator final : public FEXCore::SignalDelegator {
public:
    explicit CallbackSignalDelegator(uintptr_t callback_ret) : callback_ret_{callback_ret} {}
    uintptr_t GetThunkCallbackRET() const override { return callback_ret_; }

private:
    uintptr_t callback_ret_;
};

}  // namespace

struct GuestThread::Gdt {
    std::array<FEXCore::Core::CPUState::gdt_segment, 32> entries{};
};

struct GuestCpu::Impl {
    class Syscalls final : public FEXCore::HLE::SyscallHandler {
    public:
        explicit Syscalls(Impl* impl) : impl_{impl} { OSABI = FEXCore::HLE::SyscallOSABI::OS_GENERIC; }

        // With OS_GENERIC, FEX spills every guest register to frame->State before this call and
        // reloads them afterwards; it passes no arguments and does not store the result, so the
        // handler reads RAX from the state and writes the return value back itself.
        uint64_t HandleSyscall(FEXCore::Core::CpuStateFrame* frame, FEXCore::HLE::SyscallArguments*) override {
            auto& gregs = frame->State.gregs;
            const uint64_t rax = gregs[REG_RAX];
            uint64_t result;
            if ((rax & kHleMagicMask) != kHleMagic) {
                LOGW("guest made a raw syscall %llu at rip 0x%llx; returning -ENOSYS",
                     static_cast<unsigned long long>(rax), static_cast<unsigned long long>(frame->State.rip));
                result = static_cast<uint64_t>(-ENOSYS);
            } else if (const uint32_t index = static_cast<uint32_t>(rax);
                       index >= impl_->hle_count.load(std::memory_order_acquire)) {
                LOGE("HLE index %u out of range", index);
                result = static_cast<uint64_t>(-ENOSYS);
            } else {
                impl_->calls.fetch_add(1, std::memory_order_relaxed);
                if (impl_->stats) {
                    impl_->stats[index].fetch_add(1, std::memory_order_relaxed);
                }
                const auto& entry = impl_->hle[index];
                HleCall call{frame, index, entry.user};
                result = entry.fn(call);
            }
            gregs[REG_RAX] = result;
            return result;
        }

        FEXCore::HLE::ExecutableRangeInfo QueryGuestExecutableRange(FEXCore::Core::InternalThreadState*,
                                                                    uint64_t) override {
            // M1: everything is executable. The loader (M2) will answer from the guest image map.
            return {0, std::numeric_limits<uint64_t>::max(), true};
        }

        std::optional<FEXCore::ExecutableFileSectionInfo> LookupExecutableFileSection(
            FEXCore::Core::InternalThreadState*, uint64_t) override {
            return std::nullopt;
        }

    private:
        Impl* impl_;
    };

    struct Entry {
        const char* name = nullptr;
        HleFunction fn = nullptr;
        void* user = nullptr;
    };

    fextl::unique_ptr<FEXCore::Context::Context> ctx;
    std::unique_ptr<CallbackSignalDelegator> delegator;
    std::unique_ptr<Syscalls> syscalls;
    FEXCore::HostFeatures host{};
    void* callback_page = nullptr;

    std::array<Entry, kMaxHle> hle{};
    std::atomic<uint32_t> hle_count{0};
    std::mutex hle_mutex;
    /// SOTC_HLE_STATS=1: calls per HLE entry, the busiest printed every 5 s (StartHleStats).
    std::atomic<uint64_t>* stats = nullptr;
    std::atomic<uint64_t> calls{0};

    std::mutex threads_mutex;
    std::vector<FEXCore::Core::InternalThreadState*> threads;
};

// ---- HleCall ----------------------------------------------------------------------------------

uint64_t HleCall::Arg(int i) const {
    static constexpr int kRegs[6] = {REG_RDI, REG_RSI, REG_RDX, REG_R10, REG_R8, REG_R9};
    const auto& s = frame_->State;
    if (i < 6) return s.gregs[kRegs[i]];
    // [rsp] is the return address pushed by `call stub`; stack arguments follow it.
    const uint64_t addr = s.gregs[REG_RSP] + 8 + 8 * static_cast<uint64_t>(i - 6);
    uint64_t v;
    std::memcpy(&v, reinterpret_cast<const void*>(addr), sizeof(v));
    return v;
}

double HleCall::ArgF64(int i) const {
    std::array<__uint128_t, FEXCore::Core::CPUState::NUM_XMMS> xmm{};
    GuestCpu::Get().impl_->ctx->ReconstructXMMRegisters(tls_current, xmm.data(), nullptr);
    double v;
    std::memcpy(&v, &xmm[i], sizeof(v));
    return v;
}

float HleCall::ArgF32(int i) const {
    std::array<__uint128_t, FEXCore::Core::CPUState::NUM_XMMS> xmm{};
    GuestCpu::Get().impl_->ctx->ReconstructXMMRegisters(tls_current, xmm.data(), nullptr);
    float v;
    std::memcpy(&v, &xmm[i], sizeof(v));
    return v;
}

void HleCall::ReturnF64(double v) {
    auto* ctx = GuestCpu::Get().impl_->ctx.get();
    std::array<__uint128_t, FEXCore::Core::CPUState::NUM_XMMS> xmm{};
    ctx->ReconstructXMMRegisters(tls_current, xmm.data(), nullptr);
    xmm[0] = 0;
    std::memcpy(&xmm[0], &v, sizeof(v));
    ctx->SetXMMRegistersFromState(tls_current, xmm.data(), nullptr);
}

void HleCall::ReturnF32(float v) {
    auto* ctx = GuestCpu::Get().impl_->ctx.get();
    std::array<__uint128_t, FEXCore::Core::CPUState::NUM_XMMS> xmm{};
    ctx->ReconstructXMMRegisters(tls_current, xmm.data(), nullptr);
    xmm[0] = 0;
    std::memcpy(&xmm[0], &v, sizeof(v));
    ctx->SetXMMRegistersFromState(tls_current, xmm.data(), nullptr);
}

uint64_t HleCall::Rsp() const {
    return frame_->State.gregs[REG_RSP];
}

// Where FEX keeps XMMi in CPUState depends on the host (SSE layout: 16-byte registers with the
// AVX upper halves elsewhere; AVX layout: 32-byte registers). Found once by probing a thread.
namespace {
enum class XmmLayout { Unknown, Sse, Avx };
std::atomic<XmmLayout> g_xmm_layout{XmmLayout::Unknown};

uint64_t* XmmSlot(FEXCore::Core::CPUState& s, int i) {
    return g_xmm_layout.load(std::memory_order_relaxed) == XmmLayout::Avx ? &s.xmm.avx.data[i][0]
                                                                          : &s.xmm.sse.data[i][0];
}
}  // namespace

uint64_t HleCall::XmmLow(int i) const {
    return *XmmSlot(frame_->State, i);
}

void HleCall::SetXmmLow(int i, uint64_t v) {
    uint64_t* slot = XmmSlot(frame_->State, i);
    slot[0] = v;
    slot[1] = 0;
}

void HleCall::SetRdx(uint64_t v) {
    frame_->State.gregs[REG_RDX] = v;
}

// ---- GuestThread ------------------------------------------------------------------------------

namespace {
constexpr size_t kCallRetReservation = FEXCore::Core::InternalThreadState::CALLRET_STACK_SIZE + 2 * kPage;
}

GuestThread::~GuestThread() {
    if (native_) {
        auto* impl = GuestCpu::Get().impl_;
        {
            std::scoped_lock lock{impl->threads_mutex};
            std::erase(impl->threads, native_);
        }
        impl->ctx->DestroyThread(native_);
    }
    if (callret_reservation_) munmap(callret_reservation_, kCallRetReservation);
}

uint64_t GuestThread::Reg(int index) const {
    return native_->CurrentFrame->State.gregs[index];
}

void GuestThread::SetReg(int index, uint64_t v) {
    native_->CurrentFrame->State.gregs[index] = v;
}

uint64_t GuestThread::Rip() const {
    return native_->CurrentFrame->State.rip;
}

void GuestThread::SetRip(uint64_t rip) {
    native_->CurrentFrame->State.rip = rip;
}

void GuestThread::SetFsBase(uint64_t base) {
    native_->CurrentFrame->State.fs_cached = base;
}

void GuestThread::SetGsBase(uint64_t base) {
    native_->CurrentFrame->State.gs_cached = base;
}

// ---- GuestCpu ---------------------------------------------------------------------------------

GuestCpu& GuestCpu::Get() {
    static GuestCpu instance;
    return instance;
}

bool GuestCpu::Init(const std::string& home, std::string* error) {
    if (impl_) return true;
    auto* impl = new Impl();

    // FEX looks for its config under $HOME/.fex-emu; point it at app storage.
    setenv("HOME", home.c_str(), 1);
    FEX::Config::InitializeConfigs(FEX::Config::PortableInformation{});
    FEXCore::Config::Initialize();
    FEXCore::Config::Load();
    FEXCore::Config::Set(FEXCore::Config::CONFIG_IS64BIT_MODE, "1");
    FEXCore::Config::Set(FEXCore::Config::CONFIG_DISABLETELEMETRY, "1");
    // The guest's rdtsc is the raw ARM counter (CNTVCT_EL0), the TSC the runtime reports
    // (sceKernelReadTsc / sceKernelGetTscFrequency = CNTFRQ_EL0, 19.2 MHz on Snapdragon). FEX's
    // default scales rdtsc up to 1 GHz+ on such counters (<< 6 here): the game's own rdtsc
    // timing then ran 64x faster than the frequency it was told.
    FEXCore::Config::Set(FEXCore::Config::CONFIG_SMALLTSCSCALE, "0");
    const char* tso = getenv("SOTC_FEX_TSO");
    info_.tso = !(tso && tso[0] == '0');
    FEXCore::Config::Set(FEXCore::Config::CONFIG_TSOENABLED, info_.tso ? "1" : "0");
    // sotc-android: FEX leaves these out of the TSO emulation by default, so SSE/AVX copies and
    // REP MOVS/STOS are not ordered between threads as on the PS4. Suspected (not proven) cause
    // of the null/corrupted pointers in BPE JobWorkerTh. On by default since v0.80 (4 x 45 min with no
    // SIGSEGV, same FPS); SOTC_FEX_VECTOR_TSO=0 and SOTC_FEX_MEMCPY_TSO=0 turn them off.
    const char* vector_tso = getenv("SOTC_FEX_VECTOR_TSO");
    const char* memcpy_tso = getenv("SOTC_FEX_MEMCPY_TSO");
    const bool vector_on = !(vector_tso && vector_tso[0] == '0');
    const bool memcpy_on = !(memcpy_tso && memcpy_tso[0] == '0');
    FEXCore::Config::Set(FEXCore::Config::CONFIG_VECTORTSOENABLED, vector_on ? "1" : "0");
    FEXCore::Config::Set(FEXCore::Config::CONFIG_MEMCPYSETTSOENABLED, memcpy_on ? "1" : "0");
    StartCrashTest();
    LOGI("SOTC FEX TSO %d vector %d memcpy %d", info_.tso, vector_on, memcpy_on);
    // sotc-android: the SIGSEGV in BPE JobWorkerTh (17 Dec) faults in FEX while the guest returns
    // from a leaf (block lookup): SOTC_FEX_SMC=none|mtrack|full (FEX SMCChecks, default mtrack:
    // page-tracking invalidation of translated code) and SOTC_FEX_MULTIBLOCK=0 test whether code
    // invalidation racing that thread is the cause. Unset: FEX's defaults.
    if (const char* smc = getenv("SOTC_FEX_SMC")) {
        const char* v = std::strcmp(smc, "none") == 0 ? "0" : std::strcmp(smc, "full") == 0 ? "2" : "1";
        FEXCore::Config::Set(FEXCore::Config::CONFIG_SMCCHECKS, v);
    }
    if (const char* mb = getenv("SOTC_FEX_MULTIBLOCK")) {
        FEXCore::Config::Set(FEXCore::Config::CONFIG_MULTIBLOCK, mb[0] == '0' ? "0" : "1");
    }
    LogMan::Msg::InstallHandler(FexLog);
    LogMan::Throw::InstallHandler(FexThrow);

    impl->host = FEX::FetchHostFeatures();
    const auto& h = impl->host;
    info_.host_features = std::string("atomics=") + (h.SupportsAtomics ? "1" : "0") +
                          " rcpc=" + (h.SupportsRCPC ? "1" : "0") + " tsoimm9=" + (h.SupportsTSOImm9 ? "1" : "0") +
                          " afp=" + (h.SupportsAFP ? "1" : "0") + " flagm=" + (h.SupportsFlagM ? "1" : "0") +
                          " flagm2=" + (h.SupportsFlagM2 ? "1" : "0") + " sve128=" + (h.SupportsSVE128 ? "1" : "0") +
                          " sve256=" + (h.SupportsSVE256 ? "1" : "0") + " avx=" + (h.SupportsAVX ? "1" : "0") +
                          " preserve_all=" + (h.SupportsPreserveAllABI ? "1" : "0");
    info_.fex_version = SOTC_FEX_REVISION;

    impl->ctx = FEXCore::Context::Context::CreateNewContext(impl->host);
    if (!impl->ctx) {
        *error = "FEX CreateNewContext failed";
        delete impl;
        return false;
    }

    // Guest callbacks return to a CALLBACKRET (0F 3E) instruction, which leaves the JIT.
    impl->callback_page = mmap(nullptr, kPage, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (impl->callback_page == MAP_FAILED) {
        *error = "mmap callback page failed";
        delete impl;
        return false;
    }
    static constexpr uint8_t kCallbackRet[] = {0x0f, 0x3e};
    std::memcpy(impl->callback_page, kCallbackRet, sizeof(kCallbackRet));
    // Return address for top-level calls (Call() outside a running guest): HLT leaves the JIT.
    static_cast<uint8_t*>(impl->callback_page)[kHaltOffset] = 0xf4;
    mprotect(impl->callback_page, kPage, PROT_READ | PROT_EXEC);

    impl->delegator = std::make_unique<CallbackSignalDelegator>(reinterpret_cast<uintptr_t>(impl->callback_page));
    impl->syscalls = std::make_unique<Impl::Syscalls>(impl);
    impl->ctx->SetSignalDelegator(impl->delegator.get());
    impl->ctx->SetSyscallHandler(impl->syscalls.get());
    impl->ctx->EnableExitOnHLT();
    if (!impl->ctx->InitCore()) {
        *error = "FEX InitCore failed";
        delete impl;
        return false;
    }
    impl_ = impl;

    // SOTC_HLE_STATS=1: which imports the game calls most (calls per second, every 5 s).
    if (const char* v = getenv("SOTC_HLE_STATS"); v && v[0] == '1') {
        impl->stats = new std::atomic<uint64_t>[kMaxHle]();
        std::thread([impl] {
            std::vector<uint64_t> last(kMaxHle, 0);
            uint64_t last_total = 0, last_faults = 0;
            for (;;) {
                std::this_thread::sleep_for(std::chrono::seconds(5));
                const uint32_t n = impl->hle_count.load(std::memory_order_acquire);
                std::vector<std::pair<uint64_t, uint32_t>> rows;
                for (uint32_t i = 0; i < n; ++i) {
                    const uint64_t c = impl->stats[i].load(std::memory_order_relaxed);
                    if (c > last[i]) rows.emplace_back(c - last[i], i);
                    last[i] = c;
                }
                const uint64_t total = impl->calls.load(std::memory_order_relaxed);
                std::sort(rows.begin(), rows.end(), std::greater<>());
                const uint64_t faults = g_tracked_faults.load(std::memory_order_relaxed);
                std::string line = "SOTC HLE " + std::to_string((total - last_total) / 5) + " calls/s, " +
                                   std::to_string((faults - last_faults) / 5) + " page-tracking faults/s:";
                last_total = total;
                last_faults = faults;
                for (size_t r = 0; r < rows.size() && r < 15; ++r) {
                    line += " " + std::string(impl->hle[rows[r].second].name ? impl->hle[rows[r].second].name : "?") +
                            "=" + std::to_string(rows[r].first / 5);
                }
                LOGI("%s", line.c_str());
            }
        }).detach();
    }

    g_signal_ctx = impl->ctx.get();
    struct sigaction sa{};
    sa.sa_sigaction = SigbusHandler;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESTART;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGBUS, &sa, &g_previous_sigbus);
    struct sigaction segv{};
    if (const char* reset = getenv("SOTC_CALLRET_RESET")) g_callret_reset = reset[0] != '0';
    segv.sa_sigaction = SigsegvHandler;
    segv.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESTART;
    sigemptyset(&segv.sa_mask);
    sigaction(SIGSEGV, &segv, &g_previous_sigsegv);
    return true;
}

uint32_t GuestCpu::RegisterHle(const char* name, HleFunction fn, void* user) {
    std::scoped_lock lock{impl_->hle_mutex};
    const uint32_t index = impl_->hle_count.load(std::memory_order_relaxed);
    if (index >= kMaxHle) {
        LOGE("HLE table full (%s)", name);
        return 0;
    }
    impl_->hle[index] = {name, fn, user};
    impl_->hle_count.store(index + 1, std::memory_order_release);
    return index;
}

const char* GuestCpu::HleName(uint32_t index) const {
    return index < impl_->hle_count.load(std::memory_order_acquire) ? impl_->hle[index].name : "?";
}

void GuestCpu::WriteHleStub(uint8_t* dst, uint32_t index, bool halt) {
    const uint64_t rax = kHleMagic | index;
    uint8_t stub[kStubSize] = {
        0x4c,
        0x8b,
        0xd1,  // mov r10, rcx   (rcx is clobbered by syscall)
        0x48,
        0xb8,  // mov rax, imm64
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0x0f,
        0x05,                                      // syscall
        static_cast<uint8_t>(halt ? 0xf4 : 0xc3),  // hlt / ret
    };
    std::memcpy(stub + 5, &rax, sizeof(rax));
    std::memcpy(dst, stub, sizeof(stub));
}

std::unique_ptr<GuestThread> GuestCpu::CreateThread(uint64_t rip, uint64_t rsp, uint64_t fs_base) {
    std::unique_ptr<GuestThread> t{new GuestThread()};
    t->callret_reservation_ = mmap(nullptr, kCallRetReservation, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (t->callret_reservation_ == MAP_FAILED) {
        t->callret_reservation_ = nullptr;
        return nullptr;
    }
    // Guard page on each side of FEX's call/return prediction stack.
    void* base = static_cast<uint8_t*>(t->callret_reservation_) + kPage;
    if (mprotect(base, FEXCore::Core::InternalThreadState::CALLRET_STACK_SIZE, PROT_READ | PROT_WRITE) != 0)
        return nullptr;

    t->native_ = impl_->ctx->CreateThread(rip, rsp);
    if (!t->native_) return nullptr;
    t->native_->CallRetStackBase = base;
    auto& s = t->native_->CurrentFrame->State;
    s.callret_sp = reinterpret_cast<uint64_t>(base) + FEXCore::Core::InternalThreadState::CALLRET_STACK_SIZE / 4;
    // SOTC_CALLRET_TEST=1 starts 4 entries from the guard page, to force the overflow at once.
    if (const char* test = getenv("SOTC_CALLRET_TEST"); test && test[0] == '1') {
        s.callret_sp = reinterpret_cast<uint64_t>(base) + 0x40;
    }

    // Flat 64-bit code segment.
    t->gdt_ = std::make_unique<GuestThread::Gdt>();
    s.segment_arrays[FEXCore::Core::CPUState::SEGMENT_ARRAY_INDEX_GDT] = t->gdt_->entries.data();
    s.segment_arrays[FEXCore::Core::CPUState::SEGMENT_ARRAY_INDEX_LDT] = t->gdt_->entries.data();
    s.cs_idx = FEXCore::Core::CPUState::DEFAULT_USER_CS << 3;
    auto* cs = FEXCore::Core::CPUState::GetSegmentFromIndex(s, s.cs_idx);
    FEXCore::Core::CPUState::SetGDTBase(cs, 0);
    FEXCore::Core::CPUState::SetGDTLimit(cs, 0xF'FFFFU);
    s.cs_cached = FEXCore::Core::CPUState::CalculateGDTBase(*cs);
    cs->L = 1;
    cs->D = 0;
    s.fs_cached = fs_base;

    if (g_xmm_layout.load(std::memory_order_relaxed) == XmmLayout::Unknown) {
        std::array<__uint128_t, FEXCore::Core::CPUState::NUM_XMMS> probe{};
        const uint64_t mark = 0x5C0C'0000'0000'0001ull;
        probe[1] = mark;
        impl_->ctx->SetXMMRegistersFromState(t->native_, probe.data(), nullptr);
        XmmLayout found = XmmLayout::Unknown;
        if (s.xmm.sse.data[1][0] == mark)
            found = XmmLayout::Sse;
        else if (s.xmm.avx.data[1][0] == mark)
            found = XmmLayout::Avx;
        probe[1] = 0;
        impl_->ctx->SetXMMRegistersFromState(t->native_, probe.data(), nullptr);
        if (found == XmmLayout::Unknown)
            LOGE("cannot locate XMM registers in FEX CPUState");
        else
            LOGI("FEX keeps XMM registers in the %s layout", found == XmmLayout::Sse ? "SSE" : "AVX");
        g_xmm_layout.store(found, std::memory_order_relaxed);
    }

    std::scoped_lock lock{impl_->threads_mutex};
    impl_->threads.push_back(t->native_);
    return t;
}

void GuestCpu::Run(GuestThread& t) {
    auto* prev = tls_current;
    tls_current = t.native_;
    impl_->ctx->ExecuteThread(t.native_);
    tls_current = prev;
}

uint64_t GuestCpu::Call(uint64_t fn, std::initializer_list<uint64_t> args, GuestThread* t) {
    return Call(fn, args.begin(), args.size(), t);
}

uint64_t GuestCpu::Call(uint64_t fn, const uint64_t* args, size_t n, GuestThread* t) {
    FEXCore::Core::InternalThreadState* th = t ? t->native_ : tls_current;
    if (!th) {
        LOGE("GuestCpu::Call without a guest thread");
        return 0;
    }
    auto& s = th->CurrentFrame->State;
    SavedRegs saved;  // caller's guest state (inside an HLE call)
    saved.Save(s);

    static constexpr int kRegs[6] = {REG_RDI, REG_RSI, REG_RDX, REG_RCX, REG_R8, REG_R9};
    const size_t stack_args = n > 6 ? n - 6 : 0;
    uint64_t rsp = s.gregs[REG_RSP] - kRedZone - 8 * stack_args;
    rsp &= ~uint64_t{15};  // 16-aligned at the call; HandleCallback pushes the return address
    for (size_t i = 0; i < n; ++i) {
        if (i < 6) {
            s.gregs[kRegs[i]] = args[i];
        } else {
            std::memcpy(reinterpret_cast<void*>(rsp + 8 * (i - 6)), &args[i], sizeof(args[i]));
        }
    }
    auto* prev = tls_current;
    if (prev == th) {
        // Nested: we are inside an HLE call of this very thread, so the JIT is running and
        // HandleCallback can re-enter it (it pushes its own CALLBACKRET return address).
        s.gregs[REG_RSP] = rsp;
        impl_->ctx->HandleCallback(th, fn);
    } else {
        // Top level: no JIT frame to return to. Push a return address that points at HLT and
        // run the thread from `fn` until it halts.
        rsp -= 8;
        const uint64_t halt = reinterpret_cast<uint64_t>(impl_->callback_page) + kHaltOffset;
        std::memcpy(reinterpret_cast<void*>(rsp), &halt, sizeof(halt));
        s.gregs[REG_RSP] = rsp;
        s.rip = fn;
        tls_current = th;
        impl_->ctx->ExecuteThread(th);
    }
    tls_current = prev;

    const uint64_t ret = s.gregs[REG_RAX];
    saved.Restore(s);
    return ret;
}

void GuestCpu::InvalidateCode(uint64_t start, uint64_t length) {
    std::scoped_lock code_lock{impl_->ctx->GetCodeInvalidationMutex()};
    impl_->ctx->InvalidateCodeBuffersCodeRange(start, length);
    std::scoped_lock lock{impl_->threads_mutex};
    for (auto* th : impl_->threads) impl_->ctx->InvalidateThreadCachedCodeRange(th, start, length);
}

uint64_t GuestCpu::HleCallCount() const {
    return impl_ ? impl_->calls.load(std::memory_order_relaxed) : 0;
}

// ---- generic bridge to native functions -------------------------------------------------------

namespace {
// The guest return address of the host function running on this thread (nested calls restore it).
thread_local uintptr_t tls_guest_return = 0;

uint64_t HleHostCall(HleCall& c) {
    uint64_t ints[8], fps[8], out[3];
    for (int i = 0; i < 8; ++i) ints[i] = c.Arg(i);
    for (int i = 0; i < 8; ++i) fps[i] = c.XmmLow(i);
    // The stub runs right after the guest's `call`: its return address is on top of the stack.
    const uintptr_t saved_return = tls_guest_return;
    tls_guest_return = *reinterpret_cast<const uintptr_t*>(c.Rsp());
    const uint64_t rax = sotc_call_host(c.User(), ints, fps, out);
    tls_guest_return = saved_return;
    c.SetRdx(out[0]);
    // XMM0/XMM1 are caller-saved in System V: always handing back d0/d1 is harmless for
    // functions that return an integer, and right for float/double/16-byte FP returns.
    c.SetXmmLow(0, out[1]);
    c.SetXmmLow(1, out[2]);
    return rax;
}

// Host thread -> its guest context, for threads attached through sotc_guest_attach.
struct OwnedThread {
    std::unique_ptr<GuestThread> thread;
    void* stack = nullptr;
    size_t stack_size = 0;
    ~OwnedThread() {
        thread.reset();
        if (stack) munmap(stack, stack_size);
    }
};
thread_local OwnedThread tls_owned;
}  // namespace

extern "C" uintptr_t sotc_guest_return_address(void) {
    return tls_guest_return;
}

uint32_t GuestCpu::RegisterHostFunction(const char* name, const void* fn) {
    return RegisterHle(name, HleHostCall, const_cast<void*>(fn));
}

GuestThread* GuestCpu::CurrentThread() const {
    return tls_owned.thread.get();
}

void GuestCpu::SetFaultHook(int (*hook)(void* ucontext, void* address)) {
    g_fault_hook.store(hook, std::memory_order_release);
}

}  // namespace sotc::guest

// ---- C interface for the runtime (sotc_guest.h) ------------------------------------------------

using sotc::guest::GuestCpu;

extern "C" int sotc_guest_attach(uint64_t tcb, uint64_t stack_size) {
    auto& owned = sotc::guest::tls_owned;
    if (owned.thread) {
        owned.thread->SetFsBase(tcb);
        owned.thread->SetGsBase(tcb);
        return 0;
    }
    if (stack_size < (64u << 10)) stack_size = 64u << 10;
    stack_size = (stack_size + 0xFFFF) & ~uint64_t{0xFFFF};
    // Guest stacks are separate from the host thread's stack (the JIT runs on that one).
    void* stack = mmap(nullptr, stack_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (stack == MAP_FAILED) return -1;
    const uint64_t top = (reinterpret_cast<uint64_t>(stack) + stack_size - 64) & ~uint64_t{15};
    auto t = GuestCpu::Get().CreateThread(0, top, tcb);
    if (!t) {
        munmap(stack, stack_size);
        return -1;
    }
    t->SetGsBase(tcb);
    owned.thread = std::move(t);
    owned.stack = stack;
    owned.stack_size = stack_size;
    return 0;
}

extern "C" void sotc_guest_detach(void) {
    auto& owned = sotc::guest::tls_owned;
    owned.thread.reset();
    if (owned.stack) munmap(owned.stack, owned.stack_size);
    owned.stack = nullptr;
}

extern "C" int sotc_guest_attached(void) {
    return sotc::guest::tls_owned.thread != nullptr;
}

extern "C" uint64_t sotc_guest_call(const void* fn, unsigned count, const uint64_t* args) {
    auto& cpu = GuestCpu::Get();
    return cpu.Call(reinterpret_cast<uint64_t>(fn), args, count, cpu.CurrentThread());
}
