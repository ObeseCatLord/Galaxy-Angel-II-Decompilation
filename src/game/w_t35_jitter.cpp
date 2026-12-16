// Wave t35, game: random direction jitter vectors (clusters C01673 and C06811, the same routine for two layouts).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;

    using t35vu::normalise;
    using t35vu::squaredLength;

    // The common body. diffA / diffB are the two vector addresses (the first minus the second gives the axis), bias the value the
    // random draw is compared with after adding cache(), scale the float (times 1.5 or 0.5) that stretches the result.
    template <class CacheFn, class ScaleFn>
    void jitter(uint32_t out, uint32_t diffA, uint32_t diffB, int32_t bias, CacheFn cache, ScaleFn scaleOf)
    {
        // the first axis: vf4 = a - b (all four lanes), normalised into vf6 (stored at sp + 0)
        vu::Vec vf4 = vu::lqc2(diffA);
        vu::Vec vf5 = vu::lqc2(diffB);
        vu::Vec vf6 = vu::reg(6);
        vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
        vf5 = squaredLength(vf5, vf4);
        const vu::Vec axis = normalise(vf4, vf5, vf6);

        vu::Vec random;
        for (;;)
        {
            float v[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            for (int i = 0; i < 3; ++i)
            {
                const int32_t r = static_cast<int32_t>(Common_RandomNext31());
                v[i] = static_cast<float>(r % 100);
                const uint32_t bit = Common_RandomNext31();
                const float sign = (bit & 1u) != 0u ? floatFromBits(0x3F800000u) : floatFromBits(0xBF800000u);
                v[i] = v[i] * sign;
            }
            vf4 = _mm_set_ps(v[3], v[2], v[1], v[0]);
            vf5 = squaredLength(vf5, vf4);
            random = normalise(vf4, vf5, vf6);
            // dot product with the axis
            vf4 = random;
            vf5 = axis; // lqc2 $vf5, 0($sp)
            vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf5);
            vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
            vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
            ::ga2::setGpr128(25, vu::qmfc2(vf4)); // qmfc2.ni $t9, $vf4
            if (!(vu::lane<vu::x>(vf4) <= floatFromBits(0u)))
                break;
        }
        const int32_t draw = static_cast<int32_t>(Common_RandomNext31()) % 100;
        const int32_t threshold = static_cast<int32_t>(static_cast<uint32_t>(bias) + static_cast<uint32_t>(cache()));
        float scale = scaleOf();
        scale = scale * ((threshold < draw) ? floatFromBits(0x3FC00000u) : floatFromBits(0x3F000000u));
        // mfc1 $t9, $f0; qmtc2.ni $t9, $vf5; vmulx.xyzw $vf4, $vf4, $vf5x
        vf4 = random;
        vf5 = vu::qmtc2AfterMfc1(scale, 25);
        {
            const __m128i t9 = ::ga2::gpr128(25);
            const uint32_t bits = vu::bits(scale);
            ::ga2::setGpr128(25, _mm_unpacklo_epi64(_mm_cvtsi64_si128(static_cast<int64_t>(static_cast<int32_t>(bits))),
                                                  _mm_unpackhi_epi64(t9, t9)));
        }
        vf4 = vu::mul<vu::XYZW>(vf4, vf4, vu::bc<0>(vf5));
        ::ga2::vu0::sqc2(out, vf4);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0016ea28, eigou-1 0x00171860, eigou-2 0x0016f548; cluster C01673
// descriptive name: writes at out a random unit direction that points the same way as the (normalised) difference of the
// vectors at +0x190 of a and b (a positive dot product with it is drawn again until it holds), stretched by the float
// Game_GetFloatByState16C(b) times 1.5 when bias + Game_GetModelResourceCache_C01937(a) is below a draw modulo 100, else
// times 0.5. a0 is not used. The VU0 state (vf4 .. vf6, Q) and $t9 are left as the original leaves them.
void Game_RandomDirection_C01673(uint32_t unusedA0, gptr<void> out, gptr<void> a, gptr<void> b, int32_t bias)
{
    (void)unusedA0;
    jitter(out.addr, a.addr + 0x190u, b.addr + 0x190u, bias, [&]() { return Game_GetModelResourceCache_C01937(a); },
           [&]() { return Game_GetFloatByState16C(b); });
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001644b8, mugen-2 0x00165f58; cluster C06811
// descriptive name: the zettai / mugen-2 form of Game_RandomDirection_C01673: the axis points from the link target (+0x2fc) of
// the object to its own position (vectors at +0x180), the stretch is Game_GetFloatByRange168 of the link target and the
// threshold adds Game_C06847(obj). a0 is not used.
void Game_RandomDirection_C06811(uint32_t unusedA0, gptr<void> out, gptr<void> obj, int32_t bias)
{
    (void)unusedA0;
    jitter(out.addr, obj.addr + 0x180u, field<uint32_t>(obj, 0x2fc) + 0x180u, bias, [&]() { return Game_C06847(obj); },
           [&]() { return Game_GetFloatByRange168(gptr<void>(field<uint32_t>(obj, 0x2fc))); });
}
#endif
GA2_END_DISC_NS
