// t146: art-free tests of the static delegate thunks C06267, C06292 .. C06295 and C06298 (src/game/w_t146_delegates.cpp). Each case runs as a
// guest entry (call-in thunk, registers set) and as a C++ call; the indirect callees are stubs in the test function table. Expected values are
// written from the instruction listings (the per-disc record and function addresses from their lui / addiu pairs). g_env.ctx is restored on
// every path (CtxScope).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t146.h"
#include "w_t127_support.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t127test;

    namespace
    {
        constexpr uint64_t kResult = 0x8877665544332211ull;
        uint64_t g_regs[3] = {};
        void captureRegs(unsigned, R5900Context *ctx)
        {
            g_regs[2] = get(*ctx, 2u); // v0 at the indirect call
            g_regs[0] = get(*ctx, 8u); // t0
            g_regs[1] = get(*ctx, 9u); // t1
        }
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }

        // ---------------------------------------------------------------- the delegates
        struct DelegateCase
        {
            int16_t adjust, index, tableOffset, entryAdjust;
        };
        constexpr uint32_t kObject = 0x00930100u, kTable = 0x00940000u;

        template <auto Fn>
        void delegateCase(bool guest, uint32_t entry, uint32_t record, uint32_t fallback, const DelegateCase &c)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            Bind fixed(env.scope.runtime, fallback, &stubHandler<2>);
            GA2T_CHECK(fixed.registered);
            put16(record, static_cast<uint16_t>(c.adjust));
            put16(record + 2u, static_cast<uint16_t>(c.index));
            put16(record + 4u, static_cast<uint16_t>(c.tableOffset));
            // index >= 0: the table word at object + tableOffset, its entry index - 1 (function upper word, halfword adjustment low)
            put32(kObject + static_cast<uint32_t>(static_cast<int32_t>(c.tableOffset)), kTable);
            if (c.index >= 0)
            {
                const uint32_t e = kTable + 8u * static_cast<uint32_t>(c.index) - 8u;
                put16(e, static_cast<uint16_t>(c.entryAdjust));
                put32(e + 4u, stubAddress(0));
            }
            stubs().results[0] = {kResult};
            stubs().results[2] = {kResult ^ 0xffull};
            stubs().effect = &captureRegs;
            g_regs[0] = g_regs[1] = 0;
            const uint64_t a0 = 0x1111222233334444ull, a1 = 0x5555666677778888ull, a2 = 0x99990000aaaabbbbull, a3 = 0xccccddddeeeeffffull;
            const uint64_t got = invoke<Fn>(env, guest, entry, a0, a1, a2, a3, gptr<void>(kObject));
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == 1u);
            if (seen.size() == 1u)
            {
                const int32_t offset = c.index < 0 ? c.adjust : c.adjust + c.entryAdjust;
                if (entry == kAddr_Game_CallStaticDelegateShifted_C06267)
                    GA2T_CHECK(g_regs[2] == sx(c.index < 0 ? fallback : stubAddress(0)));
                GA2T_CHECK(seen[0].stub == (c.index < 0 ? 2u : 0u));
                GA2T_CHECK(seen[0].a0 == sx(kObject + static_cast<uint32_t>(offset)));
                GA2T_CHECK(seen[0].a1 == a0 && seen[0].a2 == a1 && seen[0].a3 == a2 && g_regs[0] == a3);
                // The original calls the stub directly. Native call-outs reserve an extra stack gap.
                GA2T_CHECK(static_cast<uint32_t>(seen[0].sp) == kStack - 0x10u - kCalloutGap);
                GA2T_CHECK(seen[0].frame[0] == kReturn);
            }
            GA2T_CHECK(got == (c.index < 0 ? kResult ^ 0xffull : kResult));
            GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }

        template <auto Fn>
        int delegateCases(const char *name, uint32_t entry, uint32_t record, uint32_t fallback)
        {
            const int before = counters().failures;
            const int checks0 = counters().checks;
            const DelegateCase cases[] = {{0x30, -1, 0x10, 0}, {-0x20, -1, -0x40, 0}, {0x20, 1, 0x10, 0x40}, {-0x10, 3, -0x40, -0x30},
                                          {0, 2, 0x10, 0}, {0x7ff0, 1, -0x40, -0x7000}, {-0x8000, -0x8000, 0x20, 0}, {0x10, 0x7ff, 0x30, -0x10}};
            for (bool guest : {true, false})
                for (const DelegateCase &c : cases)
                    delegateCase<Fn>(guest, entry, record, fallback, c);
            return report(name, before, checks0);
        }

        // (record address, fixed function address) per disc from the listings' lui / addiu pairs
        struct Addrs
        {
            uint32_t record, fallback;
        };
        constexpr Addrs pick(Addrs zettai, Addrs mugen1, Addrs mugen2, Addrs eigou1, Addrs eigou2)
        {
#if GA2_DISC_IS(ZETTAI)
            (void)mugen1; (void)mugen2; (void)eigou1; (void)eigou2;
            return zettai;
#elif GA2_DISC_IS(MUGEN_1)
            (void)zettai; (void)mugen2; (void)eigou1; (void)eigou2;
            return mugen1;
#elif GA2_DISC_IS(MUGEN_2)
            (void)zettai; (void)mugen1; (void)eigou1; (void)eigou2;
            return mugen2;
#elif GA2_DISC_IS(EIGOU_1)
            (void)zettai; (void)mugen1; (void)mugen2; (void)eigou2;
            return eigou1;
#else
            (void)zettai; (void)mugen1; (void)mugen2; (void)eigou1;
            return eigou2;
#endif
        }
    }

    int runW146DelegateC06267()
    {
        constexpr Addrs a = pick({0x2dd9b0u, 0x147418u}, {0x2fa460u, 0x14a250u}, {0x2df560u, 0x147cc0u}, {0x3087d8u, 0x146978u}, {0x2fb758u, 0x14ae18u});
        GA2T_CHECK(kData_Rec_C06267_t146 == a.record);
        return delegateCases<&Game_CallStaticDelegateShifted_C06267>(__func__, kAddr_Game_CallStaticDelegateShifted_C06267, a.record, a.fallback);
    }
    GA2T_REGISTER(runW146DelegateC06267);

    int runW146DelegateC06292()
    {
        constexpr Addrs a = pick({0x2ddfc8u, 0x14f870u}, {0x2fab08u, 0x1531b8u}, {0x2dfb78u, 0x1500d8u}, {0x308ef8u, 0x154d10u}, {0x2fbe18u, 0x153dd0u});
        GA2T_CHECK(kData_Rec_C06292_t146 == a.record);
        return delegateCases<&Game_CallStaticDelegateShifted_C06292>(__func__, kAddr_Game_CallStaticDelegateShifted_C06292, a.record, a.fallback);
    }
    GA2T_REGISTER(runW146DelegateC06292);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    int runW146DelegateC06293()
    {
        constexpr Addrs a = pick({0u, 0u}, {0x2fab10u, 0x153230u}, {0u, 0u}, {0x308f00u, 0x154d88u}, {0x2fbe20u, 0x153e48u});
        GA2T_CHECK(kData_Rec_C06293_t146 == a.record);
        return delegateCases<&Game_CallStaticDelegateShifted_C06293>(__func__, kAddr_Game_CallStaticDelegateShifted_C06293, a.record, a.fallback);
    }
    GA2T_REGISTER(runW146DelegateC06293);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    int runW146DelegateC06294()
    {
        constexpr Addrs a = pick({0u, 0u}, {0x2fab18u, 0x1533d0u}, {0u, 0u}, {0x308f08u, 0x154f28u}, {0x2fbe28u, 0x153fe8u});
        GA2T_CHECK(kData_Rec_C06294_t146 == a.record);
        return delegateCases<&Game_CallStaticDelegateShifted_C06294>(__func__, kAddr_Game_CallStaticDelegateShifted_C06294, a.record, a.fallback);
    }
    GA2T_REGISTER(runW146DelegateC06294);
