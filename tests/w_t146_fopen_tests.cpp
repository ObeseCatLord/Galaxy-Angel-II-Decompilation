// t146: art-free tests of C05625 (Libc_fopen_r_C05625, src/lib/w_t146_fopen.cpp). Each case runs as a guest entry (call-in thunk, registers
// set) and as a C++ call on synthetic guest memory; the callees run for real (Libc_ParseStreamMode_C05698, Libc_ReserveStreamRecord_C05622,
// Libc_OpenReentrant_C05646 with its always failing open stub). The expected memory is produced by replaying those callees in the listing's
// order (registers set as the listing sets them) on a copy of the start state; the claimed / released record fields are also checked
// against the listing of C05622. The successful open is never reached (the open stub always fails). g_env.ctx is restored on every path.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t32.h"
#include "w_t127_support.h"
#include "w_t128_support.h"

#include <cstdint>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;
    using ::t127test::CtxScope;
    using ::t127test::Range;
    using ::t127test::grab;
    using ::t127test::restore;

    namespace
    {
        constexpr uint32_t kReent = 0x00d00000u, kList2 = 0x00d01000u, kRecs1 = 0x00d02000u, kRecs2 = 0x00d03000u, kPath = 0x00d04000u,
                           kMode = 0x00d04100u;
        constexpr uint32_t kRecSize = 0x58u;

        struct Case
        {
            const char *name;
            const char *mode;
            bool firstFull;  // all records of the first table in use: the second table is searched
            uint32_t freeAt; // index of the first free record of the table that has one
        };

        void putText(uint32_t at, const char *s)
        {
            uint32_t i = 0;
            for (; s[i]; ++i)
                *mem(at + i) = static_cast<uint8_t>(s[i]);
            *mem(at + i) = 0;
        }

        void seed(const Case &c)
        {
            for (uint32_t o = 0; o < 0x400u; o += 4u)
                put32(kReent + o, 0x77000000u + o);
            put32(kReent + 0x38u, 1u); // initialised: no __sinit
            put32(kReent + 0x1D8u + 0u, kList2);
            put32(kReent + 0x1D8u + 4u, 3u);
            put32(kReent + 0x1D8u + 8u, kRecs1);
            put32(kList2 + 0u, 0u);
            put32(kList2 + 4u, 3u);
            put32(kList2 + 8u, kRecs2);
            for (uint32_t t = 0; t < 2u; ++t)
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    const uint32_t rec = (t == 0 ? kRecs1 : kRecs2) + i * kRecSize;
                    for (uint32_t o = 0; o < kRecSize; o += 4u)
                        put32(rec + o, 0x55000000u + o + i);
                    const bool used = t == 0 ? (c.firstFull || i != c.freeAt) : i != c.freeAt;
                    put16(rec + 0xCu, used ? 1u : 0u);
                }
            putText(kPath, "cdrom0:\\GA2\\DATA.BIN");
            putText(kMode, c.mode);
            put32(kData_Word_4e6600, 0xabcdef01u);
        }

        std::vector<Range> ranges()
        {
            return {{kReent, 0x400u}, {kList2, 0x10u}, {kRecs1, 3u * kRecSize}, {kRecs2, 3u * kRecSize}, {kData_Word_4e6600, 4u}};
        }

        void setReg(R5900Context &ctx, unsigned reg, uint64_t v) { set(ctx, reg, v); }

        // the listing's call order on the real callees; returns the value the function returns and leaves the flags word in `flagsWord`
        uint32_t reference(R5900Context &ctx, uint32_t sp, uint32_t &flagsWord)
        {
            setReg(ctx, 4u, kReent);
            setReg(ctx, 5u, kMode);
            setReg(ctx, 6u, sp);
            const int32_t flags = Libc_ParseStreamMode_C05698(gptr<void>(kReent), gptr<const char>(kMode), gptr<uint32_t>(sp));
            flagsWord = get32(sp);
            if (flags == 0)
                return 0u;
            setReg(ctx, 4u, kReent);
            const uint32_t rec = Libc_ReserveStreamRecord_C05622(gptr<void>(kReent)).addr;
            if (rec == 0u)
                return 0u;
            const uint32_t reent = get32(rec + 0x54u);
            setReg(ctx, 4u, reent);
            setReg(ctx, 5u, kPath);
            setReg(ctx, 6u, get32(sp));
            setReg(ctx, 7u, 0x1B6u);
            const int32_t fd = Libc_OpenReentrant_C05646(gptr<void>(reent), gptr<const char>(kPath), static_cast<int32_t>(get32(sp)), 0x1B6);
            if (fd < 0)
            {
                put16(rec + 0xCu, 0u);
                return 0u;
            }
            return rec; // (UNVERIFIED path: never taken)
        }

        void runCase(const Case &c, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            seed(c);
            const std::vector<Range> rs = ranges();
            const std::vector<uint8_t> start = grab(rs);
            // the reference run, in a frame like the original's
            env.prepare();
            uint32_t wantFlags = 0u, wantReturn = 0u;
            {
                ::ga2::GuestFrame frame(0x30u);
                wantReturn = reference(env.ctx, frame.addr(), wantFlags);
            }
            const std::vector<uint8_t> want = grab(rs);
            restore(rs, start);
            env.prepare();
            const uint64_t got = invoke<&Libc_fopen_r_C05625>(env, guest, kAddr_Libc_fopen_r_C05625, gptr<void>(kReent), gptr<const char>(kPath),
                                                              gptr<const char>(kMode));
            const bool same = grab(rs) == want;
            if (!same)
                std::printf("t146 C05625 case '%s' (%s): memory differs from the callee-order reference\n", c.name, guest ? "guest" : "C++");
            GA2T_CHECK(same);
            GA2T_CHECK((got & 0xffffffffu) == wantReturn);
            // the open flags word the mode parse left in the frame
            GA2T_CHECK(get32(kStack - 0x30u) == wantFlags);
            // spills: s0 +0x10, s1 +0x18, s2 +0x20, ra +0x28
            GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == pattern(18) &&
                       get64(kStack - 8u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW146FopenR()
    {
        EnvGuard guard;
        const int before = counters().failures;
        const int checks0 = counters().checks;
        const std::vector<Case> cases = {
            {"read, first record free", "r", false, 0u},
            {"write, second record free", "w", false, 1u},
            {"append, last record free", "a", false, 2u},
            {"read update", "r+", false, 0u},
            {"binary read", "rb", false, 1u},
            {"write update binary", "w+b", false, 2u},
            {"append update", "a+", false, 0u},
            {"first table full: second table", "r", true, 1u},
            {"invalid mode letter x", "x", false, 0u},
            {"invalid mode letter z", "z", false, 0u},
            {"empty mode", "", false, 0u},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
                runCase(c, guest);
        return t127test::report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW146FopenR);
}
GA2_END_DISC_NS
