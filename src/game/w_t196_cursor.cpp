// t196: the draw of a sprite with its blink overlay and its sub sprite.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace
{
    float int196(uint32_t address) { return static_cast<float>(load<int32_t>(address)); }

    // One textured rectangle with its right bottom corner (mirrored: the left edge is x - width): texture at `entry`.
    void sprite196(uint32_t target, uint32_t texture, float x, float y, bool mirrored)
    {
        const uint32_t width = Axl_GetU16_54(gptr<void>(load<uint32_t>(texture)));
        const uint32_t height = Axl_GetU16_56(gptr<void>(load<uint32_t>(texture)));
        (void)Axl_SetRasterTextureState_C04711(
            static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(texture))), 0);
        Axl_SetRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
        const float w = static_cast<float>(static_cast<int32_t>(width)), h = static_cast<float>(static_cast<int32_t>(height));
        if (mirrored)
            Axl_SetRecordCorners4_2cf4a0(target, x, y, x - w, y + h);
        else
            Axl_SetRecordCorners4_2cf4a0(target, x, y, x + w, y + h);
        (void)Axl_CopyRecordTail_C04798();
    }
}

// orig zettai 0x001d1870, mugen-2 0x001d3310; cluster C07191
// Draws the object's texture (+8) at (x, y) moved by its offsets (+0x0c, +0x10; bit 2 of the flags mirrors). At full
// alpha (1.0) it adds the blink overlay (mode 2 at +0x34: the frame of the blink time +0x98 from the table; entries of
// 12 bytes from +0x2c, built by C03325 when empty) and then the sub sprite +0xa0 (entries from +0x44). Frame 0x60.
void Game_DrawCursorSprite_C07191(gptr<void> self, uint32_t target, float x, float y, float alpha)
{
    ::ga2::GuestFrame frame(0x60u);
    for (uint32_t i = 0; i < 6u; ++i)
        w114::save(frame, 8u * i, 16u + i);
    w114::save(frame, 0x30u, w114::kRa);
    store<float>(frame.addr() + 0x38u, ::ga2::g_env.ctx->f[20]);
    store<float>(frame.addr() + 0x40u, ::ga2::g_env.ctx->f[21]);
    store<float>(frame.addr() + 0x48u, ::ga2::g_env.ctx->f[22]);
    store<float>(frame.addr() + 0x50u, ::ga2::g_env.ctx->f[23]);

    const uint32_t at = self.addr;
    const bool mirrored = ((load<int32_t>(at) >> 2) & 1) != 0;
    if (mirrored)
        x = x + int196(at + 0xcu);
    else
        x = x - int196(at + 0xcu);
    y = y - int196(at + 0x10u);
    const uint32_t level = static_cast<uint32_t>(::ga2::cvtWS(alpha * 128.0f));
    Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, level);
    const uint32_t width = Axl_GetU16_54(gptr<void>(load<uint32_t>(at + 8u)));
    const uint32_t height = Axl_GetU16_56(gptr<void>(load<uint32_t>(at + 8u)));
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Axl_SetRasterTextureState_C04711(static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(at + 8u))), 0);
    Axl_SetRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
    {
        const float w = static_cast<float>(static_cast<int32_t>(width)), h = static_cast<float>(static_cast<int32_t>(height));
        if (mirrored)
            Axl_SetRecordCorners4_2cf4a0(target, x, y, x - w, y + h);
        else
            Axl_SetRecordCorners4_2cf4a0(target, x, y, x + w, y + h);
    }
    (void)Axl_CopyRecordTail_C04798();

    if (!(alpha == 1.0f))
        return;
    if (load<int16_t>(at + 0x34u) == 2 && 0.0f < load<float>(at + 0x98u))
    {
        int32_t index = ::ga2::cvtWS(load<float>(at + 0x98u) * 60.0f);
        if (index < 0)
            index = 0;
        else if (index >= 11)
            index = 10;
        const uint32_t entryAt = kData_Tab_BlinkIndex_t196 + static_cast<uint32_t>(index);
        const int32_t first = load<int8_t>(entryAt);
        if (first != 0)
        {
            uint8_t raw = load<uint8_t>(entryAt);
            if (load<uint32_t>(static_cast<uint32_t>(first * 12) + at + 0x2cu) == 0u)
            {
                ReturnImmediately_C03325();
                raw = load<uint8_t>(entryAt);
            }
            const int32_t frameIndex = static_cast<int8_t>(raw);
            const uint32_t overlay = at + static_cast<uint32_t>(frameIndex * 12) + 0x2cu;
            const float overlayX = mirrored ? x - int196(overlay + 4u) : x + int196(overlay + 4u);
            const float overlayY = y + int196(overlay + 8u);
            sprite196(target, overlay, overlayX, overlayY, mirrored);
        }
    }

    const uint32_t sub = load<uint32_t>(at + 0xa0u);
    if (sub == 0u)
        return;
    const uint32_t entry = at + sub * 12u + 0x44u;
    const float subX = mirrored ? x - int196(entry + 4u) : x + int196(entry + 4u);
    const float subY = y + int196(entry + 8u);
    sprite196(target, entry, subX, subY, mirrored);
}
#endif
GA2_END_DISC_NS
