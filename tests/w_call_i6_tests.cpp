#include "ga2gen.h"

#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/bits.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <array>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t kStack = 0x001f0000u;
        constexpr uint32_t kReturn = 0x00102000u;
        constexpr uint32_t kObj = 0x00900000u;
        constexpr uint32_t kNested = 0x00b00000u;
        constexpr uint32_t kOutput = 0x00c00000u;
        uint32_t g_checkpoints = 0;
        uint32_t g_rngBackedges = 0;
        uint32_t g_firstRngPc = 0, g_firstRngBranch = 0;
        uint64_t g_firstRngSp = 0, g_firstRngRa = 0, g_firstRngA1 = 0, g_firstRngA2 = 0;
        uint32_t g_lastRngA1 = 0, g_lastRngA2 = 0;

        uint64_t low(const R5900Context &ctx, unsigned r)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[r]));
        }

        void put(R5900Context &ctx, unsigned r, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[r], value);
        }

        bool observeCheckpoint(PS2Runtime &, R5900Context *ctx)
        {
            ++g_checkpoints;
            if (ctx->pc == kAddr_Rng_Next + 0x20u || ctx->pc == kAddr_Rng_Next + 0x48u)
            {
                if (g_rngBackedges == 0u)
                {
                    g_firstRngPc = ctx->pc;
                    g_firstRngBranch = ctx->branch_pc;
                    g_firstRngSp = low(*ctx, 29u);
                    g_firstRngRa = low(*ctx, 31u);
                    g_firstRngA1 = low(*ctx, 5u);
                    g_firstRngA2 = low(*ctx, 6u);
                }
                g_lastRngA1 = static_cast<uint32_t>(low(*ctx, 5u));
                g_lastRngA2 = static_cast<uint32_t>(low(*ctx, 6u));
                ++g_rngBackedges;
            }
            return true;
        }

        void setup(R5900Context &ctx, uint32_t entry)
        {
            ctx = R5900Context{};
            ctx.pc = entry;
            ctx.branch_pc = 0xabcdef00u;
            put(ctx, 2u, 0xfeedfacecafebeefull);
            put(ctx, 4u, kObj);
            put(ctx, 5u, 0x123456789abcdef0ull);
            put(ctx, 6u, 0x8877665544332211ull);
            put(ctx, 7u, 0x7766554433221100ull);
            put(ctx, 8u, 0xaabbccddeeff0011ull);
            put(ctx, 16u, 0x1122334455667788ull);
            put(ctx, 29u, kStack);
            put(ctx, 31u, kReturn);
        }

        void mixRound(std::array<uint32_t, 0x20a> &s)
        {
            for (uint32_t i = 1u; i <= 0x20u; ++i)
                s[i] ^= s[i + 0x1e9u];
            for (uint32_t i = 0x21u; i <= 0x209u; ++i)
                s[i] ^= s[i - 0x20u];
        }

        uint32_t modelNext(std::array<uint32_t, 0x20a> &s)
        {
            s[0] += 1u;
            if (static_cast<int32_t>(s[0]) > 0x208)
            {
                mixRound(s);
                s[0] = 0u;
            }
            return s[s[0] + 1u] >> 1u;
        }
    }

    int runCallI6()
    {
        const int failures = counters().failures;
        installArena();
        R5900Context &ctx = installContext();
        PS2Runtime runtime;
        runtime.eeScheduler().reset(::ga2::g_arena, ctx);
        runtime.eeScheduler().requestStop();
        PS2Runtime *const oldRuntime = ::ga2::g_env.runtime;
        const auto oldCheckpoint = ::ga2::abi::g_checkpointService;
        ::ga2::g_env.runtime = &runtime;
        ::ga2::abi::g_checkpointService = &observeCheckpoint;

        // The nested setter receives byte-masked values, writes the nested object, and leaves its packed a2.
        installArena();
        setup(ctx, kAddr_Game_C06389);
        ::ga2::at<uint32_t>(kObj + 4u) = kNested;
        const uint32_t a = 0x1234a5u, b = 0x5678b6u, c = 0x9ab7c7u, value = 0xfedcba98u;
        const uint64_t cycles1 = runtime.eeScheduler().eeCycleCount();
        Game_C06389(::ga2::gptr<void>(kObj), value, a, b, c);
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles1 == 8u);
        GA2T_CHECK(::ga2::at<uint32_t>(kNested + 0xecu) == 0x9abcdef0u);
        GA2T_CHECK(::ga2::at<uint32_t>(kNested + 0xf0u) == 0x00a5b6c7u);
        GA2T_CHECK(low(ctx, 4u) == kNested && low(ctx, 5u) == 0x123456789abcdef0ull);
        GA2T_CHECK(low(ctx, 6u) == 0x00a5b6c7u && low(ctx, 7u) == 0xb600u && low(ctx, 8u) == 0xc7u);
        GA2T_CHECK(low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
        GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_C06389 + 0x20u);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // C06785 delegates the eight-byte initializer, then clears byte +8.
        installArena();
        setup(ctx, kAddr_Game_C06785);
        for (uint32_t i = 0; i < 9u; ++i)
            ::ga2::at<uint8_t>(kObj + i) = 0xffu;
        Game_C06785(::ga2::gptr<void>(kObj));
        GA2T_CHECK(::ga2::at<uint8_t>(kObj + 0u) == 0u && ::ga2::at<uint8_t>(kObj + 1u) == 1u);
        GA2T_CHECK(::ga2::at<uint8_t>(kObj + 2u) == 1u && ::ga2::at<uint8_t>(kObj + 3u) == 1u);
        GA2T_CHECK(::ga2::at<uint8_t>(kObj + 4u) == 3u && ::ga2::at<uint8_t>(kObj + 5u) == 4u);
        GA2T_CHECK(::ga2::at<uint8_t>(kObj + 6u) == 3u && ::ga2::at<uint8_t>(kObj + 7u) == 3u);
        GA2T_CHECK(::ga2::at<uint8_t>(kObj + 8u) == 0u);
        GA2T_CHECK(low(ctx, 2u) == 1u && low(ctx, 3u) == 3u && low(ctx, 5u) == 4u);
        GA2T_CHECK(low(ctx, 16u) == 0x1122334455667788ull && low(ctx, 29u) == kStack);
        GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_C06785 + 0x20u);

        // C07230 initializes the embedded FixString30 and clears the three trailing words.
        installArena();
        setup(ctx, kAddr_Game_C07230);
        for (uint32_t i = 0x58u; i <= 0x64u; i += 4u)
            ::ga2::at<uint32_t>(kObj + i) = 0xdead0000u + i;
        Game_C07230(::ga2::gptr<void>(kObj));
        GA2T_CHECK(::ga2::at<uint8_t>(kObj + 0x30u) == 0u);
        GA2T_CHECK(::ga2::at<uint16_t>(kObj + 0x50u) == 0u);
        GA2T_CHECK(::ga2::at<uint32_t>(kObj + 0x54u) == kData_VtblFixString30);
        GA2T_CHECK(::ga2::at<uint32_t>(kObj + 0x5cu) == 0u);
        GA2T_CHECK(::ga2::at<uint32_t>(kObj + 0x60u) == 0u);
        GA2T_CHECK(::ga2::at<uint32_t>(kObj + 0x64u) == 0u);
        GA2T_CHECK(low(ctx, 2u) == kData_VtblFixString30 && low(ctx, 16u) == 0x1122334455667788ull);
        GA2T_CHECK(low(ctx, 29u) == kStack && ctx.pc == kReturn);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_C07230 + 0x30u);
