// t233: text, camera, counter, emitter and string helpers. Names are descriptive except the vtable hints
// (CRearViewCamera::vfn_2, AdvMode::CRamblingCamera::vfn_2, AdvMode::CParticleEffect::vfn_4).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "game/w_t233_vcall.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t233.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x001cdfe8, mugen-1 0x001e5af0, mugen-2 0x001cfa88, eigou-1 0x001efa30, eigou-2 0x001e66d0; cluster C03263
// Prints each script list of the vector at +4 (end +8, 0x38 bytes each): the index line, then the list. The count is
// worked out again after every list. Frame 0x30: s0..s4 +0, ra +0x28.
void Game_PrintAllScriptLists_C03263(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kRa);
    // the byte length divided by 0x38 (exact division: >> 3, times the inverse of 7)
    const auto count = [self] {
        const int32_t eighths = static_cast<int32_t>(field<uint32_t>(self, 8) - field<uint32_t>(self, 4)) >> 3;
        return static_cast<uint32_t>(eighths) * 0xb6db6db7u;
    };
    if (count() == 0u)
        return;
    uint32_t index = 0u, offset = 0u;
    do
    {
        (void)Libc_printf(gptr<const char>(kData_Str_ScriptListFmt_t233), t233::sx(index), 0u, 0u, 0u, 0u, 0u, 0u, 0.0f,
                          0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        ++index;
        Game_PrintScriptLists_C03257(gptr<void>(field<uint32_t>(self, 4) + offset));
        offset += 0x38u;
    } while (index < count());
}

// orig zettai 0x002004b8, mugen-1 0x00219b58, mugen-2 0x00201f60, eigou-1 0x00226758, eigou-2 0x0021abc8; cluster C04095
// A heap copy of the string. Frame 0x20: s0..s2 +0, ra +0x18. (The cluster goes on with other entry points: a vector
// reset that loads an idx file and three small accessors; they are functions of their own and are not part of this one.)
gptr<void> Game_DuplicateString_C04095(gptr<const char> s)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t size = Libc_strlen(s) + 1u;
    const gptr<void> copy = C00061(t233::sx(size));
    (void)Libc_memcpy(copy, gptr<const void>(s.addr), size);
    return copy;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001533d0, eigou-1 0x00154f28, eigou-2 0x00153fe8; cluster C01331
// Draws the counter of slot `slot` - 6 on a sprite's position, pulsing: nothing above the last slot, or when the last
// slot's digit count is not positive. Frame 0x30: s0..s3 +0 (s3 +0x18), ra +0x20.
void Game_DrawSlotCounter_C01331(gptr<void> self, uint32_t unusedA1, uint32_t unusedA2, int32_t slot, gptr<void> sprite)
{
    (void)unusedA1;
    (void)unusedA2;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLast = 0x15cu, kLastDigits = 0x160u, kAlpha = 0x144u, kNumbers = 0x148u;
#else
    constexpr uint32_t kLast = 0x124u, kLastDigits = 0x128u, kAlpha = 0x10cu, kNumbers = 0x110u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kRa);
    const int32_t index = static_cast<int32_t>(static_cast<uint32_t>(slot) - 6u);
    const int32_t last = field<int32_t>(self, kLast);
    if (last < index)
        return;
    int32_t digits = 1;
    if (index == last)
        digits = field<int32_t>(self, kLastDigits);
    if (digits <= 0)
        return;
    const float wave = Axl_Sin(field<float>(self, kAlpha) * ::ga2::floatFromBits(0x3fc90fdau));
    const uint32_t entry = self.addr + static_cast<uint32_t>(index) * 4u;
    const float y = field<float>(sprite, 0x18);
    const float alpha = field<float>(self, kAlpha);
    const int32_t number = at<int32_t>(entry + kNumbers);
    const float x = field<float>(sprite, 0x1c);
    Game_DrawNumber_C01315(gptr<void>(self.addr + 0x14u), digits, number, -1, 0, x, y, 15.0f, wave, alpha);
}
#endif

