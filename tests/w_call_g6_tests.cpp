#include "ga2gen.h"

#include "ga2/data_addr_wave_t13.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <array>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;


    namespace
    {
        constexpr uint32_t kStack = 0x001f0000u;
        constexpr uint32_t kReturn = 0x00102000u;
        constexpr uint32_t kBase = 0x00900000u;
        constexpr uint32_t kAux = 0x00b00000u;
        constexpr uint32_t kDst = 0x00c00000u;
        constexpr uint64_t kUpper = 0x8877665544332211ull;
        struct Checkpoint
        {
            uint32_t count = 0, pc = 0, branch = 0;
            uint64_t a0 = 0, a1 = 0, sp = 0, ra = 0;
            float f12 = 0.0f;
        };
        Checkpoint g_checkpoint;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kMemberWord = 0x44cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kMemberWord = 0x4f4u;
#else
        constexpr uint32_t kMemberWord = 0x454u;
#endif

        uint64_t low(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }

        bool capture(PS2Runtime &, R5900Context *ctx)
        {
            ++g_checkpoint.count;
            g_checkpoint.pc = ctx->pc;
            g_checkpoint.branch = ctx->branch_pc;
            g_checkpoint.a0 = low(*ctx, 4u);
            g_checkpoint.a1 = low(*ctx, 5u);
            g_checkpoint.sp = low(*ctx, 29u);
            g_checkpoint.ra = low(*ctx, 31u);
            g_checkpoint.f12 = ctx->f[12];
            return true;
        }

        void prepare(R5900Context &ctx, uint32_t entry, uint64_t a0, uint64_t v0 = 0xfeedfaceu)
        {
            ctx = R5900Context{};
            ctx.pc = entry;
            ctx.branch_pc = 0xabcdef00u;
            ctx.r[2] = _mm_set_epi64x(static_cast<int64_t>(~kUpper), static_cast<int64_t>(v0));
            ctx.r[4] = _mm_set_epi64x(static_cast<int64_t>(kUpper), static_cast<int64_t>(a0));
            ctx.r[5] = _mm_set_epi64x(static_cast<int64_t>(~kUpper), 0x12345678u);
            ctx.r[29] = _mm_set_epi64x(static_cast<int64_t>(kUpper), kStack);
            ctx.r[31] = _mm_set_epi64x(static_cast<int64_t>(~kUpper), kReturn);
            ctx.f[12] = 7.25f;
        }

    }

    int runCallG6()
    {
        const int before = counters().failures;
        installArena();
        R5900Context &ctx = installContext();
        PS2Runtime runtime;
        runtime.eeScheduler().reset(::ga2::g_arena, ctx);
        runtime.eeScheduler().requestStop();
        PS2Runtime *const previousRuntime = ::ga2::g_env.runtime;
        const auto previousCheckpoint = ::ga2::abi::g_checkpointService;
        ::ga2::g_env.runtime = &runtime;
        ::ga2::abi::g_checkpointService = &capture;

        for (unsigned i = 0; i < 8; ++i)
        {
            installArena();
            const uint32_t object = kBase + i * 0x1000u;
            ::ga2::at<uint32_t>(kData_GamePtr_2cca6c) = object;
            ::ga2::at<uint32_t>(object + kMemberWord) = 0xaabbcc00u + i;
            g_checkpoint = {};
            prepare(ctx, kAddr_Game_SetCacheWordZero_C02859, 0u);
            uint64_t cycles = runtime.eeScheduler().eeCycleCount();
            GA2T_CHECK(Game_SetCacheWordZero_C02859() == 0u);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles == 8u);
            GA2T_CHECK(g_checkpoint.count == 1u && g_checkpoint.pc == kAddr_Game_SetWordMember_C01697);
            GA2T_CHECK(g_checkpoint.branch == kAddr_Game_SetCacheWordZero_C02859 + 0x10u);
            GA2T_CHECK(g_checkpoint.a0 == object && g_checkpoint.a1 == 0u && g_checkpoint.sp == kStack - 0x10u);
            GA2T_CHECK(g_checkpoint.ra == kAddr_Game_SetCacheWordZero_C02859 + 0x18u);
            GA2T_CHECK(::ga2::at<uint32_t>(object + kMemberWord) == 0u);
            GA2T_CHECK(low(ctx, 2u) == 0u && low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_SetCacheWordZero_C02859 + 0x20u);
            GA2T_CHECK(::ga2::at<uint64_t>(kStack - 0x10u) == kReturn);

            installArena();
            ::ga2::at<uint32_t>(kData_GamePtr_2cca6c) = object;
            ::ga2::at<uint32_t>(object + kMemberWord) = 0x55667788u;
            g_checkpoint = {};
            prepare(ctx, kAddr_Game_SetCacheWordOne_C02860, 0u);
            cycles = runtime.eeScheduler().eeCycleCount();
            GA2T_CHECK(Game_SetCacheWordOne_C02860() == 0u);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles == 8u);
            GA2T_CHECK(g_checkpoint.count == 1u && g_checkpoint.pc == kAddr_Game_SetWordMember_C01697);
            GA2T_CHECK(g_checkpoint.branch == kAddr_Game_SetCacheWordOne_C02860 + 0x10u);
            GA2T_CHECK(g_checkpoint.a0 == object && g_checkpoint.a1 == 1u);
            GA2T_CHECK(::ga2::at<uint32_t>(object + kMemberWord) == 1u);
            GA2T_CHECK(low(ctx, 2u) == 0u && low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_SetCacheWordOne_C02860 + 0x20u);
        }


        auto testMatrixCaller = [&](uint32_t entry, uint32_t pointerOffset, uint32_t sourceOffset, auto fn) {
            for (unsigned i = 0; i < 8; ++i)
            {
                installArena();
                const uint32_t child = (i & 1u) ? kAux : 0u;
                ::ga2::at<uint32_t>(kBase + pointerOffset) = child;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                constexpr uint32_t lockB = 0x238u;
                constexpr uint32_t matrixOffset = 0x1a0u;
                constexpr uint32_t parentOffset = 0x198u;
#else
                constexpr uint32_t lockB = 0x264u;
                constexpr uint32_t matrixOffset = 0x1b0u;
                constexpr uint32_t parentOffset = 0x19cu;
#endif
                if (child != 0u)
                    ::ga2::at<uint32_t>(child + (GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) ? 0x234u : 0x244u)) = 1u; // child function's early return
                else
                {
                    ::ga2::at<uint32_t>(child + (GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) ? 0x234u : 0x244u)) = 0u;
                    ::ga2::at<uint32_t>(child + lockB) = 0u;
                    ::ga2::at<uint32_t>(child + parentOffset) = 0u;
                }
                for (unsigned j = 0; j < 16; ++j)
                    ::ga2::at<uint32_t>(kBase + sourceOffset + j * 4u) = 0x12340000u + i * 0x100u + j;
                g_checkpoint = {};
                prepare(ctx, entry, kBase);
                const float incomingF12 = ctx.f[12];
                const uint64_t cycles = runtime.eeScheduler().eeCycleCount();
                fn(::ga2::gptr<void>(kBase));
                if (child != 0u)
                {
                    GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles == 8u);
                    GA2T_CHECK(g_checkpoint.count == 1u && g_checkpoint.pc == kAddr_Game_SetMatrixWithParent);
                    GA2T_CHECK(g_checkpoint.branch == entry + 0x1cu && g_checkpoint.a0 == child);
                    GA2T_CHECK(g_checkpoint.a1 == kBase + sourceOffset && g_checkpoint.f12 == 0.0f);
                    GA2T_CHECK(::ga2::at<uint32_t>(child + matrixOffset) == 0u);
                    GA2T_CHECK(ctx.f[12] == 0.0f);
                }
                else
                {
                    GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles == 0u);
                    GA2T_CHECK(g_checkpoint.count == 0u && ctx.f[12] == incomingF12);
                    GA2T_CHECK(::ga2::at<uint32_t>(child + matrixOffset) == 0u);
                }
                GA2T_CHECK(low(ctx, 4u) == child && low(ctx, 5u) == kBase + sourceOffset);
                GA2T_CHECK(low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
                GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == entry + 0x28u);
            }
        };
        testMatrixCaller(kAddr_Game_SetMatrixFromMember5C_C02042, 0x5cu, 0x70u,
                         Game_SetMatrixFromMember5C_C02042);
        testMatrixCaller(kAddr_Game_SetMatrixFromMember58_C03055, 0x58u, 0x60u,
                         Game_SetMatrixFromMember58_C03055);

        for (unsigned i = 0; i < 8; ++i)
        {
            installArena();
            const uint32_t object = kBase;
            ::ga2::at<uint32_t>(object + 8u) = 0xaaaaaaaa;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            g_checkpoint = {};
            prepare(ctx, kAddr_CSLGCameraViewManager_vfn_6_C02704, object);
            uint64_t cycles = runtime.eeScheduler().eeCycleCount();
            CSLGCameraViewManager_vfn_6_C02704(::ga2::gptr<void>(object));
            GA2T_CHECK(::ga2::at<uint32_t>(object + 8u) == 1u && low(ctx, 2u) == 1u);
            GA2T_CHECK(g_checkpoint.count == 0u && runtime.eeScheduler().eeCycleCount() - cycles == 0u);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_CSLGCameraViewManager_vfn_6_C02704 + 4u);

            installArena();
            ::ga2::at<uint32_t>(object + 8u) = 0xaaaaaaaa;
            g_checkpoint = {};
            prepare(ctx, kAddr_CSLGCameraViewManager_vfn_7_C02705, object, 0xdeadbeefu);
            cycles = runtime.eeScheduler().eeCycleCount();
            CSLGCameraViewManager_vfn_7_C02705(::ga2::gptr<void>(object));
            GA2T_CHECK(::ga2::at<uint32_t>(object + 8u) == 0u && low(ctx, 2u) == 0xdeadbeefu);
            GA2T_CHECK(g_checkpoint.count == 0u && runtime.eeScheduler().eeCycleCount() - cycles == 0u);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_CSLGCameraViewManager_vfn_7_C02705);
