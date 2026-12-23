// t212 test support: the sprite object and the textures of the draw tests.
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_wave_t212.h"
#include "w_t197_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace t212test
{
    using namespace t197test;

    constexpr uint32_t kSprite = 0x00600000u, kObject = 0x00601000u, kTexA = 0x00602000u, kTexB = 0x00602100u,
                       kTexC = 0x00602200u, kTexD = 0x00602300u;

    // A kind 0 sprite: rectangle (10, 20)..(110, 220), pivot (4, 8), scales (2, 0.5), no rotation.
    inline void seedSprite212(uint32_t texture)
    {
        std::memset(mem(kSprite), 0, 0x100u);
        put32(kSprite + 0xcu, texture);
        *mem(kSprite + 0x10u) = 0x12u;
        *mem(kSprite + 0x11u) = 0x35u;
        *mem(kSprite + 0x12u) = 0xffu;
        *mem(kSprite + 0x13u) = 0x80u;
        const float values[]{10.0f, 20.0f, 110.0f, 220.0f, 4.0f, 8.0f, 0.0f, 0.0f, 0.0f, 2.0f, 0.5f};
        for (uint32_t i = 0; i < 11u; ++i)
            putF(kSprite + 0x14u + 4u * i, values[i]);
    }
    inline void seedTextures212()
    {
        openPacket();
        seedTexture(kTexA, 64u, 32u);
        seedTexture(kTexB, 16u, 8u);
        seedTexture(kTexC, 128u, 64u);
        seedTexture(kTexD, 256u, 128u);
    }
}
GA2_END_DISC_NS
