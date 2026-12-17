// Libc_strtoul / Libc_strtoul_r / Libc_strtol / Libc_strtol_r called from C++ (typed arguments) against the guest-entry
// run from the same state, and against the host's strtoul / strtol.
#include "w_t40_env.h"

#include "ga2/data_addr.h"

#include <bit>
#include <cerrno>
#include <cstdlib>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t40;

    namespace
    {
        constexpr uint32_t kReent = 0x00900000u, kReent2 = 0x00940000u;
        constexpr uint32_t kText = 0x00a10000u, kEnd = 0x00a10100u;
        constexpr uint32_t kArena = 0x2000000u;

        enum class Fn { Strtoul, StrtoulR, Strtol, StrtolR };

        struct Run
        {
            uint64_t result = 0;
            uint32_t end = 0;
            uint32_t errnoWord = 0;
            std::vector<uint8_t> arena;
        };

        bool sameState(const R5900Context &a, const R5900Context &b)
        {
            return std::memcmp(a.r, b.r, sizeof a.r) == 0 && a.pc == b.pc && a.branch_pc == b.branch_pc &&
                   a.in_delay_slot == b.in_delay_slot && a.hi == b.hi && a.lo == b.lo;
        }

        uint32_t entryOf(Fn fn)
        {
            switch (fn)
            {
            case Fn::Strtoul: return kAddr_Libc_strtoul;
            case Fn::StrtoulR: return kAddr_Libc_strtoul_r;
            case Fn::Strtol: return kAddr_Libc_strtol;
            default: return kAddr_Libc_strtol_r;
            }
        }
        // the JR that leaves the guest-entry run
        uint32_t jrSiteOf(Fn fn) { return fn == Fn::Strtoul || fn == Fn::StrtoulR ? kAddr_Libc_strtoul_r + 0x224u : kAddr_Libc_strtol_r + 0x230u; }
        bool isR(Fn fn) { return fn == Fn::StrtoulR || fn == Fn::StrtolR; }

        void seedCtype()
        {
            uint8_t *table = ::ga2test::mem(kData_CtypeTable - 1); // newlib's layout: entry c + 1 for character c
            table[0] = 0;
            for (int c = 0; c < 256; ++c)
            {
                uint8_t f = 0;
                if (c < 32 || c == 127)
                    f = 0x20;
                if (c >= 9 && c <= 13)
                    f = 0x28;
                if (c == ' ')
                    f = 0x88;
                if ((c >= 33 && c <= 47) || (c >= 58 && c <= 64) || (c >= 91 && c <= 96) || (c >= 123 && c <= 126))
                    f = 0x10;
                if (c >= '0' && c <= '9')
                    f = 0x04;
                if (c >= 'A' && c <= 'Z')
                    f = (c <= 'F') ? 0x41 : 0x01;
                if (c >= 'a' && c <= 'z')
                    f = (c <= 'f') ? 0x42 : 0x02;
                table[1 + c] = f;
            }
        }

        // The normalisation tables of Libgcc_udivdi3 / Libgcc_umoddi3 (the bit width of the index), which the guest-entry
        // run of those two reads from guest memory.
        void seedDivisionTables()
        {
            const uint32_t udiv = perDisc(0x4e6018u, 0x503be8u, 0x4e7cb8u, 0x512458u, 0x505078u);
            const uint32_t umod = perDisc(0x4e6118u, 0x503ce8u, 0x4e7db8u, 0x512558u, 0x505178u);
            for (uint32_t i = 0; i != 256u; ++i)
            {
                *::ga2test::mem(udiv + i) = static_cast<uint8_t>(std::bit_width(i));
                *::ga2test::mem(umod + i) = static_cast<uint8_t>(std::bit_width(i));
            }
        }

        struct Harness
        {
            GEnv f;
            std::vector<uint8_t> base;
            Harness()
            {
                seedCtype();
                seedDivisionTables();
                wr(kReent, 0u);
                wr(kReent2, 0u);
                wr(kData_ReentVar, kReent);
                base.assign(::ga2test::mem(0), ::ga2test::mem(0) + kArena);
            }
            void reset(const std::string &text)
            {
                std::memcpy(::ga2test::mem(0), base.data(), kArena);
                put(kText, text.c_str());
                wr(kEnd, 0xdeadbeefu);
                f.ctx->hi = 0x1122334455667788ull;
                f.ctx->lo = 0x8877665544332211ull;
            }
            Run grab(uint64_t result, uint32_t reent)
            {
                Run r;
                r.result = result;
                r.end = rd(kEnd);
                r.errnoWord = rd(reent);
                r.arena.assign(::ga2test::mem(0), ::ga2test::mem(0) + kArena);
                return r;
            }
            uint64_t call(Fn fn, uint32_t reent, uint32_t end, int64_t base)
            {
                const gptr<const char> text(kText);
                const gptr<gptr<const char>> endp(end);
                switch (fn)
                {
                case Fn::Strtoul: return Libc_strtoul(text, endp, base);
                case Fn::StrtoulR: return Libc_strtoul_r(gptr<int32_t>(reent), text, endp, base);
                case Fn::Strtol: return static_cast<uint64_t>(Libc_strtol(text, endp, base));
                default: return static_cast<uint64_t>(Libc_strtol_r(gptr<int32_t>(reent), text, endp, base));
                }
            }
            // from C++ (pc at no entry): the caller's registers, hi/lo, pc, branch_pc and sp must stay as they were
            Run native(Fn fn, const std::string &text, uint32_t reent, uint32_t end, int64_t base)
            {
                reset(text);
                f.enter(0u);
                const R5900Context before = *f.ctx;
                const uint64_t result = call(fn, reent, end, base);
                GA2T_CHECK(sameState(before, *f.ctx));
                return grab(result, reent);
            }
            // as the guest calls it: pc at the entry, arguments in a0..a3
            Run guest(Fn fn, const std::string &text, uint32_t reent, uint32_t end, int64_t base)
            {
                reset(text);
                f.enter(entryOf(fn));
                unsigned n = 4u;
                if (isR(fn))
                    f.set(n++, reent);
                f.set(n++, kText);
                f.set(n++, end);
                f.set(n++, static_cast<uint64_t>(base));
                const uint64_t result = call(fn, reent, end, base);
                GA2T_CHECK(f.returned(jrSiteOf(fn)));
                GA2T_CHECK(result == f.reg(2u));
                return grab(result, reent);
            }
        };

        void expectEqual(const Run &a, const Run &b)
        {
            GA2T_CHECK(a.result == b.result);
            GA2T_CHECK(a.end == b.end);
            GA2T_CHECK(a.errnoWord == b.errnoWord);
            GA2T_CHECK(a.arena == b.arena); // every guest-memory write, the dead stack included
        }
    }

    int runStrtoulTypedTests()
    {
        const int before = ::ga2test::counters().failures;
        Harness h;
        const char *texts[] = {"0",           "7",         "42",         "  42",        "\t\n 42x",    "+42",
                               "-42",         "  -7",      "-",          "+",           "",            "abc",
                               "0x1f",        "0X1F",      "  0xff zz",  "-0x10",       "0755",        "0789",
                               "08",          "12abc",     "zz",         "Zz9",         "0xg",         "0x",
                               "1010",        "2147483647", "2147483648", "4294967295", "4294967296",  "4294967297",
                               "9223372036854775807",      "9223372036854775808",     "9223372036854775809",
                               "18446744073709551615",     "18446744073709551616",    "-9223372036854775808",
                               "-9223372036854775809",     "-18446744073709551615",   "-18446744073709551616",
                               "99999999999999999999999",  "-99999999999999999999999", "0xffffffffffffffff",
                               "0x10000000000000000",      "1777777777777777777777",  "2000000000000000000000"};
        const int64_t bases[] = {0, 8, 10, 16, 2, 36};
        // "0x" with no hex digit after it: the program's newlib has consumed the 'x' and so reports no digits (end = start),
        // glibc stops after the '0'. The host comparison is skipped where they disagree; the guest comparison covers all.
        const auto hostAgrees = [](const std::string &t, int64_t base) {
            return !((t == "0x" || t == "0xg") && (base == 0 || base == 16));
        };

        for (Fn fn : {Fn::Strtoul, Fn::StrtoulR, Fn::Strtol, Fn::StrtolR})
        {
            const bool unsignedFn = fn == Fn::Strtoul || fn == Fn::StrtoulR;
            for (const char *t : texts)
            {
                const std::string text = t;
                for (int64_t base : bases)
                {
                    const uint32_t reent = isR(fn) && (base & 1) == 0 ? kReent2 : kReent;
                    const Run n = h.native(fn, text, reent, kEnd, base);
                    const Run g = h.guest(fn, text, reent, kEnd, base);
                    expectEqual(n, g);
                    if (!hostAgrees(text, base))
                        continue;
                    // independent oracle: the host's strtoul / strtol
                    errno = 0;
                    char *hostEnd = nullptr;
                    const uint64_t want = unsignedFn ? static_cast<uint64_t>(std::strtoul(t, &hostEnd, static_cast<int>(base)))
                                                     : static_cast<uint64_t>(std::strtol(t, &hostEnd, static_cast<int>(base)));
                    const bool erange = errno == ERANGE;
                    GA2T_CHECK(n.result == want);
                    GA2T_CHECK(n.end == kText + static_cast<uint32_t>(hostEnd - t));
                    GA2T_CHECK(n.errnoWord == (erange ? 34u : 0u));
                    if (isR(fn))
                        GA2T_CHECK(rd(reent == kReent ? kReent2 : kReent) == 0u); // errno goes to the given struct only
                }
            }

            // a null end pointer is skipped, as the original does
            {
                const Run n = h.native(fn, "123abc", kReent, 0u, 10);
                const Run g = h.guest(fn, "123abc", kReent, 0u, 10);
                expectEqual(n, g);
                GA2T_CHECK(n.result == 123u);
                GA2T_CHECK(n.end == 0xdeadbeefu);
            }

            // a native call leaves pc, branch_pc, sp, every register and hi/lo as a caller in the middle of a function had them
            {
                h.reset("  -0x2a;");
                h.f.enter(0x00123450u);
                h.f.ctx->branch_pc = 0x00123444u;
                h.f.ctx->in_delay_slot = false;
                h.f.set(29u, 0x001fe000u);
                for (unsigned r : {2u, 3u, 4u, 5u, 6u, 7u, 16u, 17u, 18u, 19u, 20u, 21u, 22u, 23u, 30u})
                    h.f.set(r, 0x5a5a000000000000ull + r);
                const R5900Context pre = *h.f.ctx;
                const uint64_t r = h.call(fn, kReent, kEnd, 16);
                GA2T_CHECK(r == (unsignedFn ? 0ull - 0x2aull : static_cast<uint64_t>(-0x2a)));
                GA2T_CHECK(sameState(pre, *h.f.ctx));
                GA2T_CHECK(h.f.ctx->pc == 0x00123450u && h.f.ctx->branch_pc == 0x00123444u && h.f.reg(29u) == 0x001fe000u);
                GA2T_CHECK(rd(kEnd) == kText + 7u);
            }
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runStrtoulTypedTests);
}
GA2_END_DISC_NS
