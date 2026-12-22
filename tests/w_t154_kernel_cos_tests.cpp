// t154: __kernel_cos (C05494) against the fdlibm formula evaluated with the program's own soft double routines; the
// coefficients of fdlibm k_cos.c are written at the disc's addresses.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t154.h"
#include "w_t115_support.h"

#include <cmath>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests
{
    using namespace ::t115test;

    int runW154KernelCos()
    {
        const int before = counters().failures;
        R5900Context *const oldCtx = ::ga2::g_env.ctx;
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (env.ok)
            {
                // C1 .. C6 of k_cos.c
                const uint64_t c[6] = {0x3FA555555555554Cull, 0xBF56C16C16C15177ull, 0x3EFA01A019CB1590ull,
                                       0xBE927E4F809C52ADull, 0x3E21EE9EBDB4B1C4ull, 0xBDA8FAE9BE8838D4ull};
                const uint32_t at[6] = {kData_Dbl_KernelCos_C1_t154, kData_Dbl_KernelCos_C2_t154, kData_Dbl_KernelCos_C3_t154,
                                        kData_Dbl_KernelCos_C4_t154, kData_Dbl_KernelCos_C5_t154, kData_Dbl_KernelCos_C6_t154};
                for (unsigned i = 0; i < 6u; ++i)
                    ::ga2::store<uint64_t>(at[i], c[i]);
                const uint64_t inputs[] = {0u,
                                           0x8000000000000000ull,
                                           0x3E3FFFFFFFFFFFFFull, // last tiny high word
                                           0x3E40000000000000ull,
                                           0xBE40000000000000ull,
                                           0x3FD3333200000000ull, // last value of the first formula
                                           0x3FD3333300000000ull,
                                           0xBFD8000000000000ull,
                                           0x3FE9000000000000ull, // qx = |x| / 4
                                           0x3FE9000100000000ull, // qx = 0.28125
                                           0xBFE921FB54442D18ull,
                                           0x3FE0C152382D7365ull};
                const uint64_t tails[] = {0u, 0x3C91A62633145C07ull, 0xBC80000000000000ull};
                const uint64_t one = 0x3FF0000000000000ull, half = 0x3FE0000000000000ull;
                for (const bool guest : {true, false})
                    for (const uint64_t x : inputs)
                        for (const uint64_t y : tails)
                        {
                            env.prepare();
                            const uint64_t got = invoke<&Libc_kernel_cos>(env, guest, kAddr_Libc_kernel_cos, uint64_t{x}, uint64_t{y});
                            const uint32_t ix = static_cast<uint32_t>(x >> 32) & 0x7FFFFFFFu;
                            uint64_t expect = one;
                            if (ix >= 0x3E400000u)
                            {
                                const uint64_t z = Libgcc_muldf3(x, x);
                                uint64_t poly = c[5];
                                for (int i = 4; i >= 0; --i)
                                    poly = Libgcc_adddf3(Libgcc_muldf3(z, poly), c[i]);
                                const uint64_t r = Libgcc_muldf3(z, poly);
                                const uint64_t tail = Libgcc_subdf3(Libgcc_muldf3(z, r), Libgcc_muldf3(x, y));
                                const uint64_t hz = Libgcc_muldf3(z, half);
                                if (ix < 0x3FD33333u)
                                    expect = Libgcc_subdf3(one, Libgcc_subdf3(hz, tail));
                                else
                                {
                                    const uint64_t qx = ix > 0x3FE90000u ? 0x3FD2000000000000ull
                                                                         : static_cast<uint64_t>(ix - 0x00200000u) << 32;
                                    expect = Libgcc_subdf3(Libgcc_subdf3(one, qx), Libgcc_subdf3(Libgcc_subdf3(hz, qx), tail));
                                }
                            }
                            GA2T_CHECK(got == expect);
                            GA2T_CHECK(env.preserved());
                            // and it is a cosine
                            double value, angle, delta;
                            std::memcpy(&value, &got, 8);
                            std::memcpy(&angle, &x, 8);
                            std::memcpy(&delta, &y, 8);
                            GA2T_CHECK(std::fabs(value - std::cos(angle + delta)) < 1e-12);
                        }
            }
        }
        ::ga2::g_env.ctx = oldCtx;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW154KernelCos);
}
#endif
GA2_END_DISC_NS