#else
            const uint32_t root = kAux + i * 0x100u;
            const uint32_t nested = kDst + i * 0x100u;
            ::ga2::at<uint32_t>(kData_GamePtr_2cca6c) = root;
            ::ga2::at<uint32_t>(root + 0x160u) = nested;
            ::ga2::at<uint32_t>(nested + 0x16b0u) = 0xcccccccc;
            ::ga2::at<uint32_t>(nested + 0x16a8u) = 0xdddddddd;
            g_checkpoint = {};
            prepare(ctx, kAddr_CSLGCameraViewManager_vfn_6_C02704, object);
            uint64_t cycles = runtime.eeScheduler().eeCycleCount();
            CSLGCameraViewManager_vfn_6_C02704(::ga2::gptr<void>(object));
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles == 8u);
            GA2T_CHECK(g_checkpoint.count == 1u && g_checkpoint.pc == kAddr_Game_StoreWordAndMaybeClear_C03197);
            GA2T_CHECK(g_checkpoint.branch == kAddr_CSLGCameraViewManager_vfn_6_C02704 + 0x1cu);
            GA2T_CHECK(g_checkpoint.a0 == nested && g_checkpoint.a1 == 0u && g_checkpoint.sp == kStack - 0x10u);
            GA2T_CHECK(::ga2::at<uint32_t>(object + 8u) == 1u);
            GA2T_CHECK(::ga2::at<uint32_t>(nested + 0x16b0u) == 0u && ::ga2::at<uint32_t>(nested + 0x16a8u) == 0u);
            GA2T_CHECK(low(ctx, 2u) == root && low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_CSLGCameraViewManager_vfn_6_C02704 + 0x28u);

            installArena();
            ::ga2::at<uint32_t>(object + 8u) = 0xaaaaaaaa;
            ::ga2::at<uint32_t>(kData_GamePtr_2cca6c) = root;
            ::ga2::at<uint32_t>(root + 0x160u) = nested;
            ::ga2::at<uint32_t>(nested + 0x16b0u) = 0xcccccccc;
            ::ga2::at<uint32_t>(nested + 0x16a8u) = 0xdddddddd;
            g_checkpoint = {};
            prepare(ctx, kAddr_CSLGCameraViewManager_vfn_7_C02705, object);
            cycles = runtime.eeScheduler().eeCycleCount();
            CSLGCameraViewManager_vfn_7_C02705(::ga2::gptr<void>(object));
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles == 8u);
            GA2T_CHECK(g_checkpoint.count == 1u && g_checkpoint.pc == kAddr_Game_StoreWordAndMaybeClear_C03197);
            GA2T_CHECK(g_checkpoint.branch == kAddr_CSLGCameraViewManager_vfn_7_C02705 + 0x18u);
            GA2T_CHECK(g_checkpoint.a0 == nested && g_checkpoint.a1 == 1u);
            GA2T_CHECK(::ga2::at<uint32_t>(object + 8u) == 0u);
            GA2T_CHECK(::ga2::at<uint32_t>(nested + 0x16b0u) == 1u && ::ga2::at<uint32_t>(nested + 0x16a8u) == 0xdddddddd);
            GA2T_CHECK(low(ctx, 2u) == root && low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_CSLGCameraViewManager_vfn_7_C02705 + 0x24u);
#endif
        }

        ::ga2::abi::g_checkpointService = previousCheckpoint;
        ::ga2::g_env.runtime = previousRuntime;
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runCallG6);
} // namespace tests
GA2_END_DISC_NS
