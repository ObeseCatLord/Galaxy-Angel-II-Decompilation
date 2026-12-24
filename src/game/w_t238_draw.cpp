// t238: draw callbacks. The object arrives in a3 or t0; the registers before it are not read. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t238.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x001bb990, mugen-1 0x001bd4d8, mugen-2 0x001bd430, eigou-1 0x001c3000, eigou-2 0x001be070; cluster C02771
// Draw callback: the sprite object (a3) is drawn. Frame 0x10: ra +0. The dossier's block goes on with a routine of its own behind
// the return (a destroy callback).
void Game_DrawSpriteCallback_C02771(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, gptr<void> sprite)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x001aa610, mugen-1 0x001b8648, mugen-2 0x001ac0b0, eigou-1 0x001be0b0, eigou-2 0x001b91e0; cluster C02692
// Draw callback (a3 sprite, t0 owner): zettai / mugen-2 draw when the two counters +0x1e4 / +0x1e8 of the record at owner +0x13c are
// equal; the others draw when the second (+0x21c, eigou-1 +0x228) is not below the first (+0x218, eigou-1 +0x224) of the record at
// +0x10c (signed). Frame 0x10: ra +0.
void Game_DrawSpriteWhenFull_C02692(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, gptr<void> sprite, gptr<void> owner)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
#if GA2_FAMILY_IS(A)
    const uint32_t record = at<uint32_t>(owner.addr + 0x13cu);
    const uint32_t first = at<uint32_t>(record + 0x1e4u);
    if (at<uint32_t>(record + 0x1e8u) != first)
        return;
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFirst = 0x224u, kSecond = 0x228u;
#else
    constexpr uint32_t kFirst = 0x218u, kSecond = 0x21cu;
#endif
    const uint32_t record = at<uint32_t>(owner.addr + 0x10cu);
    const int32_t first = static_cast<int32_t>(at<uint32_t>(record + kFirst));
    if (static_cast<int32_t>(at<uint32_t>(record + kSecond)) < first)
        return;
#endif
    Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x001da748, mugen-1 0x001f2de8, mugen-2 0x001dc1f0, eigou-1 0x001fd120, eigou-2 0x001f39c8; cluster C03515
// When the panel +0x20 is set, selects view object 1 of the model system's +0xc and draws the panel with alpha
// (total +0x28 - elapsed +0x24) / total, or 1 when total is not above 0. Frame 0x10: s0 +0, ra +8.
void Game_DrawFadingPanel_C03515(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t object = self.addr;
    if (at<uint32_t>(object + 0x20u) == 0u)
        return;
    Common_SelectViewObject_C00463(gptr<void>(at<uint32_t>(at<uint32_t>(kData_Ptr_ModelSystem_t238) + 0xcu)), 1);
    float alpha = 1.0f;
    const float total = at<float>(object + 0x28u);
    if (0.0f < total)
        alpha = ::ga2::fdivS(total - at<float>(object + 0x24u), total);
    Game_DrawAlphaQuads_C03520(gptr<void>(at<uint32_t>(object + 0x20u)), alpha);
}

// orig zettai 0x001e3ff8, mugen-1 0x001fc618, mugen-2 0x001e5aa0, eigou-1 0x00206e50, eigou-2 0x001fd1f8; cluster C03659
// Draw callback: the history panel object arrives in t0. Frame 0x10: ra +0.
void Game_DrawHistoryPanelCallback_C03659(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, uint64_t unk_a3, gptr<void> self)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    (void)unk_a3;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    Game_DrawHistoryPanel_C03649(self);
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x001531b8, eigou-1 0x00154d10, eigou-2 0x00153dd0; cluster C01328
// Draw callback (self, sprite in t0): when the number +0xf4 (eigou-1 +0x128) is set, draws it from self +0x14 at the sprite's
// position (x +0x1c, y +0x18), advance 15, scale 1, alpha the sprite's byte +0x13 over 255. Frame 0x10: ra +0.
void Game_DrawNumberOnSprite_C01328(gptr<void> self, uint64_t unk_a1, uint64_t unk_a2, uint64_t unk_a3, gptr<void> sprite)
{
    (void)unk_a1;
    (void)unk_a2;
    (void)unk_a3;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kNumber = 0x128u;
#else
    constexpr uint32_t kNumber = 0xf4u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t number = at<uint32_t>(self.addr + kNumber);
    if (number == 0u)
        return;
    const uint32_t record = sprite.addr;
    const float alpha = ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(at<uint8_t>(record + 0x13u))), 255.0f);
    const float y = at<float>(record + 0x18u);
    const float x = at<float>(record + 0x1cu);
    Game_DrawNumber_C01315(gptr<void>(self.addr + 0x14u), 1, static_cast<int64_t>(static_cast<int32_t>(number)), -1, 0, x, y,
                           15.0f, 1.0f, alpha);
}
#endif
GA2_END_DISC_NS
