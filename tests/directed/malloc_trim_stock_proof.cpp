#include "ga2gen.h"

#include "ga2/data_addr_heap_lock.h"
#include "ga2/data_addr_wave_libc_sbrk.h"
#include "ps2_runtime.h"
#include "runtime/ga2_abi.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>

struct C05801StockBinding
{
    uint32_t pc;
    PS2Runtime::RecompiledFunction function;
};
#include "ga2_stock_malloc_trim.inc"

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kStack = 0x001ff000u, kReturn = 0x002b0000u;
    constexpr uint32_t kReent = 0x00900200u, kErrnoSeed = 0x687ea214u, kSharedErrnoSeed = 0x34a05e42u;
    constexpr uint32_t kHeapBegin = 0x00800000u, kHeapEnd = 0x00900020u;
    constexpr uint32_t kWrappedTop = 0xffffd000u, kWrappedTopRam = 0x00b00000u;
    constexpr uint32_t kTopAddress = kC05628AllocatorState + 8u;
    constexpr uint32_t kHeapBaseAddress = kC05628AllocatorState + 0x418u;
    constexpr uint32_t kHeapSpanAddress = kC05628AllocatorState + 0x430u;
    constexpr uint32_t kHeapBase = 0x1000u, kSpan = 0x50000u;
    constexpr uint32_t kStatus = 0x4a020003u, kEie = 0x00010000u;

    struct Case
    {
        const char *name;
        uint32_t top, topSize, oldBreak, padding, status;
        uint32_t finalSize, finalBreak, finalSpan, reentErrno, sharedErrno;
        bool recursive, released;
    };

    constexpr std::array<Case, 6> kCases{{
        {"small", 0x800000u, 0x1003u, 0x801000u, 0u, kStatus,
         0x1003u, 0x801000u, kSpan, kErrnoSeed, kSharedErrnoSeed, true, false},
        {"disjoint", 0x800000u, 0x6003u, 0x807000u, 0u, kStatus | kEie,
         0x6003u, 0x807000u, kSpan, kErrnoSeed, 0u, true, false},
        {"release", 0x800000u, 0x6003u, 0x806000u, 0x700u, kStatus | kEie,
         0x1001u, 0x801000u, kSpan - 0x5000u, kErrnoSeed, 0u, false, true},
        {"padding", 0x800000u, 0x6003u, 0x806000u, 0x6000u, kStatus,
         0x6003u, 0x806000u, kSpan, kErrnoSeed, kSharedErrnoSeed, true, false},
        {"repair", kWrappedTop, 0x4003u, 0x1000u, 0u, kStatus,
         0x4001u, 0x1000u, 0u, 12u, 0u, true, false},
        {"no-repair", 0xa00000u, 0xff610003u, 0x10000u, 0u, kStatus,
         0xff610003u, 0x10000u, kSpan, 12u, 0u, true, false},
    }};

    struct Outcome
    {
        R5900Context context{};
        std::array<uint8_t, 0x90> frame{};
        uint32_t topAddress{}, topSize{}, programBreak{}, heapSpan{}, reentErrno{}, sharedErrno{};
        uint32_t lockOwner{}, lockDepth{};
        int32_t semaCount{-1};
        uint64_t cycles{};
        bool halted{};
    };
    struct Run
    {
        uint8_t *ram;
        Outcome *out;
        int sema{};
        uint64_t cycleStart{};
    };
    Run *g_run{};

    uint64_t low(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    void stockFragment(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        for (const auto &binding : kC05801StockBindings)
            if (binding.pc == ctx->pc)
            {
                binding.function(ram, ctx, runtime);
                return;
            }
        std::fprintf(stderr, "Unbound malloc trim stock PC %08x\n", ctx->pc);
        runtime->eeScheduler().requestStop();
    }

    void nativeEntry(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_TrimTopChunk, 0u>(ram, ctx, runtime);
    }

    void halt(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
    {
        const auto &run = *g_run;
        auto &out = *run.out;
        out.context = *ctx;
        std::memcpy(out.frame.data(), run.ram + kStack - out.frame.size(), out.frame.size());
        out.topAddress = ::ga2::load<uint32_t>(kTopAddress);
        out.topSize = runtime->memory().read32(out.topAddress + 4u);
        out.programBreak = ::ga2::load<uint32_t>(kData_Word_Brk_C05801);
        out.heapSpan = ::ga2::load<uint32_t>(kHeapSpanAddress);
        out.reentErrno = ::ga2::load<uint32_t>(kReent);
        out.sharedErrno = ::ga2::load<uint32_t>(kC05652SharedErrnoWord);
        out.lockOwner = ::ga2::load<uint32_t>(kData_HeapLockOwner);
        out.lockDepth = ::ga2::load<uint32_t>(kData_HeapLockDepth);
        if (const auto *sema = runtime->eeScheduler().semaphore(run.sema))
            out.semaCount = sema->count;
        out.cycles = runtime->eeScheduler().eeCycleCount() - run.cycleStart;
        out.halted = true;
        runtime->eeScheduler().requestStop();
    }

    bool runOne(PS2Runtime &runtime, uint8_t *ram, const Case &input, bool native, Outcome &out)
    {
        std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
        std::memset(ram, 0, PS2_RAM_SIZE);
        ::ga2::store<uint32_t>(kTopAddress, input.top);
        // The repair case wraps the candidate break. Map its KSEG3 top to a real RAM page.
        const bool wrappedTop = input.top == kWrappedTop;
        if (!runtime.memory().tlbWrite(0u, kWrappedTop, kWrappedTopRam >> 12u, 0u, wrappedTop))
            return false;
        runtime.memory().write32(input.top + 4u, input.topSize);
        ::ga2::store<uint32_t>(kHeapBaseAddress, kHeapBase);
        ::ga2::store<uint32_t>(kHeapSpanAddress, kSpan);
        ::ga2::store<uint32_t>(kData_Word_Brk_C05801, input.oldBreak);
        ::ga2::store<uint32_t>(kC05801ErrnoPointerWord, kC05652SharedErrnoWord);
        ::ga2::store<uint32_t>(kC05652SharedErrnoWord, kSharedErrnoSeed);
        ::ga2::store<uint32_t>(kReent, kErrnoSeed);

        if (native)
        {
            if (!runtime.registerFunction(kC05628StockEntry, &nativeEntry))
                return false;
        }
        else
        {
            for (const auto &binding : kC05801StockBindings)
                if (!runtime.registerFunction(binding.pc, &stockFragment))
                    return false;
        }
        if (!runtime.registerFunction(kReturn, &halt))
            return false;

        R5900Context initial{};
        for (unsigned reg = 1u; reg < 32u; ++reg)
            initial.r[reg] = _mm_set_epi64x(0x4b5a690000000000ll + reg, 0x1020304000000000ll + reg);
        ::ga2::abi::setScalarReg(initial.r[4], kReent);
        ::ga2::abi::setScalarReg(initial.r[5], 0xffffbeef00000000ull | input.padding);
        ::ga2::abi::setScalarReg(initial.r[29], kStack);
        ::ga2::abi::setScalarReg(initial.r[31], kReturn);
        initial.pc = kC05628StockEntry;
        initial.branch_pc = 0x123300u;
        initial.cop0_status = input.status;

        auto &scheduler = runtime.eeScheduler();
        scheduler.reset(ram, initial);
        scheduler.bindMainContextForSyscall(initial, ram);
        runtime.configureGuestHeap(kHeapBegin, kHeapEnd);
        const int sema = scheduler.createSemaphore(input.recursive ? 0 : 1, 1, 0u, 0u);
        if (sema <= 0 || scheduler.currentThreadId() <= 0)
            return false;
        ::ga2::store<uint32_t>(kData_HeapLockOwner, input.recursive ? scheduler.currentThreadId() : UINT32_MAX);
        ::ga2::store<uint32_t>(kData_HeapLockDepth, input.recursive ? 1u : 0u);
        ::ga2::store<uint32_t>(kData_HeapLockSema, static_cast<uint32_t>(sema));

        Run run{ram, &out, sema, scheduler.eeCycleCount()};
        g_run = &run;
        scheduler.run();
        g_run = nullptr;
        return out.halted;
    }

    bool same(const Outcome &a, const Outcome &b)
    {
        return a.halted && b.halted && a.cycles == b.cycles &&
               std::memcmp(&a.context, &b.context, sizeof(a.context)) == 0 &&
               a.frame == b.frame && a.topAddress == b.topAddress && a.topSize == b.topSize &&
               a.programBreak == b.programBreak && a.heapSpan == b.heapSpan &&
               a.reentErrno == b.reentErrno && a.sharedErrno == b.sharedErrno &&
               a.lockOwner == b.lockOwner && a.lockDepth == b.lockDepth && a.semaCount == b.semaCount;
    }

    bool expected(const Case &input, const Outcome &out)
    {
        return out.halted && low(out.context, 2) == input.released && out.context.pc == kReturn &&
               (out.context.cop0_status & kEie) == (input.status & kEie) &&
               out.topAddress == input.top && out.topSize == input.finalSize && out.programBreak == input.finalBreak &&
               out.heapSpan == input.finalSpan && out.reentErrno == input.reentErrno &&
               out.sharedErrno == input.sharedErrno && out.lockDepth == (input.recursive ? 1u : 0u) &&
               out.lockOwner == (input.recursive ? EeScheduler::kMainThreadId : UINT32_MAX) &&
               out.semaCount == (input.recursive ? 0 : 1);
    }

    void explain(const Case &input, const Outcome &a, const Outcome &b)
    {
        std::fprintf(stderr, "%s C05628 %s halted=%d/%d cycles=%llu/%llu branch=%08x/%08x frame=%d\n",
                     GA2_DISC_NAME, input.name, a.halted, b.halted,
                     static_cast<unsigned long long>(a.cycles), static_cast<unsigned long long>(b.cycles),
                     a.context.branch_pc, b.context.branch_pc, a.frame == b.frame);
        std::fprintf(stderr, "  top=%08x/%08x size=%08x/%08x break=%08x/%08x span=%08x/%08x errno=%u/%u shared=%u/%u\n",
                     a.topAddress, b.topAddress, a.topSize, b.topSize, a.programBreak, b.programBreak, a.heapSpan,
                     b.heapSpan, a.reentErrno, b.reentErrno, a.sharedErrno, b.sharedErrno);
        std::fprintf(stderr, "  expected size=%08x break=%08x span=%08x; lock owner=%08x/%08x depth=%u/%u sema=%d/%d\n",
                     input.finalSize, input.finalBreak, input.finalSpan,
                     a.lockOwner, b.lockOwner, a.lockDepth, b.lockDepth, a.semaCount, b.semaCount);
        for (unsigned reg = 1u; reg < 32u; ++reg)
            if (std::memcmp(&a.context.r[reg], &b.context.r[reg], sizeof(a.context.r[reg])) != 0)
                std::fprintf(stderr, "  r%u=%016llx/%016llx\n", reg, static_cast<unsigned long long>(low(a.context, reg)),
                             static_cast<unsigned long long>(low(b.context, reg)));
    }
}

int runMallocTrimStockProof()
{
    PS2Runtime runtime;
    if (!runtime.memory().initialize())
        return 1;
    uint8_t *const ram = runtime.memory().getRDRAM();
    if (!ram)
        return 1;
    ::ga2::g_arena = ram;
    unsigned failures = 0;
    for (const auto &input : kCases)
    {
        Outcome stock{}, native{};
        const bool stockRan = runOne(runtime, ram, input, false, stock);
        const bool nativeRan = runOne(runtime, ram, input, true, native);
        if (stockRan && nativeRan && same(stock, native) && expected(input, native))
            continue;
        explain(input, stock, native);
        ++failures;
    }
    std::printf("%s C05628 stock comparisons: %zu, failures: %u\n", GA2_DISC_NAME, kCases.size(), failures);
    return failures != 0;
}

GA2_END_DISC_NS

int main()
{
    return GA2_DISC_NS::runMallocTrimStockProof();
}
