// orig zettai 0x14b0f8, mugen-1 0x14e478, mugen-2 0x14b960, eigou-1 0x14fb08, eigou-2 0x14f090; cluster C01278
// Builds a filled polygon of `count` sides (a spoke chart) as a display list node and keeps the values it was given.
#include "ga2gen.h"

#include "common/w_t208_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// The vertex list (+0, 0x18 bytes each) holds, for i = 0 .. count, the inner point (radius 159) and the outer point
// (radius 153) at the angle 2 pi i / count; more than six sides run into the saved array pointers behind it, as in the
// original. zettai and mugen-2 take five arrays of `count` words and the count in t2; the other discs take six and the
// count in t3. Frame 0x140 (0x150): vertices +0, array pointers +0xb0, registers +0xc0 (+0xd0), f20..f24 after ra.
void Game_BuildSpokeChart_C01278(gptr<void> self, uint32_t first, uint32_t second, uint32_t third, uint32_t fourth,
                                 uint32_t fifth, uint32_t sixthOrCount, uint32_t countLast)
{
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame frame(0x140u);
    constexpr uint32_t kSave = 0xc0u, kArrays = 4u;
    const int32_t count = static_cast<int32_t>(sixthOrCount);
    (void)countLast;
#else
    ::ga2::GuestFrame frame(0x150u);
    constexpr uint32_t kSave = 0xd0u, kArrays = 5u;
    const int32_t count = static_cast<int32_t>(countLast);
#endif
    w208::saveRegisters(frame, 9u, kSave + 0x48u, kSave);
    w208::saveFloats(frame, 5u, kSave + 0x50u);
    const uint32_t sp = frame.addr();
    const uint32_t chart = self.addr;
    // the last array stays in fp, the others go to the frame
#if GA2_FAMILY_IS(A)
    const uint32_t last = fifth;
    const uint32_t stored[kArrays] = {first, second, third, fourth};
#else
    const uint32_t last = sixthOrCount;
    const uint32_t stored[kArrays] = {first, second, third, fourth, fifth};
#endif
    for (uint32_t i = 0u; i < kArrays; ++i)
        w208::sw(sp + 0xb0u + 4u * i, stored[i]);
    const int32_t points = static_cast<int32_t>(static_cast<uint32_t>(count) + 1u);
    if (points > 0)
    {
        const float step = ::ga2::fdivS(w208::floatOf(0x40c90fdau), static_cast<float>(count));
        for (int32_t i = 0; i < points; ++i)
        {
            const float angle = step * static_cast<float>(i);
            const float c = -Axl_Cos(angle);
            const float s = Axl_Sin(angle);
            const uint32_t at = sp + 0x18u * static_cast<uint32_t>(i);
            w208::sf(at, s * 159.0f);
            w208::sf(at + 4u, c * 159.0f);
            w208::sw(at + 8u, 0x6064c800u);
            w208::sf(at + 0xcu, s * 153.0f);
            w208::sf(at + 0x10u, c * 153.0f);
            w208::sw(at + 0x14u, 0x6064c800u);
        }
    }
    constexpr uint32_t kNode = w208::pick(0x5cu, 0x70u, 0x5cu, 0x74u, 0x70u);
    if (w208::lw(chart + kNode) != 0u)
        Common_ReleaseCgNode_C00549(w208::ptr(w208::lw(chart + 0x48u)), w208::ptr(w208::lw(chart + kNode)));
    const uint32_t vertices = (static_cast<uint32_t>(count) << 1u) + 2u;
    const uint32_t node =
        Common_InsertSortedDisplayList_C00548(w208::ptr(w208::lw(chart + 0x48u)), 5,
                                              static_cast<int32_t>(vertices), gptr<const void>(sp), 0x3e8u)
            .addr;
    const gptr<void> manager(w208::lw(chart + 0x48u));
    w208::sw(chart + kNode, node);
    (void)Cg_SetPosition(432.0f, 240.0f, manager, w208::ptr(node));
    (void)Cg_SetVisible(w208::ptr(w208::lw(chart + 0x48u)), w208::ptr(w208::lw(chart + kNode)), 1);

    constexpr uint32_t kCount = w208::pick(0x15cu, 0x184u, 0x15cu, 0x194u, 0x184u);
    w208::sw(chart + kCount, static_cast<uint32_t>(count));
    // the copies, in the object's order of the arrays: +0, +0x30, +0x18, +0x48, +0x60 and (six arrays) +0x78
    constexpr uint32_t kValues = w208::pick(0xe0u, 0xf0u, 0xe0u, 0x100u, 0xf0u);
    for (int32_t i = 0; i < count; ++i)
    {
        const uint32_t offset = static_cast<uint32_t>(i) << 2u;
        const uint32_t to = chart + kValues + offset;
        const uint32_t a = offset + w208::lw(sp + 0xb0u);
        const uint32_t c = offset + w208::lw(sp + 0xb8u);
        const uint32_t value0 = w208::lw(a);
        const uint32_t b = offset + w208::lw(sp + 0xb4u);
        const uint32_t d = offset + w208::lw(sp + 0xbcu);
#if GA2_FAMILY_IS(A)
        w208::sw(to, value0);
        const uint32_t e = offset + last;
#else
        const uint32_t e = offset + w208::lw(sp + 0xc0u);
        w208::sw(to, value0);
        const uint32_t f = offset + last;
#endif
        w208::sw(to + 0x30u, w208::lw(c));
        w208::sw(to + 0x18u, w208::lw(b));
        w208::sw(to + 0x48u, w208::lw(d));
        w208::sw(to + 0x60u, w208::lw(e));
#if !GA2_FAMILY_IS(A)
        w208::sw(to + 0x78u, w208::lw(f));
#endif
    }
    w208::sw(chart + w208::pick(0x174u, 0x19cu, 0x174u, 0x1acu, 0x19cu), 0u);
#if GA2_FAMILY_IS(A)
    Game_RefreshSlotDisplay_C06762(self);
#elif GA2_DISC_IS(EIGOU_1)
    Game_RefreshEntryReference_C01279(self);
#else
    Game_LoadAxisScalesForSlot_C07287(self);
#endif
}

