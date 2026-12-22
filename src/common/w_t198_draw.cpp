// t198: three textured / flat quad draws into the Axl packet: axis aligned (C00519), rotated about an origin (C00520) and
// rotated about three axes (C00521). The colour word is 0xAARRGGBB; each byte c is sent as (c + 1) >> 1.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    struct Colour198
    {
        uint32_t r, g, b, a;
    };
    Colour198 colour198(uint32_t c)
    {
        return {(((c >> 16u) & 0xffu) + 1u) >> 1u, (((c >> 8u) & 0xffu) + 1u) >> 1u, ((c & 0xffu) + 1u) >> 1u,
                ((c >> 24u) + 1u) >> 1u};
    }

    // The original's unsigned word to float: a word with the top bit set is halved (low bit kept), converted as a signed
    // integer and doubled.
    float unsignedFloat198(uint32_t v)
    {
        if (static_cast<int32_t>(v) < 0)
        {
            const float f = static_cast<float>(static_cast<int32_t>((v & 1u) | (v >> 1u)));
            return f + f;
        }
        return static_cast<float>(static_cast<int32_t>(v));
    }

    gptr<float> floats198(uint32_t address) { return gptr<float>(address); }

    // The four corners of the quad around its origin in the frame at +0x50, turned by the matrix at +0x10 and moved to
    // (x - 0.5, y - 0.5).
    void corners198(uint32_t sp, float x, float y, float width, float height, float originX, float originY)
    {
        const auto put = [sp](uint32_t offset, float value) { ::ga2::store<float>(sp + offset, value); };
        const float left = -originX, top = -originY;
        put(0x8cu, 1.0f);
        put(0x5cu, 1.0f);
        put(0x6cu, 1.0f);
        put(0x7cu, 1.0f);
        put(0x60u, left);
        put(0x80u, width);
        put(0x74u, top);
        put(0x84u, height);
        put(0x50u, left);
        put(0x54u, top);
        ::ga2::store<uint32_t>(sp + 0x58u, 0u);
        put(0x64u, height);
        ::ga2::store<uint32_t>(sp + 0x68u, 0u);
        put(0x70u, width);
        ::ga2::store<uint32_t>(sp + 0x78u, 0u);
        ::ga2::store<uint32_t>(sp + 0x88u, 0u);
        sceVu0MulMatrix(floats198(sp + 0x50u), floats198(sp + 0x10u), floats198(sp + 0x50u));
        const float movedY = y - 0.5f, movedX = x - 0.5f;
        ::ga2::store<uint32_t>(sp + 0x98u, 0u);
        ::ga2::store<uint32_t>(sp + 0x9cu, 0u);
        put(0x94u, movedY);
        put(0x90u, movedX);
        for (uint32_t offset = 0x50u; offset <= 0x80u; offset += 0x10u)
            Vu0_AddVector(floats198(sp + offset), floats198(sp + offset), floats198(sp + 0x90u));
    }

    // The draw of the quad held in the frame at +0x50 .. +0x8f: with a texture the textured record at 0x2cf690, else the flat
    // one at 0x2cf5f0. Returns the address of the copy in the packet.
    uint32_t emit198(uint32_t sp, uint64_t texture, const Colour198 &c, uint32_t value)
    {
        const auto at = [sp](uint32_t offset) { return ::ga2::load<float>(sp + offset); };
        if (texture != 0u)
        {
            const uint32_t object = static_cast<uint32_t>(texture);
            (void)Axl_SetRasterTextureState_C04711(texture, 0);
            Axl_SetRecordBytes_2cf690(c.r, c.g, c.b, c.a);
            const uint32_t width = Axl_GetU16_54(gptr<void>(object));
            const uint32_t height = Axl_GetU16_56(gptr<void>(object));
            Axl_GetSizesFromWord(gptr<uint64_t>(object), gptr<int32_t>(sp + 0xa0u), gptr<int32_t>(sp + 0xa4u));
            const float u =
                ::ga2::fdivS(unsignedFloat198(width), unsignedFloat198(::ga2::load<uint32_t>(sp + 0xa0u))) + 0.0f;
            const float v =
                ::ga2::fdivS(unsignedFloat198(height), unsignedFloat198(::ga2::load<uint32_t>(sp + 0xa4u))) + 0.0f;
            ::ga2::store<float>(sp, 1.0f); // the ninth float argument
            Axl_SetFloatBlock_2cf690(0.0f, 0.0f, 0.0f, v, u, 0.0f, u, v, 1.0f);
            Axl_SetRecordCorners8_2cf690(value, value, value, value, at(0x50u), at(0x54u), at(0x60u), at(0x64u), at(0x70u),
                                         at(0x74u), at(0x80u), at(0x84u));
            return Axl_CopyFloatBlock6ToPacket().addr;
        }
        Axl_SetRecordBytes_2cf5f0(c.r, c.g, c.b, c.a);
        Axl_SetRecordCorners8_2cf5f0(value, value, value, value, at(0x50u), at(0x54u), at(0x60u), at(0x64u), at(0x70u),
                                     at(0x74u), at(0x80u), at(0x84u));
        return Axl_CopyRecordToPacket_C04783().addr;
    }
}

