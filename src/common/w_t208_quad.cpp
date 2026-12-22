// orig zettai 0x1a5340, mugen-1 0x1b2d40, mugen-2 0x1a6de0, eigou-1 0x1b87f8, eigou-2 0x1b38d8; cluster C02640
// A rotated quad of w by h around the pivot (px, py), placed at (x, y), drawn textured when `texture` is not 0.
#include "ga2gen.h"

#include "common/w_t208_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// The three angles are wrapped, then applied to a unit matrix in the order z, x, y. The four corners (from +0x50) are
// turned by that matrix and moved by (x, y). The colour channels of `modulate` are halved, rounding up. A textured
// quad takes the texture's used size over its power of two size as the far texture coordinates.
// Frame 0x130: matrix +0x10, corners +0x50, offset +0x90, sizes +0xa0, s0..s5 +0xb0, ra +0xe0, f20..f28 +0xe8.
gptr<void> Common_DrawRotatedQuad_C02640(uint64_t texture, uint32_t modulate, uint32_t color, float x, float y, float w,
                                         float h, float px, float py, float angleX, float angleY, float angleZ)
{
    ::ga2::GuestFrame frame(0x130u);
    w208::saveRegisters(frame, 6u, 0xe0u, 0xb0u);
    w208::saveFloats(frame, 9u, 0xe8u);
    const uint32_t sp = frame.addr();
    const float aboutX = Axl_WrapAngle(angleX);
    const float aboutY = Axl_WrapAngle(angleY);
    const float aboutZ = Axl_WrapAngle(angleZ);
    const uint32_t matrix = sp + 0x10u;
    w208::buildUnitMatrix();
    w208::storeUnitMatrix(matrix);
    sceVu0RotMatrixZ(gptr<float>(matrix), gptr<float>(matrix), aboutZ);
    sceVu0RotMatrixX(gptr<float>(matrix), gptr<float>(matrix), aboutX);
    sceVu0RotMatrixY(gptr<float>(matrix), gptr<float>(matrix), aboutY);
    const float left = -px, top = -py;
    const float right = w - px, bottom = h - py;
    w208::sf(sp + 0x60u, left);
    w208::sf(sp + 0x80u, right);
    w208::sf(sp + 0x74u, top);
    w208::sf(sp + 0x84u, bottom);
    w208::sf(sp + 0x8cu, 1.0f);
    w208::sf(sp + 0x50u, left);
    w208::sf(sp + 0x54u, top);
    w208::sw(sp + 0x58u, 0u);
    w208::sf(sp + 0x5cu, 1.0f);
    w208::sf(sp + 0x64u, bottom);
    w208::sw(sp + 0x68u, 0u);
    w208::sf(sp + 0x6cu, 1.0f);
    w208::sf(sp + 0x70u, right);
    w208::sw(sp + 0x78u, 0u);
    w208::sf(sp + 0x7cu, 1.0f);
    w208::sw(sp + 0x88u, 0u);
    sceVu0MulMatrix(gptr<float>(sp + 0x50u), gptr<float>(matrix), gptr<float>(sp + 0x50u));
    w208::sf(sp + 0x90u, x);
    w208::sf(sp + 0x94u, y);
    w208::sw(sp + 0x98u, 0u);
    w208::sw(sp + 0x9cu, 0u);
    for (uint32_t corner = sp + 0x50u; corner <= sp + 0x80u; corner += 0x10u)
        Vu0_AddVector(gptr<float>(corner), gptr<float>(corner), gptr<float>(sp + 0x90u));
    const uint32_t red = (((modulate >> 16u) & 0xffu) + 1u) >> 1u;
    const uint32_t green = (((modulate >> 8u) & 0xffu) + 1u) >> 1u;
    const uint32_t blue = ((modulate & 0xffu) + 1u) >> 1u;
    const uint32_t alpha = ((modulate >> 24u) + 1u) >> 1u;
    const auto at = [sp](uint32_t offset) { return w208::lf(sp + offset); };
    if (texture != 0u)
    {
        (void)Axl_SetRasterTextureState_C04711(texture, 0);
        Axl_SetRecordBytes_2cf690(red, green, blue, alpha);
        const gptr<void> entry(static_cast<uint32_t>(texture));
        const uint32_t width = Axl_GetU16_54(entry);
        const uint32_t height = Axl_GetU16_56(entry);
        Axl_GetSizesFromWord(gptr<uint64_t>(static_cast<uint32_t>(texture)), gptr<int32_t>(sp + 0xa0u),
                             gptr<int32_t>(sp + 0xa4u));
        const float u = ::ga2::fdivS(w208::toFloat(width), w208::toFloat(w208::lw(sp + 0xa0u))) + 0.0f;
        const float v = ::ga2::fdivS(w208::toFloat(height), w208::toFloat(w208::lw(sp + 0xa4u))) + 0.0f;
        w208::sf(sp, 1.0f);
        Axl_SetFloatBlock_2cf690(0.0f, 0.0f, 0.0f, v, u, 0.0f, u, v, 1.0f);
        Axl_SetRecordCorners8_2cf690(color, color, color, color, at(0x50u), at(0x54u), at(0x60u), at(0x64u), at(0x70u),
                                     at(0x74u), at(0x80u), at(0x84u));
        return Axl_CopyFloatBlock6ToPacket();
    }
    Axl_SetRecordBytes_2cf5f0(red, green, blue, alpha);
    Axl_SetRecordCorners8_2cf5f0(color, color, color, color, at(0x50u), at(0x54u), at(0x60u), at(0x64u), at(0x70u),
                                 at(0x74u), at(0x80u), at(0x84u));
    return Axl_CopyRecordToPacket_C04783();
}
GA2_END_DISC_NS