#if !GA2_DISC_IS(ZETTAI)
// orig mugen-1 0x15af60, mugen-2 0x1577f0, eigou-1 0x15cf58, eigou-2 0x15b990; cluster C01438
// Draws the texture of slot `index` (the words from +0x2c on) over the whole screen with the given colour (bytes), alpha
// preset 0. Returns 0 for an empty slot, else what the packet copy returns. Frame 0x60: s0..s7 +0, ra +0x40,
// f20 +0x48, f21 +0x50.
gptr<void> Game_DrawSlotTexture_C01438(gptr<void> self, int32_t index, uint32_t red, uint32_t green, uint32_t blue,
                                       uint32_t alpha)
{
    ::ga2::GuestFrame frame(0x60u);
    w208::saveRegisters(frame, 8u, 0x40u);
    w208::saveFloats(frame, 2u, 0x48u);
    const uint32_t slots = self.addr + 0xcu;
    const uint32_t slot = slots + (static_cast<uint32_t>(index) << 2u) + 0x20u;
    if (w208::lw(slot) == 0u)
        return gptr<void>(0u);
    const uint32_t state = Axl_GetStateMember().addr;
    const float width = w208::toFloat(Axl_GetU16_54(w208::ptr(w208::lw(slot))));
    const float height = w208::toFloat(Axl_GetU16_56(w208::ptr(w208::lw(slot))));
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Axl_SetRasterTextureState_C04711(w208::sx(w208::lw(slot)), 0);
    Axl_SetRectF(0.0f, 0.0f, width, height);
    Axl_SetRecordBytes_2cf4a0(red & 0xffu, green & 0xffu, blue & 0xffu, alpha & 0xffu);
    const float screenWidth = w208::toFloat(w208::lw(state + 8u));
    const float screenHeight = w208::toFloat(w208::lw(state + 0xcu));
    Axl_SetRecordCorners4_2cf4a0(0u, 0.0f, 0.0f, screenWidth, screenHeight);
    return Axl_CopyRecordTail_C04798();
}
#endif
GA2_END_DISC_NS
