// Wave t211, game: a textured quad drawn with an explicit register list, additive-style, around the sprite object's
// position (C02284). Name descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t211.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // The u32-to-float sequence of the original (halve, keep the low bit, double when bit 31 is set).
    float unsignedFloat211(uint32_t value)
    {
        if (static_cast<int32_t>(value) >= 0)
            return static_cast<float>(static_cast<int32_t>(value));
        const float half = static_cast<float>(static_cast<int32_t>((value >> 1) | (value & 1u)));
        return half + half;
    }
    uint64_t fixed211(float value) { return static_cast<uint64_t>(static_cast<int64_t>(::ga2::cvtWS(value))); }
}

// orig zettai 0x00189398, mugen-1 0x001969c8, mugen-2 0x0018ae38, eigou-1 0x0019c078, eigou-2 0x00197528; cluster C02284
// The part at +0x60: +4 texture, +8 scale, +0xC alpha, +0x10 (0 = off), +0x14 / +0x18 position, +0x1C depth. While the
// game's state word is set and the part is on, draws the texture centred on the scaled position (offset by the screen
// position C04632 gives) with the blend and depth test changed for the draw and restored after it. Always returns 1.
uint32_t Game_DrawScaledGlow_C02284(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xa0u);
    w114::save(frame, 0x88u, w114::kS1);
    w114::save(frame, 0x80u, w114::kS0);
    w114::save(frame, 0x90u, w114::kRa);
    const uint32_t part = self.addr + 0x60u;
    const uint32_t sp = frame.addr();
    const uint32_t game = ::ga2::load<uint32_t>(kData_Ptr_Game_t211);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t state = Game_GetWord448(gptr<void>(game));
#elif GA2_DISC_IS(EIGOU_1)
    const uint32_t state = ::ga2::load<uint32_t>(game + 0x4f0u);
#else
    const uint32_t state = ::ga2::load<uint32_t>(game + 0x450u);
#endif
    if (state == 0u)
        return 1u;
    if (::ga2::load<float>(part + 0x10u) == 0.0f)
        return 1u;
    if (::ga2::load<float>(part + 0x8u) <= 0.0f)
        return 1u;
    if (::ga2::load<uint32_t>(part + 0x4u) == 0u)
        return 1u;
    (void)Axl_GetEntry12(0u, gptr<uint32_t>(sp), gptr<uint32_t>(sp + 0x8u), gptr<uint32_t>(sp + 0x4u));
    (void)Gs_SetAlphaPreset(0u, 1u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    (void)Gs_SetFrameMask(0u, 0u);
    (void)Axl_GetScaledPair(0u, gptr<float>(sp + 0xcu), gptr<float>(sp + 0x10u));
    const auto texture = [part] { return ::ga2::load<uint32_t>(part + 0x4u); };
    (void)Axl_SetRasterTextureState_C04711(
        static_cast<uint64_t>(static_cast<int64_t>(::ga2::load<int32_t>(part + 0x4u))), 0);
    const uint32_t width = Axl_GetU16_54(gptr<void>(texture()));
    const uint32_t height = Axl_GetU16_56(gptr<void>(texture()));

    const float wide = unsignedFloat211(width);
    const float scale = ::ga2::load<float>(part + 0x8u);
    const float halfWide = wide * 0.5f * scale;
    const float high = unsignedFloat211(height);
    const float px = ::ga2::load<float>(part + 0x14u);
    const float originX = ::ga2::load<float>(sp + 0xcu);
    const float py = ::ga2::load<float>(part + 0x18u);
    const float originY = ::ga2::load<float>(sp + 0x10u);
    const float halfHigh = high * 0.5f * scale;
    const float right = px + halfWide + originX;
    const float left = px - halfWide + originX;
    const float bottom = py + halfHigh + originY;
    const float top = py - halfHigh + originY;
    const float u = wide + 0.5f;
    const float v = high + 0.5f;

    const float alpha = ::ga2::load<float>(part + 0xcu);
    const float topFixed = top * 16.0f;
    const float bottomFixed = bottom * 16.0f;
    ::ga2::store<uint64_t>(sp + 0x20u, 0x1d6u);
    const float alphaFixed = alpha * 128.0f;
    ::ga2::store<uint64_t>(sp + 0x38u, 1u);
    const float vFixed = v * 16.0f;
    const uint64_t depth = static_cast<uint64_t>(::ga2::load<int32_t>(part + 0x1cu)) << 32;
    const uint64_t leftBits = fixed211(left * 16.0f);
    const uint64_t rightBits = fixed211(right * 16.0f);
    const uint64_t uBits = fixed211(u * 16.0f);
    const uint64_t xy0 = (fixed211(topFixed) << 16) | leftBits | depth;
    const uint64_t xy1 = (fixed211(bottomFixed) << 16) | rightBits | depth;
    const uint64_t colour = (fixed211(alphaFixed) << 24) | 0x3f80000000808080ull;
    const uint64_t uv1 = (fixed211(vFixed) << 16) | uBits;

    ::ga2::store<uint64_t>(sp + 0x60u, uv1);
    ::ga2::store<uint64_t>(sp + 0x70u, xy1);
    ::ga2::store<uint64_t>(sp + 0x30u, colour);
    ::ga2::store<uint64_t>(sp + 0x40u, 0x80008u);
    ::ga2::store<uint64_t>(sp + 0x50u, xy0);
    ::ga2::store<uint64_t>(sp + 0x68u, 3u);
    ::ga2::store<uint64_t>(sp + 0x78u, 5u);
    ::ga2::store<uint64_t>(sp + 0x28u, 0u);
    ::ga2::store<uint64_t>(sp + 0x48u, 3u);
    ::ga2::store<uint64_t>(sp + 0x58u, 5u);
    Gs_WriteRegisterList(gptr<void>(sp + 0x20u), 6);
    (void)Gs_SetAlphaPreset(0u, 0u);
    const uint32_t testEnable = ::ga2::load<uint32_t>(sp);
    const uint32_t testMode = ::ga2::load<uint32_t>(sp + 0x8u);
    const uint32_t writeFlag = ::ga2::load<uint32_t>(sp + 0x4u);
    (void)Gs_SetZStateContext(0u, testEnable, testMode, writeFlag);
    (void)Gs_SetFrameMask(0u, 0xff000000u);
    return 1u;
}

GA2_END_DISC_NS
