// Libc_strtod / Libc_strtod_r called from C++ (typed arguments) against the guest-entry run from the same state.
#include "w_strtod_env.h"

#include "ga2/data_addr.h"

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
        constexpr uint32_t kReent = 0x00900000u, kReent2 = 0x00940000u, kPool = 0x00910000u, kPool2 = 0x00950000u;
        constexpr uint32_t kText = 0x00a10000u, kEnd = 0x00a10100u;
        constexpr uint32_t kArena = 0x2000000u;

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

        struct Harness
        {
            GEnv f;
            std::vector<uint8_t> base;
            Harness()
            {
                strtodenv::seedTables();
                strtodenv::seedFreeLists(kReent, kPool);
                strtodenv::seedFreeLists(kReent2, kPool2);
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
            // Libc_strtod from C++ (pc at no entry): the caller's registers, pc, branch_pc, sp must stay as they were.
            Run native(const std::string &text, uint32_t end)
            {
                reset(text);
                f.enter(0u);
                const R5900Context before = *f.ctx;
                const uint64_t result = Libc_strtod(gptr<const char>(kText), gptr<uint32_t>(end));
                GA2T_CHECK(sameState(before, *f.ctx));
                return grab(result, kReent);
            }
            Run guest(const std::string &text, uint32_t end)
            {
                reset(text);
                f.enter(kAddr_Libc_strtod);
                f.set(4u, kText);
                f.set(5u, end);
                const uint64_t result = Libc_strtod(gptr<const char>(kText), gptr<uint32_t>(end));
                GA2T_CHECK(f.returned(kAddr_Libc_strtod_r + 0xf0cu));
                GA2T_CHECK(result == f.reg(2u));
                return grab(result, kReent);
            }
            Run nativeR(const std::string &text, uint32_t reent)
            {
                reset(text);
                f.enter(0u);
                const R5900Context before = *f.ctx;
                const uint64_t result =
                    Libc_strtod_r(gptr<void>(reent), gptr<const char>(kText), gptr<uint32_t>(kEnd));
                GA2T_CHECK(sameState(before, *f.ctx));
                return grab(result, reent);
            }
            Run guestR(const std::string &text, uint32_t reent)
            {
                reset(text);
                f.enter(kAddr_Libc_strtod_r);
                f.set(4u, reent);
                f.set(5u, kText);
                f.set(6u, kEnd);
                const uint64_t result =
                    Libc_strtod_r(gptr<void>(reent), gptr<const char>(kText), gptr<uint32_t>(kEnd));
                GA2T_CHECK(f.returned(kAddr_Libc_strtod_r + 0xf0cu));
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

    int runStrtodTypedTests()
    {
        const int before = ::ga2test::counters().failures;
        Harness h;
        const char *texts[] = {"1.5",       "-0.25",  "3e2",    "  42",      "abc",    "",       "1e999",
                               "-1e999",    "1e-400", "0.1",    "12abc",     "1.5e",   ".5",     "+7",
                               "-",         "0",      "00012",  "1e22",      "1e23",   "123456789.125",
                               "3.14159265358979323846",        "0.30000000000000004441",
                               "9007199254740993", "1.7976931348623157e308"};
        for (const char *t : texts)
        {
            const std::string text = t;
            const Run n = h.native(text, kEnd);
            const Run g = h.guest(text, kEnd);
            expectEqual(n, g);
            // independent oracle: the host's correctly rounded strtod
            errno = 0;
            char *hostEnd = nullptr;
            const double want = std::strtod(t, &hostEnd);
            const bool erange = errno == ERANGE;
            GA2T_CHECK(n.result == strtodenv::bits(want));
            GA2T_CHECK(n.end == kText + static_cast<uint32_t>(hostEnd - t));
            GA2T_CHECK(n.errnoWord == (erange ? 0x22u : 0u));
        }

        // a null end pointer is skipped, as the original does
        {
            const Run n = h.native("1.5", 0u);
            const Run g = h.guest("1.5", 0u);
            expectEqual(n, g);
            GA2T_CHECK(n.result == strtodenv::bits(1.5));
            GA2T_CHECK(n.end == 0xdeadbeefu);
        }

        // _strtod_r with an explicit reentrancy struct: errno goes to that struct only
        for (const char *t : {"42", "-0.25", "1e999", "1e-400", "2.718281828459045235360287"})
        {
            const std::string text = t;
            for (uint32_t reent : {kReent, kReent2})
            {
                const Run n = h.nativeR(text, reent);
                const Run g = h.guestR(text, reent);
                expectEqual(n, g);
                errno = 0;
                char *hostEnd = nullptr;
                const double want = std::strtod(t, &hostEnd);
                GA2T_CHECK(n.result == strtodenv::bits(want));
                GA2T_CHECK(n.end == kText + static_cast<uint32_t>(hostEnd - t));
                GA2T_CHECK(n.errnoWord == (errno == ERANGE ? 0x22u : 0u));
                const uint32_t other = reent == kReent ? kReent2 : kReent;
                GA2T_CHECK(rd(other) == 0u);
            }
        }

        // a native call leaves pc/branch_pc/sp where a caller in the middle of a function had them
        {
            h.reset("2.5");
            h.f.enter(0x00123450u);
            h.f.ctx->branch_pc = 0x00123444u;
            h.f.ctx->in_delay_slot = false;
            h.f.set(29u, 0x001fe000u);
            const R5900Context pre = *h.f.ctx;
            const uint64_t r = Libc_strtod(gptr<const char>(kText), gptr<uint32_t>(kEnd));
            GA2T_CHECK(r == strtodenv::bits(2.5));
            GA2T_CHECK(sameState(pre, *h.f.ctx));
            GA2T_CHECK(h.f.ctx->pc == 0x00123450u && h.f.ctx->branch_pc == 0x00123444u && h.f.reg(29u) == 0x001fe000u);
            GA2T_CHECK(rd(kEnd) == kText + 3u);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runStrtodTypedTests);
}
GA2_END_DISC_NS
