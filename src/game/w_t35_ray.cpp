// Wave t35, game: ray against a plane-bounded triangle in the model collision (cluster C01789).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t35.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00167958, mugen-1 0x00172340, mugen-2 0x001693f8, eigou-1 0x00176010, eigou-2 0x00172e60; cluster C01789
// descriptive name: distance along a ray to a triangle given by an inverse basis. m holds the basis rows at +0x00, +0x10 and
// +0x20 (three floats each) and the origin at +0x30 (m arrives in a1, p in a2, d in a3; a0 is not read); p is the ray origin, d its direction; limit (f12) is the largest distance.
// With a = row 3 . d and b = row 3 . (p - origin) the ray is parallel when a lies within 1e-6 of zero; otherwise
// t = -b / a must exceed 1e-5 and not exceed limit + 1e-5, and the barycentric pair (u, v) of the point must be non-negative
// with u + v <= 1. Returns t, else -1.0. The double compares and the one double add are the soft-float natives (Libgcc_*);
// the three double constants are the rodata words -1e-6, +1e-6 and 1e-5 (kData_Double_2e01d0 / d8 / e0).
float Game_RayTriangleDistance_C01789(float limit, uint32_t /*unused: a0 is not read*/, gptr<void> m, gptr<float> p, gptr<float> d)
{
    auto mf = [&](uint32_t off) { return field<float>(m, off); };
    auto pf = [&](uint32_t i) { return at<float>(p.addr + 4u * i); };
    auto df = [&](uint32_t i) { return at<float>(d.addr + 4u * i); };
    float f10 = pf(0);
    float f3 = df(0);
    float f1 = mf(0x30);
    float f0 = mf(0x34);
    float f6 = pf(1);
    f10 = f10 - f1;
    float f13 = df(1);
    f6 = f6 - f0;
    f0 = mf(4);
    float f2 = mf(8);
    float f14 = mf(0x18);
    f1 = mf(0);
    float f16 = f2 * f3;
    float f8 = mf(0x10);
    const float f18 = f14 * f13;
    float f5 = mf(0x14);
    float f15 = f1 * f3;
    float f4 = mf(0x38);
    const float f17 = f8 * f13;
    float f12 = pf(2);
    f14 = f14 * f6;
    f13 = f5 * f13;
    float f11 = df(2);
    f12 = f12 - f4;
    f4 = mf(0x24);
    f8 = f8 * f6;
    float f9 = mf(0x28);
    f5 = f5 * f6;
    float f7 = mf(0x20);
    f2 = f2 * f10;
    f3 = f0 * f3;
    f1 = f1 * f10;
    f0 = f0 * f10;
    f6 = f9 * f11;
    f16 = f16 + f18;
    f9 = f9 * f12;
    f1 = f1 + f8;
    f0 = f0 + f5;
    f2 = f2 + f14;
    f5 = f7 * f11;
    f15 = f15 + f17;
    f11 = f4 * f11;
    f7 = f7 * f12;
    f4 = f4 * f12;
    f3 = f3 + f13;
    f16 = f16 + f6;
    f2 = f2 + f9;
    f1 = f1 + f7;
    f0 = f0 + f4;
    f15 = f15 + f5;
    f3 = f3 + f11;
    // the locals the original keeps on its stack: +0x18 b (f2), +0x10 (f1), +0x14 (f0), +0x20 (f15), +0x24 (f3), +0x28 a (f16)
    const float minusOne = -1.0f;
    const uint64_t dA = Libgcc_extendsfdf2(f16);
    if (!(Libgcc_cmpdf2(dA, at<uint64_t>(kData_Double_2e01d0)) < 0))
    {
        if (Libgcc_cmpdf2(dA, at<uint64_t>(kData_Double_2e01d8)) <= 0)
            return minusOne;
    }
    const float f20 = ::ga2::fdivS(-f2, f16);
    const uint64_t dT = Libgcc_extendsfdf2(f20);
    const uint64_t epsilon = at<uint64_t>(kData_Double_2e01e0);
    if (Libgcc_cmpdf2(dT, epsilon) <= 0)
        return minusOne;
    const uint64_t dLimit = Libgcc_extendsfdf2(limit);
    const uint64_t dLimitPlus = Libgcc_adddf3(dLimit, epsilon);
    if (Libgcc_cmpdf2(dT, dLimitPlus) > 0)
        return minusOne;
    const float u = f1 + f20 * f15;
    const float v = f0 + f20 * f3;
    if (u < 0.0f)
        return minusOne;
    if (v < 0.0f)
        return minusOne;
    if (1.0f < u + v)
        return minusOne;
    return f20;
}
GA2_END_DISC_NS
