#include "ga2gen.h"
#include "runtime/ee_scheduler.h"

#include "ga2/abi.h"
#include "ga2/field.h"
#include "test_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::field;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u;
        constexpr uint32_t kAux = 0x00b00000u;
        constexpr uint32_t kStack = 0x00f00000u;
        constexpr uint32_t kReturn = 0x00401234u;
        constexpr uint32_t kSlot =
#if GA2_DISC_IS(ZETTAI)
            0x002bcf00u;
#elif GA2_DISC_IS(MUGEN_1)
            0x002d9400u;
#elif GA2_DISC_IS(MUGEN_2)
            0x002bea00u;
#elif GA2_DISC_IS(EIGOU_1)
            0x002e7480u;
#else
            0x002da4a8u;
#endif

        constexpr uint32_t kRecordTable =
#if GA2_DISC_IS(ZETTAI)
            0x004e90f8u;
#elif GA2_DISC_IS(MUGEN_1)
            0x00506c78u;
#elif GA2_DISC_IS(MUGEN_2)
            0x004ead78u;
#elif GA2_DISC_IS(EIGOU_1)
            0x005154f8u;
#else
            0x005080f8u;
#endif

        constexpr uint32_t kDebug =
#if GA2_DISC_IS(ZETTAI)
            0x002b6408u;
#elif GA2_DISC_IS(MUGEN_1)
            0x002d2908u;
#elif GA2_DISC_IS(MUGEN_2)
            0x002b7f08u;
#elif GA2_DISC_IS(EIGOU_1)
            0x002e0988u;
#else
            0x002d3988u;
