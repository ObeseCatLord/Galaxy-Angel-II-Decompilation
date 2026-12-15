#include "ga2gen.h"

#include "test_support.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kObject = 0x00910000u;
        constexpr uint32_t kChild = 0x00920000u;
        constexpr uint32_t kStack = 0x00f00000u;
        constexpr uint32_t kReturnPc = 0x00100200u;
        constexpr uint64_t kCanary = 0x12345678abcdef01ull;

        uint64_t reg(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }

        void set(R5900Context &ctx, unsigned index, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[index], value);
        }

        uint64_t sx(uint32_t value)
        {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        }

        void prepare(R5900Context &ctx, uint32_t entry, uint32_t object)
        {
            ctx = R5900Context{};
            ctx.pc = entry;
            ctx.branch_pc = 0x76543210u;
            for (unsigned i = 1; i < 32; ++i)
                set(ctx, i, 0x1122334400000000ull | (uint64_t(i) << 16) | i);
            set(ctx, 4, object);
            set(ctx, 29, kStack);
            set(ctx, 31, kReturnPc);
            set(ctx, 2, 0xfeedfacecafebeefull);
        }

        bool checkParentReturn(const R5900Context &ctx, uint32_t entry, uint32_t jrOffset)
        {
            return ctx.pc == kReturnPc && ctx.branch_pc == entry + jrOffset && !ctx.in_delay_slot &&
                   reg(ctx, 29) == kStack && reg(ctx, 31) == kReturnPc &&
                   ::ga2::load<uint64_t>(kStack - 0x10u) == kReturnPc;
        }

        void checkEventGlobal(uint32_t address, void (*fn)(), uint32_t entry, uint32_t jrOffset,
                              uint32_t expectedV0, bool changesA0V1)
        {
            ::ga2::store<uint32_t>(address, 0xdeadbeefu);
            PS2Runtime runtime;
            R5900Context &ctx = ::ga2test::installContext();
            prepare(ctx, entry, 0u);
            const uint64_t cycles = runtime.eeScheduler().eeCycleCount();
            {
                const ::ga2::abi::CallScope scope(::ga2::g_arena, &ctx, &runtime);
                fn();
            }
            GA2T_CHECK(::ga2::load<uint32_t>(address) == 0u);
            GA2T_CHECK(reg(ctx, 2) == sx(expectedV0));
            GA2T_CHECK(checkParentReturn(ctx, entry, jrOffset));
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles == 8u);
            if (changesA0V1)
            {
                GA2T_CHECK(reg(ctx, 4) == sx(0x00510000u));
                GA2T_CHECK(reg(ctx, 3) == 0u);
                GA2T_CHECK(reg(ctx, 5) == 0xffffu);
            }
            else
            {
                GA2T_CHECK(reg(ctx, 4) == 1u && reg(ctx, 5) == 0xffffu);
            }
        }
    }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    int runC01452Wrapper()
    {
        const int before = ::ga2test::counters().failures;
        ::ga2test::installArena();
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t global = 0x00508f20u, entry = kAddr_Game_ResetStaticBlendEvent_C01452;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t global = 0x007ed058u, entry = kAddr_Game_ResetStaticBlendEvent_C01452;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t global = 0x005177a0u, entry = kAddr_Game_ResetStaticBlendEvent_C01452;
#else
        constexpr uint32_t global = 0x0050a3a0u, entry = kAddr_Game_ResetStaticBlendEvent_C01452;
#endif
        checkEventGlobal(global, &Game_ResetStaticBlendEvent_C01452, entry, 0x18u,
#if GA2_DISC_IS(MUGEN_2)
                         0x007f0000u,
#else
                         0x00510000u,
#endif
                         false);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runC01452Wrapper);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    int runC02780Wrapper()
    {
        const int before = ::ga2test::counters().failures;
        ::ga2test::installArena();
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t global = 0x005092e0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t global = 0x00517b68u;
#else
        constexpr uint32_t global = 0x0050a760u;
#endif
        checkEventGlobal(global, &Game_ResetEventWord_C02780, kAddr_Game_ResetEventWord_C02780,
                         0x18u, 0x00510000u, false);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runC02780Wrapper);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    int runC03076Wrapper()
    {
        const int before = ::ga2test::counters().failures;
        ::ga2test::installArena();
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t first = 0x00509360u, second = 0x00509368u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t first = 0x00517be8u, second = 0x00517bf0u;
#else
        constexpr uint32_t first = 0x0050a7e0u, second = 0x0050a7e8u;
#endif
        ::ga2::store<uint32_t>(first, 0xaaaaaaaa); ::ga2::store<uint32_t>(second, 0xbbbbbbbb);
        PS2Runtime runtime;
        R5900Context &ctx = ::ga2test::installContext();
        prepare(ctx, kAddr_Game_ResetEventWords_C03076, 0u);
        {
            const ::ga2::abi::CallScope scope(::ga2::g_arena, &ctx, &runtime);
            Game_ResetEventWords_C03076();
        }
        GA2T_CHECK(::ga2::load<uint32_t>(first) == 0u && ::ga2::load<uint32_t>(second) == 0u);
        GA2T_CHECK(reg(ctx, 2) == sx(0x00510000u));
        GA2T_CHECK(reg(ctx, 4) == sx(0x00510000u) && reg(ctx, 3) == 0u);
        GA2T_CHECK(checkParentReturn(ctx, kAddr_Game_ResetEventWords_C03076, 0x18u));
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == 8u);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runC03076Wrapper);
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
    int runC06927Wrapper()
    {
        const int before = ::ga2test::counters().failures;
        ::ga2test::installArena();
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t global = 0x007eb538u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t global = 0x00509098u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t global = 0x007ed1c8u;
#else
        constexpr uint32_t global = 0x0050a518u;
#endif
        checkEventGlobal(global, &Game_ResetEventWord_C06927, kAddr_Game_ResetEventWord_C06927,
                         0x18u,
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                         0x007f0000u,
#else
                         0x00510000u,
#endif
                         false);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runC06927Wrapper);
