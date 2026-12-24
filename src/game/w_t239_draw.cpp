// t239: two sprite callbacks, a sprite placed on a CG object's rectangle and the draw slot of the SLG scene.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x0014a730; cluster C01169
// Moves the sprite's corners by the pair of floats at +0x40/+0x44 of the entry (stride 8, index word +0x74) that starts at
// +8, clears the sprite word +0x2c and draws it. Frame 0x10: ra +0.
void Game_DrawShiftedSprite_C01169(gptr<void> self, uint32_t unusedA1, uint32_t unusedA2, uint32_t unusedA3,
                                   gptr<void> sprite)
{
    (void)unusedA1;
    (void)unusedA2;
    (void)unusedA3;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    const uint32_t s = sprite.addr;
    const uint32_t entry = self.addr + 8u + (at<uint32_t>(self.addr + 0x74u) << 3u);
    const float top = at<float>(s + 0x18u);
    const float bottom = at<float>(s + 0x20u);
    const float left = at<float>(s + 0x14u);
    const float dy = at<float>(entry + 0x44u);
    const float dx = at<float>(entry + 0x40u);
    const float right = at<float>(s + 0x1cu);
    at<uint32_t>(s + 0x2cu) = 0u;
    at<float>(s + 0x20u) = bottom + dy;
    at<float>(s + 0x18u) = top + dy;
    at<float>(s + 0x1cu) = right + dx;
    at<float>(s + 0x14u) = left + dx;
    Common_DrawSpriteObject_C00527(sprite);
}
#endif

// orig zettai 0x00148828, mugen-1 0x0014b6c0, mugen-2 0x00149090, eigou-1 0x0014ca08, eigou-2 0x0014c248; cluster C01241
// CScene_Slg::vfn_3: unless the state word of the scene object is 6, draws the layered image (holder +8), the sprite list
// (holder +4) and then calls C01734 on the scene object if there is one. Frame 0x10: s0 +0, ra +8.
void CScene_Slg_vfn_3(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kState = 0x16cu;
#else
    constexpr uint32_t kState = 0x170u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t s = self.addr;
    if (at<uint32_t>(at<uint32_t>(at<uint32_t>(s + 8u)) + kState) == 6u)
        return;
    AxlPlgSetPlugInID(1u);
    Game_DrawLayeredImage_C01618(gptr<void>(at<uint32_t>(s + 8u) + 8u));
    Common_DrawSpriteList_C00557(gptr<void>(at<uint32_t>(at<uint32_t>(s + 8u) + 4u)));
    const uint32_t scene = at<uint32_t>(at<uint32_t>(s + 8u));
    if (scene != 0u)
        (void)Game_PickFloatClearWord(gptr<void>(scene));
}

// orig zettai 0x00153e08, mugen-1 0x00157d88, mugen-2 0x00154700, eigou-1 0x00159d38, eigou-2 0x00158bf8; cluster C01382
// Puts the rectangle of the CG object of the current index (manager word +0) into the sprite's corners (+0x14..+0x23) and
// draws it. mugen-1 and the eigou discs do nothing when the index is not below the table's size (signed).
// Frame 0x20: the rectangle +0, s0 +0x10, ra +0x18.
void Game_DrawSpriteOnCgRect_C01382(gptr<void> self, uint32_t unusedA1, uint32_t unusedA2, uint32_t unusedA3,
                                    gptr<void> sprite)
{
    (void)unusedA1;
    (void)unusedA2;
    (void)unusedA3;
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kIndex = 0xd00u, kTable = 0x6cu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kIndex = 0xe3cu, kTable = 0xecu;
    constexpr int32_t kCount = 0x25;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIndex = 0x10a8u, kTable = 0x94u;
    constexpr int32_t kCount = 0x2d;
#else
    constexpr uint32_t kIndex = 0xe40u, kTable = 0x7cu;
    constexpr int32_t kCount = 0x25;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t index = at<uint32_t>(self.addr + kIndex);
#if !GA2_FAMILY_IS(A)
    if (!(static_cast<int32_t>(index) < kCount))
        return;
#endif
    const uint32_t manager = at<uint32_t>(self.addr);
    const uint32_t object = at<uint32_t>(self.addr + (index << 2u) + kTable);
    (void)Cg_GetRect(gptr<void>(manager), gptr<void>(object), gptr<float>(frame.addr()));
    const uint32_t r0 = at<uint32_t>(frame.addr());
    const uint32_t r1 = at<uint32_t>(frame.addr() + 4u);
    const uint32_t r2 = at<uint32_t>(frame.addr() + 8u);
    const uint32_t r3 = at<uint32_t>(frame.addr() + 12u);
    at<uint32_t>(sprite.addr + 0x14u) = r0;
    at<uint32_t>(sprite.addr + 0x18u) = r1;
    at<uint32_t>(sprite.addr + 0x1cu) = r2;
    at<uint32_t>(sprite.addr + 0x20u) = r3;
    Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x001aa570, mugen-1 0x001b85a8, mugen-2 0x001ac010, eigou-1 0x001be010, eigou-2 0x001b9140; cluster C02690
// Sprite callback: when the whole register a2 is 10, cuts the sprite's width (+0x14 to +0x1c) to twice the ratio of two
// counts of the owner's record (word +0x60 then +0xdc; mugen-1 and the eigou discs +0xac) and draws it. Frame 0x10: ra +0.
void Game_DrawGaugeSprite_C02690(uint32_t unusedA0, uint32_t unusedA1, uint64_t kind, gptr<void> sprite, gptr<void> owner)
{
    (void)unusedA0;
    (void)unusedA1;
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kRecord = 0xdcu, kTotal = 0x1e4u, kCurrent = 0x1e8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kRecord = 0xacu, kTotal = 0x224u, kCurrent = 0x228u;
#else
    constexpr uint32_t kRecord = 0xacu, kTotal = 0x218u, kCurrent = 0x21cu;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    if (kind != 10u)
        return;
    const uint32_t s = sprite.addr;
    const uint32_t record = at<uint32_t>(owner.addr + 0x60u + kRecord);
    const float right = at<float>(s + 0x1cu);
    const float total = static_cast<float>(at<int32_t>(record + kTotal));
    const float current = static_cast<float>(at<int32_t>(record + kCurrent));
    const float left = at<float>(s + 0x14u);
    float ratio = ::ga2::fdivS(current, total);
    ratio = ratio + ratio;
    const float cut = (right - left) * (1.0f - ratio);
    at<float>(s + 0x1cu) = right - cut;
    Common_DrawSpriteObject_C00527(sprite);
}
GA2_END_DISC_NS
