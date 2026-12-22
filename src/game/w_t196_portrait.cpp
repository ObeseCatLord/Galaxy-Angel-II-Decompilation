// Wave t196, game: drawing a character picture (body, blinking eyes, mouth) into a depth cleared scratch target and
// putting it on screen, optionally clipped to a window record. The mugen-1 / eigou form of the cursor sprite C07191.
// Name descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t196.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
    uint64_t sx196p(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    float word196(uint32_t at) { return static_cast<float>(::ga2::load<int32_t>(at)); }

    // One picture of the sprite: the texture of `entry` at its offset from (x, y), mirrored to the left of it or not.
    void part196(uint32_t target, uint32_t entry, bool mirrored, float x, float y)
    {
        const float left = mirrored ? x - word196(entry + 4u) : x + word196(entry + 4u);
        const float offsetY = word196(entry + 8u);
        const uint32_t first = ::ga2::load<uint32_t>(entry);
        const float top = y + offsetY;
        const auto width = static_cast<int32_t>(Axl_GetU16_54(gptr<void>(first)));
        const auto height = static_cast<int32_t>(Axl_GetU16_56(gptr<void>(::ga2::load<uint32_t>(entry))));
        (void)Axl_SetRasterTextureStateModified_C04712(sx196p(::ga2::load<uint32_t>(entry)), 0, 1u, 0u, 0u, 0u, 0u);
        Axl_SetRect(0, 0, width, height);
        const float right = mirrored ? left - static_cast<float>(width) : left + static_cast<float>(width);
        const float bottom = top + static_cast<float>(height);
        Axl_SetRecordCorners4_2cf4a0(target, left, top, right, bottom);
        (void)Axl_CopyRecordTail_C04798();
    }
}

