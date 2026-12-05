// Small leaf functions of the common library (wave t5): constant and word accessors, field initialisers, word and float
// copies, the CDeviceController mask slot 3, the CSceneControl slot 3, and the accessors of the disc-specific object tail
// (the same tail Common_WordTailNonNegative reads). Names are descriptive (the objects' classes are not decompiled)
// except CDeviceController::vfn_3 and CSceneControl::vfn_3 (RTTI virtual slots, db/vtables.tsv).
#include "ga2gen.h"

#include "ga2/data_addr_n4_b.h"
#include "ga2/data_addr_wave_t2.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The object tail the listings reach as lui 1 / lw -disp: 0x10000 - disp from the object (the object is larger than
    // 0x8000 bytes). The displacement differs per disc (the same value as in src/common/w_t2_small.cpp).
#if GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTailBase = 0x10000u - 0x7c80u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTailBase = 0x10000u - 0x2780u;
#else // MUGEN_1 and EIGOU_2 (and ZETTAI, where the tail functions do not exist)
    constexpr uint32_t kTailBase = 0x10000u - 0x5480u;
#endif
}

// orig zettai 0x0010db58, mugen-1 0x0010dbc0, mugen-2 0x0010dbd8, eigou-1 0x0010dbc0, eigou-2 0x0010dbc0; cluster C00224
// Stores -1 in the word at +0. (v0 is not set by the original.)
void Common_SetWord0ToMinus1(gptr<void> self)
{
    field<uint32_t>(self, 0) = 0xffffffffu;
}

