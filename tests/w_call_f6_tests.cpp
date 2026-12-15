#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/field.h"
#include "ga2/data_addr_n4_s.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <array>
#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
float Timer_StateTicksFolded_C04583();
float Timer_StateTicksScaled_C04584();
float Timer_StateTicks_C04585();
float Timer_StateTicksFoldedAlt_C04586();
float Timer_StateTicksScaledAlt_C04587();
float Timer_StateTicksAlt_C04588();
float Timer_ConvertTicksFolded(uint64_t ticks, uint64_t mode);
float Timer_ConvertTicksScaled(uint64_t ticks, uint64_t mode);
float Timer_ConvertTicks(uint64_t ticks, uint64_t mode);

namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        uint32_t bits(float value) { return std::bit_cast<uint32_t>(value); }

        struct Checkpoint
        {
            uint32_t count = 0;
            uint32_t pc[2]{};
            uint32_t branch[2]{};
            uint64_t a0[2]{};
            uint64_t a1[2]{};
            uint64_t sp[2]{};
            uint64_t ra[2]{};
        } g_checkpoint;

        uint64_t low(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }

        bool captureCheckpoint(PS2Runtime &, R5900Context *ctx)
        {
            const uint32_t i = g_checkpoint.count++;
            if (i < 2u)
            {
                g_checkpoint.pc[i] = ctx->pc;
                g_checkpoint.branch[i] = ctx->branch_pc;
                g_checkpoint.a0[i] = low(*ctx, 4u);
                g_checkpoint.a1[i] = low(*ctx, 5u);
                g_checkpoint.sp[i] = low(*ctx, 29u);
                g_checkpoint.ra[i] = low(*ctx, 31u);
            }
            return true;
        }

        template <class Fn>
        void checkStateTicks(Fn native, float (*convert)(uint64_t, uint64_t), uint32_t tickOffset)
        {
            const uint32_t state = kData_StateBlock_7f8d20;
            constexpr uint32_t modeAddress = 0x00900100u;
            constexpr std::array<uint64_t, 8> ticks{{0u, 1u, 0x12345678u, 0x100000001ull,
                0x0123456789abcdefull, 0x8000000000000000ull, 0xffffffffull, 0xffffffffffffffffull}};
            constexpr std::array<uint32_t, 8> modes{{0u, 1u, 2u, 3u, 3u, 2u, 1u, 0u}};

            for (uint32_t i = 0; i < ticks.size(); ++i)
            {
                ::ga2::at<int32_t>(state + 0x94u) = static_cast<int32_t>(i == 0u ? -1 : i - 1u);
                ::ga2::at<uint32_t>(state + 0x98u) = i == 0u ? 0x10000010u : modeAddress;
                ::ga2::at<uint32_t>(modeAddress) = modes[i] | (i << 8u);
                ::ga2::at<uint64_t>(state + 0xc0u) = tickOffset == 0xc0u ? ticks[i] : ~ticks[i];
                ::ga2::at<uint64_t>(state + 0xc8u) = tickOffset == 0xc8u ? ticks[i] : (ticks[i] ^ 0x55aa55aa55aa55aaull);

                const float actual = native();
                const float expected = i == 0u ? 0.0f : convert(ticks[i], modes[i]);
                GA2T_CHECK(bits(actual) == bits(expected));
            }
        }
    }

    int runCallF6()
    {
        const int before = counters().failures;
        installArena();
        (void)installContext();
        ::ga2::at<int32_t>(kData_TickScaleInt) = 60;
        ::ga2::at<float>(kData_TickScaleFloat) = 2.5f;
        checkStateTicks(Timer_StateTicksFolded_C04583, Timer_ConvertTicksFolded, 0xc0u);
        checkStateTicks(Timer_StateTicksScaled_C04584, Timer_ConvertTicksScaled, 0xc0u);
        checkStateTicks(Timer_StateTicks_C04585, Timer_ConvertTicks, 0xc0u);
        checkStateTicks(Timer_StateTicksFoldedAlt_C04586, Timer_ConvertTicksFolded, 0xc8u);
        checkStateTicks(Timer_StateTicksScaledAlt_C04587, Timer_ConvertTicksScaled, 0xc8u);
        checkStateTicks(Timer_StateTicksAlt_C04588, Timer_ConvertTicks, 0xc8u);

        // Exercise the guest path: outer JAL to C04570 and nested C05509
        // checkpoint, both with the actual caller continuation and spill state.
        constexpr uint32_t stack = 0x001f0000u;
        constexpr uint32_t ret = 0x00102000u;
        constexpr uint32_t modeAddress = 0x00900100u;
        const uint32_t entry = kAddr_Timer_StateTicksFolded_C04583;
        R5900Context &ctx = installContext();
        PS2Runtime runtime;
        runtime.eeScheduler().reset(::ga2::g_arena, ctx);
        runtime.eeScheduler().requestStop();
        PS2Runtime *const oldRuntime = ::ga2::g_env.runtime;
        const auto oldService = ::ga2::abi::g_checkpointService;
        ::ga2::g_env.runtime = &runtime;
        ::ga2::abi::g_checkpointService = &captureCheckpoint;
        for (unsigned i = 0; i < 8; ++i)
        {
            installArena();
            ::ga2::at<int32_t>(kData_StateBlock_7f8d20 + 0x94u) = 0;
            const uint64_t ticks = (i & 1u) ? (0x8000000000000001ull + i) : (0x123456789abcdef0ull + i);
            ::ga2::at<uint64_t>(kData_StateBlock_7f8d20 + 0xc0u) = ticks;
            ::ga2::at<uint32_t>(kData_StateBlock_7f8d20 + 0x98u) = modeAddress;
            ::ga2::at<uint32_t>(modeAddress) = i & 3u;
            g_checkpoint = {};
            ctx = R5900Context{};
            ctx.pc = entry;
            ctx.r[16] = _mm_set_epi64x(0, 0x123456789abcdef0ull);
            ctx.r[29] = _mm_set_epi64x(0, stack);
            ctx.r[31] = _mm_set_epi64x(0, ret);
            const uint64_t cycles = runtime.eeScheduler().eeCycleCount();
            const float actual = Timer_StateTicksFolded_C04583();
            GA2T_CHECK(g_checkpoint.count >= 2u);
            GA2T_CHECK(g_checkpoint.pc[0] == kAddr_Axl_GetLow2BitsOfIndirectWord);
            GA2T_CHECK(g_checkpoint.branch[0] == entry + 0x24u);
            GA2T_CHECK(g_checkpoint.a0[0] == kData_StateBlock_7f8d20 + 0x98u);
            GA2T_CHECK(g_checkpoint.ra[0] == entry + 0x2cu && g_checkpoint.sp[0] == stack - 0x10u);
            GA2T_CHECK(g_checkpoint.pc[1] == kAddr_Libgcc_floatdisf);
            constexpr uint32_t modeCall[4] = {0x40u, 0x80u, 0xc0u, 0x100u};
            const uint32_t callOffset = modeCall[i & 3u] + ((i & 1u) ? 0x14u : 0u);
            GA2T_CHECK(g_checkpoint.branch[1] == kAddr_Timer_ConvertTicksFolded + callOffset);
            GA2T_CHECK(g_checkpoint.a0[1] == ((i & 1u) ? ((ticks >> 1u) | (ticks & 1u)) : ticks));
            GA2T_CHECK(g_checkpoint.a1[1] == (i & 3u));
            GA2T_CHECK(g_checkpoint.ra[1] == kAddr_Timer_ConvertTicksFolded + callOffset + 8u);
            GA2T_CHECK(g_checkpoint.sp[1] == stack - 0x10u);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles >= 16u);
            GA2T_CHECK(ctx.pc == ret && low(ctx, 29u) == stack && low(ctx, 31u) == ret);
            GA2T_CHECK(ctx.branch_pc == kAddr_Timer_ConvertTicksFolded + 0x150u);
            GA2T_CHECK(bits(actual) == bits(Timer_ConvertTicksFolded(ticks, i & 3u)));
        }
        ::ga2::abi::g_checkpointService = oldService;
        ::ga2::g_env.runtime = oldRuntime;
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runCallF6);
} // namespace tests
GA2_END_DISC_NS
