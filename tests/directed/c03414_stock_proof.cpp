#include "ga2gen.h"
#include "ga2/data_addr_wave_t4.h"
#include "ga2/data_addr_wave_t18.h"

#if defined(GA2D_C03414_STOCK_PROOF)
#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

struct C03414StockBinding
{
    uint32_t pc;
    PS2Runtime::RecompiledFunction function;
};

#include "ga2_stock_C03414.inc"

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
    constexpr uint32_t kSelf = 0x00910000u;
    constexpr uint32_t kSlotTable = 0x00920000u;
    constexpr uint32_t kGap = 0x00930000u;
    constexpr uint32_t kTarget = 0x00940000u;
    constexpr uint32_t kEntrySp = 0x00f00000u;
    constexpr uint32_t kHaltPc = 0x001f4ff0u;

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kGapOffset = 0x68u, kIdOffset = 0x64u, kStateOffset = 0x60u, kElapsedOffset = 0x6cu;
    constexpr uint32_t kSlotBase = 0xd0u, kSlotFlags = 0u, kSlotId = 8u, kSlotIndex = 0x2cu;
#else
    constexpr uint32_t kGapOffset = 0x64u, kIdOffset = 0x60u, kStateOffset = 0x5cu, kElapsedOffset = 0x68u;
    constexpr uint32_t kSlotBase = 0xa0u, kSlotFlags = 8u, kSlotId = 0x10u, kSlotIndex = 0x34u;
