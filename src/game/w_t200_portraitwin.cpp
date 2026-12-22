// Wave t200, game: the framed portrait window (three wiping flashes, a header or name plate, frame pieces and the
// bars that stretch with the window). Name descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // eigou-1's object has 0x18 bytes more before these fields, two more pictures per set and two more kinds
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kShift200 = 0x18u, kPictures200 = 0x68u, kSet200 = 13u, kKinds200 = 7u;
    constexpr uint32_t kBanner200 = 22u;
    constexpr uint32_t kFrameSize200 = 0xb0u;
#else
    constexpr uint32_t kShift200 = 0u, kPictures200 = 0x60u, kSet200 = 11u, kKinds200 = 5u;
    constexpr uint32_t kBanner200 = 20u;
    constexpr uint32_t kFrameSize200 = 0xa0u;
#endif

    uint64_t sx200w(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    float real200(uint32_t at) { return ::ga2::load<float>(at); }
    float integer200(uint32_t at) { return static_cast<float>(::ga2::load<int32_t>(at)); }

    void quad200(uint32_t texture, int32_t alpha, int32_t width, int32_t height, float x, float y, float right,
                 float bottom)
    {
        (void)Axl_SetRasterTextureState_C04711(sx200w(texture), 0);
        Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, static_cast<uint32_t>(alpha));
        Axl_SetRect(0, 0, width, height);
        Axl_SetRecordCorners4_2cf4a0(0x00ffffffu, x, y, right, bottom);
        (void)Axl_CopyRecordTail_C04798();
    }

    // The picture of the pointer word `slot` at (x, y), scaled, unless its opacity rounds to nothing.
    void picture200(uint32_t slot, float opacity, float x, float y, float scaleX, float scaleY)
    {
        const uint32_t texture = ::ga2::load<uint32_t>(slot);
        const auto width = static_cast<int32_t>(Axl_GetU16_54(gptr<void>(texture)));
        const auto height = static_cast<int32_t>(Axl_GetU16_56(gptr<void>(texture)));
        const int32_t alpha = ::ga2::cvtWS(opacity);
        if (alpha > 0)
            quad200(texture, alpha, width, height, x, y, x + static_cast<float>(width) * scaleX,
                    y + static_cast<float>(height) * scaleY);
    }
}

