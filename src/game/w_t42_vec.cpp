// Wave t42, game: routines with floats, the Cg object natives, axis-scale setup and VU0 interpolation.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t42.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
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

    uint64_t signExtend(int32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(value)); }
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001467f8; cluster C01134
// Drives a Cg object (manager at +4, object at +0x18) from the frame counter at +0x44 (-1 = none) relative to the start frame
// +0x4c: inside the first 7 frames the float pair (0, 40 * frames) is set (and the object started when it was hidden), outside
// it the object is hidden; then the pair (0, 40 * (+0x48 - +0x4c)) goes to the object at +0x1c and the objects at +0x3c / +0x40
// are shown depending on +0x4c and +0x50. Returns the result of the last Cg_SetVisible.
uint32_t Game_UpdateCgFadeState_C01134(gptr<void> self)
{
    const float forty = floatFromBits(0x42200000u);
    auto manager = [&]() { return gptr<void>(field<uint32_t>(self, 4u)); };
    auto object = [&](uint32_t offset) { return gptr<void>(field<uint32_t>(self, offset)); };
    auto frames = [&]() { return field<uint32_t>(self, 0x44u) - field<uint32_t>(self, 0x4cu); };
    if (field<int32_t>(self, 0x44u) == -1)
    {
        if (Cg_TestVisible(manager(), object(0x18u)) != 0u)
            Cg_SetVisible(manager(), object(0x18u), 0);
    }
    else if (Cg_TestVisible(manager(), object(0x18u)) == 0u)
    {
        const uint32_t d = frames();
        if (d < 7u)
        {
            Cg_SetFloatPair(0.0f, static_cast<float>(static_cast<int32_t>(d)) * forty, manager(), object(0x18u));
            Cg_Start(0.0f, manager(), object(0x18u), 1);
        }
    }
    else
    {
        const uint32_t d = frames();
        if (d < 7u)
            Cg_SetFloatPair(0.0f, static_cast<float>(static_cast<int32_t>(d)) * forty, manager(), object(0x18u));
        else
            Cg_SetVisible(manager(), object(0x18u), 0);
    }
    const int32_t span = static_cast<int32_t>(field<uint32_t>(self, 0x48u) - field<uint32_t>(self, 0x4cu));
    Cg_SetFloatPair(0.0f, static_cast<float>(span) * forty, manager(), object(0x1cu));
    Cg_SetVisible(manager(), object(0x3cu), field<int32_t>(self, 0x4cu) > 0 ? 1 : 0);
    const int32_t limit = static_cast<int32_t>(field<uint32_t>(self, 0x50u) - 7u);
    return Cg_SetVisible(manager(), object(0x40u), field<int32_t>(self, 0x4cu) < limit ? 1 : 0);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0014e6c8, eigou-2 0x0014f2e0; cluster C07287
// With the slot k = word +0x19c: n = word (+0xf0 + 4k) - 1, m = word (+0x108 + 4k), j = word (+0x120 + 4k). Calls
// Common_ReplaceReference_C00617(word +0x48, word +0x58, word at +0x2e0 + 4 (2n + m)), gathers two six word rows (from
// +0x490 + 144 m + 24 j + 288 n and +0x4c0 + 144 m + 288 n) and passes them to Game_SetupAxisScales for the object at +0xe68.
// When the word (+0x78 + 4n) is not 0 it is stored at +4 of the object at +0xe6c and the quadword at +0x90 + 16 n is copied
// to +0x20 of that object.
void Game_LoadAxisScalesForSlot_C07287(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60);
    const gptr<int32_t> rowA = frame.ptr<int32_t>(0);
    const gptr<int32_t> rowB = frame.ptr<int32_t>(0x20);
    const uint32_t s2 = self.addr + 8u;
    const uint32_t slot = field<uint32_t>(self, 0x19cu) << 2;
    const int32_t arg0 = field<int32_t>(self, 0x48u);
    const int32_t arg1 = field<int32_t>(self, 0x58u);
    const uint32_t first = field<uint32_t>(gptr<void>(self.addr + slot), 0xf0u);
    const uint32_t m = field<uint32_t>(gptr<void>(s2 + slot), 0x100u);
    const uint32_t n = first - 1u;
    const int32_t value = field<int32_t>(gptr<void>(self.addr + (((n << 1) + m) << 2)), 0x2e0u);
    Common_ReplaceReference_C00617(signExtend(arg0), signExtend(arg1), signExtend(value));
    const uint32_t slot2 = field<uint32_t>(self, 0x19cu) << 2;
    const uint32_t a0 = field<uint32_t>(gptr<void>(s2 + slot2), 0x100u);
    const uint32_t a1 = field<uint32_t>(gptr<void>(self.addr + slot2), 0x120u);
    const uint32_t base = self.addr + a0 * 144u;
    uint32_t srcA = base + (n << 8) + 0x490u + a1 * 24u + (n << 5);
    uint32_t srcB = base + (n << 5) + 0x4c0u + (n << 8);
    for (uint32_t i = 0; i < 6u; ++i)
    {
        rowA[i] = field<int32_t>(gptr<void>(srcA), 0u);
        srcA += 4u;
        rowB[i] = field<int32_t>(gptr<void>(srcB), 0u);
        srcB += 4u;
    }
    Game_SetupAxisScales(gptr<void>(field<uint32_t>(self, 0xe68u)), rowA, rowB);
    const uint32_t entry = field<uint32_t>(gptr<void>(s2 + (n << 2)), 0x70u);
    if (entry != 0u)
    {
        const uint32_t target = field<uint32_t>(self, 0xe6cu);
        field<uint32_t>(gptr<void>(target), 4u) = entry;
        const __m128i quad = ::ga2::load128(self.addr + (n << 4) + 0x90u);
        ::ga2::setGpr128(25u, quad); // lq $t9
        ::ga2::store128(target + 0x20u, quad);
    }
}
#endif

