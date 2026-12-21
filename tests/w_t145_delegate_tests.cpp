// t145: art-free tests of the static delegate thunks C06262 .. C06265 (src/game/w_t145_delegates.cpp) and the type-info virtuals
// C05578 (__user_type_info::vfn_3) and C05582 (__si_type_info::vfn_4) (src/lib/w_t145_rtti.cpp). Each case runs as a guest entry
// (call-in thunk, registers set) and as a C++ call; the indirect callees are stubs in the test function table. Expected values are
// written from the instruction listings (the per-disc record and function addresses from their lui / addiu pairs). g_env.ctx is
// restored on every path (CtxScope).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t145.h"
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
        uint64_t g_regs[2] = {0, 0};
        void captureRegs(unsigned, R5900Context *ctx)
        {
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
                GA2T_CHECK(seen[0].stub == (c.index < 0 ? 2u : 0u));
                GA2T_CHECK(seen[0].a0 == sx(kObject + static_cast<uint32_t>(offset)));
                GA2T_CHECK(seen[0].a1 == a0 && seen[0].a2 == a1 && seen[0].a3 == a2 && g_regs[0] == a3);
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

#if GA2_DISC_IS(EIGOU_1)
    int runW145DelegateC06262()
    {
        constexpr Addrs a{0x310000u - 0x7850u, 0x150000u - 0x58d0u};
        GA2T_CHECK(kData_Rec_C06262_t145 == a.record);
        return delegateCases<&Game_CallStaticDelegateShifted_C06262>(__func__, kAddr_Game_CallStaticDelegateShifted_C06262, a.record, a.fallback);
    }
    GA2T_REGISTER(runW145DelegateC06262);

    int runW145DelegateC06263()
    {
        constexpr Addrs a{0x310000u - 0x7848u, 0x140000u + 0x2e30u};
        GA2T_CHECK(kData_Rec_C06263_t145 == a.record);
        return delegateCases<&Game_CallStaticDelegateShifted_C06263>(__func__, kAddr_Game_CallStaticDelegateShifted_C06263, a.record, a.fallback);
    }
    GA2T_REGISTER(runW145DelegateC06263);
#endif

    int runW145DelegateC06264()
    {
        constexpr Addrs a = pick({0x2e0000u - 0x2668u, 0x140000u + 0x70f8u}, {0x300000u - 0x5bb8u, 0x150000u - 0x60d0u},
                                 {0x2e0000u - 0xab8u, 0x140000u + 0x79a0u}, {0x310000u - 0x7840u, 0x150000u - 0x4c28u},
                                 {0x300000u - 0x48c0u, 0x150000u - 0x5508u});
        GA2T_CHECK(kData_Rec_C06264_t145 == a.record);
        return delegateCases<&Game_CallStaticDelegateShifted_C06264>(__func__, kAddr_Game_CallStaticDelegateShifted_C06264, a.record, a.fallback);
    }
    GA2T_REGISTER(runW145DelegateC06264);

    int runW145DelegateC06265()
    {
        constexpr Addrs a = pick({0x2e0000u - 0x2660u, 0x140000u + 0x27b0u}, {0x300000u - 0x5bb0u, 0x140000u + 0x4ad8u},
                                 {0x2e0000u - 0xab0u, 0x140000u + 0x30f0u}, {0x310000u - 0x7838u, 0x140000u + 0x5b78u},
                                 {0x300000u - 0x48b8u, 0x140000u + 0x5620u});
        GA2T_CHECK(kData_Rec_C06265_t145 == a.record);
        return delegateCases<&Game_CallStaticDelegateShifted_C06265>(__func__, kAddr_Game_CallStaticDelegateShifted_C06265, a.record, a.fallback);
    }
    GA2T_REGISTER(runW145DelegateC06265);

    // ------------------------------------------------------------------------------------------------ the type-info virtuals
    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u, kOther = 0x00900100u, kThird = 0x00900200u, kBase = 0x00910000u, kBaseVt = 0x00920000u,
                           kText = 0x00930000u, kBlock = 0x00940000u;
        constexpr uint64_t kAnswer = 0x8877665544332211ull;

        void putText(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
        // a slot holding a pointer to a string
        void slot(uint32_t at, uint32_t textAddress) { put32(at, textAddress); }
        void seedTexts(bool selfMatchesA, bool selfMatchesB)
        {
            putText(kText, "alpha");
            putText(kText + 0x20u, "beta");
            slot(kSelf, kText);
            slot(kOther, selfMatchesA ? kText : kText + 0x20u);
            slot(kThird, selfMatchesB ? kText : kText + 0x20u);
        }

        // ================================================================ C05578
        struct UserCase
        {
            uint64_t a1 = 0x0102030405060708ull; // never used
            uint64_t a2 = 0x1122334455667788ull;
            uint64_t t0 = 0x10, t2 = 0x10;
            bool matchesT1 = false, matchesA3 = false;
            bool sameSlotA3 = false; // a3 is the address of self's own slot (equal without reading)
        };

        void userCase(const UserCase &c, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            seedTexts(c.matchesT1, c.matchesA3);
            const uint64_t a3 = c.sameSlotA3 ? uint64_t{kSelf} : uint64_t{kThird};
            for (unsigned i = 0; i < 4u; ++i)
                put32(kBlock + 4u * i, 0xCAFE0000u + i);
            const uint64_t got = invoke<&__user_type_info_vfn_3>(env, guest, kAddr___user_type_info_vfn_3, uint64_t{kSelf}, c.a1, c.a2, a3, c.t0,
                                                                  uint64_t{kOther}, c.t2, uint64_t{kBlock});
            GA2T_CHECK(got == 0u);
            const uint32_t a2w = static_cast<uint32_t>(c.a2), t0w = static_cast<uint32_t>(c.t0);
            uint32_t w[4] = {0xCAFE0000u, 0xCAFE0001u, 0xCAFE0002u, 0xCAFE0003u};
            if (c.t0 == c.t2 && c.matchesT1)
                w[2] = a2w;
            else if (c.matchesA3 || c.sameSlotA3)
            {
                w[0] = t0w;
                w[1] = a2w;
                w[3] = 1u;
            }
            for (unsigned i = 0; i < 4u; ++i)
                GA2T_CHECK(get32(kBlock + 4u * i) == w[i]);
            // the frame: s0..s4 and ra
            for (unsigned i = 0; i < 5u; ++i)
                GA2T_CHECK(get64(kStack - 0x30u + 8u * i) == pattern(16 + i));
            GA2T_CHECK(get64(kStack - 0x30u + 0x28u) == kReturn);
            GA2T_CHECK(stubs().seen.empty());
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW145UserTypeInfoVfn3()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        for (const bool guest : {true, false})
        {
            UserCase c;
            userCase(c, guest); // equal offsets, nothing matches
            c.matchesT1 = true;
            userCase(c, guest); // equal offsets and t1 matches: word +8
            c.matchesA3 = true;
            userCase(c, guest); // t1 wins
            c.matchesT1 = false;
            userCase(c, guest); // equal offsets, only a3 matches
            c = UserCase{};
            c.t0 = 0x10; c.t2 = 0x30; c.matchesT1 = true;
            userCase(c, guest); // different offsets: t1 is not asked, a3 does not match
            c.matchesA3 = true;
            userCase(c, guest); // different offsets, a3 matches
            c = UserCase{};
            c.t0 = 0x1000000010ull; c.t2 = 0x10; c.matchesT1 = true; c.matchesA3 = true;
            userCase(c, guest); // the upper halves of the offsets differ: not equal
            c.t0 = 0x10; c.t2 = 0x2000000010ull;
            userCase(c, guest);
            c = UserCase{};
            c.sameSlotA3 = true; // the same slot as self: equal without reading
            userCase(c, guest);
            c.matchesT1 = true;
            userCase(c, guest);
            c.t0 = 0x8000000000000000ull; c.t2 = 0x8000000000000000ull;
            userCase(c, guest);
        }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW145UserTypeInfoVfn3);

    namespace
    {
        // ================================================================ C05582
        struct SiCase
        {
            uint64_t a1 = 0x0102030405060708ull, a2 = kOther, a3 = 0x10, t0 = 0x10;
            bool selfMatchesA2 = false;
            int16_t adjust = -0x28;
        };

        void siCase(const SiCase &c, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            seedTexts(c.selfMatchesA2, false);
            put32(kSelf + 8u, kBase);
            put32(kBase + 4u, kBaseVt);
            put16(kBaseVt + 0x20u, static_cast<uint16_t>(c.adjust));
            put32(kBaseVt + 0x24u, stubAddress(0));
            stubs().results[0] = {kAnswer};
            stubs().effect = &captureRegs;
            g_regs[0] = g_regs[1] = 0;
            const uint64_t got = invoke<&__si_type_info_vfn_4>(env, guest, kAddr___si_type_info_vfn_4, uint64_t{kSelf}, c.a1, c.a2, c.a3, c.t0);
            const auto &seen = stubs().seen;
            const bool equalSlots = c.selfMatchesA2 || c.a2 == kSelf; // C05571(a2, self): the same slot or the same text
            if (c.a3 == c.t0 && equalSlots)
            {
                GA2T_CHECK(got == 6u && seen.empty());
            }
            else
            {
                GA2T_CHECK(got == kAnswer);
                GA2T_CHECK(seen.size() == 1u);
                if (seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].a0 == sx(kBase + static_cast<uint32_t>(static_cast<int32_t>(c.adjust))));
                    GA2T_CHECK(seen[0].a1 == c.a1 && seen[0].a2 == c.a2 && seen[0].a3 == c.a3 && g_regs[0] == c.t0);
                    GA2T_CHECK(seen[0].sp == kStack - 0x30u - kCalloutGap);
                    for (unsigned i = 0; i < 5u; ++i)
                        GA2T_CHECK(seen[0].frame[i] == pattern(16 + i));
                    GA2T_CHECK(seen[0].frame[5] == kReturn);
                }
            }
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW145SiTypeInfoVfn4()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        for (const bool guest : {true, false})
        {
            SiCase c;
            siCase(c, guest); // equal a3 / t0, no match: the base class is asked
            c.selfMatchesA2 = true;
            siCase(c, guest); // equal and matching: 6
            c.a3 = 0x1000000010ull;
            siCase(c, guest); // the upper halves differ: not equal, the base class is asked although a2 matches
            c.a3 = 0x10; c.t0 = 0x2000000010ull;
            siCase(c, guest);
            c.a3 = 0x11; c.t0 = 0x10;
            siCase(c, guest);
            c = SiCase{};
            c.a2 = kSelf; // the same slot: equal without reading
            c.selfMatchesA2 = true;
            siCase(c, guest);
            c.adjust = 0x1230;
            c.a3 = c.t0 = 0x8000000000000000ull;
            c.selfMatchesA2 = false;
            siCase(c, guest);
            c.adjust = 0;
            c.a1 = ~uint64_t{0};
            siCase(c, guest);
        }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW145SiTypeInfoVfn4);
}
GA2_END_DISC_NS
