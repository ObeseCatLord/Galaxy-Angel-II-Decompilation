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
#include "ga2_stock_malloc_free.inc"

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kStack = 0x001ff000u, kReturn = 0x002b0000u, kReent = 0x00900200u;
    constexpr uint32_t kHeapBegin = 0x00800000u, kHeapEnd = 0x00900020u, kChunk = 0x00801000u;
    constexpr uint32_t kPrev = kChunk - 0x80u, kOtherTop = 0x008f0000u, kStatus = 0x4a030003u;
    constexpr uint32_t kPrevLeft = 0x00901000u, kPrevRight = 0x00901200u;
    constexpr uint32_t kNextLeft = 0x00901400u, kNextRight = 0x00901600u;
    constexpr std::array<uint32_t, 3> kLargeMembers{0x00901800u, 0x00901a00u, 0x00901c00u};
    constexpr uint32_t kState = kC05628AllocatorState, kSentinel = kState + 8u;
    constexpr uint32_t kSpan = 0x70000u, kErrnoSeed = 0x7235021au, kSharedErrnoSeed = 0x1f450c7du;

    enum class Shape { Null, Top, TopPrevious, TopTrim, Small, Backward, Forward, Both, SentinelPrevious,
                       SentinelNext, LargeWalk, LargeEmpty };

    struct Case
    {
        const char *name;
        Shape shape;
        uint32_t size, bin;
    };

    constexpr std::array<Case, 18> kCases{{
        {"null", Shape::Null, 0x80u, 0u},
        {"top", Shape::Top, 0x80u, 0u},
        {"top previous", Shape::TopPrevious, 0x80u, 0u},
        {"top trim", Shape::TopTrim, 0x80u, 0u},
        {"small", Shape::Small, 0x80u, 16u},
        {"backward", Shape::Backward, 0x80u, 32u},
        {"forward", Shape::Forward, 0x80u, 32u},
        {"both", Shape::Both, 0x80u, 48u},
        {"sentinel previous", Shape::SentinelPrevious, 0x80u, 1u},
        {"sentinel next", Shape::SentinelNext, 0x80u, 1u},
        {"large walk", Shape::LargeWalk, 0x300u, 68u},
        {"large empty", Shape::LargeEmpty, 0x400u, 72u},
        {"large 4", Shape::LargeEmpty, 0x9f8u, 95u},
        {"large 5", Shape::LargeEmpty, 0xa00u, 96u},
        {"large 21", Shape::LargeEmpty, 0x2a00u, 112u},
        {"large 85", Shape::LargeEmpty, 0xaa00u, 120u},
        {"large 341", Shape::LargeEmpty, 0x2aa00u, 124u},
        {"large 1365", Shape::LargeEmpty, 0xaaa00u, 126u},
    }};

    bool mergesPrevious(Shape shape)
    {
        return shape == Shape::TopPrevious || shape == Shape::Backward ||
               shape == Shape::Both || shape == Shape::SentinelPrevious;
    }

    bool mergesNext(Shape shape)
    {
        return shape == Shape::Forward || shape == Shape::Both || shape == Shape::SentinelNext;
    }

    bool isTop(Shape shape)
    {
        return shape == Shape::Top || shape == Shape::TopPrevious || shape == Shape::TopTrim;
    }

    uint32_t head(const Case &input)
    {
        return kState + input.bin * 8u;
    }

    std::array<uint32_t, 12> chunkAddresses(const Case &input)
    {
        const uint32_t next = kChunk + input.size;
        return {kPrev, kChunk, next, next + 0x80u, kOtherTop, kPrevLeft, kPrevRight, kNextLeft,
                kNextRight, kLargeMembers[0], kLargeMembers[1], kLargeMembers[2]};
    }

    struct Outcome
    {
        R5900Context ctx{};
        std::array<uint8_t, 0xc0> stack{};
        std::array<uint32_t, 0x440 / 4> allocator{};
        std::array<std::array<uint32_t, 4>, 12> chunks{};
        uint32_t programBreak{}, reentErrno{}, sharedErrno{}, owner{}, depth{};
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

    void link(uint32_t node, uint32_t forward, uint32_t backward)
    {
        store(node + 8u, forward);
        store(node + 0xcu, backward);
    }

    void seedHeap(const Case &input)
    {
        const Shape shape = input.shape;
        const uint32_t next = kChunk + input.size;
        const uint32_t top = isTop(shape) ? next : kOtherTop;
        store(kState + 8u, top);
        store(kState + 0x430u, kSpan);
        ::ga2::store<uint64_t>(kState + 0x408u, shape == Shape::TopTrim ? 0x2000u : UINT64_MAX);
        store(kState + 0x410u, 0u);
        store(kData_Word_Brk_C05801, top + 0x6000u);
        store(kC05801ErrnoPointerWord, kC05652SharedErrnoWord);
        store(kC05652SharedErrnoWord, kSharedErrnoSeed);
        store(kReent, kErrnoSeed);
        store(kChunk + 4u, input.size | (mergesPrevious(shape) ? 0u : 1u));
        store(next + 4u, isTop(shape) ? 0x6001u : 0x81u);
        store(next + 0x84u, mergesNext(shape) ? 0x80u : 0x81u);

        if (mergesPrevious(shape))
        {
            store(kChunk, 0x80u);
            store(kPrev + 4u, 0x81u);
            if (shape == Shape::SentinelPrevious)
            {
                link(kPrev, kSentinel, kSentinel);
                link(kSentinel, kPrev, kPrev);
            }
            else
            {
                link(kPrev, kPrevRight, kPrevLeft);
                store(kPrevLeft + 8u, kPrev);
                store(kPrevRight + 0xcu, kPrev);
            }
        }
        if (mergesNext(shape))
        {
            if (shape == Shape::SentinelNext)
            {
                link(next, kSentinel, kSentinel);
                link(kSentinel, next, next);
            }
            else
            {
                link(next, kNextRight, kNextLeft);
                store(kNextLeft + 8u, next);
                store(kNextRight + 0xcu, next);
            }
        }
        if (shape == Shape::LargeWalk)
        {
            constexpr std::array<uint32_t, 3> sizes{0x3c0u, 0x340u, 0x280u};
            for (unsigned i = 0u; i < sizes.size(); ++i)
            {
                store(kLargeMembers[i] + 4u, sizes[i] | 1u);
                link(kLargeMembers[i], i + 1u < sizes.size() ? kLargeMembers[i + 1u] : head(input),
                     i != 0u ? kLargeMembers[i - 1u] : head(input));
            }
            link(head(input), kLargeMembers.front(), kLargeMembers.back());
            store(kState + 4u, 1u << (input.bin >> 2u));
        }
        else if (input.bin > 1u)
            link(head(input), head(input), head(input));
    }

    void stockFragment(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        for (const auto &binding : kC05801StockBindings)
            if (binding.pc == ctx->pc)
            {
                binding.function(ram, ctx, runtime);
                return;
            }
        std::fprintf(stderr, "Unbound malloc free stock PC %08x\n", ctx->pc);
        runtime->eeScheduler().requestStop();
    }

    void nativeEntry(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_FreeChunk, 0u>(ram, ctx, runtime);
    }

    void halt(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
    {
        const auto &run = *g_run;
        auto &out = *run.out;
        out.ctx = *ctx;
        std::memcpy(out.stack.data(), run.ram + kStack - out.stack.size(), out.stack.size());
        std::memcpy(out.allocator.data(), run.ram + kState, sizeof(out.allocator));
        const auto addresses = chunkAddresses(*run.input);
        for (unsigned i = 0u; i < addresses.size(); ++i)
            std::memcpy(out.chunks[i].data(), run.ram + addresses[i], sizeof(out.chunks[i]));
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
            if (!runtime.registerFunction(kC05627StockEntry, &nativeEntry))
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
        ::ga2::abi::setScalarReg(initial.r[5], input.shape == Shape::Null ? 0u : kChunk + 8u);
        ::ga2::abi::setScalarReg(initial.r[29], kStack);
        ::ga2::abi::setScalarReg(initial.r[31], kReturn);
        initial.pc = kC05627StockEntry;
        initial.branch_pc = 0x123300u;
        initial.cop0_status = kStatus;

        auto &scheduler = runtime.eeScheduler();
        scheduler.reset(ram, initial);
        scheduler.bindMainContextForSyscall(initial, ram);
        runtime.configureGuestHeap(kHeapBegin, kHeapEnd);
        const bool recursive = input.shape != Shape::TopTrim;
        const int sema = scheduler.createSemaphore(recursive ? 0 : 1, 1, 0u, 0u);
        if (sema <= 0 || scheduler.currentThreadId() <= 0)
            return false;
        store(kData_HeapLockOwner, recursive ? scheduler.currentThreadId() : UINT32_MAX);
        store(kData_HeapLockDepth, recursive ? 1u : 0u);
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
               a.stack == b.stack && a.allocator == b.allocator && a.chunks == b.chunks &&
               a.programBreak == b.programBreak && a.reentErrno == b.reentErrno &&
               a.sharedErrno == b.sharedErrno && a.owner == b.owner && a.depth == b.depth && a.semaCount == b.semaCount;
    }

    bool expected(const Case &input, const Outcome &out)
    {
        const Shape shape = input.shape;
        const bool recursive = shape != Shape::TopTrim;
        const bool backward = mergesPrevious(shape);
        const uint32_t allocated = backward ? kPrev : kChunk;
        const uint32_t size = input.size + (backward ? 0x80u : 0u) + (mergesNext(shape) ? 0x80u : 0u);
        const uint32_t oldTop = isTop(shape) ? kChunk + input.size : kOtherTop;
        const uint32_t expectedBreak = shape == Shape::TopTrim ? oldTop : oldTop + 0x6000u;
        if (out.ctx.pc != kReturn || out.ctx.cop0_status != kStatus || out.programBreak != expectedBreak ||
            out.reentErrno != kErrnoSeed || out.sharedErrno != (recursive ? kSharedErrnoSeed : 0u) ||
            out.owner != (recursive ? EeScheduler::kMainThreadId : UINT32_MAX) ||
            out.depth != (recursive ? 1u : 0u) || out.semaCount != (recursive ? 0 : 1))
            return false;
        if (shape == Shape::Null)
            return out.allocator[2] == kOtherTop && out.chunks[1][1] == 0x81u && out.allocator[1] == 0u;

        const auto &chunk = out.chunks[backward ? 0u : 1u];
        if (isTop(shape))
        {
            const uint32_t topSize = shape == Shape::TopTrim ? 0x81u : (size + 0x6000u) | 1u;
            return out.allocator[2] == allocated && chunk[1] == topSize &&
                   out.allocator[0x430 / 4] == (shape == Shape::TopTrim ? kSpan - 0x6000u : kSpan) &&
                   (!backward || (out.chunks[5][2] == kPrevRight && out.chunks[6][3] == kPrevLeft));
        }

        const auto &footer = out.chunks[mergesNext(shape) ? 3u : 2u];
        if (chunk[1] != (size | 1u) || footer[0] != size || out.allocator[2] != kOtherTop ||
            (out.chunks[2][1] & 1u) != 0u ||
            (backward && shape != Shape::SentinelPrevious &&
             (out.chunks[5][2] != kPrevRight || out.chunks[6][3] != kPrevLeft)) ||
            (mergesNext(shape) && shape != Shape::SentinelNext &&
             (out.chunks[7][2] != kNextRight || out.chunks[8][3] != kNextLeft)))
            return false;
        if (shape == Shape::LargeWalk)
            return chunk[2] == kLargeMembers[2] && chunk[3] == kLargeMembers[1] &&
                   out.chunks[10][2] == allocated && out.chunks[11][3] == allocated;

        const unsigned binWord = input.bin * 2u;
        const uint32_t binMap = input.bin == 1u ? 0u : 1u << (input.bin >> 2u);
        return chunk[2] == head(input) && chunk[3] == head(input) &&
               out.allocator[binWord + 2u] == allocated && out.allocator[binWord + 3u] == allocated &&
               out.allocator[1] == binMap && out.allocator[0x430 / 4] == kSpan;
    }

    void explain(const Case &input, const Outcome &a, const Outcome &b)
    {
        std::fprintf(stderr, "%s C05627 %s halted=%d/%d cycles=%llu/%llu branch=%08x/%08x expected=%d/%d\n",
                     GA2_DISC_NAME, input.name, a.halted, b.halted,
                     static_cast<unsigned long long>(a.cycles), static_cast<unsigned long long>(b.cycles),
                     a.ctx.branch_pc, b.ctx.branch_pc, expected(input, a), expected(input, b));
        std::fprintf(stderr, "  break=%08x/%08x errno=%08x/%08x shared=%08x/%08x owner=%u/%u depth=%u/%u sema=%d/%d\n",
                     a.programBreak, b.programBreak, a.reentErrno, b.reentErrno, a.sharedErrno, b.sharedErrno,
                     a.owner, b.owner, a.depth, b.depth, a.semaCount, b.semaCount);
        for (unsigned i = 1u; i < 32u; ++i)
            if (std::memcmp(&a.ctx.r[i], &b.ctx.r[i], sizeof(a.ctx.r[i])) != 0)
                std::fprintf(stderr, "  r%u=%016llx/%016llx\n", i,
                             static_cast<unsigned long long>(_mm_cvtsi128_si64(a.ctx.r[i])),
                             static_cast<unsigned long long>(_mm_cvtsi128_si64(b.ctx.r[i])));
        for (unsigned i = 0u; i < a.chunks.size(); ++i)
            if (a.chunks[i] != b.chunks[i])
                std::fprintf(stderr, "  chunk %08x stock=%08x,%08x,%08x,%08x native=%08x,%08x,%08x,%08x\n",
                             chunkAddresses(input)[i], a.chunks[i][0], a.chunks[i][1], a.chunks[i][2], a.chunks[i][3],
                             b.chunks[i][0], b.chunks[i][1], b.chunks[i][2], b.chunks[i][3]);
        for (unsigned i = 0u; i < a.allocator.size(); ++i)
            if (a.allocator[i] != b.allocator[i])
                std::fprintf(stderr, "  allocator+%03x=%08x/%08x\n", i * 4u, a.allocator[i], b.allocator[i]);
    }
}

int runMallocFreeStockProof()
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
    std::printf("%s C05627 stock comparisons: %zu, failures: %u\n", GA2_DISC_NAME, kCases.size(), failures);
    return failures != 0;
}

GA2_END_DISC_NS

int main()
{
    return GA2_DISC_NS::runMallocFreeStockProof();
}