// orig zettai 0x0011b450, mugen-1 0x0011b668, mugen-2 0x0011b4d0, eigou-1 0x0011b668, eigou-2 0x0011b668; cluster C00519
// Descriptive name: draws the rectangle (x - 0.5, y - 0.5, width, height) with `value` as the corner word, textured when
// `texture` (whole register) is not 0. Frame 0x60: s0..s5 +0..+0x28, ra +0x30, f20..f24 +0x38..+0x58.
gptr<void> Common_DrawQuad_C00519(uint64_t texture, uint32_t colour, uint32_t value, float x, float y, float width,
                                  float height)
{
    const Colour198 c = colour198(colour);
    {
        ::ga2::GuestFrame frame(0x60u);
        for (uint32_t i = 0; i < 6u; ++i)
            w114::save(frame, 8u * i, w114::kS0 + i);
        w114::save(frame, 0x30u, w114::kRa);
        for (uint32_t i = 0; i < 5u; ++i)
            ::ga2::store<float>(frame.addr() + 0x38u + 8u * i, ::ga2::g_env.ctx->f[20u + i]);
        const float left = x - 0.5f, top = y - 0.5f;
        if (texture == 0u)
        {
            Axl_SetRecordBytes_2cf4e0(c.r, c.g, c.b, c.a);
            Axl_SetRecordCorners4_2cf4e0(value, left, top, left + width, top + height);
            return Axl_CopyFloatBlock3ToPacket();
        }
        const uint32_t object = static_cast<uint32_t>(texture);
        (void)Axl_SetRasterTextureState_C04711(texture, 0);
        Axl_SetRecordBytes_2cf4a0(c.r, c.g, c.b, c.a);
        const float textureWidth = unsignedFloat198(Axl_GetU16_54(gptr<void>(object)));
        const float textureHeight = unsignedFloat198(Axl_GetU16_56(gptr<void>(object)));
        Axl_SetRectF(0.0f, 0.0f, textureWidth, textureHeight);
        Axl_SetRecordCorners4_2cf4a0(value, left, top, left + width, top + height);
    }
    return Axl_CopyRecordTail_C04798();
}

// orig zettai 0x0011b658, mugen-1 0x0011b870, mugen-2 0x0011b6d8, eigou-1 0x0011b870, eigou-2 0x0011b870; cluster C00520
// Descriptive name: the same quad turned by `angle` about (originX, originY), which lands on (x, y). Frame 0x120: the
// ninth float argument of C04787 at +0, the rotation at +0x10, the corners at +0x50, the move at +0x90, the two texture
// sizes at +0xa0.
gptr<void> Common_DrawRotatedQuad_C00520(uint64_t texture, uint32_t colour, uint32_t value, float x, float y, float width,
                                         float height, float originX, float originY, float angle)
{
    ::ga2::GuestFrame frame(0x120u);
    for (uint32_t i = 0; i < 6u; ++i)
        w114::save(frame, 0xb0u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0xe0u, w114::kRa);
    for (uint32_t i = 0; i < 7u; ++i)
        ::ga2::store<float>(frame.addr() + 0xe8u + 8u * i, ::ga2::g_env.ctx->f[20u + i]);
    const uint32_t sp = frame.addr();
    const float spanY = height - originY;
    const float wrapped = Axl_WrapAngle(angle);
    sceVu0UnitMatrix(floats198(sp + 0x10u));
    const float spanX = width - originX;
    sceVu0RotMatrixZ(floats198(sp + 0x10u), floats198(sp + 0x10u), wrapped);
    corners198(sp, x, y, spanX, spanY, originX, originY);
    return gptr<void>(emit198(sp, texture, colour198(colour), value));
}

// orig zettai 0x0011ba18, mugen-1 0x0011bc30, mugen-2 0x0011ba98, eigou-1 0x0011bc30, eigou-2 0x0011bc30; cluster C00521
// Descriptive name: the same quad turned about Z (the ninth float, on the stack), then X, then Y. Frame 0x140.
gptr<void> Common_DrawSpunQuad_C00521(uint64_t texture, uint32_t colour, uint32_t value, float x, float y, float width,
                                      float height, float originX, float originY, float angleX, float angleY, float angleZ)
{
    ::ga2::GuestFrame frame(0x140u);
    for (uint32_t i = 0; i < 6u; ++i)
        w114::save(frame, 0xb0u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0xe0u, w114::kRa);
    for (uint32_t i = 0; i < 10u; ++i)
        ::ga2::store<float>(frame.addr() + 0xe8u + 8u * i, ::ga2::g_env.ctx->f[20u + i]);
    const uint32_t sp = frame.addr();
    const float wrappedX = Axl_WrapAngle(angleX);
    const float wrappedY = Axl_WrapAngle(angleY);
    const float wrappedZ = Axl_WrapAngle(angleZ);
    sceVu0UnitMatrix(floats198(sp + 0x10u));
    const float spanY = height - originY, spanX = width - originX;
    sceVu0RotMatrixZ(floats198(sp + 0x10u), floats198(sp + 0x10u), wrappedZ);
    sceVu0RotMatrixX(floats198(sp + 0x10u), floats198(sp + 0x10u), wrappedX);
    sceVu0RotMatrixY(floats198(sp + 0x10u), floats198(sp + 0x10u), wrappedY);
    corners198(sp, x, y, spanX, spanY, originX, originY);
    return gptr<void>(emit198(sp, texture, colour198(colour), value));
}
GA2_END_DISC_NS
