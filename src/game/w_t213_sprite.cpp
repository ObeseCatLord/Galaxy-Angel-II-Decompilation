// t213: the draw routine of a sprite effect (a flat screen rectangle or a turned quad in the world).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t213.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "game/w_t213_vu.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    inline float spriteBits213(uint32_t v) { return std::bit_cast<float>(v); }
    inline uint64_t spriteWord213(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSpriteImages213 = 0x6f8u;
    constexpr uint32_t kSpriteCamera213 = 0x4f0u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kSpriteImages213 = 0x634u;
    constexpr uint32_t kSpriteCamera213 = 0x450u;
#else
    constexpr uint32_t kSpriteImages213 = 0x584u;
#endif

    // The image of the effect's kind as the raster texture. `column` 0 or 1.
    uint32_t spriteTexture213(uint32_t block, uint32_t column)
    {
        const uint32_t game = at<uint32_t>(kData_Ptr_Game_t213);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t kind = at<uint32_t>(block + 0xcu);
        const uint32_t stride = 0x10u;
#else
        const uint32_t kind = at<uint32_t>(at<uint32_t>(block + 4u) + 8u);
        const uint32_t stride = 0xcu;
#endif
        const uint32_t images = at<uint32_t>(game + kSpriteImages213);
        const uint32_t slot = at<uint32_t>(kData_Tbl_SpriteImage_t213 + kind * stride + 4u * column);
        const uint32_t texture = at<uint32_t>(images + (slot << 2u));
        (void)Axl_SetRasterTextureState_C04711(spriteWord213(texture), 0);
        return texture;
    }
}

// orig zettai 0x001944e0, mugen-1 0x001a2370, mugen-2 0x00195f80, eigou-1 0x001a78c8, eigou-2 0x001a2ef8; cluster C02377
// Draws the sprite effect of the block at self+0x60; returns 1.
// While the game's flag word is clear: the position (self+0x70, +0x78; times 0.001) is projected with the matrix of
// Game_FieldAddr4C0 and, when the point is in front and the square of side 8 * size lies on the 640x480 screen, a
// rectangle with the texture of the kind is drawn there; the Z state is restored afterwards in every case.
// Otherwise: a square of side 25 * size, turned by self+0xf8 (zettai and mugen-2 +0xb8), is drawn at the position in
// the world with the kind's texture: mode 0 the whole image, mode 1 one cell of a 4x4 sheet picked by the time
// (self+0xe8..+0xec, 32 cells a second), any other mode nothing.
// The kind: zettai and mugen-2 take *(block+0xc) of the block *(self+0x64)+8 (+0x28 when the slot result of self+0xb0
// is nonzero); the other discs take *(*(self+0x64)+8) and call the slot result of self+0xf0 without using it.
// Frame 0x170 (zettai, mugen-2) or 0x160: screen words +0, point +0x10, identity +0x20, position +0x60, corners +0x70,
// matrix +0xb0, uv +0xf0; s registers from +0x110.
int32_t Game_DrawSpriteEffect_C02377(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x170u);
    constexpr unsigned kSaved = 7u;
    constexpr uint32_t kRaSlot = 0x148u, kF20 = 0x150u, kF21 = 0x158u, kF22 = 0x160u;
    constexpr uint32_t kSlot = 0x50u, kSize = 0x20u, kMode = 0x5cu, kAngle = 0x58u, kStart = 0x48u, kTime = 0x4cu;
#else
    ::ga2::GuestFrame frame(0x160u);
    constexpr unsigned kSaved = 5u;
    constexpr uint32_t kRaSlot = 0x138u, kF20 = 0x140u, kF21 = 0x148u, kF22 = 0x150u;
    constexpr uint32_t kSlot = 0x90u, kSize = 0x60u, kMode = 0x9cu, kAngle = 0x98u, kStart = 0x88u, kTime = 0x8cu;
