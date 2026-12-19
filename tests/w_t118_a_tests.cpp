// t118 part A: the child-slot loops C00350/C00351 and the record query C05576. Indirect calls go to stubs registered in the test
// function table (tests/w_t115_support.h); every case runs as a guest entry through the call-in thunk and as a C++ call.
// Expected values are written out from the instruction listings.
#include "ga2gen.h"

#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900100u;
        constexpr uint32_t kChild[16] = {0x00910000u, 0x00911000u, 0x00912000u, 0x00913000u, 0x00914000u, 0x00915000u, 0x00916000u, 0x00917000u,
                                         0x00918000u, 0x00919000u, 0x0091a000u, 0x0091b000u, 0x0091c000u, 0x0091d000u, 0x0091e000u, 0x0091f000u};
        constexpr uint32_t kChildTable = 0x00920000u;

        void setChild(unsigned index, uint32_t slot, int16_t adjust, unsigned stub)
        {
            put32(kSelf + 4u * index, kChild[index]);
            vtableSlot(kChild[index], kChildTable + 0x100u * index, slot, adjust, stubAddress(stub));
        }

        template <auto Fn>
        int anyChildCases(uint32_t entry, uint32_t slot)
        {
            const int before = counters().failures;
            struct Case
            {
                uint32_t w40, w4c;
                uint64_t arg;
                uint64_t r0, r1, r2;
                uint32_t expect;
                bool called;
            };
            const Case cases[] = {
                {0, 0, 0x123456789abcdef0ull, 0, 0, 0, 0u, true},
                {0, 1, 0x123456789abcdef0ull, 0, 0, 0, 0u, true},
                {0, 0, 0xffffffffffffffffull, 0, 0x100000000ull, 0, 1u, true}, // v0 tested as a whole register
                {0, 5, 0x00ff0000ull, 0x8000000000000000ull, 0, 0, 1u, true},
                {0, 0, 0x00ff0000ull, 0, 0, 1, 1u, true},
                {0, 0, 0x5, 7, 8, 9, 1u, true}, // later zero results do not clear it
                {1, 0, 0x123456789abcdef0ull, 7, 8, 9, 0u, false},
                {0x80000000u, 0, 0x1ull, 7, 8, 9, 0u, false},
            };
            for (bool guest : {true, false})
                for (const Case &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    setChild(1, slot, 0x30, 0);
                    setChild(7, slot, -0x30, 1);
                    setChild(14, slot, 0, 2);
                    // a decoy in the neighbouring slot: only the slot of the listing may be used
                    put32(kChildTable + 0x100u * 1u + (slot ^ 8u), 0xdeadbeefu);
                    put32(kSelf + 0x40u, c.w40);
                    put32(kSelf + 0x4cu, c.w4c);
                    stubs().results[0] = {c.r0};
                    stubs().results[1] = {c.r1};
                    stubs().results[2] = {c.r2};
                    const uint64_t got = invoke<Fn>(env, guest, entry, gptr<void>(kSelf), c.arg);
                    GA2T_CHECK(got == c.expect);
                    const auto &seen = stubs().seen;
                    GA2T_CHECK(seen.size() == (c.called ? 3u : 0u));
                    if (c.called && seen.size() == 3u)
                    {
                        const uint64_t arg = c.w4c == 0u ? (c.arg & 0xffffffffff00ffffull) : c.arg;
                        GA2T_CHECK(seen[0].a0 == sx(kChild[1] + 0x30u) && seen[1].a0 == sx(kChild[7] - 0x30u) && seen[2].a0 == sx(kChild[14]));
                        for (const Seen &s : seen)
                        {
                            GA2T_CHECK(s.a1 == arg);
                            GA2T_CHECK(s.sp == kStack - 0x40u - kCalloutGap);
                            // sd s0..s5 at 0..0x28, sd ra at 0x30
                            GA2T_CHECK(s.frame[0] == pattern(16u) && s.frame[1] == pattern(17u) && s.frame[2] == pattern(18u) &&
                                       s.frame[3] == pattern(19u) && s.frame[4] == pattern(20u) && s.frame[5] == pattern(21u) &&
                                       s.frame[6] == kReturn);
                        }
                    }
                    GA2T_CHECK(env.preserved());
                    if (guest)
                        GA2T_CHECK(env.ctx.pc == kReturn);
                }
            return counters().failures - before;
        }
    }

    int runW118AnyChild()
    {
        const int before = counters().failures;
        anyChildCases<&Common_AnyChildSlot28_C00350>(kAddr_Common_AnyChildSlot28_C00350, 0x28u);
        anyChildCases<&Common_AnyChildSlot30_C00351>(kAddr_Common_AnyChildSlot30_C00351, 0x30u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW118AnyChild);

    namespace
    {
        constexpr uint32_t kObj = 0x00940000u, kTbl = 0x00941000u, kObj2 = 0x00942000u, kTbl2 = 0x00943000u;
        uint32_t g_out[4];
        uint64_t g_t[4]; // t0..t3 the first stub saw
        void fillRecord(unsigned stub, R5900Context *ctx)
        {
            if (stub != 0u)
                return;
            for (unsigned i = 0; i < 4u; ++i)
                g_t[i] = get(*ctx, 8u + i);
            const uint32_t at = static_cast<uint32_t>(get(*ctx, 11u)); // t3
            for (unsigned i = 0; i < 4u; ++i)
                put32(at + 4u * i, g_out[i]);
        }
    }

    // C05576: the record is [w0, w1, w2, w3]; cases are written from the listing's branch tree.
    int runW118QueryRecord()
    {
        const int before = counters().failures;
        struct Case
        {
            uint32_t w[4];
            uint64_t a1, a2, a3, t0, t1;
            uint64_t r1; // v0 of the second call
            uint64_t expect;
            bool second;
        };
        constexpr uint64_t kObj2Arg = kObj2; // a2 is the second object (whole register; upper bits ignored for the address)
        constexpr uint64_t kObj2Hi = 0x5500000000000000ull | kObj2;
        const Case cases[] = {
            // w0 == 0: nothing else
            {{0, 0, 0, 6}, 1, 2, 3, 4, 5, 0, 0, false},
            {{0, 7, 7, 0}, 1, 2, 3, 4, 5, 0, 0, false},
            // status >= 6 (signed): w0 returned, as the sign-extended word
            {{5, 0, 0, 6}, 1, 2, 3, 4, 5, 0, 5, false},
            {{0x80000001u, 0, 0, 0x7fffffffu}, 1, 2, 3, 4, 5, 0, 0xffffffff80000001ull, false},
            // status negative or in 1..5: falls to the mask test
            {{5, 0, 0, 0xfffffffeu}, 1, 2, 3, 4, 5, 0, 0, false},
            {{5, 0, 0, 5}, 1, 2, 3, 4, 5, 0, 0, false},
            {{5, 0, 0, 1}, 1, 2, 3, 4, 5, 0, 0, false},
            // (w1 & w2) >= 6 (signed 64-bit on sign-extended words)
            {{9, 7, 6, 2}, 1, 2, 3, 4, 5, 0, 9, false},
            {{9, 6, 7, 2}, 1, 2, 3, 4, 5, 0, 9, false},
            {{9, 5, 7, 2}, 1, 2, 3, 4, 5, 0, 0, false}, // and = 5 < 6, (w2 & 5) = 5, status != 0 -> 0
            {{9, 0xfffffff0u, 0xfffffff0u, 2}, 1, 2, 3, 4, 5, 0, 0, false}, // negative and
            {{9, 0x80000006u, 0x80000006u, 2}, 1, 2, 3, 4, 5, 0, 0, false}, // sign-extended: negative
            // (w2 & 5) == 4 -> 0, even with status 0
            {{9, 0, 4, 0}, 1, 2, 3, 4, 5, 0, 0, false},
            {{9, 0, 0xc, 0}, 1, 2, 3, 4, 5, 0, 0, false},
            // status 0, a1 >= 0: (sext32(t1 - w0) ^ a1) != 0 ? 1 : 6
            {{10, 0, 0, 0}, 5, 2, 3, 4, 15, 0, 10, false},
            {{10, 0, 0, 0}, 6, 2, 3, 4, 15, 0, 0, false},
            {{10, 0, 0, 0}, 0x100000005ull, 2, 3, 4, 15, 0, 0, false},       // upper bits of a1 matter
            {{10, 0, 0, 0}, 5, 2, 3, 4, 0x123400000000ull + 15, 0, 10, false}, // upper bits of t1 do not (subu)
            {{20, 0, 0, 0}, 5, 2, 3, 4, 15, 0, 0, false},                    // t1 - w0 = -5: sext differs from 5
            {{20, 0, 0, 0}, 0x7fffffffffffffffull, 2, 3, 4, 15, 0, 0, false},
            {{0x80000000u, 0, 0, 0}, 0, 2, 3, 4, 0, 0, 0, false}, // 0 - w0 = 0x80000000 (sext) ^ 0 != 0 -> status 1 -> 0
            {{7, 0, 0, 0}, 0, 2, 3, 4, 7, 0, 7, false},                      // diff 0 ^ 0 = 0 -> status 6
            // a1 == -2 (whole register): status 1 -> 0; low word -2 with zero upper half is >= 0
            {{10, 0, 0, 0}, 0xfffffffffffffffeull, 2, 3, 4, 15, 0, 0, false},
            {{10, 0, 0, 0}, 0xfffffffeull, 2, 3, 4, 0x100000000ull + 0xfffffffeull + 10u, 0, 0, false}, // diff = -2 (t1 - 10 low word) ^ a1: sext(-2) ^ 0xfffffffe != 0 -> 1 -> 0
            // other negative a1: slot 0x20 of the a2 object decides, its whole v0 compared signed with 6
            {{10, 0, 0, 0}, 0xffffffffffffffffull, kObj2Arg, 3, 4, 5, 6, 10, true},
            {{10, 0, 0, 0}, 0xffffffffffffffffull, kObj2Arg, 3, 4, 5, 5, 0, true},
            {{10, 0, 0, 0}, 0xffffffffffffffffull, kObj2Hi, 3, 4, 5, 0x100000000ull, 10, true},
            {{10, 0, 0, 0}, 0xffffffffffffffffull, kObj2Arg, 3, 4, 5, 0xffffffff00000007ull, 0, true},
            {{10, 0, 0, 0}, 0x8000000000000000ull, kObj2Arg, 3, 4, 5, 0x7fffffffffffffffull, 10, true},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                vtableSlot(kObj, kTbl, 0x18u, 0x40, stubAddress(0));
                put32(kObj + 4u, kTbl);
                // the first call's table: at +4 of the object
                vtableSlot(kObj2, kTbl2, 0x20u, -0x20, stubAddress(1));
                put32(kObj2 + 4u, kTbl2);
                put32(kObj, 0u);
                for (unsigned i = 0; i < 4u; ++i)
                    g_out[i] = c.w[i];
                stubs().effect = &fillRecord;
                stubs().results[0] = {0x1122334455667788ull};
                stubs().results[1] = {c.r1};
                const uint64_t got = invoke<&Common_QueryRecord_C05576>(env, guest, kAddr_Common_QueryRecord_C05576, gptr<void>(kObj), c.a1,
                                                                        c.a2, c.a3, c.t0, c.t1);
                GA2T_CHECK(got == c.expect);
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == (c.second ? 2u : 1u));
                if (!seen.empty())
                {
                    const Seen &s = seen[0];
                    GA2T_CHECK(s.stub == 0u);
                    GA2T_CHECK(s.a0 == sx(kObj + 0x40u) && s.a1 == c.a1 && s.a2 == 6u && s.a3 == c.a2);
                    GA2T_CHECK(g_t[0] == c.a3 && g_t[1] == c.t0 && g_t[2] == c.t1 && g_t[3] == kStack - 0x40u);
                    GA2T_CHECK(s.sp == kStack - 0x40u - kCalloutGap);
                    // sd s0..s3 at 0x10..0x28, sd ra at 0x30
                    GA2T_CHECK(s.frame[2] == pattern(16u) && s.frame[3] == pattern(17u) && s.frame[4] == pattern(18u) &&
                               s.frame[5] == pattern(19u) && s.frame[6] == kReturn);
                }
                if (c.second && seen.size() == 2u)
                {
                    const Seen &s = seen[1];
                    GA2T_CHECK(s.stub == 1u);
                    GA2T_CHECK(s.a0 == sx(kObj2 - 0x20u) && s.a1 == c.a1 && s.a2 == c.t0 && s.a3 == sx(c.w[0]));
                    GA2T_CHECK(s.sp == kStack - 0x40u - kCalloutGap);
                }
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
                stubs().effect = nullptr;
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW118QueryRecord);
}
GA2_END_DISC_NS
