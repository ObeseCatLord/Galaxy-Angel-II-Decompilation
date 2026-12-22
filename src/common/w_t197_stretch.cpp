// t197: textures drawn as one stretched rectangle.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    inline uint64_t wide197(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    inline void saveFloat197(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        ::ga2::store<uint32_t>(frame.addr() + offset, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[number]));
    }

    // Blend preset 0, the texture, its whole rectangle: the texture's size (C04715, C04716) has been read before.
    void bindWhole197(uint32_t texture, float width, float height)
    {
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Axl_SetRasterTextureState_C04711(wide197(texture), 0);
        Axl_SetRectF(0.0f, 0.0f, width, height);
    }

    // The whole texture at (x, y) at its own size, tinted with half-intensity colour and alpha.
    void drawTexture197(uint32_t texture, float x, float y, float width, float height, uint32_t alpha)
    {
        bindWhole197(texture, width, height);
        Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, alpha);
        Axl_SetRecordCorners4_2cf4a0(0u, x, y, x + width, y + height);
        (void)Axl_CopyRecordTail_C04798();
    }

    // The original's float to unsigned conversion of an alpha value, then its low byte.
    uint32_t alphaByte197(float value)
    {
        const float limit = std::bit_cast<float>(0x4f000000u); // 2^31
        if (limit <= value)
            return (static_cast<uint32_t>(::ga2::cvtWS(value - limit)) | 0x80000000u) & 0xffu;
        return static_cast<uint32_t>(::ga2::cvtWS(value)) & 0xffu;
    }

    float textureWidth197(uint32_t texture)
    {
        return static_cast<float>(Axl_GetU16_54(gptr<void>(texture)));
    }
    float textureHeight197(uint32_t texture)
    {
        return static_cast<float>(Axl_GetU16_56(gptr<void>(texture)));
    }
}

// orig zettai 0x0013f440, mugen-1 0x00141680, mugen-2 0x0013fff0, eigou-1 0x00141290, eigou-2 0x001424b0; cluster C01100
// Draws the texture table[index] stretched over the whole screen (the size in the state object) with the given colour
// (each channel's low byte). Frame 0x50: s0..s6 +0..+0x30, ra +0x38, f20 +0x40, f21 +0x48.
void Common_DrawScreenTexture_C01100(gptr<void> table, uint32_t index, uint32_t r, uint32_t g, uint32_t b, uint32_t a)
{
    ::ga2::GuestFrame frame(0x50u);
    for (unsigned i = 0; i < 7u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x38, w114::kRa);
    saveFloat197(frame, 0x40, 20u);
    saveFloat197(frame, 0x48, 21u);

    const uint32_t slot = table.addr + (index << 2u);
    const uint32_t screen = Axl_GetStateMember().addr;
    const float width = textureWidth197(at<uint32_t>(slot));
    const float height = textureHeight197(at<uint32_t>(slot));
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Axl_SetRasterTextureState_C04711(wide197(at<uint32_t>(slot)), 0);
    Axl_SetRectF(0.0f, 0.0f, width, height);
    Axl_SetRecordBytes_2cf4a0(r & 0xffu, g & 0xffu, b & 0xffu, a & 0xffu);
    const float screenWidth = static_cast<float>(at<uint32_t>(screen + 0x8u));
    const float screenHeight = static_cast<float>(at<uint32_t>(screen + 0xcu));
    Axl_SetRecordCorners4_2cf4a0(0u, 0.0f, 0.0f, screenWidth, screenHeight);
    (void)Axl_CopyRecordTail_C04798();
}

// orig zettai 0x00140e00, mugen-1 0x00143120, mugen-2 0x00141840, eigou-1 0x00144178, eigou-2 0x00143d80; cluster C01120
// Draws a cross-fade of two textures: +0x48 at (+0x5c, +0x60) and +0x44 at (+0x54, +0x58), the second with alpha
// 128 * t, t = +0x50 / +0x4c. With both, the first is opaque and the second is drawn over it; if only +0x48 is set, it
// is opaque, or faded with 128 * (1 - t) when the object's kind (+0) is 3. Frame 0x40: s0 +0, s1 +8, ra +0x10,
// f20..f24 +0x18..+0x38.
void Common_DrawCrossFade_C01120(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x0, w114::kS0);
    w114::save(frame, 0x8, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    for (unsigned i = 0; i < 5u; ++i)
        saveFloat197(frame, 0x18u + 8u * i, 20u + i);

    const uint32_t object = self.addr;
    float t = ::ga2::fdivS(at<float>(object + 0x50u), at<float>(object + 0x4cu));
    const uint32_t under = at<uint32_t>(object + 0x48u);
    if (under != 0u)
    {
        if (at<uint32_t>(object + 0x44u) != 0u)
        {
            const float x = at<float>(object + 0x5cu);
            const float y = at<float>(object + 0x60u);
            float width = textureWidth197(under);
            float height = textureHeight197(under);
            drawTexture197(under, x, y, width, height, 0x80u);
            const uint32_t over = at<uint32_t>(object + 0x44u);
            const float overY = at<float>(object + 0x58u);
            const float overX = at<float>(object + 0x54u);
            width = textureWidth197(over);
            height = textureHeight197(over);
            bindWhole197(over, width, height);
            Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, alphaByte197(t * 128.0f));
            Axl_SetRecordCorners4_2cf4a0(0u, overX, overY, overX + width, overY + height);
            (void)Axl_CopyRecordTail_C04798();
            return;
        }
        const bool faded = at<uint32_t>(object) == 3u;
        if (faded)
            t = 1.0f - t;
        const float x = at<float>(object + 0x5cu);
        const float y = at<float>(object + 0x60u);
        const float width = textureWidth197(under);
        const float height = textureHeight197(under);
        bindWhole197(under, width, height);
        Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, faded ? alphaByte197(t * 128.0f) : 0x80u);
        Axl_SetRecordCorners4_2cf4a0(0u, x, y, x + width, y + height);
        (void)Axl_CopyRecordTail_C04798();
        return;
    }
    const uint32_t over = at<uint32_t>(object + 0x44u);
    if (over == 0u)
        return;
    const float y = at<float>(object + 0x58u);
    const float x = at<float>(object + 0x54u);
    const float width = textureWidth197(over);
    const float height = textureHeight197(over);
    bindWhole197(over, width, height);
    Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, alphaByte197(t * 128.0f));
    Axl_SetRecordCorners4_2cf4a0(0u, x, y, x + width, y + height);
    (void)Axl_CopyRecordTail_C04798();
}
GA2_END_DISC_NS