// orig zettai 0x00178f70, mugen-1 0x00183c68, mugen-2 0x0017aa10, eigou-1 0x00187b88, eigou-2 0x00184788; cluster C02035
// Picks the row (word +0x4c modulo 5) of a table of five rows of four floats and stores at +0xd0 .. +0xd8 the row's
// floats plus a random offset of +-half the scale (scale = a float constant, random / 0x4effffff * scale - scale * 0.5), and at
// +0xf4 a random value in [0.5, 1.5). Returns the last random number.
uint32_t Game_RandomizeFloatRow_C02035(gptr<void> self)
{
    const float divisor = floatFromBits(0x4effffffu);
    const float half = floatFromBits(0x3f000000u);
    const uint32_t row = kData_Table_RandomRows_C02035 + (field<uint32_t>(self, 0x4cu) % 5u) * 16u;
    for (uint32_t i = 0; i < 3u; ++i)
    {
        const uint32_t random = Axl_NextRandomFromGlobalState();
        const float scale = ::ga2::at<float>(kData_Float_RandomScale_C02035);
        float value = ::ga2::at<float>(row + i * 4u);
        const float offset = scale * half;
        float spread = ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(random)), divisor);
        spread = spread * scale;
        value = value + spread;
        value = value - offset;
        field<float>(self, 0xd0u + i * 4u) = value;
    }
    const uint32_t random = Axl_NextRandomFromGlobalState();
    float last = ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(random)), divisor);
    last = last + half;
    field<float>(self, 0xf4u) = last;
    return random;
}

// orig zettai 0x001efb40, mugen-1 0x00208f68, mugen-2 0x001f15f8, eigou-1 0x00215590, eigou-2 0x00209cc8; cluster C03854
// Stores vf0 at +0x50 and clears the word at +0x60 (the vector's +0x10), then stores there the first of the bits 0..3 for which
// Game_GetBitOfWord7C is set; clamps x (+0x50) to [-26, 25.9] and z (+0x58) to [-10, 9.9]; y (+0x54) = 20 * -(the word +0x60);
// copies a global word to +0x88 and returns it.
uint32_t Game_ResetVecAndFindBit_C03854(gptr<void> self)
{
    const gptr<void> vec(self.addr + 0x50u);
    vu::sqc2(vec.addr, vu::reg(0));
    field<uint32_t>(vec, 0x10u) = 0u;
    for (uint32_t bit = 0; bit < 4u; ++bit)
    {
        if (Game_GetBitOfWord7C(self, bit) != 0u)
        {
            field<uint32_t>(self, 0x60u) = bit;
            break;
        }
    }
    const float x = field<float>(vec, 0u);
    const float maxX = floatFromBits(0x41cf3333u);
    const float minX = floatFromBits(0xc1d00000u);
    float newX;
    if (x < maxX)
        newX = (x < minX) ? minX : x;
    else
        newX = maxX;
    field<float>(vec, 0u) = newX;
    const float z = field<float>(vec, 8u);
    const float maxZ = floatFromBits(0x411e6666u);
    const float minZ = floatFromBits(0xc1200000u);
    float newZ;
    if (z < maxZ)
        newZ = (z < minZ) ? minZ : z;
    else
        newZ = maxZ;
    const uint32_t negated = 0u - field<uint32_t>(vec, 0x10u);
    field<float>(vec, 8u) = newZ;
    field<float>(vec, 4u) = static_cast<float>(static_cast<int32_t>(negated)) * floatFromBits(0x41a00000u);
    const uint32_t word = ::ga2::at<uint32_t>(kData_Word_C03854Source);
    field<uint32_t>(self, 0x88u) = word;
    return word;
}

