// t199: draws a textured rectangle into the display area of a texture's frame buffer (C00193).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    uint64_t ld199q(uint32_t at) { return ::ga2::load<uint64_t>(at); }
    void sd199q(uint32_t at, uint64_t v) { ::ga2::store<uint64_t>(at, v); }
    float lf199q(uint32_t at) { return ::ga2::load<float>(at); }
    // cvt.w.s, mfc1: the 32-bit result sign extended to the register
    uint64_t fix199q(float v) { return static_cast<uint64_t>(static_cast<int64_t>(::ga2::cvtWS(v))); }

    // the 0xc0 bytes of a register block, 0x20 bytes at a time
    void copy199q(uint32_t to, uint32_t from)
    {
        for (uint32_t at = 0u; at < 0xc0u; at += 0x20u)
        {
            uint64_t word[4];
            for (uint32_t i = 0u; i < 4u; ++i)
                word[i] = ld199q(from + at + 8u * i);
            for (uint32_t i = 0u; i < 4u; ++i)
                sd199q(to + at + 8u * i, word[i]);
        }
    }
}

// orig zettai 0x10b520, mugen-1 0x10b588, mugen-2 0x10b5a0, eigou-1 0x10b588, eigou-2 0x10b588; cluster C00193
// Sets up the draw registers for the frame buffer of `self` (from a copy of the current block), binds `texture` and
// draws the rectangle: corners (x + ox, y + oy) and (x + width + ox, y + height + oy), texture corners (u, v) and
// (u + uw, v + vh), all in 1/16 units; then restores the block. Frame 0x280: the block copy at +0, the draw block at
// +0xc0, the offset pair at +0x180, the GIF list at +0x190, s0..s5 +0x1f0.., ra +0x220, f20..f29 +0x228..+0x270.
void Common_DrawFrameRect_C00193(gptr<void> self, uint64_t texture, float x, float y, float width, float height, float u, float v, float uw,
                                 float vh)
{
    ::ga2::GuestFrame frame(0x280u);
    const uint32_t sp = frame.addr();
    for (uint32_t i = 0u; i < 6u; ++i)
        w114::save(frame, 0x1f0u + 8u * i, 16u + i);
    w114::save(frame, 0x220u, w114::kRa);
    for (uint32_t i = 0u; i < 10u; ++i)
        ::ga2::store<float>(sp + 0x228u + 8u * i, ::ga2::g_env.ctx->f[20u + i]);

    const uint32_t current = Axl_AddrOf_7f8e10().addr;
    copy199q(sp, current);
    const uint32_t draw = sp + 0xc0u;
    copy199q(draw, sp);

    const uint32_t format = Axl_GetByte_58(self);
    const uint32_t wide = Axl_GetU16_54(self);
    const uint32_t high = Axl_GetU16_56(self);
    const float halfWide = static_cast<float>(wide) * 0.5f;
    const float halfHigh = static_cast<float>(high) * 0.5f;
    const uint32_t page = Axl_GetLow14(gptr<uint64_t>(self.addr)) >> 5u;
    Axl_SetupGsContextRegisters(gptr<void>(draw), 0u, page, wide, high, format, 0u, 0x31u, halfWide, halfHigh);
    Gs_LoadRegisterBlock(gptr<void>(draw));
    (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
    (void)Axl_GetScaledPair(0u, gptr<float>(sp + 0x180u), gptr<float>(sp + 0x184u));
    const float offsetY = lf199q(sp + 0x184u);
    const float offsetX = lf199q(sp + 0x180u);
    const float top = y + offsetY;
    const float left = x + offsetX;
    (void)Axl_SetRasterTextureState_C04711(texture, 0);

    const float textureRight = u + uw;
    const float textureBottom = v + vh;
    const float bottom = top + height;
    const float right = left + width;

    const uint64_t colour = 0x3f80000080808080ull;
    sd199q(sp + 0x1a8u, 1u);
    sd199q(sp + 0x190u, 0x116u);
    sd199q(sp + 0x1a0u, colour);
    sd199q(sp + 0x1d8u, 3u);
    sd199q(sp + 0x1b8u, 3u);
    const uint64_t depth = 0x00ffffff00000000ull;
    const uint64_t y0 = fix199q(top * 16.0f);
    const uint64_t y1 = fix199q(bottom * 16.0f);
    const uint64_t v0 = fix199q(v * 16.0f);
    const uint64_t v1 = fix199q(textureBottom * 16.0f);
    const uint64_t x0 = fix199q(left * 16.0f);
    const uint64_t x1 = fix199q(right * 16.0f);
    const uint64_t u0 = fix199q(u * 16.0f);
    const uint64_t uEnd = fix199q(textureRight * 16.0f);
    sd199q(sp + 0x1e8u, 5u);
    sd199q(sp + 0x198u, 0u);
    sd199q(sp + 0x1b0u, (v0 << 16u) | u0);
    sd199q(sp + 0x1c0u, (y0 << 16u) | x0 | depth);
    sd199q(sp + 0x1d0u, (v1 << 16u) | uEnd);
    sd199q(sp + 0x1e0u, (y1 << 16u) | x1 | depth);
    sd199q(sp + 0x1c8u, 5u);
    Gs_WriteRegisterList(gptr<void>(sp + 0x190u), 6);
    Gs_LoadRegisterBlock(gptr<void>(sp));
}
GA2_END_DISC_NS
