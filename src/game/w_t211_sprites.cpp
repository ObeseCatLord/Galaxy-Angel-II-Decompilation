// Wave t211, game: two more sprite draw callbacks, one attaching a CLUT image by the frame parity and one showing the
// sprite while a gauge of the selected unit is full. Names descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t211.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x001830b0, mugen-1 0x0018ec38, mugen-2 0x00184b50, eigou-1 0x00194298, eigou-2 0x0018f798; cluster C02202
// Attaches one of the object's two CLUT images (bit 0 of the state word +0x40) to the sprite's texture (+0xC), selects
// the texture and draws the sprite.
void Game_DrawSpriteWithClutByFrame_C02202(uint32_t unused_a0, uint32_t unused_a1, uint32_t unused_a2, gptr<void> sprite,
                                           gptr<void> object)
{
    (void)unused_a0, (void)unused_a1, (void)unused_a2;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kImages = 0xb24u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kImages = 0xa1cu;
#else
    constexpr uint32_t kImages = 0x938u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t which = Axl_GetStateWord40() & 1u;
    const uint32_t texture = ::ga2::load<uint32_t>(sprite.addr + 0xcu);
    const uint32_t image = ::ga2::load<uint32_t>(object.addr + which * 4u + kImages);
    (void)AxlTexAttachClutImage(gptr<void>(texture), gptr<void>(image));
    const int32_t again = ::ga2::load<int32_t>(sprite.addr + 0xcu);
    (void)Axl_SetRasterTextureState_C04711(static_cast<uint64_t>(static_cast<int64_t>(again)), 0);
    Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x001a5760, mugen-1 0x001b3160, mugen-2 0x001a7200, eigou-1 0x001b8c18, eigou-2 0x001b3cf8; cluster C02641
// State 0 (the game's state word): while C02323 of the panel record says 2, take the unit of the selection record (kind
// +8 = 1 or 2: the one at +0x2C, else +0x28) and draw when its gauge is full (not now < max). State 1: the same for the
// record at object +0x120 (zettai / mugen-2: now == max).
void Game_DrawSpriteWhenGaugeFull_C02641(uint32_t unused_a0, uint32_t unused_a1, uint32_t unused_a2, gptr<void> sprite,
                                         gptr<void> object)
{
    (void)unused_a0, (void)unused_a1, (void)unused_a2;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kPanel = 0x52cu, kSelection = 0x514u;
    constexpr uint32_t kShown = 0x364u, kEnabled = 0x1ecu, kMax = 0x1e4u, kNow = 0x1e8u;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t part = object.addr + 0x60u;
    const auto state = static_cast<int32_t>(Game_GetWord448(gptr<void>(::ga2::load<uint32_t>(kData_Ptr_Game_t211))));
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0x4f0u, kPanel = 0x5dcu, kSelection = 0x5c4u;
    constexpr uint32_t kShown = 0x3ecu, kEnabled = 0x22cu, kMax = 0x224u, kNow = 0x228u;
#else
    constexpr uint32_t kState = 0x450u, kPanel = 0x53cu, kSelection = 0x524u;
    constexpr uint32_t kShown = 0x3bcu, kEnabled = 0x220u, kMax = 0x218u, kNow = 0x21cu;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t part = object.addr + 0x60u;
    const int32_t state = ::ga2::load<int32_t>(::ga2::load<uint32_t>(kData_Ptr_Game_t211) + kState);
#endif
    if (state == 0)
    {
        const uint32_t panel = ::ga2::load<uint32_t>(::ga2::load<uint32_t>(kData_Ptr_Game_t211) + kPanel);
        const uint32_t answer = Game_GetWord8C(gptr<void>(panel));
        if (answer != 2u)
            return;
        const uint32_t selection = ::ga2::load<uint32_t>(::ga2::load<uint32_t>(kData_Ptr_Game_t211) + kSelection);
        const uint32_t kind = ::ga2::load<uint32_t>(selection + 0x8u);
        const uint32_t unit = ::ga2::load<uint32_t>(selection + ((kind == 1u || kind == 2u) ? 0x2cu : 0x28u));
        if (unit == 0u || ::ga2::load<uint32_t>(unit + kShown) == 0u || ::ga2::load<uint32_t>(unit + kEnabled) == 0u)
            return;
        const int32_t max = ::ga2::load<int32_t>(unit + kMax);
        const int32_t now = ::ga2::load<int32_t>(unit + kNow);
        if (!(now < max))
            Common_DrawSpriteObject_C00527(sprite);
    }
    else if (state == 1)
    {
        const uint32_t record = ::ga2::load<uint32_t>(part + 0xc0u);
        const int32_t max = ::ga2::load<int32_t>(record + kMax);
        const int32_t now = ::ga2::load<int32_t>(record + kNow);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        if (now == max)
#else
        if (!(now < max))
#endif
            Common_DrawSpriteObject_C00527(sprite);
    }
}

GA2_END_DISC_NS
