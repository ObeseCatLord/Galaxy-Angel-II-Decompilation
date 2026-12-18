// Small routines of the game proper (wave t70): the fill of an effect record (C03082), the endpoints of a faded line (C03301), the
// constructor of the AdvMode::CTvEffect object (C03533) and the timed curve blend of the effect object (C03607). Names are
// descriptive (no symbols) except where RTTI names something (cited in the comments); every number that differs between the
// discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t70.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
}

// orig mugen-1 0x001d0ae0, eigou-1 0x001d8228, eigou-2 0x001d1678; cluster C03082
// descriptive name: fills the record dst from the object src (a3) and the vectors: the vector at the word +8 of src, +0x30 (a 16 byte
// copy) goes to dst + 0 and dst + 0x10; dst + 0x28 = owner, +0x2c = a2, +0x30 = src, +0x34 = t1, the 16 byte vector at t0 goes to
// dst + 0x40; with flag == 0 (a whole 64 bit register) dst +0x20 = src word +0x24 and the owner's word +0x210 (+0x21c on eigou-1)
// is lowered by the truncated product (float)(src word +0x2c) * (owner float +0x2cc, +0x2e0 on eigou-1), else dst +0x20 = src
// word +0xb8 and it is lowered by (float)(src word +0xbc); +0x58 = low word of flag, +0x50, +0x54 and +0x24 = 0. v0 and t9 are not meaningful.
void Game_FillEffectRecord_C03082(gptr<void> dst, gptr<void> owner, uint32_t a2, gptr<void> src, gptr<void> t0, uint32_t t1, int64_t flag)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOwnerWord = 0x21Cu, kOwnerScale = 0x2E0u;
#else
    constexpr uint32_t kOwnerWord = 0x210u, kOwnerScale = 0x2CCu;
#endif
    const uint32_t inner = field<uint32_t>(src, 8);
    ::ga2::store128(dst.addr, ::ga2::load128(inner + 0x30u));
    ::ga2::store128(dst.addr + 0x10u, ::ga2::load128(dst.addr));
    field<uint32_t>(dst, 0x2C) = a2;
    field<uint32_t>(dst, 0x30) = src.addr;
    field<uint32_t>(dst, 0x28) = owner.addr;
    ::ga2::store128(dst.addr + 0x40u, ::ga2::load128(t0.addr));
    field<uint32_t>(dst, 0x34) = t1;
    field<uint32_t>(dst, 0x20) = field<uint32_t>(src, flag == 0 ? 0x24u : 0xB8u);
    field<uint32_t>(dst, 0x58) = static_cast<uint32_t>(flag);
    field<uint32_t>(dst, 0x50) = 0u;
    field<uint32_t>(dst, 0x54) = 0u;
    field<uint32_t>(dst, 0x24) = 0u;
    const gptr<void> word(owner.addr + kOwnerWord);
    const int32_t before = field<int32_t>(word, 0);
    float amount;
    if (flag == 0)
        amount = static_cast<float>(field<int32_t>(src, 0x2C)) * field<float>(owner, kOwnerScale);
    else
        amount = static_cast<float>(field<int32_t>(src, 0xBC));
    field<int32_t>(word, 0) = before - ::ga2::cvtWS(amount);
}

// orig zettai 0x001d1068, mugen-1 0x001e8b78, mugen-2 0x001d2b08, eigou-1 0x001f2b30, eigou-2 0x001e9758; cluster C03301
// descriptive name: a record whose word +0xe0 (+0xf8 and every other offset +0x18 higher on eigou-1) is negative yields 1 and five outputs; with the
// start (x0 = +0xf4, y0 = +0xf8), the scale s = +0xfc and the extents (+0xec, +0xf0): *out0 = x0 + (+0xe4 - x0) * s + 10.0,
// *out1 = x0 + (+0xe4 - x0) * s + +0xec * s - 18.0, *out2 = y0 + (+0xe8 - y0) * s + 6.0, *out3 = y0 + (+0xe8 - y0) * s + +0xf0 * s
// - 12.0 (each sum in the listing's order) and *out4 = the word +0x100. A non-negative word yields 0 and writes nothing.
uint32_t Game_GetFadeLinePoints_C03301(gptr<void> self, gptr<void> out0, gptr<void> out1, gptr<void> out2, gptr<void> out3, gptr<void> out4)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSign = 0xF8u, kX0 = 0x10Cu, kY0 = 0x110u, kX1 = 0xFCu, kY1 = 0x100u, kE0 = 0x104u, kE1 = 0x108u, kScale = 0x114u, kLast = 0x118u;
#else
    constexpr uint32_t kSign = 0xE0u, kX0 = 0xF4u, kY0 = 0xF8u, kX1 = 0xE4u, kY1 = 0xE8u, kE0 = 0xECu, kE1 = 0xF0u, kScale = 0xFCu, kLast = 0x100u;