#endif

        uint64_t low(const R5900Context &ctx, unsigned r)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[r]));
        }
        void begin(R5900Context &ctx, uint32_t entry)
        {
            ctx = R5900Context{};
            for (unsigned r = 1; r < 32; ++r)
                ::ga2::abi::setScalarReg(ctx.r[r], static_cast<int64_t>(0x1122334400000000ull | (0x100u + r)));
            ::ga2::abi::setScalarReg(ctx.r[29], static_cast<int32_t>(kStack));
            ::ga2::abi::setScalarReg(ctx.r[31], static_cast<int32_t>(kReturn));
            ctx.pc = entry;
            ctx.branch_pc = 0x00100000u;
            ctx.in_delay_slot = true;
        }

        void testSceneIndexWrapper()
        {
            installArena();
            auto &ctx = installContext();
            field<uint32_t>(gptr<void>(kSlot), 0u) = 0xffffffffu;
            begin(ctx, kAddr_Game_ReleaseScenePathIndex_C01244);
            Game_ReleaseScenePathIndex_C01244();
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_ReleaseScenePathIndex_C01244 + 0x18u);
            GA2T_CHECK(!ctx.in_delay_slot && low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
            // C00229's negative-index path leaves the loaded word in a0 and
            // sign-extends it, while the wrapper's table slot remains intact.
            GA2T_CHECK(low(ctx, 4u) == 0xffffffffffffffffull && low(ctx, 2u) == 0xffffffffffffffffull);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kSlot), 0u) == 0xffffffffu);

            installArena();
            auto &positiveCtx = installContext();
            field<uint32_t>(gptr<void>(kSlot), 0u) = 0u;
            field<uint32_t>(gptr<void>(kRecordTable), 0u) = kAux;
            field<uint32_t>(gptr<void>(kRecordTable), 0x0cu) = kSelf;
            field<uint32_t>(gptr<void>(kRecordTable), 0x10u) = 2u;
            begin(positiveCtx, kAddr_Game_ReleaseScenePathIndex_C01244);
            Game_ReleaseScenePathIndex_C01244();
            GA2T_CHECK(field<uint32_t>(gptr<void>(kSlot), 0u) == 0xffffffffu);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kRecordTable), 0x10u) == 1u);
            GA2T_CHECK(positiveCtx.pc == kReturn &&
                       positiveCtx.branch_pc == kAddr_Game_ReleaseScenePathIndex_C01244 + 0x18u);
        }

        void testConditionalReleaseReturns()
        {
            installArena();
            auto &ctx = installContext();
            field<uint32_t>(gptr<void>(kSelf), 0u) = 0xffffffffu;
            begin(ctx, kAddr_Common_ReleaseIndexAndMaybeFree_C00226);
            ::ga2::abi::setScalarReg(ctx.r[4], 0u); // null payload keeps the disabled-free synthetic path safe.
            ::ga2::abi::setScalarReg(ctx.r[5], 0u);
            Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(0u), 0u);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Common_ReleaseIndexAndMaybeFree_C00226 + 0x4cu);
            GA2T_CHECK(!ctx.in_delay_slot && low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
            GA2T_CHECK(low(ctx, 16u) == 0x1122334400000110ull && low(ctx, 17u) == 0x1122334400000111ull);

            begin(ctx, kAddr_Common_ReleaseIndexAndMaybeFree_C00226);
            ::ga2::abi::setScalarReg(ctx.r[4], 0u);
            ::ga2::abi::setScalarReg(ctx.r[5], 1u);
            Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(0u), 1u);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_C00060 + 0x28u);
            GA2T_CHECK(!ctx.in_delay_slot && low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);

            begin(ctx, kAddr_Game_ReleaseResCacheIfSelected_C03269);
            ::ga2::abi::setScalarReg(ctx.r[4], static_cast<int32_t>(kSelf));
            ::ga2::abi::setScalarReg(ctx.r[5], 0u);
            Game_ReleaseResCacheIfSelected_C03269(gptr<void>(kSelf), 0u);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_ReleaseResCacheIfSelected_C03269 + 0x4cu);
            GA2T_CHECK(!ctx.in_delay_slot && low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
            begin(ctx, kAddr_Game_ReleaseResCacheIfSelected_C03269);
            ::ga2::abi::setScalarReg(ctx.r[4], 0u);
            ::ga2::abi::setScalarReg(ctx.r[5], 1u);
            Game_ReleaseResCacheIfSelected_C03269(gptr<void>(0u), 1u);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_C00060 + 0x28u);
            GA2T_CHECK(!ctx.in_delay_slot && low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void testPostEffectWrapper()
        {
            installArena();
            auto &ctx = installContext();
            begin(ctx, kAddr_Game_InitializeScenePostEffect_C01564);
            ::ga2::abi::setScalarReg(ctx.r[4], static_cast<int32_t>(kSelf));
            Game_InitializeScenePostEffect_C01564(gptr<void>(kSelf));
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_InitializeScenePostEffect_C01564 + 0x14u);
            GA2T_CHECK(!ctx.in_delay_slot && low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
            GA2T_CHECK(field<uint8_t>(gptr<void>(kSelf), 7u) == 3u);
            GA2T_CHECK(field<uint8_t>(gptr<void>(kSelf), 2u) == 1u);
        }
#endif

        void testZeroCountModelAllocation()
        {
            installArena();
            auto &ctx = installContext();
            field<uint32_t>(gptr<void>(kSelf), 0x44u) = 0xaaaaaaaa;
            field<uint32_t>(gptr<void>(kSelf), 0x48u) = 0xbbbbbbbb;
            begin(ctx, kAddr_Common_AllocateAndClearModelBytes_C00358);
            ::ga2::abi::setScalarReg(ctx.r[4], static_cast<int32_t>(kSelf));
            ::ga2::abi::setScalarReg(ctx.r[5], 0u);
            Common_AllocateAndClearModelBytes_C00358(gptr<void>(kSelf), 0u);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Common_AllocateAndClearModelBytes_C00358 + 0x3cu);
            GA2T_CHECK(!ctx.in_delay_slot && low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), 0x44u) == 0u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), 0x48u) == 0u);
        }

        void testModelAllocationWithHeap()
        {
            installArena();
            auto &ctx = installContext();
            const uint32_t heap = kDebug + 0x18u;
            field<uint32_t>(gptr<void>(heap + 0x20u), 0u) = kSelf + 0x200u;
            field<uint32_t>(gptr<void>(heap + 0x24u), 0u) = 0x2b0u;
            field<uint32_t>(gptr<void>(heap + 0x28u), 0u) = kSelf + 0x320u;
            field<uint32_t>(gptr<void>(heap + 0x2cu), 0u) = 1u;
            field<uint32_t>(gptr<void>(heap + 0x30u), 0u) = 0x100u;
            field<uint32_t>(gptr<void>(heap + 0x34u), 0u) = 0x110u;
            field<uint32_t>(gptr<void>(heap + 0x38u), 0u) = 1u;
            field<uint32_t>(gptr<void>(heap + 0x3cu), 0u) = 0x180u;
            field<uint32_t>(gptr<void>(heap + 0x40u), 0u) = 0x190u;
            field<uint32_t>(gptr<void>(heap + 0x44u), 0u) = 0x180u;
            field<uint32_t>(gptr<void>(heap + 0x48u), 0u) = 1u;
            field<uint32_t>(gptr<void>(kDebug), 0u) = 0xffffffffu;
            field<uint32_t>(gptr<void>(kDebug + 4u), 0u) = 0u;
            field<uint32_t>(gptr<void>(kDebug + 8u), 0u) = 0u;
            field<uint32_t>(gptr<void>(kSelf), 0x200u) = 0u;
            field<uint32_t>(gptr<void>(kSelf), 0x204u) = 0x100u;
            field<uint32_t>(gptr<void>(kSelf), 0x208u) = 2u;
            field<uint32_t>(gptr<void>(kSelf), 0x20cu) = 0x100u;
            field<uint32_t>(gptr<void>(kSelf), 0x310u) = 0x100u;
            field<uint32_t>(gptr<void>(kSelf), 0x314u) = 0x180u;
            field<uint32_t>(gptr<void>(kSelf), 0x318u) = 3u;
            field<uint32_t>(gptr<void>(kSelf), 0x31cu) = 0x180u;
            field<uint32_t>(gptr<void>(kSelf), 0x4a0u) = 0x180u;
            field<uint32_t>(gptr<void>(kSelf), 0x4a4u) = 0u;
            field<uint32_t>(gptr<void>(kSelf), 0x4a8u) = 1u;
            field<uint32_t>(gptr<void>(kSelf), 0x4acu) = 0u;
            for (uint32_t i = 0; i < 3; ++i) field<uint32_t>(gptr<void>(kSelf), 0x320u + i * 4u) = 0u;
            field<uint32_t>(gptr<void>(kSelf), 0x32cu) = 0x180u;
            begin(ctx, kAddr_Common_AllocateAndClearModelBytes_C00358);
            ::ga2::abi::setScalarReg(ctx.r[4], static_cast<int32_t>(kSelf));
            ::ga2::abi::setScalarReg(ctx.r[5], 3u);
            Common_AllocateAndClearModelBytes_C00358(gptr<void>(kSelf), 3u);
            const uint32_t result = field<uint32_t>(gptr<void>(kSelf), 0x48u);
            GA2T_CHECK(result != 0u && field<uint32_t>(gptr<void>(kSelf), 0x44u) == 3u);
            GA2T_CHECK(::ga2::load<uint8_t>(result) == 0u && ::ga2::load<uint8_t>(result + 1u) == 0u &&
                       ::ga2::load<uint8_t>(result + 2u) == 0u);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Common_AllocateAndClearModelBytes_C00358 + 0x3cu);
        }
    }

    int runWCallM2()
    {
        const int before = counters().failures;
        const auto previous = ::ga2::g_env;
        auto *previousArena = ::ga2::g_arena;
        installArena();
        auto &initial = installContext();
        PS2Runtime runtime;
        runtime.eeScheduler().reset(::ga2::g_arena, initial);
        runtime.eeScheduler().bindMainContextForSyscall(initial, ::ga2::g_arena);
        ::ga2::g_env.runtime = &runtime;
        testSceneIndexWrapper();
        testConditionalReleaseReturns();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        testPostEffectWrapper();
#endif
        testZeroCountModelAllocation();
        testModelAllocationWithHeap();
        ::ga2::g_env = previous;
        ::ga2::g_arena = previousArena;
        return counters().failures - before;
    }

    GA2T_REGISTER(runWCallM2);
}
GA2_END_DISC_NS
