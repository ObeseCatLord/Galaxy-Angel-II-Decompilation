// Wave t159, common: two functions of common/effectmodel.c (names from their assertion strings).
#include "ga2gen.h"

#include "common/w_t159_assert.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
    namespace vu0 = ::ga2::vu0;
    using vu0::Vec;
    using vu0::XYZW;
    using vu0::bc;
    using vu0::lqc2;
    using vu0::sqc2;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint64_t kLineUpdateFrame = 0x684u, kLineCalcKey = 0x20Eu;
#else
    constexpr uint64_t kLineUpdateFrame = 0x68Du, kLineCalcKey = 0x20Fu;
#endif

    // lhu, mtc1, cvt.s.w, div.s by 60.0: a key time in seconds.
    float seconds(uint32_t address)
    {
        return ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(::ga2::load<uint16_t>(address))), 60.0f);
    }
    float real(uint32_t address) { return ::ga2::load<float>(address); }
}

// orig zettai 0x125b30, mugen-1 0x125d00, mugen-2 0x125bb0, eigou-1 0x125d00, eigou-2 0x125d00; cluster C00647
// EffectModelClumpUpdateFrame: for the clump's root frame (+0xc) and each following sibling (+0x18): the world matrix (+0x70)
// is the local matrix (+0x30) applied to `parent`; the first child (+0x20) is handled by Common_ConcatNodeMatrices. Returns 1.
int32_t EffectModelClumpUpdateFrame(uint64_t clump, ::ga2::gptr<float> parent)
{
    ::ga2::GuestFrame guest(0x20u);
    const uint32_t s1 = parent.addr;
    if (clump == 0u)
        t159::assertionFailed(kData_Str_EffectAssert_t159, kData_Str_EffectFile_t159, kLineUpdateFrame,
                              kData_Str_EffectUpdateFrame_t159, kData_Str_EffectNotNull_t159,
                              kAddr_EffectModelClumpUpdateFrame + 0x44u);
    uint32_t node = ::ga2::load<uint32_t>(static_cast<uint32_t>(clump) + 0xCu);
    do
    {
        const uint32_t out = node + 0x70u;
        const uint32_t local = node + 0x30u;
        const Vec vf4 = lqc2(s1 + 0x00), vf5 = lqc2(s1 + 0x10), vf6 = lqc2(s1 + 0x20), vf7 = lqc2(s1 + 0x30);
        Vec acc = vu0::acc();
        Vec vf9 = vu0::reg(9);
        Vec vf8 = vu0::reg(8);
        for (uint32_t row = 0; row < 4u; ++row)
        {
            vf8 = lqc2(local + 0x10u * row);
            acc = vu0::mula<XYZW>(acc, vf4, bc<vu0::x>(vf8));
            acc = vu0::madda<XYZW>(acc, vf5, bc<vu0::y>(vf8));
            acc = vu0::madda<XYZW>(acc, vf6, bc<vu0::z>(vf8));
            vf9 = vu0::madd<XYZW>(vf9, acc, vf7, bc<vu0::w>(vf8));
            sqc2(out + 0x10u * row, vf9);
        }
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
        vu0::set(8, vf8);
        vu0::set(9, vf9);
        vu0::setAcc(acc);
        const uint32_t child = ::ga2::load<uint32_t>(node + 0x20u);
        if (child != 0u)
            Common_ConcatNodeMatrices(gptr<void>(child), gptr<float>(out));
        node = ::ga2::load<uint32_t>(node + 0x18u);
    } while (node != 0u);
    return 1;
}