#endif

    int runC06352Wrapper()
    {
        const int before = ::ga2test::counters().failures;
        ::ga2test::installArena();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t childOffset = 0x80cu;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t childOffset = 0xcc4u;
#else
        constexpr uint32_t childOffset = 0xeb0u;
#endif
        constexpr float input = -3.25f;
        ::ga2::store<uint32_t>(kObject + childOffset, kChild);
        ::ga2::store<uint32_t>(kChild + 0x90u, 0xdeadbeefu);
        ::ga2::store<uint32_t>(kChild + 0x94u, 0xaabbccddu);
        ::ga2::store<uint32_t>(kChild + 0x98u, 0x11223344u);
        PS2Runtime runtime;
        R5900Context &ctx = ::ga2test::installContext();
        prepare(ctx, kAddr_Game_SetFloat90StartFromChild_C06352, kObject);
        ctx.f[12] = input;
        {
            const ::ga2::abi::CallScope scope(::ga2::g_arena, &ctx, &runtime);
            Game_SetFloat90StartFromChild_C06352(::ga2::gptr<void>(kObject), input);
        }
        GA2T_CHECK(::ga2::load<uint32_t>(kChild + 0x90u) == std::bit_cast<uint32_t>(input));
        GA2T_CHECK(::ga2::load<uint32_t>(kChild + 0x94u) == 0u);
        GA2T_CHECK(::ga2::load<uint32_t>(kChild + 0x98u) == 1u);
        GA2T_CHECK(reg(ctx, 4) == sx(kChild + 0x60u) && reg(ctx, 2) == 1u);
        GA2T_CHECK(ctx.f[12] == input);
        GA2T_CHECK(checkParentReturn(ctx, kAddr_Game_SetFloat90StartFromChild_C06352, 0x14u));
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == 8u);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runC06352Wrapper);

    int runC06387AndC06388Wrappers()
    {
        const int before = ::ga2test::counters().failures;
        ::ga2test::installArena();
        ::ga2::store<uint32_t>(kObject + 4u, kChild);
        ::ga2::store<uint32_t>(kChild + 0x108u, 0xdeadbeefu);
        PS2Runtime runtime;
        R5900Context &ctx = ::ga2test::installContext();
        prepare(ctx, kAddr_Game_StoreChildReturn_C06387, kObject);
        {
            const ::ga2::abi::CallScope scope(::ga2::g_arena, &ctx, &runtime);
            Game_StoreChildReturn_C06387(::ga2::gptr<void>(kObject));
        }
        GA2T_CHECK(::ga2::load<uint32_t>(kChild + 0x108u) == 1u && reg(ctx, 2) == 1u);
        GA2T_CHECK(reg(ctx, 4) == sx(kChild));
        GA2T_CHECK(checkParentReturn(ctx, kAddr_Game_StoreChildReturn_C06387, 0x14u));
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == 8u);

        ::ga2::store<uint32_t>(kChild + 0x108u, 0xabcdef01u);
        prepare(ctx, kAddr_Game_ClearChildWord_C06388, kObject);
        set(ctx, 2, kCanary);
        {
            const ::ga2::abi::CallScope scope(::ga2::g_arena, &ctx, &runtime);
            Game_ClearChildWord_C06388(::ga2::gptr<void>(kObject));
        }
        GA2T_CHECK(::ga2::load<uint32_t>(kChild + 0x108u) == 0u && reg(ctx, 2) == kCanary);
        GA2T_CHECK(reg(ctx, 4) == sx(kChild));
        GA2T_CHECK(checkParentReturn(ctx, kAddr_Game_ClearChildWord_C06388, 0x14u));
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == 16u);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runC06387AndC06388Wrappers);
}
GA2_END_DISC_NS