#endif
    if (field<int32_t>(self, kSign) >= 0)
        return 0u;
    const float f3 = field<float>(self, kX0);
    const float f4 = field<float>(self, kY0);
    float f5 = field<float>(self, kX1);
    float f6 = field<float>(self, kY1);
    f5 = f5 - f3;
    const float f2 = field<float>(self, kScale);
    f6 = f6 - f4;
    float f0 = field<float>(self, kE0);
    float f1 = field<float>(self, kE1);
    f0 = f0 * f2;
    const float f9 = floatFromBits(0x41200000u); // 10.0
    f5 = f5 * f2;
    const float f10 = floatFromBits(0x41900000u); // 18.0
    f6 = f6 * f2;
    const float f7 = floatFromBits(0x40C00000u); // 6.0
    f1 = f1 * f2;
    const float f8 = floatFromBits(0x41400000u); // 12.0
    float g3 = f3 + f5;
    float g4 = f4 + f6;
    f0 = g3 + f0;
    f1 = g4 + f1;
    g3 = g3 + f9;
    g4 = g4 + f7;
    f0 = f0 - f10;
    f1 = f1 - f8;
    field<float>(out0, 0) = g3;
    field<float>(out1, 0) = f0;
    field<float>(out2, 0) = g4;
    field<float>(out3, 0) = f1;
    field<uint32_t>(out4, 0) = field<uint32_t>(self, kLast);
    return 1u;
}

// orig zettai 0x001dc090, mugen-1 0x001f4730, mugen-2 0x001ddb38, eigou-1 0x001fea68, eigou-2 0x001f5310; cluster C03533
// Constructor of AdvMode::CTvEffect (the vtable stored at +0x18 is the RTTI object vtbl_AdvMode__CTvEffect, db/classes.tsv; the
// sibling of C03509): Game_C03502(self, parent, key, -1, 0.0, 0.0), then the vtable, a sorted node allocated from the parent's word
// +0x48 (Common_AllocSortedNode(head, tag, self, 1, key)) kept at +0x1c, +0x20 = 0.0, +0x24 = 32.0, +0x28 = 96.0. The tag is
// hardcoded per disc from the listing's lui/addiu pair (as in C03509). v0 is the node and is not returned.
void Game_InitTvEffect_C03533(gptr<void> self, gptr<void> parent, uint32_t key)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kTag = 0x290000u + 0x4340u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kTag = 0x2B0000u + 0x7F0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTag = 0x290000u + 0x5E50u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTag = 0x2C0000u - 0x17C8u;
#else // EIGOU_2
    constexpr uint32_t kTag = 0x2B0000u + 0x1870u;
#endif
    Game_C03502(self, parent.addr, key, 0xFFFFFFFFu, floatFromBits(0u), floatFromBits(0u));
    field<uint32_t>(self, 0x18) = kData_Vtbl_C03533;
    const gptr<void> node = Common_AllocSortedNode(gptr<void>(field<uint32_t>(parent, 0x48)), kTag, self.addr, 1u, key);
    field<uint32_t>(self, 0x20) = 0u;
    field<uint32_t>(self, 0x1C) = node.addr;
    field<uint32_t>(self, 0x24) = 0x42000000u; // 32.0
    field<uint32_t>(self, 0x28) = 0x42C00000u; // 96.0
}

// orig zettai 0x001e0e10, mugen-1 0x001f9478, mugen-2 0x001e28b8, eigou-1 0x00203be0, eigou-2 0x001fa058; cluster C03607
// descriptive name: while bit 3 of the flag word +0x48 is set and the timer float (+0x674; +0x678 on mugen-1 / eigou-2, +0x6a0 on
// eigou-1) is not the end value 1/6 (0x3e2aaaaa), the timer grows by t (f12) and is capped at 1/6; the blend factor
// k = Cg_SampleCurve(timer / (1/6), 6) sets the float +0x668 (+0x66c, +0x694) to (+0x66c * k) + (+0x670 * (1 - k)) (+0x670 and +0x674,
// +0x698 and +0x69c on the other discs). v0 is not meaningful.
void Game_BlendEffectTimer_C03607(gptr<void> self, float t)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTimer = 0x674u, kA = 0x66Cu, kB = 0x670u, kOut = 0x668u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTimer = 0x6A0u, kA = 0x698u, kB = 0x69Cu, kOut = 0x694u;
#else // mugen-1, eigou-2
    constexpr uint32_t kTimer = 0x678u, kA = 0x670u, kB = 0x674u, kOut = 0x66Cu;
#endif
    if ((field<uint32_t>(self, 0x48) & 8u) == 0u)
        return;
    float f0 = field<float>(self, kTimer);
    const float end = floatFromBits(0x3E2AAAAAu);
    if (f0 == end)
        return;
    f0 = f0 + t;
    field<float>(self, kTimer) = f0;
    if (end <= f0)
        field<float>(self, kTimer) = end;
    const float x = ::ga2::fdivS(field<float>(self, kTimer), end);
    const float k = Cg_SampleCurve(x, 6);
    float f3 = field<float>(self, kA);
    const float one = floatFromBits(0x3F800000u);
    float f2 = field<float>(self, kB);
    f3 = f3 * k;
    const float f1 = one - k;
    f2 = f2 * f1;
    f3 = f3 + f2;
    field<float>(self, kOut) = f3;
}
GA2_END_DISC_NS
