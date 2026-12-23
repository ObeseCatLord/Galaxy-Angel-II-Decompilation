// Wave t211, game: sprite draw callbacks that draw the sprite's quad themselves: a gauge that shortens the sprite from
// the bottom (C02307) and a pulsing picture (C02763). Names descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t211.h"
#include "ga2/fpu.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    struct Rect211
    {
        float left, top, width, height;
    };

    // The colour arguments (R, G, B, A, each halved rounding up) and the rectangle drawn into the textured record
    // (the caller then copies it out) or, without a texture, the flat one.
    bool quad211(uint32_t texture, uint32_t r, uint32_t g, uint32_t b, uint32_t a, const Rect211 &at)
    {
        if (texture != 0u)
        {
            (void)Axl_SetRasterTextureState_C04711(
                static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(texture))), 0);
            Axl_SetRecordBytes_2cf4a0(r, g, b, a);
            const uint32_t width = Axl_GetU16_54(gptr<void>(texture));
            const uint32_t height = Axl_GetU16_56(gptr<void>(texture));
            Axl_SetRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
            Axl_SetRecordCorners4_2cf4a0(0u, at.left, at.top, at.left + at.width, at.top + at.height);
            return true;
        }
        Axl_SetRecordBytes_2cf4e0(r, g, b, a);
        Axl_SetRecordCorners4_2cf4e0(0u, at.left, at.top, at.left + at.width, at.top + at.height);
        (void)Axl_CopyFloatBlock3ToPacket();
        return false;
    }

    uint32_t half211(uint32_t channel) { return (channel + 1u) >> 1; }
}