// orig zettai 0x001aca70, mugen-1 0x001bc180, mugen-2 0x001ae510, eigou-1 0x001c1be8, eigou-2 0x001bcd18; cluster C02748
// Blends, with t = the float at +0x1b8, the pairs of the object that Game_GetTableWord1xx returns for the manager word:
// +0x150 / +0x154 = (1 - t) * the object's two floats + t * 0, +0x15c = (1 - t) * +0x1b0 + t * +0x1b4, +0x1a4 = t *
// (the float at +4 of the object's vector - 10); then lerps (VU0) +0x1a0 from zero to +0x190, +0x160 from +0x180 to
// (+0x190 + the object's vector) by t, and when t >= 1 calls Game_SetWordMember_C01697(manager, 1).
void Game_BlendCgPositions_C02748(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kIndexOffset = 0x544u, kVecOffset = 0x180u, kFloatA = 0xae0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIndexOffset = 0x5fcu, kVecOffset = 0x190u, kFloatA = 0xdb0u;
#else
    constexpr uint32_t kIndexOffset = 0x554u, kVecOffset = 0x190u, kFloatA = 0xcb0u;
#endif
    ::ga2::GuestFrame frame(0x50);
    const uint32_t local = frame.addr();
    const float one = floatFromBits(0x3f800000u);
    const gptr<void> manager(::ga2::at<uint32_t>(kData_Ptr_Manager_C02748));
    const int32_t index = field<int32_t>(manager, kIndexOffset);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    const gptr<void> object(Game_GetTableWord178(manager, index));
#else
    const gptr<void> object(Game_GetTableWord174(manager, index));
#endif
    const float t = field<float>(self, 0x1b8u);
    const uint32_t vec = object.addr + kVecOffset;
    const float oneMinusT = one - t;
    const float zero = floatFromBits(0u);
    const float a = field<float>(self, 0x1b0u);
    const float b = field<float>(self, 0x1b4u);
    const float tz = t * zero;
    const float lowered = floatFromBits(0xc1200000u);
    float x = oneMinusT * field<float>(object, kFloatA);
    const float cx = t * b;
    float c = oneMinusT * a;
    x = x + tz;
    c = c + cx;
    field<float>(self, 0x150u) = x;
    float y = oneMinusT * field<float>(object, kFloatA + 4u);
    y = y + tz;
    field<float>(self, 0x154u) = y;
    float lift = field<float>(gptr<void>(vec), 4u);
    field<float>(self, 0x15cu) = c;
    lift = lift + lowered;
    field<float>(self, 0x1a4u) = t * lift;
    Libc_memset(gptr<void>(local), 0, 0x10u);
    // vf4 = zero vector (sp), vf5 = +0x190, vf6.x = t: vf4.xyz += (vf5 - vf4).xyz * t -> +0x1a0
    vu::Vec vf4 = vu::lqc2(local);
    vu::Vec vf5 = vu::lqc2(self.addr + 0x190u);
    vu::Vec vf6 = t35vu::mfc1Qmtc2(25u, field<float>(self, 0x1b8u));
    vf5 = vu::sub<vu::XYZ>(vf5, vf5, vf4);
    vf5 = vu::mul<vu::XYZ>(vf5, vf5, vu::bc<0>(vf6));
    vf4 = vu::add<vu::XYZ>(vf4, vf4, vf5);
    vu::sqc2(self.addr + 0x1a0u, vf4);
    vf4 = vu::lqc2(self.addr + 0x190u);
    vf5 = vu::lqc2(vec);
    vf4 = vu::add<vu::XYZW>(vf4, vf4, vf5);
    vu::sqc2(local + 0x10u, vf4);
    vf4 = vu::lqc2(self.addr + 0x180u);
    vf5 = vu::lqc2(local + 0x10u);
    vf6 = t35vu::mfc1Qmtc2(25u, field<float>(self, 0x1b8u));
    vf5 = vu::sub<vu::XYZ>(vf5, vf5, vf4);
    vf5 = vu::mul<vu::XYZ>(vf5, vf5, vu::bc<0>(vf6));
    vf4 = vu::add<vu::XYZ>(vf4, vf4, vf5);
    vu::sqc2(self.addr + 0x160u, vf4);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    if (one <= field<float>(self, 0x1b8u))
        Game_SetWordMember_C01697(manager, 1u);
}
GA2_END_DISC_NS