#endif

    int runW146DelegateC06295()
    {
        constexpr Addrs a = pick({0x2ddfd0u, 0x14ebd0u}, {0x2fab20u, 0x153480u}, {0x2dfb80u, 0x14f438u}, {0x308f10u, 0x154fd8u}, {0x2fbe30u, 0x154098u});
        GA2T_CHECK(kData_Rec_C06295_t146 == a.record);
        return delegateCases<&Game_CallStaticDelegateShifted_C06295>(__func__, kAddr_Game_CallStaticDelegateShifted_C06295, a.record, a.fallback);
    }
    GA2T_REGISTER(runW146DelegateC06295);

    int runW146DelegateC06298()
    {
        constexpr Addrs a = pick({0x2de860u, 0x153e08u}, {0x2fb3c0u, 0x157d88u}, {0x2e0410u, 0x154700u}, {0x3097b0u, 0x159d38u}, {0x2fc7e0u, 0x158bf8u});
        GA2T_CHECK(kData_Rec_C06298_t146 == a.record);
        return delegateCases<&Game_CallStaticDelegateShifted_C06298>(__func__, kAddr_Game_CallStaticDelegateShifted_C06298, a.record, a.fallback);
    }
    GA2T_REGISTER(runW146DelegateC06298);

}
GA2_END_DISC_NS
