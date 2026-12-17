// Three float tests of the game proper (wave t56): a VU0 distance comparison that sets a flag word, a span test of the zettai /
// mugen-2 form of a text object, and the blend value of a slot that depends on the game mode. Names are descriptive (no symbols);
// every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/data_addr_wave_t56.h"
#include "ga2/bits.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x001d09d8, eigou-1 0x001d8120, eigou-2 0x001d1570; cluster C03080
// descriptive name: self is a record with positions at +0 and +0x10, objects at +0x2c, +0x30, +0x34 and the flag word +0x54;
// a0 = self, a1 = a vector. The flag word is set to 1 when the object at +0x34 has a non-zero word +0x94, when the object at +0x2c is
// missing, has a zero word +0x3bc (+0x3ec on eigou-1) or a word +0x204 (+0x208 on eigou-1) not above 0, when the length of the
// vector a1 (VU0 vsqrt of x*x + y*y + z*z) is below the distance between the positions at +0x10 and +0, or when twice the float
// +0x34 of the object at +0x30 divided by 3.0 is below the float +0x24 of self. vf4, vf5, Q and $t9 are left as the original
// leaves them (the second root is also in $v0, not modelled: the function returns nothing).
void Game_SetFlag54IfOutOfReach_C03080(gptr<void> self, gptr<void> vec)
{
    namespace vu = ::ga2::vu0;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffAlive = 0x3EC, kOffHealth = 0x208;
#else
    constexpr uint32_t kOffAlive = 0x3BC, kOffHealth = 0x204;
#endif
    const gptr<void> watched(field<uint32_t>(self, 0x34));
    if (watched.addr != 0u && field<int32_t>(watched, 0x94) != 0)
        field<uint32_t>(self, 0x54) = 1u;
    const gptr<void> owner(field<uint32_t>(self, 0x2C));
    if (owner.addr == 0u || field<int32_t>(owner, kOffAlive) == 0 || !(field<int32_t>(owner, kOffHealth) > 0))
        field<uint32_t>(self, 0x54) = 1u;
    vu::Vec vf4 = vu::lqc2(vec.addr);
    vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf4);
    vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
    vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
    const float q1 = vu::sqrt(vu::lane<vu::x>(vf4));
    vu::setQ(q1);
    if (auto *ctx = ::ga2::g_env.ctx)
        ::ga2::abi::setScalarReg(ctx->r[25], static_cast<int64_t>(static_cast<int32_t>(vu::bits(q1))));
    const float f0 = q1;
    vf4 = vu::lqc2(self.addr + 0x10u);
    vu::Vec vf5 = vu::lqc2(self.addr);
    vf5 = vu::sub<vu::XYZ>(vf5, vf4, vf5);
    vf5 = vu::mul<vu::XYZ>(vf5, vf5, vf5);
    vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<1>(vf5));
    vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<2>(vf5));
    const float q2 = vu::sqrt(vu::lane<vu::x>(vf5));
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::setQ(q2);
    const float f1 = q2;
    if (f0 < f1)
        field<uint32_t>(self, 0x54) = 1u;
    const gptr<void> radiusObj(field<uint32_t>(self, 0x30));
    float half = ::ga2::fdivS(field<float>(radiusObj, 0x34), floatFromBits(0x40400000u)); // 3.0
    half = half + half;
    if (half < field<float>(self, 0x24))
        field<uint32_t>(self, 0x54) = 1u;
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00147648, mugen-2 0x00147ef0; cluster C06756
// descriptive name (the other discs' form is Game_IsSpanInRange_C01136): the word table behind the global kData_TblPtr_C06756 gives
// an object chosen by the words +0, +8, +0xc of self (+0 non-zero: word 2; else +8 and +0xc both zero: word 1, otherwise word 0);
// its width w = Axl_GetU16_56(object) as a float (unsigned conversion through srl/andi/or and a doubling when the 32 bit value is
// negative). Returns 1 when a < float(+0x5c) + w and not b <= float(+0x5c), else 0.
int32_t Game_IsSpanInRange_C06756(gptr<void> self, float a, float b)
{
    const auto entry = [](uint32_t k) { return field<uint32_t>(gptr<void>(at<uint32_t>(kData_TblPtr_C06756)), k * 4u); };
    uint32_t object;
    if (field<int32_t>(self, 0) != 0)
        object = entry(2);
    else if (field<int32_t>(self, 8) == 0 && field<int32_t>(self, 0xC) == 0)
        object = entry(1);
    else
        object = entry(0);
    const uint32_t r = Axl_GetU16_56(gptr<void>(object));
    float width;
    if (static_cast<int32_t>(r) < 0)
    {
        const uint32_t half = (r >> 1) | (r & 1u);
        width = static_cast<float>(static_cast<int32_t>(half));
        width = width + width;
    }
    else
    {
        width = static_cast<float>(static_cast<int32_t>(r));
    }
    const float base = field<float>(self, 0x5C);
    const float end = base + width;
    if (end <= a)
        return 0;
    if (b <= base)
        return 0;
    return 1;
}

// orig zettai 0x00164e88, mugen-2 0x00166928; cluster C06816
// descriptive name: self holds a blend float at +0x5f4 and other is a table object. When the float is 1.0 it is returned. Otherwise
// when the game holder's mode word +0x448 is not 2 or 5 the float is set to 1.0 and returned. Otherwise by
// Game_RangeBaseOfWord168(other): 1 returns 1.0 when the word +0x168 of other equals the holder word +0x544 (else the float), 10 returns
// 1.0 when Game_GetSlotResult(other) is non-zero (else the float), any other value returns the float.
float Game_BlendOfSlotMode_C06816(gptr<void> self, gptr<void> other)
{
    const float one = floatFromBits(0x3F800000u);
    const float blend = field<float>(self, 0x5F4);
    if (blend == one)
        return blend;
    const gptr<void> holder(at<uint32_t>(kData_GameHolder_t56));
    const int32_t mode = field<int32_t>(holder, 0x448);
    if (mode != 2 && mode != 5)
    {
        field<float>(self, 0x5F4) = one;
        return one;
    }
    const int32_t kind = Game_RangeBaseOfWord168(other);
    if (kind == 1)
    {
        const gptr<void> holder2(at<uint32_t>(kData_GameHolder_t56));
        if (field<int32_t>(other, 0x168) == field<int32_t>(holder2, 0x544))
            return one;
        return field<float>(self, 0x5F4);
    }
    if (kind == 10)
    {
        if (Game_GetSlotResult(other) == 0u)
            return field<float>(self, 0x5F4);
        return one;
    }
    return field<float>(self, 0x5F4);
}
#endif
GA2_END_DISC_NS