// orig zettai 0x00206148, mugen-1 0x0021f878, mugen-2 0x00207bf0, eigou-1 0x0022c530, eigou-2 0x002208e8; cluster C04200
// Draws the 14 text labels of the global table (0x2a bytes each: text, +0x24 size, +0x25 alignment kind, +0x26 x,
// +0x28 y). Frame 0x30: s0..s3 +0, ra +0x20.
void Game_DrawLabelTable_C04200()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x20u, w114::kRa);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    for (uint32_t i = 0; i < 0xeu; ++i)
    {
        const uint32_t record = kData_Tbl_Labels_t233 + 0x2au * i;
        const uint32_t kind = at<uint8_t>(record + 0x25u);
        const int32_t x = at<int16_t>(record + 0x26u);
        const int32_t y = at<int16_t>(record + 0x28u);
        const int32_t size = at<uint8_t>(record + 0x24u);
        uint32_t flags = 8u;
        if ((kind ^ 2u) == 0u)
            flags = 9u;
        if ((kind ^ 1u) == 0u)
            flags = 0xau;
        (void)Common_DrawAlignedSjisText_C00277(0u, size, 0x80707070u, 0x80000000u, flags, gptr<const uint8_t>(record),
                                                static_cast<float>(x), static_cast<float>(y));
    }
}

// orig zettai 0x001f0780, mugen-1 0x00209ba8, mugen-2 0x001f2238, eigou-1 0x002161d0, eigou-2 0x0020a908; cluster C03871
// Follows the camera node; while the debug text window's two words are equal, appends the three floats at +0x110..+0x118
// to it. Frame 0x30: s0..s4 +0, ra +0x28.
void AdvMode_CRamblingCamera_vfn_2_C03871(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x28u, w114::kRa);
    Game_FollowRaHandleNode_C03866(self, 0u);
    if (at<uint32_t>(kData_Word_DebugA_t233) != at<uint32_t>(kData_Word_DebugB_t233))
        return;
    const uint64_t x = Libgcc_extendsfdf2(field<float>(self, 0x110));
    const uint64_t y = Libgcc_extendsfdf2(field<float>(self, 0x114));
    const uint64_t z = Libgcc_extendsfdf2(field<float>(self, 0x118));
    Common_AppendFormattedText_C00291(gptr<void>(kData_Obj_DebugText_t233), gptr<const char>(kData_Str_CameraFmt_t233), x, y,
                                      z, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00157308, mugen-2 0x00158da0; cluster C06776
// A sprite callback: unless bit (index - 10) of the word at `mask` is set, the sprite's three color bytes are cleared,
// then it is drawn. Frame 0x10: ra +0. (The cluster goes on with a second callback at +0x48 that halves the bytes
// instead; it is an entry point of its own and is not part of this function.)
void Game_DrawSpriteUnlockedBit_C06776(uint32_t unusedA0, uint32_t unusedA1, int32_t index, gptr<void> object,
                                       gptr<uint32_t> mask)
{
    (void)unusedA0;
    (void)unusedA1;
    const uint32_t word = at<uint32_t>(mask.addr);
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const uint32_t bit = 1u << ((static_cast<uint32_t>(index) - 0xau) & 31u);
    if ((word & bit) == 0u)
    {
        field<uint8_t>(object, 0x10) = 0u;
        field<uint8_t>(object, 0x11) = 0u;
        field<uint8_t>(object, 0x12) = 0u;
    }
    Common_DrawSpriteObject_C00527(object);
}
#endif

// orig zettai 0x001a4bb0, mugen-1 0x001b2588, mugen-2 0x001a6650, eigou-1 0x001b8040, eigou-2 0x001b3120; cluster C02631
// Looks up the current unit, asks its part (vtable slot +0xa8) for a node, puts 1.8 times the node's size at self+0x160
// (with +0x164 = 0 and +0x168 = 10 while the unit's word is zero) and, in view 1, applies the view. Frame 0x20:
// s0..s2 +0, ra +0x18.
void CRearViewCamera_vfn_2(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kIndex = 0x544u, kPart = 0x624u, kFlag = 0xad0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIndex = 0x5fcu, kPart = 0x764u, kFlag = 0xda0u, kView = 0x4f0u;
#else
    constexpr uint32_t kIndex = 0x554u, kPart = 0x684u, kFlag = 0xca0u, kView = 0x450u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t holder = at<uint32_t>(kData_Ptr_GameHolder_t233);
    const int32_t index = static_cast<int32_t>(at<uint32_t>(holder + kIndex));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    const uint32_t unit = Game_GetTableWord178(gptr<void>(holder), index);
#else
    const uint32_t unit = Game_GetTableWord174(gptr<void>(holder), index);
#endif
    const uint32_t part = at<uint32_t>(unit + kPart);
    const uint32_t slot = at<uint32_t>(part) + 0xa8u;
    const uint32_t adjusted = t233::adjusted(part, slot);
    const uint32_t function = at<uint32_t>(slot + 4u);
    const uint32_t node = static_cast<uint32_t>(
        ::ga2::call<uint64_t(uint64_t, uint64_t)>(function, t233::sx(adjusted), t233::sx(part)));
    const uint32_t info = at<uint32_t>(node + 0x20u);
    const uint32_t flag = at<uint32_t>(unit + kFlag);
    field<float>(self, 0x160) = field<float>(gptr<void>(info), 0x24) * ::ga2::floatFromBits(0x3fe66666u);
    if (flag == 0u)
    {
        field<uint32_t>(self, 0x164) = 0u;
        field<uint32_t>(self, 0x168) = 0x41200000u;
    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t view = Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_GameHolder_t233)));
