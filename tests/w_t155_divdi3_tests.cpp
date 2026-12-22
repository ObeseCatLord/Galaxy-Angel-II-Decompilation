// t155: art-free tests of C06053 (Libgcc_divdi3) and C06054 (Libgcc_moddi3). Non-zero divisors are compared with the C division of
// the host on a list of signed edges and pseudo-random values; the zero divisor is checked for the breakpoint and for the
// result of the divisor taken as 0xffffffff (computed from the unsigned natives, which model that path).
#include "ga2gen.h"

#include "w_t127_support.h"
#include "w_t128_support.h"

#include <cstdint>
#include <limits>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;

    int runW155Divdi3()
    {
        EnvGuard guard;
        const int before = counters().failures;
        constexpr int64_t kMin = std::numeric_limits<int64_t>::min(), kMax = std::numeric_limits<int64_t>::max();
        const int64_t edges[] = {0,          1,           -1,          2,          -2,         3,           7,           -7,
                                 10,         -10,         255,         256,        65535,      65536,       16777216,    0x7fffffffll,
                                 0x80000000ll, 0xffffffffll, 0x100000000ll, -0x80000000ll, -0x100000000ll, 0x123456789abcdefll,
                                 -0x123456789abcdefll, kMax, kMin, kMin + 1};
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return counters().failures - before;
        auto check = [&](int64_t n, int64_t d) {
            const int64_t q = (n == kMin && d == -1) ? kMin : n / d;
            const int64_t r = (n == kMin && d == -1) ? 0 : n % d;
            GA2T_CHECK(Libgcc_divdi3(n, d) == q);
            GA2T_CHECK(Libgcc_moddi3(n, d) == r);
        };
        for (int64_t n : edges)
            for (int64_t d : edges)
                if (d != 0)
                    check(n, d);
        Rng rng(155);
        for (int i = 0; i < 4000; ++i)
        {
            const int64_t n = static_cast<int64_t>((static_cast<uint64_t>(rng.next()) << 32u) | rng.next()) >> rng.below(64u);
            const int64_t d = static_cast<int64_t>((static_cast<uint64_t>(rng.next()) << 32u) | rng.next()) >> rng.below(64u);
            if (d != 0)
                check(n, d);
        }
        // guest entry: both arguments are whole registers
        env.prepare();
        GA2T_CHECK(invoke<&Libgcc_divdi3>(env, true, kAddr_Libgcc_divdi3, int64_t{-0x123456789all}, int64_t{1000}) ==
                   static_cast<uint64_t>(-0x123456789all / 1000));
        GA2T_CHECK(env.preserved() && entered(env, true));
        env.prepare();
        GA2T_CHECK(invoke<&Libgcc_moddi3>(env, true, kAddr_Libgcc_moddi3, int64_t{-0x123456789all}, int64_t{1000}) ==
                   static_cast<uint64_t>(-0x123456789all % 1000));
        GA2T_CHECK(env.preserved() && entered(env, true));
        // zero divisor: break, then the result of the code going on
        for (int64_t n : {int64_t{0}, int64_t{1234567}, int64_t{-1234567}, int64_t{0x123456789abcdefll}, kMin})
        {
            const uint64_t mag = n < 0 ? 0u - static_cast<uint64_t>(n) : static_cast<uint64_t>(n);
            const uint64_t q = Libgcc_udivdi3(mag, 0u);
            const uint64_t r = Libgcc_umoddi3(mag, 0u);
            env.prepare();
            env.ctx.cop0_cause = 0u;
            env.ctx.cop0_status = 0u;
            env.ctx.pc = 0x00400100u;
            GA2T_CHECK(static_cast<uint64_t>(Libgcc_divdi3(n, 0)) == (n < 0 ? 0u - q : q));
            GA2T_CHECK(((env.ctx.cop0_cause >> 2) & 0x1Fu) == 9u && env.ctx.cop0_epc == kAddr_Libgcc_divdi3 + 0x23Cu);
            env.prepare();
            env.ctx.cop0_cause = 0u;
            env.ctx.cop0_status = 0u;
            env.ctx.pc = 0x00400100u;
            GA2T_CHECK(static_cast<uint64_t>(Libgcc_moddi3(n, 0)) == (n < 0 ? 0u - r : r));
            GA2T_CHECK(((env.ctx.cop0_cause >> 2) & 0x1Fu) == 9u && env.ctx.cop0_epc == kAddr_Libgcc_moddi3 + 0x17Cu);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW155Divdi3);
}
GA2_END_DISC_NS
