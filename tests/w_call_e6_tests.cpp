#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <array>
#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kStack = 0x001f0000u;
        constexpr uint32_t kReturn = 0x00100200u;
        constexpr uint32_t kBase = 0x00900000u, kAux = 0x00b00000u;
        constexpr uint64_t kHi = 0x8877665544332211ull;
        struct Snapshot { uint32_t count = 0, pc = 0, branch = 0; uint64_t sp = 0, a0 = 0, a1 = 0, ra = 0; };
        Snapshot g_checkpoint;

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kC02094Global = 0x002cd168u;
        constexpr uint32_t kC02094Flag = 0x9b0u, kC02094Zero = 0x9b4u, kC02094Low = 0x9bcu, kC02094High = 0x9c0u, kC02094Result = 0x5ecu;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kC02094Global = 0x002e96f0u;
        constexpr uint32_t kC02094Flag = 0xaa0u, kC02094Zero = 0xaa4u, kC02094Low = 0xaacu, kC02094High = 0xab0u, kC02094Result = 0x648u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kC02094Global = 0x002cec88u;
        constexpr uint32_t kC02094Flag = 0x9b0u, kC02094Zero = 0x9b4u, kC02094Low = 0x9bcu, kC02094High = 0x9c0u, kC02094Result = 0x5ecu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kC02094Global = 0x002f77a0u;
        constexpr uint32_t kC02094Flag = 0xba0u, kC02094Zero = 0xba4u, kC02094Low = 0xbacu, kC02094High = 0xbb0u, kC02094Result = 0x720u;
#else
        constexpr uint32_t kC02094Global = 0x002ea7a0u;
        constexpr uint32_t kC02094Flag = 0xaa0u, kC02094Zero = 0xaa4u, kC02094Low = 0xaacu, kC02094High = 0xab0u, kC02094Result = 0x648u;