#endif
    constexpr uint32_t kSlotStride = 0x48u;
    constexpr uint32_t kTargetClearOffset = 0xacu;

    struct Point
    {
        uint32_t pc = 0;
        uint32_t branchPc = 0;
        uint64_t cycles = 0;
        R5900Context context{};
        std::array<uint8_t, 0x40> frame{};
    };

    struct Outcome
    {
        std::vector<Point> checkpoints;
        Point finish;
        std::array<uint8_t, 0x200> self{};
        std::array<uint8_t, 0x200> target{};
        std::array<uint8_t, 0x300> slotTable{};
        std::array<uint8_t, 0x100> gap{};
        uint32_t slotMask = 0;
        uint8_t lookupByte = 0;
        bool halted = false;
    };

    enum class Case : uint8_t { NoGap, ZeroId, ResetWithTarget, ResetNoTarget, MaskedMiss, SuccessSpan, SecondSpan, BetweenSpans, PastEnd };
    bool g_resumed = false;
    uint64_t g_entryCycle = 0;
    Outcome *g_outcome = nullptr;
    uint8_t *g_rdram = nullptr;
    ::ga2::abi::CheckpointService g_previousCheckpoint = nullptr;

    uint64_t low64(const __m128i &value)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(value));
    }

    bool checkpointPc(uint32_t pc)
    {
        return pc == kAddr_Common_IsSlotFlagSet || pc == kAddr_Common_ClassifySlot ||
               pc == kAddr_Common_IsTimeInGap || pc == kAddr_Common_LookupMaskedByte48 ||
               pc == kAddr_Game_SetBit0ClearWordA0 || pc == kAddr_Game_GetBit0OfWord0 ||
               pc == kAddr_Common_IsTimeInGap + 0x58u || pc == kAddr_Common_IsTimeInGap + 0x30u ||
               pc == kAddr_Common_IsTimeInGap + 0x80u || pc == kAddr_Common_IsTimeInGap + 0x8cu;
    }

    void capture(Point &point, const R5900Context *ctx, PS2Runtime &runtime)
    {
        point.pc = ctx->pc;
        point.branchPc = ctx->branch_pc;
        point.context = *ctx;
        point.cycles = runtime.eeScheduler().eeCycleCount() - g_entryCycle;
        const uint32_t sp = static_cast<uint32_t>(low64(ctx->r[29]));
        if (sp <= PS2_RAM_SIZE - point.frame.size())
            std::memcpy(point.frame.data(), g_rdram + sp, point.frame.size());
    }

    void recordCheckpoint(PS2Runtime &runtime, R5900Context *ctx)
    {
        if (g_outcome && checkpointPc(ctx->pc))
        {
            Point point;
            capture(point, ctx, runtime);
            g_outcome->checkpoints.push_back(point);
        }
    }

    bool observeNativeCheckpoint(PS2Runtime &runtime, R5900Context *ctx)
    {
        if (!g_resumed && ctx->pc == kAddr_Common_IsTimeInGap + 0x58u)
        {
            // Match stockFragment's observation at resumed entry, after dispatch.
            if (!g_previousCheckpoint || !g_previousCheckpoint(runtime, ctx)) return false;
            g_resumed = true;
            runtime.postEeEvent({EeEventType::ExternalWake, 0, 0});
        }
        recordCheckpoint(runtime, ctx);
        // Inline callees continue on the native host stack after observation.
        return true;
    }

    const C03414StockBinding *bindingAt(uint32_t pc)
    {
        for (const C03414StockBinding &binding : kC03414StockBindings)
            if (binding.pc == pc)
                return &binding;
        return nullptr;
    }

    void stockFragment(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
    {
        if (ctx->pc == kC03414StockEntry)
            g_entryCycle = runtime->eeScheduler().eeCycleCount();
        // Force both generated gap-loop backedges to yield at their published PCs.
        if (ctx->pc == kAddr_Common_IsTimeInGap || ctx->pc == kAddr_Common_IsTimeInGap + 0x58u)
            runtime->postEeEvent({EeEventType::ExternalWake, 0, 0});
        recordCheckpoint(*runtime, ctx);
        const C03414StockBinding *const binding = bindingAt(ctx->pc);
        if (binding)
            binding->function(rdram, ctx, runtime);
    }

    void stockHalt(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
    {
        g_outcome->halted = true;
        capture(g_outcome->finish, ctx, *runtime);
        std::memcpy(g_outcome->self.data(), g_rdram + kSelf, g_outcome->self.size());
        std::memcpy(g_outcome->target.data(), g_rdram + kTarget, g_outcome->target.size());
        std::memcpy(g_outcome->slotTable.data(), g_rdram + kSlotTable, g_outcome->slotTable.size());
        std::memcpy(g_outcome->gap.data(), g_rdram + kGap, g_outcome->gap.size());
        std::memcpy(&g_outcome->slotMask, g_rdram + kData_Word_2ce400, sizeof(g_outcome->slotMask));
        g_outcome->lookupByte = g_rdram[kData_Table_2ce130];
        runtime->eeScheduler().requestStop();
    }

    void lostFiber(uint8_t *, R5900Context *, PS2Runtime *runtime)
    {
        std::fprintf(stderr, "lost native gap continuation\n");
        runtime->eeScheduler().requestStop();
    }

    void nativeEntry(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
    {
        g_entryCycle = runtime->eeScheduler().eeCycleCount();
        for (unsigned i = 0; i < 8; ++i)
            runtime->postEeEvent({EeEventType::ExternalWake, 0, 0});
        ::ga2::abi::callin<&Game_UpdateSlotGapAnimation_C03414, 0u>(rdram, ctx, runtime);
    }

    void clearDispatchTable()
    {
        std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
    }

    void write32(uint8_t *ram, uint32_t address, uint32_t value)
    {
        std::memcpy(ram + address, &value, sizeof(value));
    }

    void seedContext(R5900Context &ctx, float delta)
    {
        constexpr uint64_t high = 0x9e37000000000000ull;
        ctx = R5900Context{};
        for (unsigned r = 1; r < 32; ++r)
            ctx.r[r] = _mm_set_epi64x(static_cast<int64_t>(high + r), static_cast<int64_t>(0x100u + r));
        ctx.r[4] = _mm_set_epi64x(static_cast<int64_t>(high + 4u), kSelf);
        ctx.r[16] = _mm_set_epi64x(static_cast<int64_t>(high + 16u), 0x16161616u);
        ctx.r[17] = _mm_set_epi64x(static_cast<int64_t>(high + 17u), 0x17171717u);
        ctx.r[29] = _mm_set_epi64x(static_cast<int64_t>(high + 29u), kEntrySp);
        ctx.r[31] = _mm_set_epi64x(static_cast<int64_t>(high + 31u), kHaltPc);
        ctx.f[12] = delta;
        ctx.f[20] = -7.5f;
        ctx.pc = kC03414StockEntry;
        ctx.branch_pc = 0x12345678u;
        ctx.in_delay_slot = false;
    }

    void setupCase(uint8_t *ram, Case which)
    {
        std::memset(ram, 0, PS2_RAM_SIZE);
        write32(ram, kData_AdvTextSlotFlags_2b68e0, kSlotTable);
        write32(ram, kData_Word_2ce400, which == Case::MaskedMiss ? 0u : 1u);
        ram[kData_Table_2ce130] = 1u;
        write32(ram, kSelf + kGapOffset, which == Case::NoGap ? 0u : kGap);
        write32(ram, kSelf + kIdOffset, which == Case::ZeroId ? 0u : 1u);
        write32(ram, kSelf + kStateOffset, 0u);
        write32(ram, kSelf + 0x10u, (which == Case::ResetNoTarget) ? 0u : kTarget);
        write32(ram, kSelf + kElapsedOffset, 0x3e800000u); // 0.25 seconds.
        const uint32_t slot = kSlotTable + kSlotBase + kSlotStride;
        write32(ram, slot + kSlotFlags, which == Case::ResetWithTarget || which == Case::ResetNoTarget ? 0u : 1u);
        write32(ram, slot + kSlotId, 1u);
        write32(ram, slot + kSlotIndex, 0u);
        write32(ram, kGap, 1u);
        const uint16_t end = 1000u;
        std::memcpy(ram + kGap + 2u, &end, sizeof(end));
        if (which == Case::SuccessSpan)
        {
            const uint16_t start = 0u, length = 100u;
            std::memcpy(ram + kGap + 4u, &start, sizeof(start));
            std::memcpy(ram + kGap + 6u, &length, sizeof(length));
        }
        if (which == Case::SecondSpan || which == Case::BetweenSpans || which == Case::PastEnd)
        {
            ram[kGap] = which == Case::PastEnd ? 1u : 2u;
            write32(ram, kGap + 4u, 10u << 16);
            write32(ram, kGap + 8u, (20u << 16) | (which == Case::BetweenSpans ? 50u : 40u));
        }
        write32(ram, kTarget, 1u);
        write32(ram, kTarget + kTargetClearOffset, 0xa5a55a5au);
    }

    bool runOne(PS2Runtime &runtime, uint8_t *ram, Case which, bool native, Outcome &outcome)
    {
        clearDispatchTable();
        outcome = Outcome{};
        g_outcome = &outcome;
        g_rdram = ram;
        g_resumed = false;
        setupCase(ram, which);
        if (native)
        {
            if (!runtime.registerFunction(kC03414StockEntry, &nativeEntry) ||
                !runtime.registerFunction(kAddr_Common_IsTimeInGap + 0x58u, &lostFiber))
                return false;
        }
        else
        {
            for (const C03414StockBinding &binding : kC03414StockBindings)
                if (!runtime.registerFunction(binding.pc, &stockFragment))
                    return false;
        }
        if (!runtime.registerFunction(kHaltPc, &stockHalt))
            return false;

        R5900Context initial{};
        seedContext(initial, which == Case::NoGap || which == Case::ZeroId ? 2.0f : 0.5f);
        runtime.eeScheduler().reset(ram, initial);
        if (native)
        {
            g_previousCheckpoint = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &observeNativeCheckpoint;
        }
        if (!native)
            for (uint64_t when = 4; when <= 60; when += 8)
                runtime.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, when);
        runtime.eeScheduler().run();
        if (native)
            ::ga2::abi::g_checkpointService = g_previousCheckpoint;
        g_previousCheckpoint = nullptr;
        return outcome.halted;
    }

    bool equalSnapshots(const std::vector<Point> &left, const std::vector<Point> &right)
    {
        if (left.size() != right.size())
            return false;
        for (size_t i = 0; i < left.size(); ++i)
            if (left[i].pc != right[i].pc || left[i].branchPc != right[i].branchPc ||
                left[i].cycles != right[i].cycles ||
                std::memcmp(&left[i].context, &right[i].context, sizeof(R5900Context)) != 0 ||
                left[i].frame != right[i].frame)
            {
                const auto *a = reinterpret_cast<const unsigned char *>(&left[i].context);
                const auto *b = reinterpret_cast<const unsigned char *>(&right[i].context);
                for (size_t j = 0; j < sizeof(R5900Context); ++j)
                    if (a[j] != b[j])
                        std::fprintf(stderr, "checkpoint %zu context byte %zu: %02x/%02x\n", i, j, a[j], b[j]);
                return false;
            }
        return true;
    }

    int runC03414StockProof()
    {
        using namespace ::ga2test;
        const int before = counters().failures;
        const char *oldFibers = std::getenv("GA2_EE_FIBERS");
        const char *oldLevel = std::getenv("GA2_EE_FIBERS_LEVEL");
        const std::string fibers = oldFibers ? oldFibers : "";
        const std::string level = oldLevel ? oldLevel : "";
        const bool hadFibers = oldFibers != nullptr, hadLevel = oldLevel != nullptr;
#if defined(_MSC_VER)
        _putenv_s("GA2_EE_FIBERS", "1"); _putenv_s("GA2_EE_FIBERS_LEVEL", "3");
#else
        setenv("GA2_EE_FIBERS", "1", 1); setenv("GA2_EE_FIBERS_LEVEL", "3", 1);
#endif
        struct RestoreEnvironment
        {
            bool hadFibers; bool hadLevel; std::string fibers; std::string level;
            ~RestoreEnvironment()
            {
#if defined(_MSC_VER)
                _putenv_s("GA2_EE_FIBERS", hadFibers ? fibers.c_str() : "");
                _putenv_s("GA2_EE_FIBERS_LEVEL", hadLevel ? level.c_str() : "");
#else
                if (hadFibers) setenv("GA2_EE_FIBERS", fibers.c_str(), 1); else unsetenv("GA2_EE_FIBERS");
                if (hadLevel) setenv("GA2_EE_FIBERS_LEVEL", level.c_str(), 1); else unsetenv("GA2_EE_FIBERS_LEVEL");
#endif
            }
        } restoreEnvironment{hadFibers, hadLevel, fibers, level};

        PS2Runtime runtime;
        GA2T_CHECK(runtime.memory().initialize());
        uint8_t *const ram = runtime.memory().getRDRAM();
        if (!ram)
            return counters().failures - before;
        struct RestoreArena { uint8_t *old = ::ga2::g_arena; ~RestoreArena() { ::ga2::g_arena = old; } } restoreArena;
        ::ga2::g_arena = ram;

        const std::array<Case, 9> cases{Case::NoGap, Case::ZeroId, Case::ResetWithTarget,
                                        Case::ResetNoTarget, Case::MaskedMiss, Case::SuccessSpan,
                                        Case::SecondSpan, Case::BetweenSpans, Case::PastEnd};
        for (Case which : cases)
        {
            Outcome stock, native;
            const bool stockRan = runOne(runtime, ram, which, false, stock);
            const bool nativeRan = runOne(runtime, ram, which, true, native);
            GA2T_CHECK(stockRan && nativeRan);
            if (!stockRan || !nativeRan)
                continue;
            constexpr std::array<size_t, 9> expectedCounts{0, 0, 3, 1, 3, 7, 9, 8, 7};
            GA2T_CHECK(stock.checkpoints.size() == expectedCounts[static_cast<unsigned>(which)]);
            const bool same = stock.checkpoints.size() == native.checkpoints.size() &&
                equalSnapshots(stock.checkpoints, native.checkpoints) &&
                stock.finish.pc == native.finish.pc && stock.finish.branchPc == native.finish.branchPc &&
                stock.finish.cycles == native.finish.cycles &&
                std::memcmp(&stock.finish.context, &native.finish.context, sizeof(R5900Context)) == 0 &&
                stock.finish.frame == native.finish.frame && stock.self == native.self &&
                stock.target == native.target && stock.slotTable == native.slotTable && stock.gap == native.gap &&
                stock.slotMask == native.slotMask && stock.lookupByte == native.lookupByte;
            if (!same)
                std::fprintf(stderr, "[C03414 stock proof] %s case %u diverged (%zu stock checkpoints, %zu native)\n",
                             GA2_DISC_NAME, static_cast<unsigned>(which), stock.checkpoints.size(), native.checkpoints.size());
            if (!same)
            {
                std::fprintf(stderr, "cycles %llu/%llu branch %08x/%08x frame %d self %d target %d gap %d slots %d\n",
                             static_cast<unsigned long long>(stock.finish.cycles),
                             static_cast<unsigned long long>(native.finish.cycles),
                             stock.finish.branchPc, native.finish.branchPc, stock.finish.frame == native.finish.frame,
                             stock.self == native.self, stock.target == native.target, stock.gap == native.gap,
                             stock.slotTable == native.slotTable);
                const auto *a = reinterpret_cast<const unsigned char *>(&stock.finish.context);
                const auto *b = reinterpret_cast<const unsigned char *>(&native.finish.context);
                for (size_t i = 0; i < sizeof(R5900Context); ++i)
                    if (a[i] != b[i]) std::fprintf(stderr, "finish byte %zu %02x/%02x\n", i, a[i], b[i]);
                for (unsigned i = 0; i < 32; ++i)
                    if (std::memcmp(&stock.finish.context.r[i], &native.finish.context.r[i], sizeof(__m128i)))
                        std::fprintf(stderr, "r%u differs\n", i);
                for (const auto *result : {&stock, &native})
                {
                    std::fprintf(stderr, "%s", result == &stock ? "stock" : "native");
                    for (const auto &point : result->checkpoints)
                        std::fprintf(stderr, " %08x@%llu", point.pc, static_cast<unsigned long long>(point.cycles));
                    std::fputc('\n', stderr);
                }
            }
            GA2T_CHECK(same);
            GA2T_CHECK(stock.halted && native.halted);
            if (which == Case::SuccessSpan || which == Case::SecondSpan)
            {
                uint32_t elapsed = 0;
                std::memcpy(&elapsed, native.self.data() + kElapsedOffset, sizeof(elapsed));
                GA2T_CHECK(elapsed == 0x3f400000u); // 0.75 seconds.
                uint32_t bitWord = 0;
                std::memcpy(&bitWord, native.target.data(), sizeof(bitWord));
                GA2T_CHECK(bitWord == 0u);
            }
            if (which == Case::ResetWithTarget)
            {
                uint32_t value = 0;
                std::memcpy(&value, native.self.data() + kStateOffset, sizeof(value));
                GA2T_CHECK(value == 0xffffffffu);
                std::memcpy(&value, native.target.data(), sizeof(value));
                GA2T_CHECK(value == 0u);
            }
        }
        g_outcome = nullptr;
        g_rdram = nullptr;
        return counters().failures - before;
    }
}

int runC03414StockOracle() { return runC03414StockProof(); }
GA2T_REGISTER(runC03414StockOracle);
}
GA2_END_DISC_NS

int main()
{
    const int failures = GA2_DISC_NS::tests::runC03414StockOracle();
    if (failures == 0)
        std::printf("%s C03414 stock/native proof passed\n", GA2_DISC_NAME);
    return failures == 0 ? 0 : 1;
}
#endif
