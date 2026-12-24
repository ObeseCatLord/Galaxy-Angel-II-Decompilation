#include "ga2gen.h"
#include "ga2/abi.h"
#include "ga2/field.h"

#include "test_support.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;

    namespace
    {
        struct RuntimeNullScope
        {
            PS2Runtime *old = ::ga2::g_env.runtime;
            RuntimeNullScope() { ::ga2::g_env.runtime = nullptr; }
            ~RuntimeNullScope() { ::ga2::g_env.runtime = old; }
        };

        constexpr uint32_t self = 0x00900000u;
        constexpr uint32_t manager = 0x00a00000u;
        constexpr uint32_t child = 0x00b00000u;
        constexpr uint32_t stack = 0x01fe0000u;
        constexpr uint32_t ra = 0x00100300u;

        void set(R5900Context &ctx, unsigned r, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[r], static_cast<int64_t>(value));
        }

        uint64_t get(const R5900Context &ctx, unsigned r)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[r]));
        }

        uint64_t sx(uint32_t value)
        {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        }

        void enter(R5900Context &ctx, uint32_t pc)
        {
            ctx.pc = pc;
            ctx.branch_pc = 0x1fffc0u;
            ctx.in_delay_slot = true;
        }

        void setWindowState(uint32_t object, float firstWindow, float width,
                            float position, float upper, float secondWindow)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t pos = 0x60u, wid = 0x70u, up = 0x74u, first = 0x78u, second = 0x6cu;
#else
            constexpr uint32_t pos = 0x70u, wid = 0x80u, up = 0x84u, first = 0x88u, second = 0x7cu;