#endif
    for (unsigned i = 0; i < kSaved; ++i)
        w114::save(frame, 0x110u + 8u * i, w114::kS0 + i);
    w114::save(frame, kRaSlot, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + kF22, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[22]));
    ::ga2::store<uint32_t>(frame.addr() + kF21, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[21]));
    ::ga2::store<uint32_t>(frame.addr() + kF20, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    const uint32_t sp = frame.addr();
    const uint32_t beam = self.addr + 0x60u;

    const uint32_t result = Game_GetSlotResult(gptr<void>(at<uint32_t>(beam + kSlot)));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t object = at<uint32_t>(beam + 4u);
    const uint32_t block = object + (result == 0u ? 0x8u : 0x28u);
#else
    (void)result;
    const uint32_t block = beam; // the kind is read through *(beam+4) at each use
#endif
    const float size = at<float>(beam + kSize) * 25.0f;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const bool inWorld =
        Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_Game_t213))) != 0u;
#else
    const bool inWorld = at<uint32_t>(at<uint32_t>(kData_Ptr_Game_t213) + kSpriteCamera213) != 0u;
#endif

    const float unit = spriteBits213(0x3a83126eu);
    if (!inWorld)
    {
        (void)Axl_GetEntry12(0u, gptr<uint32_t>(sp), gptr<uint32_t>(sp + 8u), gptr<uint32_t>(sp + 4u));
        (void)Gs_SetZStateContext(0u, 0u, 2u, 0u);
        Axl_SetFlag(4);
        const uint32_t texture = spriteTexture213(block, 0u);
        const uint32_t width = Axl_GetU16_54(gptr<void>(texture));
        const uint32_t height = Axl_GetU16_56(gptr<void>(texture));
        Axl_SetRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
        (void)Gs_SetAlphaPreset(0u, 1u);
        Axl_SetRecordBytes_2cf4a0(255u, 255u, 255u, 255u);

        const uint32_t point = sp + 0x10u;
        const float x0 = at<float>(beam + 0x10u) * unit;
        at<uint32_t>(point + 4u) = 0u;
        at<float>(point) = x0;
        const float z0 = at<float>(beam + 0x18u);
        at<float>(point + 0xcu) = 1.0f;
        at<float>(point + 8u) = z0 * unit;
        const gptr<void> matrix = Game_FieldAddr4C0(gptr<void>(at<uint32_t>(kData_Ptr_Game_t213)));
        t213vu::transform(matrix.addr, point, point, 1u);

        const float w = at<float>(point + 0xcu);
        float half = at<float>(beam + kSize) * 8.0f;
        if (!(w == 0.0f))
        {
            const float sx = (::ga2::fdivS(at<float>(point), w) - 2048.0f) + 320.0f;
            half = half * 0.5f;
            const float sy = (::ga2::fdivS(at<float>(point + 4u), w) - 2048.0f) + 240.0f;
            const float right = sx + half;
            const float left = sx - half;
            const float bottom = sy + half;
            const float top = sy - half;
            if (0.0f <= right && left <= 639.0f && 0.0f <= bottom && top <= 479.0f)
            {
                Axl_SetRecordCorners4_2cf4a0(0u, left, top, right, bottom);
                (void)Axl_CopyRecordTail_C04798();
            }
        }
        (void)Gs_SetZStateContext(0u, at<uint32_t>(sp), at<uint32_t>(sp + 8u), at<uint32_t>(sp + 4u));
        return 1;
    }

    (void)Gs_SetAlphaPreset(0u, 1u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 0u);
    const uint32_t identity = sp + 0x20u;
    t213vu::identity(identity);
    AxlAddMatrix(1u, gptr<float>(identity));
    (void)Axl_SetRenderParam7_C04746(spriteWord213(at<uint32_t>(kData_Word_RenderTexture_t213)));
    Axl_SetFlag(1);
    Axl_ClearFlag(3);
    Axl_ClearFlag(5);
    Axl_ClearFlag(6);
    Axl_ClearFlag(7);
    Axl_ClearFlag(8);
    Axl_SetFlag(2);
    Axl_SetFlag(4);

    const uint32_t position = sp + 0x60u;
    at<float>(position) = at<float>(beam + 0x10u);
    at<float>(position + 4u) = at<float>(beam + 0x14u);
    at<float>(position + 8u) = at<float>(beam + 0x18u);
    at<float>(position + 0xcu) = 1.0f;
    const uint32_t system = at<uint32_t>(kData_Ptr_ModelSystem_t213);
    const uint32_t cameras = at<uint32_t>(system + 0xcu);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t index = Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_Game_t213)));