// orig zettai 0x00113350, mugen-1 0x00113400, mugen-2 0x001133d0, eigou-1 0x00113400, eigou-2 0x00113400; cluster C00305
// Returns the constant 0x600000 (lui 0x60).
uint32_t Common_GetConst600000()
{
    return 0x600000u;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00116690, eigou-1 0x00116690, eigou-2 0x00116690; cluster C00394
// Initialises the base fields of a CModel (the virtual table kData_Vtbl_CModel, db/classes.tsv, at +0x1c; the words
// +0 .. +0x18 and the 16-byte blocks at +0x20, +0x30, +0x40 and +0x54 zero), then Common_ResetModelFields on the same
// object. The caller's v0 after the original is the callee's (not meaningful).
void Common_InitModel(gptr<void> self)
{
    field<uint32_t>(self, 0x0) = 0;
    field<uint32_t>(self, 0x8) = 0;
    field<uint32_t>(self, 0x4) = 0;
    field<uint32_t>(self, 0xc) = 0;
    field<uint32_t>(self, 0x1c) = kData_Vtbl_CModel;
    field<uint32_t>(self, 0x10) = 0;
    field<uint32_t>(self, 0x14) = 0;
    field<uint32_t>(self, 0x18) = 0;
    field<uint32_t>(self, 0x2c) = 0;
    field<uint32_t>(self, 0x3c) = 0;
    field<uint32_t>(self, 0x4c) = 0;
    field<uint32_t>(self, 0x60) = 0;
    field<uint32_t>(self, 0x24) = 0;
    field<uint32_t>(self, 0x28) = 0;
    field<uint32_t>(self, 0x34) = 0;
    field<uint32_t>(self, 0x38) = 0;
    field<uint32_t>(self, 0x44) = 0;
    field<uint32_t>(self, 0x48) = 0;
    field<uint32_t>(self, 0x58) = 0;
    field<uint32_t>(self, 0x5c) = 0;
    Common_ResetModelFields(self);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00133070, eigou-1 0x001331d0, eigou-2 0x00133070; cluster C00909
// Copies the word at +0 and the five words (float registers: bit copies) at +0x10, +0x14, +0x18, +0x1c, +0x20 from the
// source to the destination; returns dst + 0x10.
gptr<void> Common_CopyWordAndFloats5(gptr<void> dst, gptr<const void> src)
{
    const uint32_t w = field<uint32_t>(src, 0);
    field<uint32_t>(dst, 0) = w;
    const uint32_t f1c = field<uint32_t>(src, 0x1c);
    const uint32_t f10 = field<uint32_t>(src, 0x10);
    const uint32_t f14 = field<uint32_t>(src, 0x14);
    const uint32_t f18 = field<uint32_t>(src, 0x18);
    field<uint32_t>(dst, 0x10) = f10;
    field<uint32_t>(dst, 0x1c) = f1c;
    field<uint32_t>(dst, 0x14) = f14;
    field<uint32_t>(dst, 0x18) = f18;
    field<uint32_t>(dst, 0x20) = field<uint32_t>(src, 0x20);
    return gptr<void>(dst.addr + 0x10u);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001326e0, mugen-2 0x00132da0; cluster C06716
// Copies the word at +0 and the four words (float registers: bit copies) at +0x10 .. +0x1c; returns the word at +0 of the
// source (the original leaves it in v0).
uint32_t Common_CopyWordAndFloats4(gptr<void> dst, gptr<const void> src)
{
    const uint32_t w = field<uint32_t>(src, 0);
    field<uint32_t>(dst, 0) = w;
    const uint32_t f1c = field<uint32_t>(src, 0x1c);
    const uint32_t f10 = field<uint32_t>(src, 0x10);
    const uint32_t f14 = field<uint32_t>(src, 0x14);
    const uint32_t f18 = field<uint32_t>(src, 0x18);
    field<uint32_t>(dst, 0x1c) = f1c;
    field<uint32_t>(dst, 0x10) = f10;
    field<uint32_t>(dst, 0x14) = f14;
    field<uint32_t>(dst, 0x18) = f18;
    return w;
}
#endif

// orig zettai 0x00113ca8, mugen-1 0x00113d58, mugen-2 0x00113d28, eigou-1 0x00113d58, eigou-2 0x00113d58; cluster C00335
// CDeviceController virtual slot 3 (RTTI class 17CDeviceController, db/vtables.tsv): with i the word at +4, the bits of
// the mask that are set in the second table's word i and clear in the first table's word i (the two tables of slot 2).
uint32_t CDeviceController_vfn_3(gptr<void> self, uint32_t mask)
{
    const uint32_t i = field<uint32_t>(self, 4) << 2;
    const uint32_t a = at<uint32_t>(kData_DeviceControllerTableA + i);
    const uint32_t b = at<uint32_t>(kData_DeviceControllerTableB + i);
    return (~a & b) & mask;
}

#if !GA2_DISC_IS(ZETTAI)
// orig mugen-1 0x00129190, mugen-2 0x00128fd8, eigou-1 0x001292f0, eigou-2 0x00129190; cluster C00708
// The word 4 bytes after the tail base (the word Common_WordTailNonNegative tests is at the base).
uint32_t Common_GetTailWord4(gptr<void> self)
{
    return field<uint32_t>(self, kTailBase + 4u);
}

// orig mugen-1 0x00128d68, mugen-2 0x00128bb0, eigou-1 0x00128ec8, eigou-2 0x00128d68; cluster C00702
// Hands out a pair of tail words: when bit 0 of the word at tail + 0x38 is set and the word at tail + 0x24 is not
// negative, *out0 = tail + 0x28 and *out1 = tail + 0x2c, return 1; otherwise when Common_WordTailNonNegative holds,
// *out0 = tail + 0x18 and *out1 = tail + 0x1c, return 1; otherwise both are zeroed and 0 is returned.
uint32_t Common_GetTailWordPair(gptr<void> self, gptr<uint32_t> out0, gptr<uint32_t> out1)
{
    if ((field<uint32_t>(self, kTailBase + 0x38u) & 1u) != 0)
    {
        if (static_cast<int32_t>(field<uint32_t>(self, kTailBase + 0x24u)) >= 0)
        {
            const uint32_t a = field<uint32_t>(self, kTailBase + 0x28u);
            field<uint32_t>(out0, 0) = a;
            const uint32_t b = field<uint32_t>(self, kTailBase + 0x2cu);
            field<uint32_t>(out1, 0) = b;
            return 1;
        }
    }
    else if (Common_WordTailNonNegative(self) != 0)
    {
        const uint32_t a = field<uint32_t>(self, kTailBase + 0x18u);
        field<uint32_t>(out0, 0) = a;
        const uint32_t b = field<uint32_t>(self, kTailBase + 0x1cu);
        field<uint32_t>(out1, 0) = b;
        return 1;
    }
    field<uint32_t>(out0, 0) = 0;
    field<uint32_t>(out1, 0) = 0;
    return 0;
}
#endif

// orig zettai 0x00113e08, mugen-1 0x00113ed0, mugen-2 0x00113e88, eigou-1 0x00113ed0, eigou-2 0x00113ed0; cluster C00344
// Clears the 16 words at +0 .. +0x3c, then +0x40 = 0, +0x4c = 1, +0x44 = 0, +0x48 = 0. (The original leaves v0 = 1.)
void Common_ClearWords16AndFlag(gptr<void> self)
{
    for (uint32_t i = 0; i != 16; ++i)
        field<uint32_t>(self, i * 4u) = 0;
    field<uint32_t>(self, 0x40) = 0;
    field<uint32_t>(self, 0x4c) = 1;
    field<uint32_t>(self, 0x44) = 0;
    field<uint32_t>(self, 0x48) = 0;
}

// orig zettai 0x00118ab0, mugen-1 0x00118c08, mugen-2 0x00118b30, eigou-1 0x00118c08, eigou-2 0x00118c08; cluster C00443
// For an index below 3: copies the four words at a to +idx*16 and the four words at b to +0x30 + idx*16, and stores the
// float f at +0x60 + idx*4 (float registers: the copies are bit copies). Any other index does nothing.
void Common_SetRowPair(gptr<void> self, uint32_t idx, gptr<const void> a, gptr<const void> b, float f)
{
    if (idx >= 3u)
        return;
    const uint32_t row = idx << 4;
    field<uint32_t>(self, row + 0x0) = field<uint32_t>(a, 0x0);
    field<uint32_t>(self, row + 0x4) = field<uint32_t>(a, 0x4);
    field<uint32_t>(self, row + 0x8) = field<uint32_t>(a, 0x8);
    field<uint32_t>(self, row + 0xc) = field<uint32_t>(a, 0xc);
    field<uint32_t>(self, row + 0x30) = field<uint32_t>(b, 0x0);
    field<uint32_t>(self, row + 0x34) = field<uint32_t>(b, 0x4);
    field<uint32_t>(self, row + 0x38) = field<uint32_t>(b, 0x8);
    field<uint32_t>(self, row + 0x3c) = field<uint32_t>(b, 0xc);
    field<float>(self, (idx << 2) + 0x60u) = f;
}

// orig zettai 0x0011ad70, mugen-1 0x0011af88, mugen-2 0x0011adf0, eigou-1 0x0011af88, eigou-2 0x0011af88; cluster C00509
// The word at +4 of the object the pointer at +0 names.
uint32_t Common_GetWord4OfWord0(gptr<void> self)
{
    const uint32_t p = field<uint32_t>(self, 0);
    return at<uint32_t>(p + 4u);
}

// orig zettai 0x0012a5e0, mugen-1 0x0012ae58, mugen-2 0x0012aca0, eigou-1 0x0012afb8, eigou-2 0x0012ae58; cluster C00744
// Stores the words at +0x80 and +0x84 through the two pointers (each when not null); returns self + 0xc0.
gptr<void> Common_GetWordPair80(gptr<void> self, gptr<uint32_t> out0, gptr<uint32_t> out1)
{
    if (out0.addr != 0)
        field<uint32_t>(out0, 0) = field<uint32_t>(self, 0x80);
    if (out1.addr != 0)
        field<uint32_t>(out1, 0) = field<uint32_t>(self, 0x84);
    return gptr<void>(self.addr + 0xc0u);
}

// orig zettai 0x0012a610, mugen-1 0x0012ae88, mugen-2 0x0012acd0, eigou-1 0x0012afe8, eigou-2 0x0012ae88; cluster C00745
// Stores the words at +0xa4 and +0xa8 through the two pointers (each when not null); returns the word at +0xa0.
uint32_t Common_GetWordPairA4(gptr<void> self, gptr<uint32_t> out0, gptr<uint32_t> out1)
{
    if (out0.addr != 0)
        field<uint32_t>(out0, 0) = field<uint32_t>(self, 0xa4);
    if (out1.addr != 0)
        field<uint32_t>(out1, 0) = field<uint32_t>(self, 0xa8);
    return field<uint32_t>(self, 0xa0);
}

// orig zettai 0x0027db70, mugen-1 0x002996d0, mugen-2 0x0027f630, eigou-1 0x002a6450, eigou-2 0x0029a750; cluster C06075
// CSceneControl virtual slot 3 (RTTI class 13CSceneControl, db/vtables.tsv): +0x10 = a3, +8 = a1, +4 = 1, +0xc = a2.
// (The original leaves v0 = 1.)
void CSceneControl_vfn_3(gptr<void> self, uint32_t a1, uint32_t a2, uint32_t a3)
{
    field<uint32_t>(self, 0x10) = a3;
    field<uint32_t>(self, 0x8) = a1;
    field<uint32_t>(self, 0x4) = 1;
    field<uint32_t>(self, 0xc) = a2;
}
GA2_END_DISC_NS