#endif
            ::ga2::field<float>(gptr<void>(object), pos) = position;
            ::ga2::field<float>(gptr<void>(object), wid) = width;
            ::ga2::field<float>(gptr<void>(object), up) = upper;
            ::ga2::field<float>(gptr<void>(object), first) = firstWindow;
            ::ga2::field<float>(gptr<void>(object), second) = secondWindow;
        }

        void testSetWindow()
        {
            auto &ctx = installContext();
            setWindowState(self, 0.0f, 1.0f, 0.0f, 4.0f, 0.5f);
            ctx = R5900Context{};
            set(ctx, 4u, self);
            set(ctx, 29u, stack);
            set(ctx, 31u, ra);
            ctx.f[12] = 1.25f;
            enter(ctx, kAddr_Game_C01210);
            Game_C01210(gptr<void>(self), -9.0f);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t position = 0x60u;
#else
            constexpr uint32_t position = 0x70u;
#endif
            GA2T_CHECK(::ga2::field<float>(gptr<void>(self), position) == 1.25f);
            GA2T_CHECK(get(ctx, 29u) == stack && get(ctx, 31u) == ra && ctx.pc == ra);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C01210 + 0x14u && !ctx.in_delay_slot);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x10u) == ra);
            GA2T_CHECK(ctx.f[12] == 1.25f);
        }

        void testSetWindowLowerBoundFpuState()
        {
            auto &ctx = installContext();
            setWindowState(self, 0.0f, 1.0f, 0.0f, 4.0f, 0.5f);
            ctx = R5900Context{};
            set(ctx, 4u, self);
            set(ctx, 29u, stack);
            set(ctx, 31u, ra);
            ctx.f[12] = -1.25f;
            for (unsigned i = 5; i != 32; ++i)
                if (i != 12u) ctx.f[i] = static_cast<float>(i) + 0.25f;
            ctx.fcr31 = 0x00000002u;
            enter(ctx, kAddr_Game_C01210);
            Game_C01210(gptr<void>(self), 99.0f);

            GA2T_CHECK(ctx.f[0] == -0.5f);
            GA2T_CHECK(ctx.f[1] == -1.25f);
            GA2T_CHECK(ctx.f[2] == 0.5f);
            GA2T_CHECK(ctx.f[3] == 1.0f);
            GA2T_CHECK(ctx.f[4] == 4.0f);
            GA2T_CHECK((ctx.fcr31 & 0x00800000u) != 0u);
            GA2T_CHECK(ctx.f[12] == -1.25f);
            for (unsigned i = 5; i != 32; ++i)
                if (i != 12u) GA2T_CHECK(ctx.f[i] == static_cast<float>(i) + 0.25f);
        }

        void testAdvanceWindowBranches()
        {
            auto &ctx = installContext();
            constexpr uint32_t positionOffset =
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                0x60u;
#else
                0x70u;
#endif
            setWindowState(self, 4.0f, 1.0f, 2.0f, 6.0f, 0.5f);
            ctx = R5900Context{};
            set(ctx, 4u, self);
            set(ctx, 29u, stack);
            set(ctx, 31u, ra);
            ctx.f[12] = 0.5f;
            enter(ctx, kAddr_Game_C01212);
            Game_C01212(gptr<void>(self), -10.0f);
            GA2T_CHECK(::ga2::field<float>(gptr<void>(self), positionOffset) == 2.5f);
            GA2T_CHECK(ctx.f[12] == 0.5f && get(ctx, 2u) == sx(self));
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C01212 + 0x38u && ctx.pc == ra);
            GA2T_CHECK(get(ctx, 29u) == stack && get(ctx, 31u) == ra);

            setWindowState(self, 0.0f, 1.0f, 5.0f, 8.0f, 0.5f);
            ctx = R5900Context{};
            set(ctx, 4u, self);
            set(ctx, 29u, stack);
            set(ctx, 31u, ra);
            ctx.f[12] = 0.75f;
            enter(ctx, kAddr_Game_C01212);
            Game_C01212(gptr<void>(self), 100.0f);
            GA2T_CHECK(::ga2::field<float>(gptr<void>(self), positionOffset) == 5.0f);
            GA2T_CHECK(ctx.f[0] == 1.0f && ctx.f[1] == 1.0f && ctx.f[2] == 5.0f);
            GA2T_CHECK((ctx.fcr31 & 0x00800000u) == 0u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C01212 + 0x38u && ctx.pc == ra);

            setWindowState(self, 0.0f, 1.0f, -1.25f, 4.0f, 0.5f);
            ctx = R5900Context{};
            set(ctx, 4u, self);
            set(ctx, 29u, stack);
            set(ctx, 31u, ra);
            ctx.f[12] = 0.0f;
            ctx.fcr31 = 0x00000002u;
            enter(ctx, kAddr_Game_C01212);
            Game_C01212(gptr<void>(self), 20.0f);
            GA2T_CHECK(::ga2::field<float>(gptr<void>(self), positionOffset) == -1.25f);
            GA2T_CHECK(ctx.f[0] == -0.5f && ctx.f[1] == -1.25f && ctx.f[2] == 0.5f);
            GA2T_CHECK((ctx.fcr31 & 0x00800000u) != 0u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C01212 + 0x38u && ctx.pc == ra);
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void testTwoStageSceneInit()
        {
            auto &ctx = installContext();
            for (uint32_t i = 0; i < 0x20u; ++i)
                ::ga2::store<uint8_t>(self + i, 0xa5u);
            constexpr uint64_t s0 = 0x1122334455667788ull;
            ctx = R5900Context{};
            set(ctx, 4u, self);
            set(ctx, 16u, s0);
            set(ctx, 29u, stack);
            set(ctx, 31u, ra);
            enter(ctx, kAddr_Game_C01565);
            Game_C01565(gptr<void>(self));
            for (uint32_t off : {0u, 8u, 0xau})
                GA2T_CHECK(::ga2::load<uint8_t>(self + off) == 0u);
            GA2T_CHECK(::ga2::load<uint8_t>(self + 1u) == 1u);
            GA2T_CHECK(::ga2::load<uint8_t>(self + 2u) == 1u);
            GA2T_CHECK(::ga2::load<uint8_t>(self + 3u) == 1u);
            GA2T_CHECK(::ga2::load<uint8_t>(self + 4u) == 3u);
            GA2T_CHECK(::ga2::load<uint8_t>(self + 5u) == 3u);
            GA2T_CHECK(::ga2::load<uint8_t>(self + 6u) == 3u);
            GA2T_CHECK(::ga2::load<uint8_t>(self + 7u) == 3u);
            GA2T_CHECK(get(ctx, 2u) == sx(3u) && get(ctx, 3u) == sx(1u));
            GA2T_CHECK(get(ctx, 16u) == s0 && get(ctx, 29u) == stack && get(ctx, 31u) == ra);
            GA2T_CHECK(ctx.pc == ra && ctx.branch_pc == kAddr_Game_C01565 + 0x24u);
        }