#endif
        constexpr float kLow = 0.5f, kHigh = 2.5f;

        void prepareCall(R5900Context &ctx, uint32_t entry, uint32_t self)
        {
            ctx = R5900Context{};
            ctx.pc = entry;
            ctx.branch_pc = 0xabcdef00u;
            ctx.r[4] = _mm_cvtsi64_si128(self);
            ctx.r[7] = _mm_cvtsi64_si128(0x12345678u);
            ctx.r[8] = _mm_cvtsi64_si128(0x87654321u);
            ctx.r[29] = _mm_cvtsi64_si128(kStack);
            ctx.r[31] = _mm_cvtsi64_si128(kReturn);
        }

        bool capture(PS2Runtime &, R5900Context *ctx)
        {
            ++g_checkpoint.count;
            g_checkpoint.pc = ctx->pc;
            g_checkpoint.branch = ctx->branch_pc;
            g_checkpoint.sp = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[29]));
            g_checkpoint.a0 = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[4]));
            g_checkpoint.a1 = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[5]));
            g_checkpoint.ra = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[31]));
            return true;
        }

        uint64_t low(const R5900Context &ctx, unsigned r)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[r]));
        }
    }

    int runCallE6()
    {
        const int before = counters().failures;
        installArena();
        PS2Runtime runtime;
        R5900Context &ctx = installContext();
        runtime.eeScheduler().reset(::ga2::g_arena, ctx);
        runtime.eeScheduler().requestStop();
        PS2Runtime *const previousRuntime = ::ga2::g_env.runtime;
        const auto previousCheckpoint = ::ga2::abi::g_checkpointService;
        ::ga2::g_env.runtime = &runtime;
        ::ga2::abi::g_checkpointService = &capture;

        constexpr std::array<uint64_t, 8> t0{{0u, 1u, 0xffffffff80000000ull, 0x100000001ull,
                                                0x123456789abcdef0ull, 0xffffffffffffffffull, 0x80000000u, 0xfeedfaceu}};
        constexpr std::array<uint64_t, 8> a3{{0u, 0x77u, 0xffffffff80000000ull, 0x100000002ull,
                                                0xabcdef0123456789ull, 0x8000000000000000ull, 0xffffffffu, 0x1234u}};
        for (unsigned i = 0; i < t0.size(); ++i)
        {
            ctx = R5900Context{};
            ctx.pc = kAddr_Game_CallReturnImmediately_C03681;
            ctx.r[8] = _mm_set_epi64x(static_cast<int64_t>(kHi), static_cast<int64_t>(t0[i]));
            ctx.r[7] = _mm_set_epi64x(static_cast<int64_t>(~kHi), static_cast<int64_t>(a3[i]));
            ctx.r[29] = _mm_set_epi64x(0x1122334455667788ll, kStack);
            ctx.r[31] = _mm_set_epi64x(0x9988776655443322ll, kReturn + i * 4u);
            g_checkpoint = {};
            const uint64_t cycles = runtime.eeScheduler().eeCycleCount();
            Game_CallReturnImmediately_C03681();
            GA2T_CHECK(g_checkpoint.count == 1u && g_checkpoint.pc == kAddr_ReturnImmediately_C03682);
            GA2T_CHECK(g_checkpoint.branch == kAddr_Game_CallReturnImmediately_C03681 + 0x0cu);
            GA2T_CHECK(g_checkpoint.sp == kStack - 0x10u && g_checkpoint.a0 == t0[i] && g_checkpoint.a1 == a3[i]);
            GA2T_CHECK(g_checkpoint.ra == kAddr_Game_CallReturnImmediately_C03681 + 0x14u);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles == 8u);
            GA2T_CHECK(low(ctx, 4u) == t0[i] && low(ctx, 5u) == a3[i]);
            GA2T_CHECK(low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn + i * 4u);
            GA2T_CHECK(_mm_extract_epi64(ctx.r[29], 1) == 0x1122334455667788ll);
            GA2T_CHECK(::ga2::at<uint64_t>(kStack - 0x10u) == (kReturn + i * 4u));
            GA2T_CHECK(ctx.pc == kReturn + i * 4u && ctx.branch_pc == kAddr_Game_CallReturnImmediately_C03681 + 0x18u &&
                       !ctx.in_delay_slot);
        }

        // Keep recording until every checkpointed call has returned.

        // C02093 preserves the inherited a0/f12, and the callee chooses both its
        // stored code and FCR31 compare bit from the per-disc global high bound.
        ::ga2::at<float>(kC02094Global) = kLow;
        ::ga2::at<float>(kC02094Global + 4u) = kHigh;
        constexpr std::array<float, 8> values{{-1.f, 0.f, 0.5f, 1.f, 2.5f, 3.f, 4.f, -0.25f}};
        for (float value : values)
        {
            prepareCall(ctx, kAddr_Game_CallC02094_C02093, kBase);
            ctx.f[12] = value;
            ctx.fcr31 = 0x102u;
            ::ga2::at<uint32_t>(kBase + kC02094Flag) = 0xaaaaaaaa;
            ::ga2::at<uint32_t>(kBase + kC02094Zero) = 0xbbbbbbbb;
            const uint64_t cycles = runtime.eeScheduler().eeCycleCount();
            g_checkpoint = {};
            Game_CallC02094_C02093();
            const bool le = value <= kHigh;
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles == 8u);
            GA2T_CHECK(g_checkpoint.count == 1u && g_checkpoint.pc == kAddr_Game_C02094);
            GA2T_CHECK(g_checkpoint.branch == kAddr_Game_CallC02094_C02093 + 8u);
            GA2T_CHECK(g_checkpoint.sp == kStack - 0x10u && g_checkpoint.a0 == kBase);
            GA2T_CHECK(g_checkpoint.ra == kAddr_Game_CallC02094_C02093 + 0x10u);
            GA2T_CHECK(::ga2::at<uint32_t>(kBase + kC02094Flag) == 1u);
            GA2T_CHECK(::ga2::at<uint32_t>(kBase + kC02094Zero) == 0u);
            GA2T_CHECK(::ga2::at<float>(kBase + kC02094Low) == kLow);
            GA2T_CHECK(::ga2::at<float>(kBase + kC02094High) == kHigh);
            GA2T_CHECK(::ga2::at<uint32_t>(kBase + kC02094Result) == (le ? 0x36u : 0x35u));
            GA2T_CHECK(low(ctx, 2u) == (le ? 0x36u : 0x35u) && low(ctx, 3u) == ((GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)) ? 0x002d0000u : 0x002f0000u));
            GA2T_CHECK(ctx.f[0] == kLow && ctx.f[1] == kHigh && ctx.f[12] == value);
            GA2T_CHECK(ctx.fcr31 == (le ? (0x102u | 0x800000u) : 0x102u));
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_CallC02094_C02093 + 0x14u);
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // C07151 exercises both sides of C00499's branch-likely: state 2 leaves
        // the delay-store annulled; every other seeded state gets cleared.
        for (uint32_t state : {0u, 1u, 2u, 0x80000000u})
        {
            prepareCall(ctx, kAddr_Game_ClearNonTwoState_C07151, kBase);
            ::ga2::at<uint32_t>(kBase) = kAux;
            ::ga2::at<uint32_t>(kAux + 0xcu) = state;
            const uint64_t cycles = runtime.eeScheduler().eeCycleCount();
            g_checkpoint = {};
            Game_ClearNonTwoState_C07151();
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles == 8u);
            GA2T_CHECK(g_checkpoint.count == 1u && g_checkpoint.pc == kAddr_Common_ClearNonTwoState_C00499);
            GA2T_CHECK(g_checkpoint.branch == kAddr_Game_ClearNonTwoState_C07151 + 8u);
            GA2T_CHECK(::ga2::at<uint32_t>(kAux + 0xcu) == (state == 2u ? 2u : 0u));
            GA2T_CHECK(low(ctx, 4u) == kAux && low(ctx, 3u) == 2u &&
                       low(ctx, 2u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(state))));
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_ClearNonTwoState_C07151 + 0x14u);
        }
#endif

        // C00115 is a tail J, with no JAL dispatch charge. Its delay-slot SP
        // restore precedes entry to C00139; the callee's JR owns final branch_pc.
        for (int32_t index : {0, 1, -1, 7})
        {
            prepareCall(ctx, kAddr_Common_TailCall_C00139_C00115, kBase);
            ctx.r[5] = _mm_cvtsi64_si128(index);
            const uint32_t self = kBase + 0x143cu;
            const uint32_t word = 0x87654321u;
            ::ga2::at<uint32_t>(self + 4u) = word;
            Common_TailCall_C00139_C00115();
            const uint32_t result = word + (static_cast<uint32_t>(index) << 4u);
            GA2T_CHECK(low(ctx, 4u) == self && low(ctx, 5u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(index) << 4u))));
            GA2T_CHECK(low(ctx, 2u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(result))));
            GA2T_CHECK(low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Common_C00139 + 8u && !ctx.in_delay_slot);
        }

        ::ga2::abi::g_checkpointService = previousCheckpoint;
        ::ga2::g_env.runtime = previousRuntime;
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runCallE6);
} // namespace tests
GA2_END_DISC_NS
