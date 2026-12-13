#include "ga2gen.h"

#include "runtime/ee_scheduler.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kStack = 0x01fe0000u;
        constexpr uint32_t kFrame = kStack - 0x40u;
        constexpr uint64_t kRa = 0x1234000000100100ull;
        constexpr uint64_t kHigh = 0xabba001200000000ull;
        constexpr uint64_t kSentinel = 0xccccccccccccccccull;

        struct Conversion
        {
            uint64_t bits;
            int32_t result;
            uint32_t kind;
            int32_t exp;
            uint64_t fraction;
            int32_t v1, a0, a1;
        };

        constexpr Conversion kConversions[]{
            {0x0000000000000000ull, 0, 2, 0, 0, 0, 2, 0},
            {0x8000000000000000ull, 0, 2, 0, 0, 0, 2, 0},
            {0x8000000000000001ull, 0, 2, 0, 0, 0, 2, 0},
            {0x7ff0000000000001ull, 0, 0, 1023, 1, 2, 0, 1},
            {0xfff8000000000100ull, 0, 1, 1023, 0x8000000000100ull, 3, 1, 1},
            {0x3fe8000000000000ull, 0, 3, -1, 0x1800000000000000ull, 1, 3, -1},
            {0x4045600000000000ull, 42, 3, 5, 0x1560000000000000ull, -42, 0, 5},
            {0xc045600000000000ull, -42, 3, 5, 0x1560000000000000ull, -42, 1, 5},
            {0x41dffffffff00000ull, INT32_MAX, 3, 30, 0x1ffffffff0000000ull, -INT32_MAX, 0, 30},
            {0x41e0000000000000ull, INT32_MAX, 3, 31, 0x1000000000000000ull, 0, INT32_MIN, 31},
            {0xc1e0000000200000ull, INT32_MIN, 3, 31, 0x1000000020000000ull, 1, INT32_MIN, 31},
            {0x7ff0000000000000ull, INT32_MAX, 4, 1023, 0x1000000000000000ull, 0, INT32_MIN, 0},
            {0xfff0000000000000ull, INT32_MIN, 4, 1023, 0x1000000000000000ull, 1, INT32_MIN, 0}
        };

        struct UnpackDispatch
        {
            uint32_t pc, branch;
            uint64_t a0, a1, sp, ra, bits, savedRa;
            bool delay;
            unsigned visits;
        } g_unpack{};

        uint64_t low(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }

        bool captureUnpack(PS2Runtime &, R5900Context *ctx)
        {
            g_unpack = {ctx->pc, ctx->branch_pc, low(*ctx, 4), low(*ctx, 5), low(*ctx, 29), low(*ctx, 31),
                        ::ga2::load<uint64_t>(kFrame + 0x20u), ::ga2::load<uint64_t>(kFrame + 0x30u),
                        ctx->in_delay_slot, g_unpack.visits + 1u};
            return true;
        }
    }

    int runSoftfloatDptoli()
    {
        const int before = counters().failures;
        PS2Runtime runtime;
        GA2T_CHECK(runtime.memory().initialize());
        uint8_t *const ram = runtime.memory().getRDRAM();
        if (!ram)
            return counters().failures - before;
        uint8_t *const previousArena = ::ga2::g_arena;
        const auto previousService = ::ga2::abi::g_checkpointService;
        ::ga2::g_arena = ram;

        for (const Conversion &test : kConversions)
        {
            std::memset(ram + kFrame, 0xcc, 0x40u);
            R5900Context initial{};
            for (unsigned i = 1; i < 32; ++i)
                initial.r[i] = _mm_set_epi64x(static_cast<int64_t>(kHigh + i), 0x12300000u + i);
            ::ga2::abi::setScalarReg(initial.r[4], test.bits);
            ::ga2::abi::setScalarReg(initial.r[29], kStack);
            ::ga2::abi::setScalarReg(initial.r[31], kRa);
            initial.pc = kAddr_Libgcc_dptoli;
            runtime.eeScheduler().reset(ram, initial);
            // A level 3 reset installs the runtime fiber service.
            ::ga2::abi::g_checkpointService = &captureUnpack;
            runtime.eeScheduler().bindMainContextForSyscall(initial, ram);
            R5900Context *const active = runtime.eeScheduler().currentContext();
            GA2T_CHECK(active != nullptr);
            if (!active)
                break;
            runtime.eeScheduler().requestStop();
            const uint64_t start = runtime.eeScheduler().eeCycleCount();
            g_unpack = {};
            ::ga2::abi::callin<&Libgcc_dptoli, 0u>(ram, active, &runtime);

            GA2T_CHECK(g_unpack.visits == 1u && g_unpack.pc == kAddr_Libgcc_unpack_d && !g_unpack.delay);
            GA2T_CHECK(g_unpack.branch == kAddr_Libgcc_dptoli + 0x10u && g_unpack.ra == kAddr_Libgcc_dptoli + 0x18u);
            GA2T_CHECK(g_unpack.a0 == kFrame + 0x20u && g_unpack.a1 == kFrame && g_unpack.sp == kFrame);
            GA2T_CHECK(g_unpack.bits == test.bits && g_unpack.savedRa == kRa);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == start + 8u);
            GA2T_CHECK(static_cast<int64_t>(low(*active, 2)) == test.result);
            GA2T_CHECK(static_cast<int64_t>(low(*active, 3)) == test.v1);
            GA2T_CHECK(static_cast<int64_t>(low(*active, 4)) == test.a0 && static_cast<int64_t>(low(*active, 5)) == test.a1);
            GA2T_CHECK(low(*active, 6) == kFrame && low(*active, 7) == ((test.bits >> 52) & 0x7ffu));
            GA2T_CHECK(low(*active, 29) == kStack && low(*active, 31) == kRa);
            GA2T_CHECK(active->pc == static_cast<uint32_t>(kRa) && !active->in_delay_slot &&
                       active->branch_pc == kAddr_Libgcc_dptoli + 0x94u);
            for (unsigned i = 1; i < 32; ++i)
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(active->r[i], 8))) == kHigh + i);

            GA2T_CHECK(::ga2::load<uint32_t>(kFrame) == test.kind);
            GA2T_CHECK(::ga2::load<uint32_t>(kFrame + 4u) == (test.bits >> 63));
            GA2T_CHECK(::ga2::load<uint32_t>(kFrame + 8u) ==
                       (test.kind == 2u ? static_cast<uint32_t>(kSentinel) : static_cast<uint32_t>(test.exp)));
            GA2T_CHECK(::ga2::load<uint64_t>(kFrame + 0x10u) == (test.kind == 2u ? kSentinel : test.fraction));
            GA2T_CHECK(::ga2::load<uint64_t>(kFrame + 0x18u) == kSentinel);
            GA2T_CHECK(::ga2::load<uint64_t>(kFrame + 0x28u) == kSentinel && ::ga2::load<uint64_t>(kFrame + 0x38u) == kSentinel);
        }

        ::ga2::abi::g_checkpointService = previousService;
        ::ga2::g_arena = previousArena;
        return counters().failures - before;
    }
    GA2T_REGISTER(runSoftfloatDptoli);
}
GA2_END_DISC_NS