#endif

        void testLastEntryPredicate()
        {
            auto &ctx = installContext();
            ::ga2::store<uint32_t>(self + 0x164u, manager);
            ::ga2::store<uint32_t>(manager + 0x1c08u, 0u);
            ctx = R5900Context{};
            set(ctx, 4u, self); set(ctx, 29u, stack); set(ctx, 31u, ra);
            enter(ctx, kAddr_Game_C01895);
            GA2T_CHECK(Game_C01895(gptr<void>(self)) == 0u);
            GA2T_CHECK(get(ctx, 2u) == 0u && get(ctx, 3u) == 0u && get(ctx, 5u) == 0u);
            GA2T_CHECK(get(ctx, 4u) == sx(manager));
            GA2T_CHECK(ctx.pc == ra && ctx.branch_pc == kAddr_Game_C01895 + 0x18u);

            ::ga2::store<uint32_t>(manager + 0x1c08u, 1u);
            ::ga2::store<uint32_t>(manager + 4u, 0x80abcdefu);
            ctx = R5900Context{};
            set(ctx, 4u, self); set(ctx, 29u, stack); set(ctx, 31u, ra);
            enter(ctx, kAddr_Game_C01895);
            GA2T_CHECK(Game_C01895(gptr<void>(self)) == 0u);
            GA2T_CHECK(get(ctx, 3u) == sx(manager + 8u));
            GA2T_CHECK(get(ctx, 4u) == sx(0xff000000u) && get(ctx, 5u) == sx(0x80000000u));

            ::ga2::store<uint32_t>(manager + 4u, 0x7fabcdefu);
            ctx = R5900Context{};
            set(ctx, 4u, self); set(ctx, 29u, stack); set(ctx, 31u, ra);
            enter(ctx, kAddr_Game_C01895);
            GA2T_CHECK(Game_C01895(gptr<void>(self)) == 1u && get(ctx, 2u) == 1u);
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void testClearSceneBlock()
        {
            auto &ctx = installContext();
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t global = 0x002e8fbcu;
            constexpr uint32_t second = 0xaa4u, third = 0xaa8u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t global = 0x002f7070u;
            constexpr uint32_t second = 0xbb0u, third = 0xbb4u;
#else
            constexpr uint32_t global = 0x002ea06cu;
            constexpr uint32_t second = 0xaa4u, third = 0xaa8u;
#endif
            ::ga2::store<uint32_t>(global, manager);
            ::ga2::store<uint32_t>(manager + 0x164u, 0x11111111u);
            ::ga2::store<uint32_t>(manager + second, 0x22222222u);
            ::ga2::store<uint32_t>(manager + third, 0x33333333u);
            ctx = R5900Context{};
            set(ctx, 29u, stack); set(ctx, 31u, ra);
            enter(ctx, kAddr_Game_C02913);
            GA2T_CHECK(Game_C02913() == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(manager + 0x164u) == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(manager + second) == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(manager + third) == 0u);
            GA2T_CHECK(get(ctx, 2u) == 0u && get(ctx, 4u) == sx(manager));
            GA2T_CHECK(ctx.pc == ra && ctx.branch_pc == kAddr_Game_C02913 + 0x20u);
        }

        void testSetSceneFlag()
        {
            auto &ctx = installContext();
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t global = 0x002e8fbcu;
            constexpr uint32_t childOffset = 0x540u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t global = 0x002f7070u;
            constexpr uint32_t childOffset = 0x5e0u;
#else
            constexpr uint32_t global = 0x002ea06cu;
            constexpr uint32_t childOffset = 0x540u;
#endif
            ::ga2::store<uint32_t>(global, manager);
            ::ga2::store<uint32_t>(manager + childOffset, child);
            ::ga2::store<uint32_t>(child + 0x198u, 0x105u);
            ctx = R5900Context{};
            set(ctx, 29u, stack); set(ctx, 31u, ra);
            enter(ctx, kAddr_Game_C02916);
            GA2T_CHECK(Game_C02916() == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(child + 0x198u) == 0x107u);
            GA2T_CHECK(get(ctx, 2u) == 0u && get(ctx, 3u) == sx(0x002f0000u));
            GA2T_CHECK(get(ctx, 4u) == sx(child) && get(ctx, 5u) == sx(1u));
            GA2T_CHECK(ctx.pc == ra && ctx.branch_pc == kAddr_Game_C02916 + 0x24u);

            // a C++ caller: the flag of the child, not of the manager's own memory
            ::ga2::store<uint32_t>(child + 0x198u, 0x105u);
            ::ga2::store<uint32_t>(manager + childOffset + 0x198u, 0x105u);
            ctx = R5900Context{};
            set(ctx, 29u, stack); set(ctx, 31u, ra);
            ctx.pc = 0x00100000u;
            GA2T_CHECK(Game_C02916() == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(child + 0x198u) == 0x107u);
            GA2T_CHECK(::ga2::load<uint32_t>(manager + childOffset + 0x198u) == 0x105u);
        }
#endif
    }

    int runCallI4Tests()
    {
        RuntimeNullScope noRuntime;
        installArena();
        testSetWindow();
        testSetWindowLowerBoundFpuState();
        testAdvanceWindowBranches();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        testTwoStageSceneInit();
#endif
        testLastEntryPredicate();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        testClearSceneBlock();
        testSetSceneFlag();
#endif
        return counters().failures;
    }
    GA2T_REGISTER(runCallI4Tests);
}
GA2_END_DISC_NS