// orig zettai 0x001cfcf0, mugen-1 0x001e77f8, mugen-2 0x001d1790, eigou-1 0x001f1740, eigou-2 0x001e83d8; cluster C03290
//
// self (offsets of the other discs; eigou-1 adds 0x18 from +0xb8 on and its pictures start at +0x68): +0x60 pictures,
// +0xb8 three flash textures, +0xc8 / +0xcc / +0xd0 left cap, stretched width and right cap, +0xd4 / +0xd8 / +0xdc the
// same vertically, +0xe0 hidden while not negative, +0xe4 / +0xe8 target corner, +0xec / +0xf0 full size, +0xf4 / +0xf8
// start corner, +0xfc open amount, +0x100 opacity, +0x14c three flash positions, +0x164 flash time, +0x1ac kind,
// +0x1b0 1 for the second picture set.
void Game_DrawPortraitWindow_C03290(gptr<void> self)
{
    const uint32_t me = self.addr, at = me + kShift200;
    // the original builds its frame before it looks at the hide word
    ::ga2::GuestFrame frame(kFrameSize200);
    for (uint32_t n = 0u; n < 7u; ++n) // s0..s6
        w114::save(frame, 8u * n, w114::kS0 + n);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFloats = 0x50u;
    w114::save(frame, 0x38u, 23u); // s7
    w114::save(frame, 0x40u, 30u); // fp
    w114::save(frame, 0x48u, w114::kRa);
#else
    constexpr uint32_t kFloats = 0x40u;
    w114::save(frame, 0x38u, w114::kRa);
#endif
    for (uint32_t n = 20u; n <= 31u; ++n)
        ::ga2::store<float>(frame.addr() + kFloats + 8u * (n - 20u), ::ga2::g_env.ctx->f[n]);
    if (::ga2::load<int32_t>(at + 0xe0u) >= 0)
        return;

    uint32_t set = 0u;
    bool second = false;
    if (::ga2::load<uint32_t>(at + 0x1acu) < kKinds200 && ::ga2::load<uint32_t>(at + 0x1b0u) == 1u)
    {
        set = kSet200;
        second = true;
    }
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    (void)Gs_SetAlphaPreset(0u, 0u);
#endif

    if (0.0f < real200(at + 0x164u))
    {
        for (int32_t i = 0; i < 3; ++i)
        {
            float time = real200(at + 0x164u);
            const float length = static_cast<float>(i + 1) * 0.25f;
            const float start = 1.0f - length;
            if (!(start < time))
                continue;
            time = ::ga2::fdivS(time - start, length);
            const uint32_t texture = ::ga2::load<uint32_t>(at + 0xb8u + 4u * static_cast<uint32_t>(i));
            const uint32_t place = at + 0x14cu + 8u * static_cast<uint32_t>(i);
            const float y = real200(place + 4u), x = real200(place);
            const auto width = static_cast<int32_t>(Axl_GetU16_54(gptr<void>(texture)));
            const auto height = static_cast<int32_t>(Axl_GetU16_56(gptr<void>(texture)));
            const int32_t alpha = ::ga2::cvtWS(time * 128.0f);
            if (alpha > 0)
                quad200(texture, alpha, width, height, x, y, x + static_cast<float>(width),
                        y + static_cast<float>(height));
        }
    }

    float opacity = real200(at + 0x100u);
    if (opacity <= 0.0f)
        return;

    const uint32_t capLeft = ::ga2::load<uint32_t>(at + 0xc8u), capRight = ::ga2::load<uint32_t>(at + 0xd0u);
    const uint32_t capTop = ::ga2::load<uint32_t>(at + 0xd4u), capBottom = ::ga2::load<uint32_t>(at + 0xdcu);
    const float open = real200(at + 0xfcu);
    const float startX = real200(at + 0xf4u), startY = real200(at + 0xf8u);
    const float targetX = real200(at + 0xe4u), targetY = real200(at + 0xe8u);
    const float fullWidth = real200(at + 0xecu), fullHeight = real200(at + 0xf0u);
    const float left = startX + (targetX - startX) * open; // f21
    const float top = startY + (targetY - startY) * open;  // f26
    const float spanX = (fullWidth - static_cast<float>(static_cast<int32_t>(capLeft + capRight))) * open;
    const float spanY = (fullHeight - static_cast<float>(static_cast<int32_t>(capTop + capBottom))) * open;
    const float barX = ::ga2::fdivS(spanX, integer200(at + 0xccu)); // f29
    const float barY = ::ga2::fdivS(spanY, integer200(at + 0xd8u)); // f31
    const float middleX = left + static_cast<float>(static_cast<int32_t>(capLeft)) * open;                     // f25
    const float rightX = left + (fullWidth - static_cast<float>(static_cast<int32_t>(capRight))) * open;       // f30
    const float middleY = top + static_cast<float>(static_cast<int32_t>(capTop)) * open;                       // f27
    const float bottomY = top + (fullHeight - static_cast<float>(static_cast<int32_t>(capBottom))) * open;     // f28

    const uint32_t pictures = me + kPictures200;
    const uint32_t ours = pictures + 4u * set;

    uint32_t kind = ::ga2::load<uint32_t>(at + 0x1acu);
    if (kind == 0u && fullHeight == 104.0f)
    { // the banner: its opacity is not tested
        const float x = startX + ((targetX + -19.0f) - startX) * open;
        const float y = startY + ((targetY + -26.0f) - startY) * open;
        const int32_t width = static_cast<int32_t>(capLeft + 0x13u);
        const uint32_t texture = ::ga2::load<uint32_t>(pictures + 4u * (second ? kBanner200 : 9u));
        (void)Axl_SetRasterTextureState_C04711(sx200w(texture), 0);
        const int32_t alpha = ::ga2::cvtWS(opacity * 128.0f);
        Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, static_cast<uint32_t>(alpha));
        Axl_SetRect(0, 0, width, 0x80);
        Axl_SetRecordCorners4_2cf4a0(0x00ffffffu, x, y, x + static_cast<float>(width) * open, y + open * 128.0f);
        (void)Axl_CopyRecordTail_C04798();
        kind = ::ga2::load<uint32_t>(at + 0x1acu);
        opacity = real200(at + 0x100u);
    }
