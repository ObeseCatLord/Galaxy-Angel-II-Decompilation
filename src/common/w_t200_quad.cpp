// t200: draws one sprite object: a textured quad (kind 0) or a model (kind 2).
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace
{
    // The blend preset chosen by the low four bits of the object's mode word: 1 and 2 pick that preset, 3 leaves the
    // state alone, everything else picks preset 0.
    inline void blend200(uint32_t mode)
    {
        const uint32_t key = (mode << 4) & 0xf0u;
        if (key == 0x20u)
            (void)Gs_SetAlphaPreset(0u, 2u);
        else if (key == 0x10u)
            (void)Gs_SetAlphaPreset(0u, 1u);
        else if (key != 0x30u)
            (void)Gs_SetAlphaPreset(0u, 0u);
    }
}

// orig zettai 0x11c958, mugen-1 0x11cb70, mugen-2 0x11c9d8, eigou-1 0x11cb70, eigou-2 0x11cb70; cluster C00527
// The colour is the bytes +0x10..+0x13 as A = [3], R = [0], G = [1], B = [2]. Kind 0 (word +0): the rectangle
// +0x14/+0x18 .. +0x1C/+0x20, pivot +0x24/+0x28, scales +0x38/+0x3C, texture +0xC; a plain quad when the angles
// +0x2C, +0x30, +0x34 are all zero, a rotated one when only +0x34 is not, a spun one otherwise. Kind 2: the model
// record the object points to (+4, 0x58 bytes) is copied to the frame, given the colour, position, angles and scales,
// and drawn. Other kinds draw nothing.
void Common_DrawSpriteObject_C00527(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xc0u);
    w114::save(frame, 0x70, w114::kS0);
    w114::save(frame, 0x78, w114::kS1);
    w114::save(frame, 0x80, w114::kRa);
    R5900Context *const ctx = ::ga2::g_env.ctx;
    for (unsigned n = 0; n < 6u; ++n) // f25..f20 at +0xB0 down to +0x88
        ::ga2::store<float>(frame.addr() + 0x88u + 8u * n, ctx->f[20u + n]);

    const uint32_t base = self.addr;
    const uint32_t colour = (static_cast<uint32_t>(::ga2::load<uint8_t>(base + 0x10u)) << 16) |
                            (static_cast<uint32_t>(::ga2::load<uint8_t>(base + 0x13u)) << 24) |
                            (static_cast<uint32_t>(::ga2::load<uint8_t>(base + 0x11u)) << 8) |
                            static_cast<uint32_t>(::ga2::load<uint8_t>(base + 0x12u));
    const uint32_t kind = ::ga2::load<uint32_t>(base);
    if (kind == 0u)
    {
        const float left = ::ga2::load<float>(base + 0x14u);
        const float top = ::ga2::load<float>(base + 0x18u);
        const float spanX = ::ga2::load<float>(base + 0x1cu) - left;
        const float spanY = ::ga2::load<float>(base + 0x20u) - top;
        const uint32_t mode = ::ga2::load<uint32_t>(base + 0x8u);
        const float scaleX = ::ga2::load<float>(base + 0x38u);
        const float scaleY = ::ga2::load<float>(base + 0x3cu);
        const float pivotX = ::ga2::load<float>(base + 0x24u);
        const float pivotY = ::ga2::load<float>(base + 0x28u);
        const float width = spanX * scaleX;
        const float originX = pivotX * scaleX;
        const float originY = pivotY * scaleY;
        const float height = spanY * scaleY;
        const float x = left + pivotX;
        const float y = top + pivotY;
        blend200(mode);
        const float angleX = ::ga2::load<float>(base + 0x2cu);
        const float angleY = ::ga2::load<float>(base + 0x30u);
        const auto texture = [&] {
            return static_cast<uint64_t>(static_cast<int64_t>(::ga2::load<int32_t>(base + 0xcu)));
        };
        if (angleX == 0.0f && angleY == 0.0f)
        {
            const float angleZ = ::ga2::load<float>(base + 0x34u);
            if (angleZ == 0.0f)
                (void)Common_DrawQuad_C00519(texture(), colour, 0u, x - originX, y - originY, width, height);
            else
                (void)Common_DrawRotatedQuad_C00520(texture(), colour, 0u, x, y, width, height, originX, originY,
                                                    angleZ);
        }
        else
        {
            const uint64_t handle = texture();
            const float angleZ = ::ga2::load<float>(base + 0x34u);
            ::ga2::store<float>(frame.addr(), angleZ); // the ninth float argument
            (void)Common_DrawSpunQuad_C00521(handle, colour, 0u, x, y, width, height, originX, originY, angleX, angleY,
                                             angleZ);
        }
    }
    else if (kind == 2u)
    {
        const uint32_t source = ::ga2::load<uint32_t>(base + 0x4u);
        const uint32_t record = frame.addr() + 0x10u;
        for (uint32_t offset = 0u; offset < 0x40u; offset += 8u)
            ::ga2::store<uint64_t>(record + offset, ::ga2::load<uint64_t>(source + offset));
        const uint32_t mode = ::ga2::load<uint32_t>(base + 0x8u);
        const uint32_t x = ::ga2::load<uint32_t>(base + 0x14u);
        const uint32_t y = ::ga2::load<uint32_t>(base + 0x18u);
        uint32_t tail[5]; // +0x2C, +0x30, +0x34, +0x38, +0x3C
        for (uint32_t i = 0u; i < 5u; ++i)
            tail[i] = ::ga2::load<uint32_t>(base + 0x2cu + 4u * i);
        for (uint32_t offset = 0x40u; offset < 0x58u; offset += 8u)
            ::ga2::store<uint64_t>(record + offset, ::ga2::load<uint64_t>(source + offset));
        ::ga2::store<uint32_t>(record + 0x10u, colour);
        ::ga2::store<uint32_t>(record + 0x14u, x);
        ::ga2::store<uint32_t>(record + 0x18u, y);
        for (uint32_t i = 0u; i < 5u; ++i)
            ::ga2::store<uint32_t>(record + 0x2cu + 4u * i, tail[i]);
        blend200(mode);
        Common_DrawModelObject_C00524(gptr<void>(record));
    }
}

GA2_END_DISC_NS
