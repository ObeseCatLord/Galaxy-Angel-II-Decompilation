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
#include "ga2_stock_malloc_grow.inc"

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kStack = 0x001ff000u, kReturn = 0x002b0000u, kReent = 0x00900200u;
    constexpr uint32_t kHeapBegin = 0x00800000u, kHeapEnd = 0x00900020u, kStatus = 0x4a030003u;
    constexpr uint32_t kState = kC05628AllocatorState, kOldTop = 0x00805000u;
    constexpr uint32_t kErrnoSeed = 0x7235021au, kHigh0 = 0x1000u, kHigh1 = 0x95000u;
    constexpr uint32_t kFreeBin = kState + 30u * 8u;

    enum class Fence { None, Tiny, Markers, Free };
    struct Case
    {
        const char *name;
        uint32_t top, header, base, startingBreak, request, padding, span;
        uint32_t finalTop, finalHeader, finalBreak, finalBase, finalSpan, error;
        bool raisesMarks;
        Fence fence;
    };

    constexpr std::array<Case, 8> kCases{{
        {"initial failure", kOldTop, 0x1001u, kHeapBegin, 0x900018u, 0x220u, 0u, 0x12000u,
         kOldTop, 0x1001u, 0x900018u, kHeapBegin, 0x12000u, 12u, false, Fence::None},
        {"below old top", kOldTop, 0x1001u, kHeapBegin, 0x804000u, 0x220u, 0u, 0x12000u,
         kOldTop, 0x1001u, 0x805000u, kHeapBegin, 0x12000u, 0u, false, Fence::None},
        {"contiguous", kOldTop, 0x1001u, kHeapBegin, 0x806000u, 0x420u, 0x30u, 0x12000u,
         kOldTop, 0x2001u, 0x807000u, kHeapBegin, 0x13000u, 0u, true, Fence::None},
        {"first allocation", kState, 0u, UINT32_MAX, 0x10003u, 0x200u, 0u, 0u,
         0x10008u, 0xff9u, 0x11000u, 0x10003u, 0xffdu, 0u, true, Fence::None},
        {"correction failure", kOldTop, 0x1001u, kHeapBegin, 0x8ff010u, 0x220u, 0u, 0x12000u,
         kOldTop, 0x1001u, 0x900010u, kHeapBegin, 0x10c010u, 12u, false, Fence::None},
        {"tiny old top", kOldTop, 0x9u, kHeapBegin, 0x806020u, 0x220u, 0u, 0x12000u,
         0x806028u, 1u, 0x808000u, kHeapBegin, 0x14ff8u, 0u, false, Fence::Tiny},
        {"fence only", kOldTop, 0x11u, kHeapBegin, 0x806020u, 0x220u, 0u, 0x12000u,
         0x806028u, 0x1fd9u, 0x808000u, kHeapBegin, 0x14ff0u, 0u, true, Fence::Markers},
        {"fence and free", kOldTop, 0x101u, kHeapBegin, 0x806028u, 0x220u, 0u, 0x94000u,
         0x806028u, 0x1fd9u, 0x808000u, kHeapBegin, 0x96f00u, 0u, true, Fence::Free},
    }};

    struct Outcome
    {
        R5900Context ctx{};
        std::array<uint8_t, 0x100> stack{};
        std::array<uint32_t, 0x440 / 4> allocator{};
        std::array<uint32_t, 0x120 / 4> oldChunk{};
        uint32_t top{}, topHeader{}, programBreak{}, reentErrno{}, sharedErrno{}, owner{}, depth{};
        int semaCount{-1};
        uint64_t cycles{};
        bool halted{};
    };

    struct Run
    {
        const Case *input;
        uint8_t *ram;
        Outcome *out;
        int sema;
        uint64_t cycleStart;
    };
    Run *g_run{};

    void store(uint32_t address, uint32_t value)
    {
        ::ga2::store<uint32_t>(address, value);
    }

    void seedHeap(const Case &input)
    {
        store(kState + 8u, input.top);
        store(input.top + 4u, input.header);
        store(kState + 0x410u, input.padding);
        store(kState + 0x418u, input.base);
        ::ga2::store<uint64_t>(kState + 0x420u, kHigh0);
        ::ga2::store<uint64_t>(kState + 0x428u, kHigh1);
        store(kState + 0x430u, input.span);
        store(kData_Word_Brk_C05801, input.startingBreak);
        store(kC05801ErrnoPointerWord, kC05652SharedErrnoWord);
        store(kC05652SharedErrnoWord, 0x1f450c7du);
        store(kReent, kErrnoSeed);
        if (input.fence == Fence::Free)
        {
            store(kFreeBin + 8u, kFreeBin);
            store(kFreeBin + 0xcu, kFreeBin);
        }
    }

    void stockFragment(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        for (const auto &binding : kC05801StockBindings)
            if (binding.pc == ctx->pc)
            {
                binding.function(ram, ctx, runtime);
                return;
            }
        std::fprintf(stderr, "Unbound malloc grow stock PC %08x\n", ctx->pc);
        runtime->eeScheduler().requestStop();
    }

    void nativeEntry(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_GrowTopChunk, 0u>(ram, ctx, runtime);
    }

    void halt(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
    {
        const Run &run = *g_run;
        auto &out = *run.out;
        out.ctx = *ctx;
        std::memcpy(out.stack.data(), run.ram + kStack - out.stack.size(), out.stack.size());
        std::memcpy(out.allocator.data(), run.ram + kState, sizeof(out.allocator));
        std::memcpy(out.oldChunk.data(), run.ram + run.input->top, sizeof(out.oldChunk));
        out.top = ::ga2::load<uint32_t>(kState + 8u);
        out.topHeader = ::ga2::load<uint32_t>(out.top + 4u);
        out.programBreak = ::ga2::load<uint32_t>(kData_Word_Brk_C05801);
        out.reentErrno = ::ga2::load<uint32_t>(kReent);
        out.sharedErrno = ::ga2::load<uint32_t>(kC05652SharedErrnoWord);
        out.owner = ::ga2::load<uint32_t>(kData_HeapLockOwner);
        out.depth = ::ga2::load<uint32_t>(kData_HeapLockDepth);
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
        seedHeap(input);
        if (native)
        {
            if (!runtime.registerFunction(kC05639StockEntry, &nativeEntry))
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
        for (unsigned i = 1u; i < 32u; ++i)
            initial.r[i] = _mm_set_epi64x(0x4b5a690000000000ll + i, 0x1020304000000000ll + i);
        ::ga2::abi::setScalarReg(initial.r[4], kReent);
        ::ga2::abi::setScalarReg(initial.r[5], 0xffff45e100000000ull | input.request);
        ::ga2::abi::setScalarReg(initial.r[29], kStack);
        ::ga2::abi::setScalarReg(initial.r[31], kReturn);
        initial.pc = kC05639StockEntry;
        initial.branch_pc = 0x123300u;
        initial.cop0_status = kStatus;

        auto &scheduler = runtime.eeScheduler();
        scheduler.reset(ram, initial);
        scheduler.bindMainContextForSyscall(initial, ram);
        runtime.configureGuestHeap(kHeapBegin, kHeapEnd);
        const int sema = scheduler.createSemaphore(0, 1, 0u, 0u);
        if (sema <= 0 || scheduler.currentThreadId() <= 0)
            return false;
        store(kData_HeapLockOwner, scheduler.currentThreadId());
        store(kData_HeapLockDepth, 1u);
        store(kData_HeapLockSema, static_cast<uint32_t>(sema));
        Run run{&input, ram, &out, sema, scheduler.eeCycleCount()};
        g_run = &run;
        scheduler.run();
        g_run = nullptr;
        return out.halted;
    }

    bool same(const Outcome &a, const Outcome &b)
    {
        return a.halted && b.halted && a.cycles == b.cycles &&
               std::memcmp(&a.ctx, &b.ctx, sizeof(a.ctx)) == 0 &&
               a.stack == b.stack && a.allocator == b.allocator && a.oldChunk == b.oldChunk &&
               a.top == b.top && a.topHeader == b.topHeader && a.programBreak == b.programBreak &&
               a.reentErrno == b.reentErrno && a.sharedErrno == b.sharedErrno &&
               a.owner == b.owner && a.depth == b.depth && a.semaCount == b.semaCount;
    }

    bool expected(const Case &input, const Outcome &out)
    {
        const uint32_t hi0 = input.raisesMarks ? std::max(kHigh0, input.finalSpan) : kHigh0;
        const uint32_t hi1 = input.raisesMarks ? std::max(kHigh1, input.finalSpan) : kHigh1;
        if (out.ctx.pc != kReturn || out.ctx.cop0_status != kStatus ||
            out.top != input.finalTop || out.topHeader != input.finalHeader || out.programBreak != input.finalBreak ||
            out.reentErrno != (input.error ? input.error : kErrnoSeed) || out.sharedErrno != input.error ||
            out.allocator[0x418 / 4] != input.finalBase || out.allocator[0x430 / 4] != input.finalSpan ||
            out.allocator[0x420 / 4] != hi0 || out.allocator[0x424 / 4] != 0u ||
            out.allocator[0x428 / 4] != hi1 || out.allocator[0x42c / 4] != 0u ||
            out.owner != EeScheduler::kMainThreadId || out.depth != 1u || out.semaCount != 0)
            return false;
        switch (input.fence)
        {
        case Fence::None:
            return out.oldChunk[1] == (input.top == input.finalTop ? input.finalHeader : input.header);
        case Fence::Tiny:
            return out.oldChunk[1] == input.header;
        case Fence::Markers:
            return out.oldChunk[1] == 5u && out.oldChunk[2] == 5u;
        case Fence::Free:
            return out.oldChunk[1] == 0xf1u && out.oldChunk[2] == kFreeBin && out.oldChunk[3] == kFreeBin &&
                   out.oldChunk[0xf0 / 4] == 0xf0u && out.oldChunk[0xf4 / 4] == 4u &&
                   out.oldChunk[0xf8 / 4] == 5u && out.allocator[1] == (1u << 7u) &&
                   out.allocator[(kFreeBin - kState + 8u) / 4] == kOldTop &&
                   out.allocator[(kFreeBin - kState + 0xcu) / 4] == kOldTop;
        }
        return false;
    }

    void explain(const Case &input, const Outcome &a, const Outcome &b)
    {
        std::fprintf(stderr, "%s C05639 %s halted=%d/%d cycles=%llu/%llu branch=%08x/%08x expected=%d/%d\n",
                     GA2_DISC_NAME, input.name, a.halted, b.halted,
                     static_cast<unsigned long long>(a.cycles), static_cast<unsigned long long>(b.cycles),
                     a.ctx.branch_pc, b.ctx.branch_pc, expected(input, a), expected(input, b));
        std::fprintf(stderr, "  top=%08x/%08x size=%08x/%08x break=%08x/%08x span=%08x/%08x errno=%u/%u\n",
                     a.top, b.top, a.topHeader, b.topHeader, a.programBreak, b.programBreak,
                     a.allocator[0x430 / 4], b.allocator[0x430 / 4], a.reentErrno, b.reentErrno);
        std::fprintf(stderr, "  expected top=%08x size=%08x break=%08x span=%08x\n",
                     input.finalTop, input.finalHeader, input.finalBreak, input.finalSpan);
        for (unsigned i = 1u; i < 32u; ++i)
            if (std::memcmp(&a.ctx.r[i], &b.ctx.r[i], sizeof(a.ctx.r[i])) != 0)
                std::fprintf(stderr, "  r%u=%016llx/%016llx\n", i,
                             static_cast<unsigned long long>(_mm_cvtsi128_si64(a.ctx.r[i])),
                             static_cast<unsigned long long>(_mm_cvtsi128_si64(b.ctx.r[i])));
        for (unsigned i = 0u; i < a.allocator.size(); ++i)
            if (a.allocator[i] != b.allocator[i])
                std::fprintf(stderr, "  allocator+%03x=%08x/%08x\n", i * 4u, a.allocator[i], b.allocator[i]);
    }
}

int runMallocGrowStockProof()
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
        if (runOne(runtime, ram, input, false, stock) && runOne(runtime, ram, input, true, native) &&
            same(stock, native) && expected(input, native))
            continue;
        explain(input, stock, native);
        ++failures;
    }
    std::printf("%s C05639 stock comparisons: %zu, failures: %u\n", GA2_DISC_NAME, kCases.size(), failures);
    return failures != 0;
}

GA2_END_DISC_NS

int main()
{
    return GA2_DISC_NS::runMallocGrowStockProof();
}
