// Art-free tests of the wave t153 acosf (C05488). The reference is a register-by-register transcription of the listing with the
// runtime's FPU macros; results are compared bit for bit.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "test_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        float w153(uint32_t bits) { return ::ga2::floatFromBits(bits); }

        float referenceAcosf153(float x)
        {
            const uint32_t a0 = ::ga2::bitsOfFloat(x);
            const int32_t v1 = static_cast<int32_t>(a0 & 0x7fffffffu);
            float f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10, f11 = x, f13, f20, f21, f22;
            if (v1 == 0x3f800000)
                return static_cast<int32_t>(a0) > 0 ? 0.0f : w153(0x40490fdau);
            if (0x3f800000 < v1)
            {
                f0 = f11 - f11;
                return ::ga2::fdivS(f0, f0);
            }
            if (!(0x3effffff < v1))
            {
                f0 = w153(0x3fc90fdau);
                if (!(0x23000000 < v1))
                    return f0;
                f21 = f11 * f11;
                f1 = f21 * w153(0x3811ef08u);
                f2 = f21 * w153(0x3d9dc62du);
                f1 = f1 + w153(0x3a4f7f04u);
                f2 = f2 + w153(0xbf303360u);
                f1 = f21 * f1;
                f2 = f21 * f2;
                f1 = f1 + w153(0xbd241146u);
                f2 = f2 + w153(0x4001572cu);
                f1 = f21 * f1;
                f2 = f21 * f2;
                f1 = f1 + w153(0x3e4e0aa8u);
                f2 = f2 + w153(0xc019d138u);
                f1 = f21 * f1;
                f2 = f21 * f2;
                f1 = f1 + w153(0xbea6b08fu);
                f22 = f2 + 1.0f;
                f1 = f21 * f1;
                f1 = f1 + w153(0x3e2aaaaau);
                f20 = f21 * f1;
                f1 = f11 * ::ga2::fdivS(f20, f22);
                f0 = w153(0x33a22168u) - f1;
                f0 = f11 - f0;
                return w153(0x3fc90fdau) - f0;
            }
            if (static_cast<int32_t>(a0) < 0)
            {
                f10 = 1.0f;
                f3 = 0.5f;
                f2 = f11 + f10;
                f21 = f2 * f3;
                f0 = f21 * w153(0x3811ef08u);
                f1 = f21 * w153(0x3d9dc62du);
                f0 = f0 + w153(0x3a4f7f04u);
                f1 = f1 + w153(0xbf303360u);
                f0 = f21 * f0;
                f1 = f21 * f1;
                f0 = f0 + w153(0xbd241146u);
                f1 = f1 + w153(0x4001572cu);
                f0 = f21 * f0;
                f1 = f21 * f1;
                f0 = f0 + w153(0x3e4e0aa8u);
                f1 = f1 + w153(0xc019d138u);
                f0 = f21 * f0;
                f1 = f21 * f1;
                f0 = f0 + w153(0xbea6b08fu);
                f22 = f1 + f10;
                f0 = f21 * f0;
                f0 = f0 + w153(0x3e2aaaaau);
                f20 = f21 * f0;
                f13 = Libc_sqrtf(f21);
                f0 = ::ga2::fdivS(f20, f22) * f13;
                f0 = f0 - w153(0x33a22168u);
                f0 = f13 + f0;
                f0 = f0 + f0;
                return w153(0x40490fdau) - f0;
            }
            f20 = 1.0f;
            f0 = f20 - f11;
            f21 = f0 * 0.5f;
            f11 = Libc_sqrtf(f21);
            f13 = f11;
            f11 = w153(::ga2::bitsOfFloat(f11) & 0xfffff000u);
            f3 = f11 * f11;
            f0 = f21 * w153(0x3811ef08u);
            f5 = w153(0x3a4f7f04u);
            f9 = w153(0xbd241146u);
            f1 = f21 * w153(0x3d9dc62du);
            f4 = w153(0xbf303360u);
            f8 = w153(0x3e4e0aa8u);
            f7 = w153(0x4001572cu);
            f3 = f21 - f3;
            f10 = w153(0xbea6b08fu);
            f2 = f13 + f11;
            f0 = f0 + f5;
            f5 = w153(0x3e2aaaaau);
            f1 = f1 + f4;
            f6 = w153(0xc019d138u);
            f3 = ::ga2::fdivS(f3, f2);
            f0 = f21 * f0;
            f1 = f21 * f1;
            f0 = f0 + f9;
            f1 = f1 + f7;
            f0 = f21 * f0;
            f1 = f21 * f1;
            f0 = f0 + f8;
            f1 = f1 + f6;
            f0 = f21 * f0;
            f1 = f21 * f1;
            f0 = f0 + f10;
            f22 = f1 + f20;
            f0 = f21 * f0;
            f0 = f0 + f5;
            f20 = f21 * f0;
            f0 = ::ga2::fdivS(f20, f22) * f13;
            f0 = f0 + f3;
            f0 = f11 + f0;
            return f0 + f0;
        }
    }

    int runW153Acosf()
    {
        const int before = counters().failures;
        const uint32_t edges[] = {0x3f800000u, 0x3f800001u, 0x3f7fffffu, 0x3f000000u, 0x3effffffu, 0x3f000001u, 0x23000000u, 0x23000001u,
                                  0x22ffffffu, 0x00000000u, 0x00000001u, 0x3e800000u, 0x3f400000u, 0x40000000u, 0x7f7fffffu, 0x7f800000u,
                                  0x7fc00000u, 0x7fffffffu};
        auto one = [](uint32_t bits) {
            const float x = w153(bits);
            GA2T_CHECK(::ga2::bitsOfFloat(Libc_ieee754_acosf_C05488(x)) == ::ga2::bitsOfFloat(referenceAcosf153(x)));
        };
        for (uint32_t bits : edges)
        {
            one(bits);
            one(bits | 0x80000000u);
        }
        Rng rng(153);
        for (int i = 0; i < 20000; ++i)
        {
            const uint32_t r = rng.next();
            one(r);
            one((r & 0x807fffffu) | (0x3f000000u)); // [0.5, 1) both signs
            one((r & 0x807fffffu) | (0x3e000000u)); // small range
        }
        // fixed points of the function
        GA2T_CHECK(::ga2::bitsOfFloat(Libc_ieee754_acosf_C05488(1.0f)) == 0u);
        GA2T_CHECK(::ga2::bitsOfFloat(Libc_ieee754_acosf_C05488(-1.0f)) == 0x40490fdau);
        GA2T_CHECK(::ga2::bitsOfFloat(Libc_ieee754_acosf_C05488(0.0f)) == 0x3fc90fdau);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW153Acosf);
}
GA2_END_DISC_NS