#else
    const uint32_t index = at<uint32_t>(at<uint32_t>(kData_Ptr_Game_t213) + kSpriteCamera213);
#endif
    const uint32_t view = at<uint32_t>(cameras + (index << 2u)) + 0x20u;
    t213vu::transform(view, position, position, 1u);
    AxlAddMatrix(0u, gptr<float>(identity));

    const float half = size * 0.5f;
    const uint32_t mode = at<uint32_t>(beam + kMode);
    if (mode == 0u)
        spriteTexture213(block, 0u);
    else if (mode == 1u)
        spriteTexture213(block, 1u);

    // Corners (-h,-h), (h,-h), (-h,h), (h,h), each z 0 and w 1.
    const uint32_t corners = sp + 0x70u;
    for (uint32_t i = 0; i < 4u; ++i)
    {
        at<float>(corners + 0x10u * i) = (i & 1u) != 0u ? half : -half;
        at<float>(corners + 0x10u * i + 4u) = i < 2u ? -half : half;
        at<uint32_t>(corners + 0x10u * i + 8u) = 0u;
        at<float>(corners + 0x10u * i + 0xcu) = 1.0f;
    }
    const uint32_t turn = sp + 0xb0u;
    t213vu::identity(turn);
    at<float>(turn) = Libc_cosf(at<float>(beam + kAngle));
    at<float>(turn + 4u) = -Libc_sinf(at<float>(beam + kAngle));
    at<float>(turn + 0x10u) = Libc_sinf(at<float>(beam + kAngle));
    at<float>(turn + 0x14u) = Libc_cosf(at<float>(beam + kAngle));
    sceVu0TransMatrix(gptr<float>(turn), gptr<float>(turn), gptr<float>(position));
    for (uint32_t i = 0; i < 4u; ++i)
        t213vu::transform(turn, corners + 0x10u * i, corners + 0x10u * i, 1u);

    const uint32_t shown = at<uint32_t>(beam + kMode);
    const float full = spriteBits213(0x437f0000u);
    const float alpha = spriteBits213(0x43000000u);
    if (shown == 0u)
    {
        const uint32_t uv = sp + 0xf0u;
        for (uint32_t i = 0; i < 4u; ++i)
            at<uint64_t>(uv + 8u * i) = at<uint64_t>(kData_Tbl_SpriteUv_t213 + 8u * i);
        Axl_BeginPrimitive_C04761(0x13u);
        Axl_SetVec4(full, full, full, alpha);
        for (uint32_t i = 0; i < 4u; ++i)
        {
            const uint32_t corner = corners + 0x10u * i;
            Axl_SetVec2Slot(at<float>(uv + 8u * i), at<float>(uv + 8u * i + 4u), 0u);
            (void)Axl_AddChunkPoint_C04765(at<float>(corner), at<float>(corner + 4u), at<float>(corner + 8u));
        }
        (void)Axl_CountAndFlush_C04764();
    }
    else if (shown == 1u)
    {
        const float start = at<float>(beam + kStart);
        float cells = (at<float>(beam + kTime) - start) * 16.0f;
        cells = cells + cells;
        const int32_t cell = ::ga2::cvtWS(cells);
        Axl_BeginPrimitive_C04761(0x13u);
        Axl_SetVec4(full, full, full, alpha);
        const int32_t row = cell / 4;
        const float rowV = static_cast<float>(row) * 0.25f;
        const float columnU = static_cast<float>(cell - row * 4) * 0.25f;
        for (int32_t i = 0; i < 4; ++i)
        {
            const uint32_t corner = corners + 0x10u * static_cast<uint32_t>(i);
            const float u = columnU + static_cast<float>(i % 2) * 0.25f;
            const float v = rowV + static_cast<float>(i / 2) * 0.25f;
            Axl_SetVec2Slot(u, v, 0u);
            (void)Axl_AddChunkPoint_C04765(at<float>(corner), at<float>(corner + 4u), at<float>(corner + 8u));
        }
        (void)Axl_CountAndFlush_C04764();
    }
    AxlAddMatrix(0u, gptr<float>(view));
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
GA2_END_DISC_NS
