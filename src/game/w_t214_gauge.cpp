// t214: the palette of a gauge sprite. Names are descriptive.
#include "game/w_t214_common.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // value * 99 / full + 1; 0 when the value is not above 0, else at least 1
    int32_t percent214(int32_t value, int32_t full)
    {
        const int32_t scaled = static_cast<int32_t>(static_cast<uint32_t>(value) * 99u);
        int32_t quotient;
        if (full == 0)
            quotient = scaled < 0 ? 1 : -1; // the R5900 div result; the original has a `break` here
        else if (full == -1)
            quotient = static_cast<int32_t>(0u - static_cast<uint32_t>(scaled));
        else
            quotient = scaled / full;
        const int32_t level = static_cast<int32_t>(static_cast<uint32_t>(quotient) + 1u);
        if (!(value > 0))
            return 0;
        return level > 0 ? level : 1;
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // the low-level colour cycle: 0xffff00ff, 0xffffff00, 0xffffffff, 0xff00ffff, one step per call
    void cycle214(uint32_t address)
    {
        const uint32_t now = load<uint32_t>(address);
        if (now == 0xffff00ffu)
            store<uint32_t>(address, 0xffffff00u);
        else if (now == 0xffffff00u)
            store<uint32_t>(address, 0xffffffffu);
        else if (now == 0xffffffffu)
            store<uint32_t>(address, 0xff00ffffu);
        else if (now == 0xff00ffffu)
            store<uint32_t>(address, 0xffff00ffu);
    }
#endif
}

// orig zettai 0x001a8960, mugen-1 0x001b62c8, mugen-2 0x001aa400, eigou-1 0x001bbd80, eigou-2 0x001b6e60; cluster C02676
// descriptive name: draws the gauge sprite `sprite` (Common_DrawSpriteObject_C00527) after, for the kind 8 or 9 and with
// the owner's unit, repainting the palette of its picture: the first `level` entries of the index table (level: 0..100
// from the unit's value and maximum) get the colour of the level (31 and above: the kind's full colour; 11..30:
// 0x550000f0; 10 and below: the warning colour, which zettai and mugen-2 cycle here and the others copy from the game),
// the rest become 0. The palette of the drawn frame (bit 0 of Axl_GetStateWord40) is then attached to the sprite's
// texture. Frame 0x40. The first two arguments are not used.
void Game_DrawGaugeSprite_C02676(uint32_t, uint32_t, uint32_t kind, gptr<void> sprite, gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kUnit = 0x13cu, kImagesA = 0x150u, kImagesB = 0x158u, kValueA = 0x1d0u, kFullA = 0x1ccu,
                       kValueB = 0x1dcu, kFullB = 0x1d8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kUnit = 0x10cu, kImagesA = 0x118u, kImagesB = 0x120u, kValueA = 0x208u, kFullA = 0x200u,
                       kValueB = 0x21cu, kFullB = 0x218u;
#else
    constexpr uint32_t kUnit = 0x10cu, kImagesA = 0x118u, kImagesB = 0x120u, kValueA = 0x204u, kFullA = 0x200u,
                       kValueB = 0x210u, kFullB = 0x20cu;
#endif
    ::ga2::GuestFrame frame(0x40u);
    w214::save(frame, 0x0u, w114::kS0);
    w214::save(frame, 0x8u, w114::kS1);
    w214::save(frame, 0x10u, w114::kS2);
    w214::save(frame, 0x18u, w114::kS3);
    w214::save(frame, 0x20u, w114::kS4);
    w214::save(frame, 0x28u, w114::kS5);
    w214::save(frame, 0x30u, w114::kRa);
    const uint32_t base = self.addr;

    const uint32_t first = Axl_GetStateWord40() & 1u;
    const uint32_t imageA = load<uint32_t>(base + kImagesA + 4u * first);
    const uint32_t second = Axl_GetStateWord40() & 1u;
    const uint32_t unit = load<uint32_t>(base + kUnit);
    const uint32_t imageB = load<uint32_t>(base + kImagesB + 4u * second);

    if (unit != 0u && (kind == 8u || kind == 9u))
    {
        const bool other = kind == 9u;
        const uint32_t buffer = Axl_GetStateWord40() & 1u;
        const uint32_t record = load<uint32_t>(base + kUnit);
        const int32_t value = load<int32_t>(record + (other ? kValueB : kValueA));
        const int32_t full = load<int32_t>(record + (other ? kFullB : kFullA));
        const int32_t level = percent214(value, full);
        const bool low = level < 11;
        const uint32_t warning = kData_Word_GaugeColour_C02676_t214 + (other ? 4u : 0u);
        if (low)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            cycle214(warning);
#elif GA2_DISC_IS(EIGOU_1)
            store<uint32_t>(warning, load<uint32_t>(load<uint32_t>(kData_Ptr_ObjMgr_t214) + 0x504u));
#else
            store<uint32_t>(warning, load<uint32_t>(load<uint32_t>(kData_Ptr_ObjMgr_t214) + 0x464u));
#endif
        }
        const uint32_t slot = base + (other ? kImagesB : kImagesA) + 4u * buffer;
        const uint32_t table = kData_Table_GaugeIndex_C02676_t214;
        const uint32_t full31 = other ? 0x55f08c20u : 0x5520d0f0u;
        for (int32_t i = 0; i < level; ++i)
        {
            const uint32_t index = load<uint8_t>(table + static_cast<uint32_t>(i));
            if (!(level < 31))
                store<uint32_t>(load<uint32_t>(slot) + 4u * index, full31);
            else if (!low)
                store<uint32_t>(load<uint32_t>(slot) + 4u * index, 0x550000f0u);
            else
            {
                const uint32_t palette = load<uint32_t>(slot);
                store<uint32_t>(palette + 4u * index, load<uint32_t>(warning));
            }
        }
        if (level < 256)
        {
            const uint32_t palette = load<uint32_t>(slot);
            for (int32_t i = level; i < 256; ++i)
                store<uint32_t>(palette + 4u * load<uint8_t>(table + static_cast<uint32_t>(i)), 0u);
        }
        const uint32_t image = other ? imageB : imageA;
        (void)AxlTexAttachClutImage(gptr<void>(load<uint32_t>(sprite.addr + 0xcu)), gptr<void>(image));
        (void)Axl_SetRasterTextureState_C04711(w214::sx(load<uint32_t>(sprite.addr + 0xcu)), 0);
    }
    Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x001a8050, mugen-1 0x001b59a0, mugen-2 0x001a9af0, eigou-1 0x001bb458, eigou-2 0x001b6538; cluster C02674