#else
    const uint32_t view = at<uint32_t>(at<uint32_t>(kData_Ptr_GameHolder_t233) + kView);
#endif
    if (view == 1u)
        Common_ApplyViewObject_C00448(self);
}

// orig zettai 0x001e5e90, mugen-1 0x001fe570, mugen-2 0x001e7938, eigou-1 0x00208da8, eigou-2 0x001ff150; cluster C03694
// While the planes word is set, classifies `self` against `planes` (0: nothing to draw, returns 0) and keeps the depth
// state (render state 4) at 1 exactly for the answer 1 while the select word is set, else 0; `state` holds the current
// value. Then counts the draw with the depth test on or off and returns 1. Frame 0x10: s0 +0, ra +8.
int32_t Game_SelectDepthAndCount_C03694(uint64_t self, uint64_t planes, gptr<uint32_t> state)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    if (at<uint32_t>(kData_Word_ClassifyPlanes_t233) != 0u)
    {
        const int32_t answer = Game_ClassifyWorldSphere_C03686(self, planes);
        if (answer == 0)
            return 0;
        uint32_t want = 0u;
        if (at<uint32_t>(kData_Word_ZSelect_t233) != 0u)
            want = answer == 1 ? 1u : 0u;
        if (want != at<uint32_t>(state.addr))
        {
            at<uint32_t>(state.addr) = want;
            (void)Gs_SetZState(4u, want);
        }
    }
    const uint32_t counter = at<uint32_t>(state.addr) != 0u ? kData_Word_CountOn_t233 : kData_Word_CountOff_t233;
    at<uint32_t>(counter) = at<uint32_t>(counter) + 1u;
    return 1;
}

// orig zettai 0x001da698, mugen-1 0x001f2d38, mugen-2 0x001dc140, eigou-1 0x001fd070, eigou-2 0x001f3918; cluster C03513
// Without an emitter at +0x20 returns 0. Else updates the emitter; while the limit +0x28 is positive the time +0x24 is
// advanced by dt and held at the limit. Returns 0 once the emitter is finished (C03526) or the limit was reached, else 1.
// Frame 0x20: s0 +0, s1 +8, ra +0x10, f20 +0x18.
uint32_t AdvMode_CParticleEffect_vfn_4_C03513(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    ::ga2::store<uint32_t>(frame.addr() + 0x18u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t emitter = field<uint32_t>(self, 0x20);
    if (emitter == 0u)
        return 0u;
    bool reached = false;
    Game_UpdateEmitter_C03519(gptr<void>(emitter), dt);
    const float limit = field<float>(self, 0x28);
    if (0.0f < limit)
    {
        const float time = field<float>(self, 0x24) + dt;
        field<float>(self, 0x24) = time;
        if (limit <= time)
        {
            field<float>(self, 0x24) = limit;
            reached = true;
        }
    }
    if (C03526(gptr<void>(field<uint32_t>(self, 0x20))) != 0u)
        return 0u;
    return reached ? 0u : 1u;
}
GA2_END_DISC_NS
