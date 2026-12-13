#include "ga2gen.h"

#include "ga2/data_addr_wave_libc_sbrk.h"
#include "ps2_runtime.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>

struct C05801StockBinding
{
    uint32_t pc;
    PS2Runtime::RecompiledFunction function;
};
#include "ga2_stock_C05801.inc"

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kStack = 0x001ff000u;
    constexpr uint32_t kReturn = 0x002b0000u;
    constexpr uint32_t kErrno = 0x00110080u;
    constexpr uint32_t kRequestedErrno = 0x00110084u;
    constexpr uint32_t kCurrentErrnoSeed = 0x7f7f7f7fu;
    constexpr uint32_t kRequestedErrnoSeed = 0xf7135069u;
    constexpr uint32_t kSharedErrnoSeed = 0xcf1032b1u;
    constexpr uint32_t kHeapStart = 0x00800000u;
    constexpr uint32_t kHeapEnd = 0x00900020u;
    constexpr uint32_t kEie = 0x00010000u;
    constexpr uint32_t kStatusOther = 0x4a020003u;

    enum class Mode : uint8_t { Direct, ReentrantSeparate, ReentrantShared };

    uint32_t entryFor(Mode mode)
    {
        return mode == Mode::Direct ? kC05801StockEntry : kC05652StockEntry;
    }

    uint32_t errnoPointerFor(Mode mode)
    {
        return mode == Mode::ReentrantShared ? kC05652SharedErrnoWord : kErrno;
    }

    enum class Scenario : uint8_t
    {
        SuccessEieClear,
        NegativeIncrementEieSet,
        ExactHeapEnd,
        OverflowEieClear,
        OverflowEieSet,
        WrappedCandidate,
    };

    struct Inputs
    {
        Scenario scenario;
        uint32_t oldBreak;
        int32_t increment;
        uint32_t status;
        uint32_t result;
        uint32_t finalBreak;
        uint32_t errnoValue;
        uint64_t expectedCycles;
    };

    constexpr std::array<Inputs, 6> kCases{{
        {Scenario::SuccessEieClear, 0x008ff000u, 0x10, kStatusOther, 0x008ff000u, 0x008ff010u, 0u, 24u},
        {Scenario::NegativeIncrementEieSet, 0x00900010u, -0x20, kStatusOther | kEie,
         0x00900010u, 0x008ffff0u, 0u, 24u},
        {Scenario::ExactHeapEnd, 0x00900010u, 0x10, kStatusOther | kEie,
         0x00900010u, 0x00900020u, 0u, 24u},
        {Scenario::OverflowEieClear, 0x00900010u, 0x11, kStatusOther,
         0xffffffffu, 0x00900010u, 12u, 32u},
        {Scenario::OverflowEieSet, 0x00900010u, 0x11, kStatusOther | kEie,
         0xffffffffu, 0x00900010u, 12u, 32u},
        {Scenario::WrappedCandidate, 0x7fffffe0u, 0x40, kStatusOther,
         0xffffffffu, 0x7fffffe0u, 12u, 32u},
    }};

    struct Outcome
    {
        R5900Context context{};
        std::array<uint8_t, 0x60> frame{};
        uint32_t breakWord{};
        uint32_t errnoPointer{};
        uint32_t errnoWord{};
        uint32_t requestedErrno{}, sharedErrno{};
        uint64_t cycles{};
        bool halted{};
    };

    Outcome *g_outcome{};
    uint8_t *g_ram{};
    uint64_t g_cycleStart{};

    uint64_t low(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    uint64_t high(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[reg], 8)));
    }

    const C05801StockBinding *bindingAt(uint32_t pc)
    {
        for (const auto &binding : kC05801StockBindings)
            if (binding.pc == pc)
                return &binding;
        return nullptr;
    }

    void capture(PS2Runtime &runtime, R5900Context *ctx)
    {
        g_outcome->context = *ctx;
        std::memcpy(g_outcome->frame.data(), g_ram + kStack - g_outcome->frame.size(),
                    g_outcome->frame.size());
        g_outcome->breakWord = ::ga2::load<uint32_t>(kData_Word_Brk_C05801);
        g_outcome->errnoPointer = ::ga2::load<uint32_t>(kC05801ErrnoPointerWord);
        g_outcome->errnoWord = ::ga2::load<uint32_t>(g_outcome->errnoPointer);
        g_outcome->requestedErrno = ::ga2::load<uint32_t>(kRequestedErrno);
        g_outcome->sharedErrno = ::ga2::load<uint32_t>(kC05652SharedErrnoWord);
        g_outcome->cycles = runtime.eeScheduler().eeCycleCount() - g_cycleStart;
    }

    void stockFragment(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        const C05801StockBinding *const binding = bindingAt(ctx->pc);
        if (!binding)
        {
            std::fprintf(stderr, "[C05801 stock proof] %s: unbound generated PC 0x%08x\n", GA2_DISC_NAME, ctx->pc);
            runtime->eeScheduler().requestStop();
            return;
        }
        binding->function(ram, ctx, runtime);
    }

    void nativeEntry(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_Sbrk, 0u>(ram, ctx, runtime);
    }

    void nativeWrapper(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_SbrkReentrant, 0u>(ram, ctx, runtime);
    }

    void halt(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
    {
        g_outcome->halted = true;
        capture(*runtime, ctx);
        runtime->eeScheduler().requestStop();
    }

    void clearTable()
    {
        std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
    }

    void seed(R5900Context &ctx, const Inputs &input, Mode mode)
    {
        ctx = R5900Context{};
        for (unsigned reg = 1u; reg < 32u; ++reg)
            ctx.r[reg] = _mm_set_epi64x(0x4b5a690000000000ll + reg, 0x1020304000000000ll + reg);
        const auto increment = static_cast<uint64_t>(static_cast<int64_t>(input.increment));
        if (mode == Mode::Direct)
            ::ga2::abi::setScalarReg(ctx.r[4], increment);
        else
        {
            ::ga2::abi::setScalarReg(ctx.r[4], kRequestedErrno);
            ::ga2::abi::setScalarReg(ctx.r[5], increment);
        }
        ::ga2::abi::setScalarReg(ctx.r[29], kStack);
        ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
        ctx.pc = entryFor(mode);
        ctx.branch_pc = 0x00123300u;
        ctx.cop0_status = input.status;
    }

    bool runOne(PS2Runtime &runtime, uint8_t *ram, const Inputs &input, Mode mode, bool native, Outcome &out)
    {
        clearTable();
        out = Outcome{};
        g_outcome = &out;
        g_ram = ram;
        std::memset(ram, 0, PS2_RAM_SIZE);
        ::ga2::store<uint32_t>(kData_Word_Brk_C05801, input.oldBreak);
        ::ga2::store<uint32_t>(kC05801ErrnoPointerWord, errnoPointerFor(mode));
        ::ga2::store<uint32_t>(kErrno, kCurrentErrnoSeed);
        ::ga2::store<uint32_t>(kRequestedErrno, kRequestedErrnoSeed);
        ::ga2::store<uint32_t>(kC05652SharedErrnoWord, kSharedErrnoSeed);
        if (native)
        {
            if (!runtime.registerFunction(entryFor(mode), mode == Mode::Direct ? &nativeEntry : &nativeWrapper))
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
        seed(initial, input, mode);
        runtime.eeScheduler().reset(ram, initial);
        runtime.eeScheduler().bindMainContextForSyscall(initial, ram);
        runtime.configureGuestHeap(kHeapStart, kHeapEnd);
        R5900Context *const active = runtime.eeScheduler().currentContext();
        if (!active)
            return false;
        g_cycleStart = runtime.eeScheduler().eeCycleCount();
        runtime.eeScheduler().run();
        return out.halted;
    }

    bool same(const Outcome &a, const Outcome &b)
    {
        return a.halted && b.halted && a.cycles == b.cycles &&
               std::memcmp(&a.context, &b.context, sizeof(R5900Context)) == 0 &&
               a.frame == b.frame && a.breakWord == b.breakWord && a.errnoPointer == b.errnoPointer &&
               a.errnoWord == b.errnoWord && a.requestedErrno == b.requestedErrno && a.sharedErrno == b.sharedErrno;
    }

    void explainDifference(const Inputs &input, Mode mode, const Outcome &stock, const Outcome &native)
    {
        std::fprintf(stderr, "[C05801 stock proof] %s case=%u mode=%u initial-status=%08x cycles stock=%llu native=%llu\n",
                     GA2_DISC_NAME, static_cast<unsigned>(input.scenario), static_cast<unsigned>(mode),
                     input.status,
                     static_cast<unsigned long long>(stock.cycles),
                     static_cast<unsigned long long>(native.cycles));
        std::fprintf(stderr, "  PC stock=%08x native=%08x branch stock=%08x native=%08x delay stock=%u native=%u\n",
                     stock.context.pc, native.context.pc, stock.context.branch_pc, native.context.branch_pc,
                     stock.context.in_delay_slot ? 1u : 0u, native.context.in_delay_slot ? 1u : 0u);
        std::fprintf(stderr, "  COP0 index=%08x/%08x random=%08x/%08x entrylo0=%08x/%08x entrylo1=%08x/%08x context=%08x/%08x pagemask=%08x/%08x wired=%08x/%08x badvaddr=%08x/%08x\n",
                     stock.context.cop0_index, native.context.cop0_index,
                     stock.context.cop0_random, native.context.cop0_random,
                     stock.context.cop0_entrylo0, native.context.cop0_entrylo0,
                     stock.context.cop0_entrylo1, native.context.cop0_entrylo1,
                     stock.context.cop0_context, native.context.cop0_context,
                     stock.context.cop0_pagemask, native.context.cop0_pagemask,
                     stock.context.cop0_wired, native.context.cop0_wired,
                     stock.context.cop0_badvaddr, native.context.cop0_badvaddr);
        std::fprintf(stderr, "  COP0 count=%08x/%08x entryhi=%08x/%08x compare=%08x/%08x status=%08x/%08x cause=%08x/%08x epc=%08x/%08x prid=%08x/%08x config=%08x/%08x\n",
                     stock.context.cop0_count, native.context.cop0_count,
                     stock.context.cop0_entryhi, native.context.cop0_entryhi,
                     stock.context.cop0_compare, native.context.cop0_compare,
                     stock.context.cop0_status, native.context.cop0_status,
                     stock.context.cop0_cause, native.context.cop0_cause,
                     stock.context.cop0_epc, native.context.cop0_epc,
                     stock.context.cop0_prid, native.context.cop0_prid,
                     stock.context.cop0_config, native.context.cop0_config);
        std::fprintf(stderr, "  COP0 badpaddr=%08x/%08x debug=%08x/%08x perf=%08x/%08x taglo=%08x/%08x taghi=%08x/%08x errorepc=%08x/%08x\n",
                     stock.context.cop0_badpaddr, native.context.cop0_badpaddr,
                     stock.context.cop0_debug, native.context.cop0_debug,
                     stock.context.cop0_perf, native.context.cop0_perf,
                     stock.context.cop0_taglo, native.context.cop0_taglo,
                     stock.context.cop0_taghi, native.context.cop0_taghi,
                     stock.context.cop0_errorepc, native.context.cop0_errorepc);
        for (unsigned reg = 1u; reg < 32u; ++reg)
            if (_mm_movemask_epi8(_mm_cmpeq_epi32(stock.context.r[reg], native.context.r[reg])) != 0xffff)
                std::fprintf(stderr, "  r%u low stock=%016llx native=%016llx high stock=%016llx native=%016llx\n",
                             reg, static_cast<unsigned long long>(low(stock.context, reg)),
                             static_cast<unsigned long long>(low(native.context, reg)),
                             static_cast<unsigned long long>(high(stock.context, reg)),
                             static_cast<unsigned long long>(high(native.context, reg)));
        for (size_t i = 0u; i < stock.frame.size(); ++i)
            if (stock.frame[i] != native.frame[i])
            {
                std::fprintf(stderr, "  frame+0x%02zx stock=%02x native=%02x\n",
                             i, stock.frame[i], native.frame[i]);
                break;
            }
        std::fprintf(stderr, "  break stock=%08x native=%08x errno-ptr stock=%08x native=%08x errno stock=%08x native=%08x\n",
                     stock.breakWord, native.breakWord, stock.errnoPointer, native.errnoPointer,
                     stock.errnoWord, native.errnoWord);
        std::fprintf(stderr, "  requested errno=%08x/%08x shared errno=%08x/%08x\n",
                     stock.requestedErrno, native.requestedErrno, stock.sharedErrno, native.sharedErrno);
    }

    int runProof()
    {
        using namespace ::ga2test;
        const int before = counters().failures;
        PS2Runtime runtime;
        const bool initialized = runtime.memory().initialize();
        GA2T_CHECK(initialized);
        if (!initialized)
            return counters().failures - before;
        uint8_t *const ram = runtime.memory().getRDRAM();
        if (!ram)
            return counters().failures - before;
        struct RestoreArena
        {
            uint8_t *saved{::ga2::g_arena};
            ~RestoreArena() { ::ga2::g_arena = saved; }
        } restoreArena;
        ::ga2::g_arena = ram;

        constexpr std::array modes{Mode::Direct, Mode::ReentrantSeparate, Mode::ReentrantShared};
        for (const Mode mode : modes)
        {
            const bool direct = mode == Mode::Direct;
            const bool shared = mode == Mode::ReentrantShared;
            for (const Inputs &input : kCases)
            {
                Outcome stock{}, native{};
                const bool stockRan = runOne(runtime, ram, input, mode, false, stock);
                const bool nativeRan = runOne(runtime, ram, input, mode, true, native);
                GA2T_CHECK(stockRan && nativeRan);
                if (!stockRan || !nativeRan)
                    continue;
                const bool match = same(stock, native);
                if (!match)
                    explainDifference(input, mode, stock, native);
                GA2T_CHECK(match);

                const uint32_t finalEie = native.context.cop0_status & kEie;
                const uint32_t initialEie = input.status & kEie;
                GA2T_CHECK(finalEie == initialEie);
                GA2T_CHECK(static_cast<uint32_t>(low(native.context, 2)) == input.result);
                GA2T_CHECK(native.breakWord == input.finalBreak);
                const uint32_t errnoSeed = shared ? 0u : kCurrentErrnoSeed;
                GA2T_CHECK(native.errnoWord == (input.errnoValue == 0u ? errnoSeed : input.errnoValue));
                GA2T_CHECK(native.sharedErrno == (direct ? kSharedErrnoSeed : shared ? input.errnoValue : 0u));
                GA2T_CHECK(native.requestedErrno ==
                           (shared && input.errnoValue != 0u ? input.errnoValue : kRequestedErrnoSeed));
                GA2T_CHECK(native.cycles == input.expectedCycles + (direct ? 0u : 8u));
                GA2T_CHECK(native.errnoPointer == errnoPointerFor(mode));
                GA2T_CHECK(native.context.pc == kReturn &&
                           native.context.branch_pc == entryFor(mode) + (direct ? 0xa4u : 0x50u));
            }
        }
        return counters().failures - before;
    }
}

namespace tests
{
    int runC05801StockProof() { return runProof(); }
}
GA2_END_DISC_NS

int main()
{
    const int failures = GA2_DISC_NS::tests::runC05801StockProof();
    if (failures == 0)
        std::printf("%s C05652/C05801 generated-stock proof passed (18 comparisons)\n", GA2_DISC_NAME);
    return failures == 0 ? 0 : 1;
}
