// t187: one textured sprite as a GS register list.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x0010bb28, mugen-1 0x0010bb90, mugen-2 0x0010bba8, eigou-1 0x0010bb90, eigou-2 0x0010bb90; cluster C00198
// A sprite from (x0, y0) to (x1, y1), offset by the screen origin, with the texture rectangle (u0, v0)-(u1, v1) and the
// given alpha: PRIM, RGBAQ, UV, XYZ2, UV, XYZ2. opaque != 0 selects the alpha blending PRIM (0x156 instead of 0x116).
// Frame 0xd0.
void Common_DrawTexturedSprite_C00198(uint64_t blend, float x0, float y0, float x1, float y1, float u0, float v0, float u1,
                                      float v1, float alpha)
{
    ::ga2::GuestFrame frame(0xd0u);
    const uint32_t sp = frame.addr();
    (void)Axl_GetScaledPair(0u, gptr<float>(sp), gptr<float>(sp + 4u));
    const float originX = at<float>(sp);
    const float originY = at<float>(sp + 4u);
    const float sixteen = ::ga2::floatFromBits(0x41800000u);
    const float scale = ::ga2::floatFromBits(0x43000000u);
    const auto fix = [](float f) { return static_cast<uint64_t>(static_cast<int64_t>(::ga2::cvtWS(f))); };
    const uint64_t left = fix((x0 + originX) * sixteen);
    const uint64_t top = fix((y0 + originY) * sixteen);
    const uint64_t right = fix((x1 + originX) * sixteen);
    const uint64_t bottom = fix((y1 + originY) * sixteen);
    const uint64_t depth = 0x00ffffff00000000ull;
    at<uint64_t>(sp + 0x10u) = blend != 0u ? 0x156u : 0x116u;
    at<uint64_t>(sp + 0x58u) = 3u;
    at<uint64_t>(sp + 0x38u) = 3u;
    at<uint64_t>(sp + 0x28u) = 1u;
    at<uint64_t>(sp + 0x68u) = 5u;
    at<uint64_t>(sp + 0x48u) = 5u;
    at<uint64_t>(sp + 0x18u) = 0u;
    at<uint64_t>(sp + 0x20u) = (fix(alpha * scale) << 24) | 0x3f80000000808080ull;
    at<uint64_t>(sp + 0x30u) = fix(u0 * sixteen) | (fix(v0 * sixteen) << 16);
    at<uint64_t>(sp + 0x40u) = left | (top << 16) | depth;
    at<uint64_t>(sp + 0x50u) = fix(u1 * sixteen) | (fix(v1 * sixteen) << 16);
    at<uint64_t>(sp + 0x60u) = right | (bottom << 16) | depth;
    Gs_WriteRegisterList(gptr<void>(sp + 0x10u), 6);
}
GA2_END_DISC_NS