// orig zettai 0x123be8, mugen-1 0x123e80, mugen-2 0x123c68, eigou-1 0x123e80, eigou-2 0x123e80; cluster C00637
// _CalcChannelKey of effectmodel.c: *out = the channel's value at time t (seconds). `chan` has the key count (u16 +2), `keys`
// are 16 byte records: u16 type (0 linear, 1 hermite, 2 step), u16 time in 1/60 s, value +4, tangents +8 and +0xc. A type above
// 2 on the interpolating path asserts and leaves *out zero.
void _CalcChannelKey_C00637(::ga2::gptr<float> out, ::ga2::gptr<void> chan, ::ga2::gptr<void> keys, float t)
{
    ::ga2::GuestFrame guest(0x20u);
    const uint32_t sp = guest.addr();
    const uint32_t result = out.addr, base = keys.addr;
    ::ga2::store<uint32_t>(result, 0u);
    int32_t index = 0; // t3
    if (::ga2::load<uint16_t>(chan.addr + 2u) != 1u)
    {
        if (!(t <= seconds(base + 2u)))
        {
            const int32_t n = ::ga2::load<uint16_t>(chan.addr + 2u);
            int32_t low = 0;
            int32_t high = n - 1;
            if (seconds(base + (static_cast<uint32_t>(n) << 4) - 0xEu) <= t)
                index = high;
            else
            {
                for (;;)
                {
                    const int32_t middle = (low + high) >> 1;
                    index = middle;
                    const float time = seconds(base + (static_cast<uint32_t>(middle) << 4) + 2u);
                    if (t < time)
                        high = middle - 1;
                    else if (time < t)
                        low = middle + 1;
                    else
                        break;
                    if (high < low)
                    {
                        index = low;
                        break;
                    }
                }
            }
        }
    }
    const uint32_t cur = base + (static_cast<uint32_t>(index) << 4);
    const float time = seconds(cur + 2u);
    if (index == 0 && t <= time)
    {
        ::ga2::store<float>(result, real(cur + 4u));
        return;
    }
    const int32_t n = ::ga2::load<uint16_t>(chan.addr + 2u);
    if (index == n - 1 && time <= t)
    {
        ::ga2::store<float>(result, real(cur + 4u));
        return;
    }
    if (index == 0)
    {
        ::ga2::store<float>(result, real(cur + 4u));
        return;
    }
    const uint32_t prev = cur - 0x10u;
    const uint32_t type = ::ga2::load<uint16_t>(cur);
    const float before = seconds(prev + 2u);
    const float fromStart = t - before;
    const float span = time - before;
    const float u = ::ga2::fdivS(fromStart, span);
    if (type == 1u)
    {
        float leave = real(prev + 0xCu);
        float arrive = real(cur + 8u);
        if (index - 1 > 0)
            leave = leave * ::ga2::fdivS(span, time - seconds(cur - 0x1Eu));
        if (index < n - 1)
            arrive = arrive * ::ga2::fdivS(span, seconds(cur + 0x12u) - before);
        const float u2 = u * u;
        const float u3 = u * u2;
        const float threeU2 = u2 * 3.0f;
        const float twoU2 = u2 + u2;
        const float twoU3 = u3 + u3;
        float h2 = u3 * -2.0f;
        const float u3minus2u2 = u3 - twoU2;
        const float h4 = u3 - u2;
        const float h1sub = twoU3 - threeU2;
        h2 = h2 + threeU2;
        const float h3 = u3minus2u2 + u;
        ::ga2::store<float>(sp + 0xCu, h4);
        const float term4 = h4 * arrive;
        const float h1 = h1sub + 1.0f;
        ::ga2::store<float>(sp + 4u, h2);
        ::ga2::store<float>(sp + 8u, h3);
        const float term3 = h3 * leave;
        ::ga2::store<float>(sp, h1);
        const float first = h1 * real(prev + 4u);
        const float second = h2 * real(cur + 4u);
        float sum = first + second;
        sum = sum + term3;
        sum = sum + term4;
        ::ga2::store<float>(result, sum);
        return;
    }
    if (type == 0u)
    {
        const float start = real(prev + 4u);
        float delta = real(cur + 4u) - start;
        delta = delta * u;
        ::ga2::store<float>(result, start + delta);
        return;
    }
    if (type == 2u)
    {
        ::ga2::store<float>(result, real(prev + 4u));
        return;
    }
    t159::assertionFailed(kData_Str_EffectAssert_t159, kData_Str_EffectFile_t159, kLineCalcKey, kData_Str_EffectCalcKey_t159,
                          kData_Str_EffectFalse_t159, kAddr__CalcChannelKey_C00637 + 0x30Cu);
}
GA2_END_DISC_NS
