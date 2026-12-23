// t211 test support. Each native is compared with a model written out from its listing, run from the same seeded state
// (t197test::same: all guest memory below the stacks must come out alike). The addresses are written here again.
#pragma once
#include "w_t197_support.h"

#include <cstring>
#include <limits>

GA2_BEGIN_DISC_NS
namespace t211test
{
    using namespace t197test;

    constexpr uint32_t kSprite = 0x00600000u, kObject = 0x00601000u, kTexture = 0x00602000u, kUnit = 0x00603000u,
                       kGame = 0x00610000u, kSelf = 0x00620000u, kPart = 0x00630000u, kSpare = 0x00640000u;

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kGamePtr = 0x2cca6cu, kMapPtr = 0x2b6640u, kState = 0x448u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kGamePtr = 0x2e8fbcu, kMapPtr = 0x2d2b40u, kState = 0x450u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kGamePtr = 0x2ce58cu, kMapPtr = 0x2b8140u, kState = 0x448u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kGamePtr = 0x2f7070u, kMapPtr = 0x2e0bc0u, kState = 0x4f0u;
#else
    constexpr uint32_t kGamePtr = 0x2ea06cu, kMapPtr = 0x2d3bc0u, kState = 0x450u;
#endif

    inline void putByte(uint32_t at, uint32_t v) { *mem(at) = static_cast<uint8_t>(v); }
    inline void putQ(uint32_t at, float x, float y, float z, float w)
    {
        putF(at, x);
        putF(at + 4u, y);
        putF(at + 8u, z);
        putF(at + 12u, w);
    }

    // A sprite object the painter C00527 draws as a plain quad, so that a call of it shows in the packet.
    inline void seedSprite()
    {
        openPacket();
        seedTexture(kTexture, 200u, 100u);
        std::memset(mem(kSprite), 0, 0x100u);
        put32(kSprite + 0xcu, kTexture);
        putByte(kSprite + 0x10u, 0x12u);
        putByte(kSprite + 0x11u, 0x34u);
        putByte(kSprite + 0x12u, 0x56u);
        putByte(kSprite + 0x13u, 0x98u);
        putQ(kSprite + 0x14u, 10.0f, 20.0f, 110.0f, 220.0f);
        putF(kSprite + 0x24u, 4.0f);
        putF(kSprite + 0x28u, 8.0f);
        putF(kSprite + 0x38u, 2.0f);
        putF(kSprite + 0x3cu, 0.5f);
        put32(kGamePtr, kGame);
    }
    inline void paint() { Common_DrawSpriteObject_C00527(gptr<void>(kSprite)); }
    inline gptr<void> sprite() { return gptr<void>(kSprite); }
    inline gptr<void> object() { return gptr<void>(kObject); }
}
GA2_END_DISC_NS