// descriptive name: draws the lock-on frame sprite around the owner's screen position while the shared fade is not 0; the
// shared slide rises by 2 per call to 48 (reset at fade 0). Kinds 2 to 5 offset the sprite by the slide towards one
// corner; kind 7 (once the slide is 48) draws four copies turned by quarter turns with an alpha that rises and falls by
// 8 * min(fade, 1) per call. Frame 0x70: the stack angle +0, s0..s5 +0x10..+0x38, ra +0x40, f20..f24 +0x48..+0x68. The
// first two arguments are not used.
void Game_DrawLockFrame_C02674(uint32_t, uint32_t, uint32_t kind, gptr<void> sprite, gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kX = 0x140u, kY = 0x144u;
#else
    constexpr uint32_t kX = 0x110u, kY = 0x114u;
#endif
    ::ga2::GuestFrame frame(0x70u);
    w214::save(frame, 0x10u, w114::kS0);
    w214::save(frame, 0x18u, w114::kS1);
    w214::save(frame, 0x20u, w114::kS2);
    w214::save(frame, 0x28u, w114::kS3);
    w214::save(frame, 0x30u, w114::kS4);
    w214::save(frame, 0x38u, w114::kS5);
    w214::save(frame, 0x40u, w114::kRa);
    w214::saveF(frame, 0x68u, 24u);
    w214::saveF(frame, 0x60u, 23u);
    w214::saveF(frame, 0x58u, 22u);
    w214::saveF(frame, 0x50u, 21u);
    w214::saveF(frame, 0x48u, 20u);
    const uint32_t sp = frame.addr();
    const uint32_t s0 = sprite.addr;
    const uint32_t base = self.addr;

    if (load<float>(kData_Float_LockFade_C02674_t214) == 0.0f)
        store<float>(kData_Float_LockSlide_C02674_t214, 0.0f);
    else
    {
        float slide = load<float>(kData_Float_LockSlide_C02674_t214);
        if (!(slide == 48.0f))
            slide += 2.0f;
        store<float>(kData_Float_LockSlide_C02674_t214, slide);
    }

    float x = 0.0f, y = 0.0f;
    if (kind >= 2u && kind <= 5u)
    {
        const float slide = load<float>(kData_Float_LockSlide_C02674_t214);
        const float px = load<float>(base + kX);
        const float py = load<float>(base + kY);
        switch (kind)
        {
        case 2u:
            x = px - slide;
            y = py - slide;
            break;
        case 3u:
            x = ((px + 160.0f) - 96.0f) + slide;
            y = py - slide;
            break;
        case 4u:
            x = px - slide;
            y = ((py + 160.0f) - 96.0f) + slide;
            break;
        default:
            x = ((px + 160.0f) - 96.0f) + slide;
            y = ((py + 160.0f) - 96.0f) + slide;
            break;
        }
    }
    const float fade = load<float>(kData_Float_LockFade_C02674_t214);
    const float left = load<float>(s0 + 0x14u);
    const float top = load<float>(s0 + 0x18u);
    const float right = load<float>(s0 + 0x1cu) - left;
    const float bottom = load<float>(s0 + 0x20u) - top;
    const float scaleX = load<float>(s0 + 0x38u);
    const float scaleY = load<float>(s0 + 0x3cu);
    const uint32_t rgb = (static_cast<uint32_t>(load<uint8_t>(s0 + 0x10u)) << 16) |
                         (static_cast<uint32_t>(load<uint8_t>(s0 + 0x11u)) << 8) | load<uint8_t>(s0 + 0x12u);
    uint32_t colour = rgb | (static_cast<uint32_t>(load<uint8_t>(s0 + 0x13u)) << 24);
    const float width = right * scaleX;
    const float height = bottom * scaleY;
    if (fade == 0.0f)
    {
        store<uint32_t>(kData_Word_LockRising_C02674_t214, 1u);
        store<uint32_t>(kData_Word_LockAlpha_C02674_t214, 0u);
        return;
    }

    const auto draw = [&](float px, float py, float turn) {
        const uint32_t texture = load<uint32_t>(s0 + 0xcu);
        const float pivotX = load<float>(s0 + 0x24u);
        const float pivotY = load<float>(s0 + 0x28u);
        const float angleX = load<float>(s0 + 0x2cu);
        const float angleY = load<float>(s0 + 0x30u);
        store<float>(sp, turn);
        Common_DrawRotatedSprite_C02670(gptr<void>(texture), colour, 0u, px, py, width, height, pivotX, pivotY, angleX,
                                        angleY, turn);
    };
    if (kind != 7u)
    {
        draw(x, y, load<float>(s0 + 0x34u));
        return;
    }

    if (!(load<float>(kData_Float_LockSlide_C02674_t214) == 48.0f))
        return;
    if (load<uint32_t>(kData_Word_LockStarted_C02674_t214) == 0u)
    {
        store<uint32_t>(kData_Word_LockStarted_C02674_t214, 1u);
        store<float>(kData_Float_LockSpeed_C02674_t214, fade * 8.0f);
    }
    if (1.0f <= fade)
        store<float>(kData_Float_LockSpeed_C02674_t214, 8.0f);
    else
        store<float>(kData_Float_LockSpeed_C02674_t214, fade * 8.0f);

    {
        const uint32_t tinted = (static_cast<uint32_t>(load<uint8_t>(s0 + 0x10u)) << 16) |
                                (static_cast<uint32_t>(load<uint8_t>(s0 + 0x11u)) << 8) | load<uint8_t>(s0 + 0x12u);
        colour = tinted | (load<uint32_t>(kData_Word_LockAlpha_C02674_t214) << 24);
    }
    const float quarter = w214::fb(0x3fc90fdau);
    draw(load<float>(base + kX) - 48.0f, load<float>(base + kY) - 48.0f, load<float>(s0 + 0x34u));
    draw((load<float>(base + kX) - 48.0f) + 160.0f, load<float>(base + kY) - 48.0f, load<float>(s0 + 0x34u) + quarter);
    draw(load<float>(base + kX) - 48.0f, (load<float>(base + kY) - 48.0f) + 160.0f, load<float>(s0 + 0x34u) - quarter);
    {
        const float py = load<float>(base + kY) - 48.0f;
        const float px = load<float>(base + kX) - 48.0f;
        draw(px + 160.0f, py + 160.0f, load<float>(s0 + 0x34u) + w214::fb(0x40490fdau));
    }

    const uint32_t alphaAt = kData_Word_LockAlpha_C02674_t214, risingAt = kData_Word_LockRising_C02674_t214;
    bool turnAround = false;
    if (load<uint32_t>(risingAt) == 0u)
        turnAround = true;
    else if (!(load<uint32_t>(alphaAt) < 0xffu))
    {
        store<uint32_t>(risingAt, 0u);
        store<uint32_t>(alphaAt, 0xffu);
        turnAround = true;
    }
    if (turnAround && load<uint32_t>(alphaAt) == 0u)
    {
        store<uint32_t>(alphaAt, 0u);
        store<uint32_t>(risingAt, 1u);
    }
    const bool rising = load<uint32_t>(risingAt) != 0u;
    const float speed = load<float>(kData_Float_LockSpeed_C02674_t214);
    const float limit = w214::fb(0x4f000000u);
    const uint32_t step = limit <= speed ? static_cast<uint32_t>(::ga2::cvtWS(speed - limit)) | 0x80000000u
                                         : static_cast<uint32_t>(::ga2::cvtWS(speed));
    const uint32_t alpha = load<uint32_t>(alphaAt);
    store<uint32_t>(alphaAt, rising ? alpha + step : alpha - step);
    if (load<uint32_t>(kData_Word_LockHold_C02674_t214) == 0u)
    {
        store<uint32_t>(alphaAt, 0u);
        store<uint32_t>(risingAt, 1u);
    }
}
GA2_END_DISC_NS