#if GA2_DISC_IS(EIGOU_1)
    else if (kind != 1u) // kind 1 has no header pieces
#else
    else
#endif
    {
        picture200(ours, opacity * 128.0f, left, top, open, open);
        picture200(ours + 4u, real200(at + 0x100u) * 128.0f, left, middleY, open, barY);
        picture200(ours + 8u, real200(at + 0x100u) * 128.0f, left, bottomY, open, open);
        kind = ::ga2::load<uint32_t>(at + 0x1acu);
        opacity = real200(at + 0x100u);
    }

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kPlates = 5u;
#else
    constexpr uint32_t kPlates = 3u;
#endif
    if (kind - 1u < kPlates && real200(at + 0xf0u) == 104.0f)
    { // the name plate, and the top and bottom bars broken around it
        const float plate = real200(kData_PortraitPlate_t200 + 4u * kind);
        const float nameY = startY + ((targetY + -26.0f) - startY) * open;
        const float nameX = startX + ((targetX + ((plate - 27.0f) - targetX)) - startX) * open;
        const float nameRight = nameX + open * 48.0f;
#if GA2_DISC_IS(EIGOU_1)
        uint32_t index = 10u;
        if (kind == 1u)
            index = 11u;
        if (kind == 5u)
            index = 12u;
        if (second)
        {
            index = 23u;
            if (kind == 1u)
                index = 24u;
            if (kind == 5u)
                index = 25u;
        }
#else
        const uint32_t index = second ? 21u : 10u;
#endif
        picture200(pictures + 4u * index, opacity * 128.0f, nameX, nameY, open, open);
        if (middleX < nameX)
        {
            const float scale = ::ga2::fdivS(nameX - middleX, integer200(at + 0xccu));
            picture200(ours + 0xcu, real200(at + 0x100u) * 128.0f, middleX, top, scale, open);
            picture200(ours + 0x10u, real200(at + 0x100u) * 128.0f, middleX, middleY, scale, barY);
            picture200(ours + 0x14u, real200(at + 0x100u) * 128.0f, middleX, bottomY, scale, open);
        }
        if (nameRight < rightX)
        {
            const float scale = ::ga2::fdivS(rightX - nameRight, integer200(at + 0xccu));
            picture200(ours + 0xcu, real200(at + 0x100u) * 128.0f, nameRight, top, scale, open);
            picture200(ours + 0x10u, real200(at + 0x100u) * 128.0f, nameRight, middleY, scale, barY);
            picture200(ours + 0x14u, real200(at + 0x100u) * 128.0f, nameRight, bottomY, scale, open);
        }
    }
    else
    {
        picture200(ours + 0xcu, opacity * 128.0f, middleX, top, barX, open);
        picture200(ours + 0x10u, real200(at + 0x100u) * 128.0f, middleX, middleY, barX, barY);
        picture200(ours + 0x14u, real200(at + 0x100u) * 128.0f, middleX, bottomY, barX, open);
    }

#if GA2_DISC_IS(EIGOU_1)
    if (::ga2::load<uint32_t>(at + 0x1acu) == 5u)
        return;
#endif
    picture200(ours + 0x18u, real200(at + 0x100u) * 128.0f, rightX, top, open, open);
    picture200(ours + 0x1cu, real200(at + 0x100u) * 128.0f, rightX, middleY, open, barY);
    picture200(ours + 0x20u, real200(at + 0x100u) * 128.0f, rightX, bottomY, open, open);
}
GA2_END_DISC_NS
