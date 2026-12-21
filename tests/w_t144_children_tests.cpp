// t144: art-free tests of C00348 and C00352 (src/common/w_t144_children.cpp), the child-slot loops with vtable slots 0x18 and 0x38.
// Indirect calls go to stubs in the test function table (tests/w_t115_support.h); every case runs as a guest entry through the call-in
// thunk and as a C++ call. Expected values are written out from the instruction listings.
#include "ga2gen.h"

#include "w_t127_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t127test;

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

        struct Case
        {
            uint32_t w40, w4c;
            uint64_t arg;
            uint64_t r0, r1, r2;
            uint32_t expect;
            bool called;
        };
        const Case kCases[] = {
            {0, 0, 0x123456789abcdef0ull, 0, 0, 0, 0u, true},
            {0, 1, 0x123456789abcdef0ull, 0, 0, 0, 0u, true},
            {0, 0, 0xffffffffffffffffull, 0, 0x100000000ull, 0, 1u, true}, // v0 tested as a whole register
            {0, 5, 0x00ff0000ull, 0x8000000000000000ull, 0, 0, 1u, true},
            {0, 0, 0x00ff0000ull, 0, 0, 1, 1u, true},
            {0, 0, 0x5, 7, 8, 9, 1u, true}, // later zero results do not clear it
            {1, 0, 0x123456789abcdef0ull, 7, 8, 9, 0u, false},
            {0x80000000u, 0, 0x1ull, 7, 8, 9, 0u, false},
        };

        template <auto Fn>
        int run(uint32_t entry, uint32_t slot, uint32_t decoySlot)
        {
            const int before = ::ga2test::counters().failures;
            for (bool guest : {true, false})
                for (const Case &c : kCases)
                {
                    CtxScope scope;
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return ::ga2test::counters().failures - before;
                    env.prepare();
                    setChild(1, slot, 0x30, 0);
                    setChild(7, slot, -0x30, 1);
                    setChild(14, slot, 0, 2);
                    put32(kChildTable + 0x100u * 1u + decoySlot + 4u, 0xdeadbeefu); // decoy: only the chosen slot may be used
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
                            // the original's 0x40 byte frame: s0-s5 then ra at +0x30
                            GA2T_CHECK(s.frame[0] == pattern(16) && s.frame[1] == pattern(17) && s.frame[2] == pattern(18) &&
                                       s.frame[3] == pattern(19) && s.frame[4] == pattern(20) && s.frame[5] == pattern(21) && s.frame[6] == kReturn);
                            GA2T_CHECK(s.sp == kStack - 0x40u - kCalloutGap);
                        }
                    }
                    GA2T_CHECK(env.preserved());
                    if (guest)
                        GA2T_CHECK(env.ctx.pc == kReturn);
                }
            return ::ga2test::counters().failures - before;
        }
    }

    int runW144AnyChildSlot18()
    {
        return run<&Common_AnyChildSlot18_C00348>(kAddr_Common_AnyChildSlot18_C00348, 0x18u, 0x20u);
    }
    GA2T_REGISTER(runW144AnyChildSlot18);

    int runW144AnyChildSlot38()
    {
        return run<&Common_AnyChildSlot38_C00352>(kAddr_Common_AnyChildSlot38_C00352, 0x38u, 0x18u);
    }
    GA2T_REGISTER(runW144AnyChildSlot38);
}
GA2_END_DISC_NS