// orig mugen-1 0x001e93f8, eigou-1 0x001f33b0, eigou-2 0x001e9fd8; cluster C03308 (no zettai, mugen-2)
//
// self: +0 flags (bit 2 mirrors), +8 body texture, +0xc / +0x10 anchor, +0x14 / +0x18 half width / quarter height (filled
// while negative), +0x1c window scale (0.6 while not positive), +0x38 + 12k eye frames, +0x40 mode, +0x50 + 12k mouth
// frames, +0xa4 blink time, +0xac mouth. window: +0x13 alpha byte, +0x14..+0x20 the screen rectangle.
void Game_DrawPortrait_C03308(gptr<void> self, uint32_t target, gptr<void> window, float x, float y, float alpha)
{
    const uint32_t me = self.addr, box = window.addr;
    ::ga2::GuestFrame frame(0x160u);
    const uint32_t sp = frame.addr();
    const uint32_t first = Axl_GetStateMember().addr;
    const uint32_t screenWidth = ::ga2::load<uint32_t>(first + 8u);
    const uint32_t second = Axl_GetStateMember().addr;
    const uint32_t screenHeight = ::ga2::load<uint32_t>(second + 0xcu);
    bool mirrored = ((static_cast<int32_t>(::ga2::load<uint32_t>(me)) >> 2) & 1) != 0;
    const bool flipped = mirrored; // the window copy keeps the picture's side
    ::ga2::store<uint32_t>(sp + 0xc4u, flipped ? 1u : 0u);
    if (box != 0u)
    { // drawn off screen unmirrored
        const float level = static_cast<float>(::ga2::load<uint8_t>(box + 0x13u));
        mirrored = false;
        alpha = alpha * ::ga2::fdivS(level, 255.0f);
    }
    { // keep the draw state
        const uint32_t state = Axl_AddrOf_7f8e10().addr;
        for (uint32_t offset = 0u; offset < 0xc0u; offset += 8u)
            ::ga2::store<uint64_t>(sp + offset, ::ga2::load<uint64_t>(state + offset));
    }
    if (mirrored)
        x = x + word196(me + 0xcu);
    else
        x = x - word196(me + 0xcu);
    y = y - word196(me + 0x10u);
    if (box != 0u && y < 0.0f)
        y = 0.0f;
    const auto width = static_cast<int32_t>(Axl_GetU16_54(gptr<void>(::ga2::load<uint32_t>(me + 8u))));
    auto height = static_cast<int32_t>(Axl_GetU16_56(gptr<void>(::ga2::load<uint32_t>(me + 8u))));
    const float fullHeight = static_cast<float>(height);
    const float below = y + fullHeight;
    if (below < 0.0f)
        return;
    const uint32_t scratch =
        Game_CreateClearedDepthTarget_C03309(sx196p(me), sx196p(screenWidth), sx196p(screenHeight)).addr;
    ::ga2::store<uint32_t>(sp + 0xc0u, scratch);
    (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
    (void)Gs_SetAlphaPreset(0u, 0u);
    Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, 0x80u);
    (void)Axl_SetRasterTextureStateModified_C04712(sx196p(::ga2::load<uint32_t>(me + 8u)), 0, 1u, 0u, 0u, 0u, 0u);
    Axl_SetRect(0, 0, width, height);
    {
        const float wide = static_cast<float>(width);
        Axl_SetRecordCorners4_2cf4a0(target, x, y, mirrored ? x - wide : x + wide, below);
        (void)Axl_CopyRecordTail_C04798();
    }
    (void)Gs_SetFrameMask(0u, 0xff000000u);
    if (::ga2::load<uint32_t>(kData_Word_PortraitShowEyes_t196) != 0u)
        Axl_SetRecordBytes_2cf4a0(0x80u, 0u, 0u, 0x80u);
    if (::ga2::load<int16_t>(me + 0x40u) == 2 && 0.0f < ::ga2::load<float>(me + 0xa4u))
    { // blinking: the frame for this 60th of a second
        int32_t tick = ::ga2::cvtWS(::ga2::load<float>(me + 0xa4u) * 60.0f);
        if (tick < 0)
            tick = 0;
        else if (tick >= 11)
            tick = 10;
        const uint32_t slot = kData_Tab_PortraitBlink_t196 + static_cast<uint32_t>(tick);
        const int32_t index = ::ga2::load<int8_t>(slot);
        uint32_t again = ::ga2::load<uint8_t>(slot);
        if (index != 0)
        {
            if (::ga2::load<uint32_t>(me + static_cast<uint32_t>(index * 12) + 0x38u) == 0u)
            {
                ReturnImmediately_C03325();
                again = ::ga2::load<uint8_t>(slot);
            }
            const int32_t shown = static_cast<int8_t>(again);
            part196(target, me + static_cast<uint32_t>(shown * 12) + 0x38u, mirrored, x, y);
        }
    }
    if (::ga2::load<uint32_t>(kData_Word_PortraitShowMouth_t196) != 0u)
        Axl_SetRecordBytes_2cf4a0(0u, 0x80u, 0u, 0x80u);
    if (const uint32_t mouth = ::ga2::load<uint32_t>(me + 0xacu); mouth != 0u)
        part196(target, me + mouth * 12u + 0x50u, mirrored, x, y);
    (void)Gs_SetFrameMask(0u, 0u);
    Gs_LoadRegisterBlock(gptr<void>(sp));
    Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, static_cast<uint32_t>(::ga2::cvtWS(alpha * 128.0f)));
    (void)Axl_SetRasterTextureState_C04711(sx196p(::ga2::load<uint32_t>(sp + 0xc0u)), 0);
    if (box != 0u)
    { // the window's part of the scratch target, scaled, to the window's place on screen
        const float left = 0.0f < x ? x : 0.0f;
        const float top = 0.0f < y ? y : 0.0f;
        int32_t halfWidth = ::ga2::load<int32_t>(me + 0x14u);
        if (halfWidth < 0)
        {
            halfWidth = static_cast<int32_t>(static_cast<uint32_t>(width) + (static_cast<uint32_t>(width) >> 31)) >> 1;
            ::ga2::store<int32_t>(me + 0x14u, halfWidth);
        }
        int32_t quarterHeight = ::ga2::load<int32_t>(me + 0x18u);
        if (quarterHeight < 0)
        {
            if (height < 0)
                height += 3;
            quarterHeight = height >> 2;
            ::ga2::store<int32_t>(me + 0x18u, quarterHeight);
        }
        float scale = ::ga2::load<float>(me + 0x1cu);
        if (scale <= 0.0f)
        {
            scale = 0x1.333332p-1f; // 0x3f199999
            ::ga2::store<float>(me + 0x1cu, scale);
        }
        const float srcWidth = ::ga2::fdivS(::ga2::load<float>(box + 0x1cu) - ::ga2::load<float>(box + 0x14u), scale);
        const float srcHeight = ::ga2::fdivS(::ga2::load<float>(box + 0x20u) - ::ga2::load<float>(box + 0x18u), scale);
        const float centreX = left + static_cast<float>(halfWidth);
        const float centreY = top + static_cast<float>(quarterHeight);
        Axl_SetRectF(centreX - srcWidth * 0.5f, centreY - srcHeight * 0.5f,
                     static_cast<float>(::ga2::cvtWS(srcWidth)), static_cast<float>(::ga2::cvtWS(srcHeight)));
        if (::ga2::load<uint32_t>(sp + 0xc4u) != 0u)
            Axl_SetRecordCorners4_2cf4a0(target, ::ga2::load<float>(box + 0x1cu), ::ga2::load<float>(box + 0x18u),
                                         ::ga2::load<float>(box + 0x14u), ::ga2::load<float>(box + 0x20u));
        else
            Axl_SetRecordCorners4_2cf4a0(target, ::ga2::load<float>(box + 0x14u), ::ga2::load<float>(box + 0x18u),
                                         ::ga2::load<float>(box + 0x1cu), ::ga2::load<float>(box + 0x20u));
    }
    else
    { // the picture as it is, cut at the screen's left and top
        float left = x;
        const float bottom = y + fullHeight;
        float right = x + static_cast<float>(width);
        if (mirrored)
        {
            right = x;
            left = x - static_cast<float>(width);
        }
        const float u = left < 0.0f ? 0.0f : left;
        const float v = y < 0.0f ? 0.0f : y;
        Axl_SetRectF(u, v, right - u, bottom - v);
        Axl_SetRecordCorners4_2cf4a0(target, u, v, right, bottom);
    }
    (void)Axl_CopyRecordTail_C04798();
    (void)Axl_ReleaseTexture_C04692(gptr<void>(::ga2::load<uint32_t>(sp + 0xc0u)));
}
#endif
GA2_END_DISC_NS