// orig zettai 0x0018a3e8, mugen-1 0x00197a00, mugen-2 0x0018be88, eigou-1 0x0019d0b0, eigou-2 0x00198560; cluster C02307
// a2 = 4 / 5 / 6 names one of the unit's three gauges (flag, maximum, value). While the gauge is on and not full, lowers
// the sprite's bottom edge to 1 - value/maximum of its height (written back to +0x1C) and draws it: in its own colour
// bytes below 0.9 and for a2 = 6, else in the warning colour (zettai / mugen-2 step it through four colours here).
void Game_DrawGaugeShade_C02307(uint32_t unused_a0, uint32_t unused_a1, int64_t which, gptr<void> sprite, gptr<void> object)
{
    (void)unused_a0, (void)unused_a1;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlag[3] = {0x214u, 0x220u, 0x22cu};
    constexpr uint32_t kMax[3] = {0x200u, 0x218u, 0x224u};
    constexpr uint32_t kValue[3] = {0x208u, 0x21cu, 0x228u};
    constexpr uint32_t kWarning = 0x504u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kFlag[3] = {0x208u, 0x214u, 0x220u};
    constexpr uint32_t kMax[3] = {0x200u, 0x20cu, 0x218u};
    constexpr uint32_t kValue[3] = {0x204u, 0x210u, 0x21cu};
    constexpr uint32_t kWarning = 0x464u;
#else
    constexpr uint32_t kFlag[3] = {0x1d4u, 0x1e0u, 0x1ecu};
    constexpr uint32_t kMax[3] = {0x1ccu, 0x1d8u, 0x1e4u};
    constexpr uint32_t kValue[3] = {0x1d0u, 0x1dcu, 0x1e8u};
#endif
    const uint32_t s = sprite.addr;
    bool textured = false;
    {
        ::ga2::GuestFrame frame(0x50u);
        for (unsigned n = 0; n < 5u; ++n)
            w114::save(frame, 8u * n, w114::kS0 + n);
        w114::save(frame, 0x28u, w114::kRa);
        R5900Context *const ctx = ::ga2::g_env.ctx;
        for (unsigned n = 0; n < 4u; ++n) // f23..f20 at +0x48 down to +0x30
            ::ga2::store<float>(frame.addr() + 0x30u + 8u * n, ctx->f[20u + n]);

        float level = 1.0f;
        const uint32_t unit = ::ga2::load<uint32_t>(object.addr + 0xa0u);
        if (unit != 0u && which >= 4 && which <= 6)
        {
            const auto gauge = static_cast<uint32_t>(which - 4);
            if (::ga2::load<uint32_t>(unit + kFlag[gauge]) != 0u)
            {
                const auto maximum = static_cast<float>(::ga2::load<int32_t>(unit + kMax[gauge]));
                const auto value = static_cast<float>(::ga2::load<int32_t>(unit + kValue[gauge]));
                level = level - ::ga2::fdivS(value, maximum);
            }
        }
        if (level == 1.0f)
            return;

        const float bottom = ::ga2::load<float>(s + 0x1cu);
        const float top = ::ga2::load<float>(s + 0x14u);
        float cut = bottom - top;
        const float leftEdge = ::ga2::load<float>(s + 0x18u);
        const bool low = level < 0x1.cccccc0000000p-1f; // 0x3F666666
        const float pivotX = ::ga2::load<float>(s + 0x24u);
        const float rightEdge = ::ga2::load<float>(s + 0x20u);
        const float x = top + pivotX;
        const float scaleX = ::ga2::load<float>(s + 0x38u);
        cut = cut * level;
        const float pivotY = ::ga2::load<float>(s + 0x28u);
        const float spanY = rightEdge - leftEdge;
        const float scaleY = ::ga2::load<float>(s + 0x3cu);
        const float originX = pivotX * scaleX;
        const float originY = pivotY * scaleY;
        const float newBottom = bottom - cut;
        const float height = spanY * scaleY;
        const float y = leftEdge + pivotY;
        const float spanX = newBottom - top;
        ::ga2::store<float>(s + 0x1cu, newBottom);
        const float width = spanX * scaleX;

        uint32_t colour;
        if (low || which == 6)
        {
            colour = (static_cast<uint32_t>(::ga2::load<uint8_t>(s + 0x10u)) << 16) |
                     (static_cast<uint32_t>(::ga2::load<uint8_t>(s + 0x13u)) << 24) |
                     (static_cast<uint32_t>(::ga2::load<uint8_t>(s + 0x11u)) << 8) |
                     static_cast<uint32_t>(::ga2::load<uint8_t>(s + 0x12u));
        }
        else
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            const uint32_t now = ::ga2::load<uint32_t>(kData_Word_PulseColour_t211);
            if (now == 0xffff00ffu)
                ::ga2::store<uint32_t>(kData_Word_PulseColour_t211, 0xffffff00u);
            else if (now == 0xffffff00u)
                ::ga2::store<uint32_t>(kData_Word_PulseColour_t211, 0xffffffffu);
            else if (now == 0xffffffffu)
                ::ga2::store<uint32_t>(kData_Word_PulseColour_t211, 0xff00ffffu);
            else if (now == 0xff00ffffu)
                ::ga2::store<uint32_t>(kData_Word_PulseColour_t211, 0xffff00ffu);
            colour = ::ga2::load<uint32_t>(kData_Word_PulseColour_t211);
#else
            colour = ::ga2::load<uint32_t>(::ga2::load<uint32_t>(kData_Ptr_Game_t211) + kWarning);
#endif
        }
        const uint32_t texture = ::ga2::load<uint32_t>(s + 0xcu);
        const Rect211 at{x - originX, y - originY, width, height};
        textured = quad211(texture, half211((colour >> 16) & 0xffu), half211((colour >> 8) & 0xffu),
                           half211(colour & 0xffu), half211(colour >> 24), at);
    }
    if (textured) // a tail jump of the original
        (void)Axl_CopyRecordTail_C04798();
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001bca50, eigou-1 0x001c2578, eigou-2 0x001bd5e8; cluster C02763 (no zettai, mugen-2)
// While the game's word +0x700 has bit 2, draws the sprite with its colour bytes and alpha = byte +0x12 scaled by
// |cos(phase)|.
void Game_DrawPulsingSprite_C02763(uint32_t unused_a0, uint32_t unused_a1, uint32_t unused_a2, gptr<void> sprite)
{
    (void)unused_a0, (void)unused_a1, (void)unused_a2;
    const uint32_t s = sprite.addr;
    bool textured = false;
    {
        ::ga2::GuestFrame frame(0x50u);
        for (unsigned n = 0; n < 5u; ++n)
            w114::save(frame, 8u * n, w114::kS0 + n);
        w114::save(frame, 0x28u, w114::kRa);
        R5900Context *const ctx = ::ga2::g_env.ctx;
        for (unsigned n = 0; n < 4u; ++n)
            ::ga2::store<float>(frame.addr() + 0x30u + 8u * n, ctx->f[20u + n]);

        if (Game_TestWord700Bit2(gptr<void>(::ga2::load<uint32_t>(kData_Ptr_Game_t211))) == 0u)
            return;
        const uint32_t red = ::ga2::load<uint8_t>(s + 0x10u);
        const uint32_t green = ::ga2::load<uint8_t>(s + 0x11u);
        const float phase = ::ga2::load<float>(kData_Float_PulsePhase_t211);
        const uint32_t blue = ::ga2::load<uint8_t>(s + 0x12u);
        const uint32_t rgb = (red << 16) | (green << 8) | blue;
        const float peak = static_cast<float>(static_cast<int32_t>(blue));
        const float scaled = peak * std::fabs(Libc_cosf(phase));
        uint32_t alpha;
        if (!(2147483648.0f <= scaled))
            alpha = static_cast<uint32_t>(::ga2::cvtWS(scaled));
        else
            alpha = static_cast<uint32_t>(::ga2::cvtWS(scaled - 2147483648.0f)) | 0x80000000u;
        const uint32_t colour = rgb | (alpha << 24);

        const float left = ::ga2::load<float>(s + 0x14u);
        const float scaleX = ::ga2::load<float>(s + 0x38u);
        const float top = ::ga2::load<float>(s + 0x18u);
        const float scaleY = ::ga2::load<float>(s + 0x3cu);
        const float pivotX = ::ga2::load<float>(s + 0x24u);
        const float pivotY = ::ga2::load<float>(s + 0x28u);
        const float right = ::ga2::load<float>(s + 0x1cu);
        const float originX = pivotX * scaleX;
        const float bottom = ::ga2::load<float>(s + 0x20u);
        const float originY = pivotY * scaleY;
        const float spanX = right - left;
        const uint32_t texture = ::ga2::load<uint32_t>(s + 0xcu);
        const float spanY = bottom - top;
        const float x = left + pivotX;
        const float y = top + pivotY;
        const Rect211 at{x - originX, y - originY, spanX * scaleX, spanY * scaleY};
        textured = quad211(texture, half211(rgb >> 16), half211((colour >> 8) & 0xffu), half211(colour & 0xffu),
                           half211(colour >> 24), at);
    }
    if (textured)
        (void)Axl_CopyRecordTail_C04798();
}
#endif

GA2_END_DISC_NS