#endif

        // C04898 has a zero-pointer return and a signed-displacement tail call.
        installArena();
        setup(ctx, kAddr_Axl_C04898);
        ::ga2::at<uint32_t>(kObj + 0x1cu) = 0u;
        const uint64_t nullCycles = runtime.eeScheduler().eeCycleCount();
        GA2T_CHECK(Axl_C04898(::ga2::gptr<void>(kObj)) == 0u);
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == nullCycles);
        GA2T_CHECK(low(ctx, 3u) == 0u && low(ctx, 4u) == 0u && low(ctx, 29u) == kStack);
        GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Axl_C04898 + 0x2cu);

        installArena();
        setup(ctx, kAddr_Axl_C04898);
        ::ga2::at<uint32_t>(kObj + 0x1cu) = kNested;
        ::ga2::at<int32_t>(kNested + 4u) = 0x20;
        ::ga2::at<uint16_t>(kNested + 0x40u) = 0x8173u;
        const uint64_t tailCycles = runtime.eeScheduler().eeCycleCount();
        GA2T_CHECK(Axl_C04898(::ga2::gptr<void>(kObj)) == 0x8173u);
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == tailCycles);
        GA2T_CHECK(low(ctx, 2u) == 0x8173u && low(ctx, 4u) == kNested + 0x20u);
        GA2T_CHECK(low(ctx, 29u) == kStack && ctx.pc == kReturn);
        GA2T_CHECK(ctx.branch_pc == kAddr_Unknown_C04901 + 8u);

        // A native caller retains its own PC. The leaf then returns the count
        // directly without updating the guest return register.
        setup(ctx, kAddr_Game_C03052);
        GA2T_CHECK(Axl_C04898(::ga2::gptr<void>(kObj)) == 0x8173u);
        GA2T_CHECK(low(ctx, 29u) == kStack && ctx.pc == kAddr_Game_C03052);

        // Exercise the RNG wrapper before and at the 521-word refill boundary.
        for (uint32_t oldIndex : {0u, 0x208u})
        {
            installArena();
            setup(ctx, kAddr_Game_C03052);
            std::array<uint32_t, 0x20a> expected{};
            for (uint32_t i = 1u; i < expected.size(); ++i)
                expected[i] = 0x9e3779b9u * (i + 17u) ^ (i << (oldIndex & 7u));
            expected[0] = oldIndex;
            for (uint32_t i = 0u; i < expected.size(); ++i)
                ::ga2::at<uint32_t>(kData_RngState_7fd890 + i * 4u) = expected[i];
            const uint32_t random = modelNext(expected);
            g_rngBackedges = 0u;
            const uint64_t rngCycles = runtime.eeScheduler().eeCycleCount();
            const float result = Game_C03052();
            const float expectedFloat = ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(random)),
                                                       ::ga2::floatFromBits(0x4effffffu));
            GA2T_CHECK(result == expectedFloat && ctx.f[0] == expectedFloat);
            const uint64_t expectedCycles = oldIndex == 0x208u ? 8u + 519u * 32u : 8u;
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - rngCycles == expectedCycles);
            GA2T_CHECK(g_rngBackedges == (oldIndex == 0x208u ? 519u : 0u));
            GA2T_CHECK(::ga2::at<uint64_t>(kStack - 0x20u) == kAddr_Game_C03052 + 0x10u);
            GA2T_CHECK(::ga2::at<uint64_t>(kStack - 0x10u) == kReturn);
            GA2T_CHECK(::ga2::at<uint32_t>(kData_RngState_7fd890) == expected[0]);
            GA2T_CHECK(low(ctx, 2u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(random))));
            GA2T_CHECK(low(ctx, 1u) == 0x4effffffu);
            GA2T_CHECK(low(ctx, 4u) == kData_RngState_7fd890 && low(ctx, 7u) == kData_RngState_7fd890 + 4u);
            if (oldIndex == 0x208u)
            {
                GA2T_CHECK(low(ctx, 3u) == kData_RngState_7fd890 + 4u);
                GA2T_CHECK(low(ctx, 5u) == kData_RngState_7fd890 + 0x828u && low(ctx, 6u) == 0xffffffffffffffffull);
                GA2T_CHECK(g_firstRngPc == kAddr_Rng_Next + 0x20u);
                GA2T_CHECK(g_firstRngBranch == kAddr_Rng_Next + 0x34u);
                GA2T_CHECK(g_firstRngSp == kStack - 0x10u && g_firstRngRa == kAddr_Game_C03052 + 0x10u);
                GA2T_CHECK(g_firstRngA1 == kData_RngState_7fd890 + 8u && g_firstRngA2 == 30u);
                GA2T_CHECK(g_lastRngA1 == kData_RngState_7fd890 + 0x824u && g_lastRngA2 == 0u);
            }
            else
            {
                GA2T_CHECK(low(ctx, 3u) == kData_RngState_7fd890 + 8u);
                GA2T_CHECK(low(ctx, 5u) == 0x123456789abcdef0ull);
                GA2T_CHECK(low(ctx, 6u) == 0x8877665544332211ull);
            }
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_C03052 + 0x34u);
        }

        ::ga2::g_env.runtime = oldRuntime;
        ::ga2::abi::g_checkpointService = oldCheckpoint;
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - failures;
    }
    GA2T_REGISTER(runCallI6);
} // namespace tests
GA2_END_DISC_NS
