// Art-free test of __ieee754_atan2f (C05489, wave t107), compiled once per disc. The special cases are bit patterns derived from
// the listing (pi 0x40490fda, pi/2 0x3fc90fda, pi_lo 0x34222168; the quadrant bits m); the general cases use the callees (the
// program's atanf with its table seeded, fabsf) and host float arithmetic in the listing's order as the oracle.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n4_s.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        uint32_t bits107(float f) { return ::ga2::bitsOfFloat(f); }
        float flt107(uint32_t b) { return ::ga2::floatFromBits(b); }
    }

    int runW107Atan2f()
    {
        installArena();
        R5900Context *const oldCtx = ::ga2::g_env.ctx;
        installContext();
        const int before = counters().failures;
        // the program's atanf constants (fdlibm s_atanf.c) in the guest data
        static const float atanhi[4] = {4.6364760399e-01f, 7.8539812565e-01f, 9.8279368877e-01f, 1.5707962513e+00f};
        static const float atanlo[4] = {5.0121582440e-09f, 3.7748947079e-08f, 3.4473217170e-08f, 7.5497894159e-08f};
        static const float aT[11] = {3.3333334327e-01f, -2.0000000298e-01f, 1.4285714924e-01f, -1.1111110449e-01f, 9.0908870101e-02f, -7.6918758452e-02f,
                                     6.6610731184e-02f, -5.8335702866e-02f, 4.9768779427e-02f, -3.6531571299e-02f, 1.6285819933e-02f};
        std::memcpy(mem(kData_AtanTable), atanhi, 16);
        std::memcpy(mem(kData_AtanTable + 0x10), atanlo, 16);
        std::memcpy(mem(kData_AtanTable + 0x20), aT, 44);
        constexpr uint32_t kPi = 0x40490fdau, kHalfPi = 0x3fc90fdau, kNeg = 0x80000000u, kLo = 0x34222168u;
        auto at2 = [](uint32_t yb, uint32_t xb) { return bits107(Libc_ieee754_atan2f_C05489(flt107(yb), flt107(xb))); };

        // x == 1.0: atanf(y), whatever y is
        for (uint32_t yb : {0x3f000000u, 0xc0000000u, 0u, 0x80000000u, 0x00000001u, 0x7149f2c9u, 0x3f800000u, 0x42c80000u})
            GA2T_CHECK(at2(yb, 0x3f800000u) == bits107(Libc_atanf(flt107(yb))));
        // y zero or denormal (|y| bits <= 0x7fffff): +y and -y over x > 0 give y itself, x < 0 gives +-pi
        for (uint32_t yb : {0x00000000u, 0x00000001u, 0x007fffffu})
        {
            GA2T_CHECK(at2(yb, 0x40000000u) == yb);
            GA2T_CHECK(at2(yb | kNeg, 0x40000000u) == (yb | kNeg));
            GA2T_CHECK(at2(yb, 0xc0000000u) == kPi);
            GA2T_CHECK(at2(yb | kNeg, 0xc0000000u) == (kPi | kNeg));
            GA2T_CHECK(at2(yb, 0x00000000u) == yb); // the y test comes before the x test
            GA2T_CHECK(at2(yb | kNeg, 0x80000000u) == (kPi | kNeg));
        }
        // the smallest normal y is not "zero": x = 0 gives +-pi/2, the ratio is computed otherwise
        GA2T_CHECK(at2(0x00800000u, 0x00000000u) == kHalfPi);
        GA2T_CHECK(at2(0x80800000u, 0x00000000u) == (kHalfPi | kNeg));
        // x zero or denormal with y of any size: +-pi/2 by the sign of y
        for (uint32_t xb : {0x00000000u, 0x80000000u, 0x00000001u, 0x807fffffu})
        {
            GA2T_CHECK(at2(0x3f800000u, xb) == kHalfPi);
            GA2T_CHECK(at2(0xbf800000u, xb) == (kHalfPi | kNeg));
            GA2T_CHECK(at2(0x7e800000u, xb) == kHalfPi);
        }
        // exponent difference k >= 0x3d: exactly +-pi/2 for x > 0; pi - (pi/2 - pi_lo) / (pi/2 - pi_lo) - pi for x < 0
        const float halfLo = flt107(kHalfPi) - flt107(kLo);
        const uint32_t twoTo62 = 0x5e800000u, twoTo61 = 0x5e000000u, twoTo60 = 0x5d800000u;
        GA2T_CHECK(at2(twoTo62, 0x40000000u) == kHalfPi);              // k = 0x3d
        GA2T_CHECK(at2(twoTo62 | kNeg, 0x40000000u) == (kHalfPi | kNeg));
        GA2T_CHECK(at2(twoTo62, 0xc0000000u) == bits107(flt107(kPi) - halfLo));
        GA2T_CHECK(at2(twoTo62 | kNeg, 0xc0000000u) == bits107(halfLo - flt107(kPi)));
        // k = 0x3c: the quotient is computed
        {
            const float q = Libc_atanf(Libc_fabsf(flt107(twoTo61) / flt107(0x40000000u)));
            GA2T_CHECK(at2(twoTo61, 0x40000000u) == bits107(q));
            GA2T_CHECK(at2(twoTo61 | kNeg, 0x40000000u) == (bits107(q) ^ kNeg));
        }
        GA2T_CHECK(at2(twoTo60, 0x40000000u) == bits107(Libc_atanf(Libc_fabsf(flt107(twoTo60) / 2.0f))));
        // x < 0 and k < -0x3c: the arctangent is 0 (no division); k = -0x3c computes the quotient
        {
            const uint32_t tiny61 = 0x1f000000u /* 2^-65 */, tiny60 = 0x21800000u /* 2^-60 */;
            const float zero = 0.0f;
            GA2T_CHECK(at2(tiny61, 0xbf800000u) == bits107(flt107(kPi) - (zero - flt107(kLo))));        // k = -0x42: m = 2
            GA2T_CHECK(at2(tiny61 | kNeg, 0xbf800000u) == bits107((zero - flt107(kLo)) - flt107(kPi))); // m = 3
            // y = 2^-60, x = -1: exponent difference -60 = -0x3c, not below: computed
            const float z = Libc_atanf(Libc_fabsf(flt107(tiny60) / flt107(0xbf800000u)));
            GA2T_CHECK(at2(tiny60, 0xbf800000u) == bits107(flt107(kPi) - (z - flt107(kLo))));
            GA2T_CHECK(at2(tiny60 | kNeg, 0xbf800000u) == bits107((z - flt107(kLo)) - flt107(kPi)));
            // x > 0 with a tiny y: still computed (quotient 2^-73)
            const float t = Libc_atanf(Libc_fabsf(flt107(0x1b800000u) / 2.0f));
            GA2T_CHECK(at2(0x1b800000u, 0x40000000u) == bits107(t));
            GA2T_CHECK(at2(0x9b800000u, 0x40000000u) == (bits107(t) ^ kNeg));
        }
        // general quotients in the four quadrants
        const float ys[] = {1.0f, 0.5f, 3.25f, 100.0f, 1.0e-3f, 123456.0f};
        const float xs[] = {2.0f, 0.75f, 7.0f, 1.0e-2f, 5.0e5f, 1.25f};
        for (float ya : ys)
            for (float xa : xs)
            {
                const float z = Libc_atanf(Libc_fabsf(ya / xa));
                const float pi = flt107(kPi), lo = flt107(kLo);
                GA2T_CHECK(bits107(Libc_ieee754_atan2f_C05489(ya, xa)) == bits107(z));              // m = 0
                GA2T_CHECK(bits107(Libc_ieee754_atan2f_C05489(-ya, xa)) == (bits107(z) ^ kNeg));    // m = 1
                const float z2 = Libc_atanf(Libc_fabsf(ya / -xa));
                GA2T_CHECK(bits107(Libc_ieee754_atan2f_C05489(ya, -xa)) == bits107(pi - (z2 - lo))); // m = 2
                GA2T_CHECK(bits107(Libc_ieee754_atan2f_C05489(-ya, -xa)) == bits107((z2 - lo) - pi)); // m = 3
            }
        ::ga2::g_env.ctx = oldCtx;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW107Atan2f);
} // namespace tests
GA2_END_DISC_NS
