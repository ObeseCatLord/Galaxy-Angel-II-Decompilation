// t212: the sprite draw callbacks that wrap Common_DrawSpriteObject_C00527, the tinted picture callback and the selection
// bar with its text. The callbacks take the sprite in a3 and the owning object in t0.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t212.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx212(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    void saveFloat212(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        store<float>(frame.addr() + offset, ::ga2::g_env.ctx->f[number]);
    }

    // The shape of C01428 / C01429 / C01430: draw the sprite with its texture word (+0xc) replaced by the word at
    // `offset` of the object, then put the sprite's own word back.
    void drawWithTexture212(gptr<void> sprite, gptr<void> object, uint32_t offset)
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x10u, w114::kRa);
        w114::save(frame, 0x08u, w114::kS1);
        const uint32_t texture = load<uint32_t>(object.addr + offset);
        const uint32_t own = load<uint32_t>(sprite.addr + 0xcu);
        store<uint32_t>(sprite.addr + 0xcu, texture);
        Common_DrawSpriteObject_C00527(sprite);
        store<uint32_t>(sprite.addr + 0xcu, own);
    }
}

// orig zettai 0x00155ed0, mugen-1 0x00159e40, mugen-2 0x001567c8, eigou-1 0x0015be08, eigou-2 0x0015acb0; cluster C01426
// descriptive name: draws the sprite while the object's word +0x24 is not zero.
void Game_DrawSpriteIfFlag_C01426(uint64_t unused0, uint64_t unused1, uint64_t unused2, gptr<void> sprite, gptr<void> object)
{
    (void)unused0;
    (void)unused1;
    (void)unused2;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    if (load<uint32_t>(object.addr + 0x24u) != 0u)
        Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x00155ef8, mugen-1 0x00159e68, mugen-2 0x001567f0, eigou-1 0x0015be30, eigou-2 0x0015acd8; cluster C01427
// descriptive name: draws the sprite while the object's word +0x24 is zero.
void Game_DrawSpriteIfNoFlag_C01427(uint64_t unused0, uint64_t unused1, uint64_t unused2, gptr<void> sprite,
                                    gptr<void> object)
{
    (void)unused0;
    (void)unused1;
    (void)unused2;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    if (load<uint32_t>(object.addr + 0x24u) == 0u)
        Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x00155f20, mugen-1 0x00159e90, mugen-2 0x00156818, eigou-1 0x0015be58, eigou-2 0x0015ad00; cluster C01428
// descriptive name: draws the sprite with the object's word +0x1c as its texture.
void Game_DrawSpriteWithObjectTexture1C_C01428(uint64_t unused0, uint64_t unused1, uint64_t unused2, gptr<void> sprite,
                                               gptr<void> object)
{
    (void)unused0;
    (void)unused1;
    (void)unused2;
    drawWithTexture212(sprite, object, 0x1cu);
}

// orig zettai 0x00155f60, mugen-1 0x00159ed0, mugen-2 0x00156858, eigou-1 0x0015be98, eigou-2 0x0015ad40; cluster C01429
// descriptive name: draws the sprite with the object's word +0x18 as its texture.
void Game_DrawSpriteWithObjectTexture18_C01429(uint64_t unused0, uint64_t unused1, uint64_t unused2, gptr<void> sprite,
                                               gptr<void> object)
{
    (void)unused0;
    (void)unused1;
    (void)unused2;
    drawWithTexture212(sprite, object, 0x18u);
}

// orig zettai 0x00155fa0, mugen-1 0x00159f10, mugen-2 0x00156898, eigou-1 0x0015bed8, eigou-2 0x0015ad80; cluster C01430
// descriptive name: draws the sprite with the object's word +0x20 as its texture.
void Game_DrawSpriteWithObjectTexture20_C01430(uint64_t unused0, uint64_t unused1, uint64_t unused2, gptr<void> sprite,
                                               gptr<void> object)
{
    (void)unused0;
    (void)unused1;
    (void)unused2;
    drawWithTexture212(sprite, object, 0x20u);
}

// orig zettai 0x0016c578, mugen-1 0x00176f70, mugen-2 0x0016e018, eigou-1 0x0017ac30, eigou-2 0x00177a90; cluster C01881
// descriptive name: while the object's word +0x174 is set, draws the selection bar (252 x 22) at the row +0x17c below the
// sprite's corner, its height eased into the float +0x180 (0.3 old + 0.7 new, taken at once from 0); then draws the
// object's text (+0x164) at the sprite's corner. Frame 0x30.
void Game_DrawSelectionBarText_C01881(uint64_t unused0, uint64_t unused1, uint64_t unused2, gptr<void> sprite,
                                      gptr<void> object)
{
    (void)unused0;
    (void)unused1;
    (void)unused2;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t s = sprite.addr;
    const uint32_t o = object.addr;
    if (load<uint32_t>(o + 0x174u) != 0u)
    {
        const float pivotY = load<float>(s + 0x28u);
        const float scaleY = load<float>(s + 0x3cu);
        const float top = load<float>(s + 0x18u);
        const float pivotX = load<float>(s + 0x24u);
        const float y = (top + pivotY) - pivotY * scaleY;
        const float left = load<float>(s + 0x14u);
        const float scaleX = load<float>(s + 0x38u);
        const float old = load<float>(o + 0x180u);
        const uint32_t row = load<uint32_t>(o + 0x17cu) * 0x16u;
        const float x = (left + pivotX) - pivotX * scaleX;
        const uint32_t target = static_cast<uint32_t>(::ga2::cvtWS(y)) + row;
        const uint32_t barX = static_cast<uint32_t>(::ga2::cvtWS(x));
        const float wanted = static_cast<float>(static_cast<int32_t>(target));
        if (old == 0.0f)
            store<float>(o + 0x180u, wanted);
        else
        {
            const float kept = old * std::bit_cast<float>(0x3e99999au); // 0.3
            const float added = wanted * std::bit_cast<float>(0x3f333333u); // 0.7
            store<float>(o + 0x180u, kept + added);
        }
        const uint32_t barY = static_cast<uint32_t>(::ga2::cvtWS(load<float>(o + 0x180u)));
        Axl_SetRecordBytes_2cf4e0(0x80u, 0xfeu, 0xffu, 0x80u);
        Axl_SetRecordCentered4_2cf4e0(barX, barY, barX + 0xfcu, barY + 0x16u, 0u);
        (void)Axl_CopyFloatBlock3ToPacket();
    }
    const float pivotX = load<float>(s + 0x24u);
    const float pivotY = load<float>(s + 0x28u);
    const float scaleY = load<float>(s + 0x3cu);
    const float left = load<float>(s + 0x14u);
    const float top = load<float>(s + 0x18u);
    const float offsetY = pivotY * scaleY;
    const float scaleX = load<float>(s + 0x38u);
    const float sumX = left + pivotX;
    const float sumY = top + pivotY;
    const uint32_t text = load<uint32_t>(o + 0x164u);
    const float offsetX = pivotX * scaleX;
    Game_DrawObjectText_C03282(gptr<const uint8_t>(text), 0u, sumX - offsetX, sumY - offsetY);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001baf18, mugen-2 0x001bc9b8; cluster C07134
// descriptive name: while bit 2 of the game's flags is set, draws the sprite's picture (+0xc) or a plain rectangle,
// tinted by half the bytes +0x10..+0x12 (rounded up) and half the alpha of a global float, at the sprite's rectangle
// (+0x14..+0x20) scaled (+0x38, +0x3c) about its pivot (+0x24, +0x28). Frame 0x50; the textured path ends in a tail call.
void Game_DrawTintedPicture_C07134(uint64_t unused0, uint64_t unused1, uint64_t unused2, gptr<void> sprite)
{
    (void)unused0;
    (void)unused1;
    (void)unused2;
    bool tail = false;
    {
        const uint32_t game = load<uint32_t>(kData_Ptr_Game_t212);
        ::ga2::GuestFrame frame(0x50u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x28u, w114::kRa);
        saveFloat212(frame, 0x48u, 23u);
        saveFloat212(frame, 0x40u, 22u);
        saveFloat212(frame, 0x38u, 21u);
        saveFloat212(frame, 0x30u, 20u);
        if (Game_TestWord700Bit2(gptr<void>(game)) != 0u)
        {
            const uint32_t s = sprite.addr;
            const uint32_t red = load<uint8_t>(s + 0x10u);
            const float level = load<float>(kData_Flt_PictureAlpha_t212);
            const uint32_t green = load<uint8_t>(s + 0x11u);
            const uint32_t blue = load<uint8_t>(s + 0x12u);
            constexpr float kTwo31 = 2147483648.0f;
            const uint32_t alpha = kTwo31 <= level
                                       ? static_cast<uint32_t>(::ga2::cvtWS(level - kTwo31)) | 0x80000000u
                                       : static_cast<uint32_t>(::ga2::cvtWS(level));
            const uint32_t r = (red + 1u) >> 1;
            const uint32_t g = (green + 1u) >> 1;
            const uint32_t b = (blue + 1u) >> 1;
            const uint32_t a = ((alpha & 0xffu) + 1u) >> 1;
            const float left = load<float>(s + 0x14u);
            const float scaleX = load<float>(s + 0x38u);
            const float top = load<float>(s + 0x18u);
            const float scaleY = load<float>(s + 0x3cu);
            const float pivotX = load<float>(s + 0x24u);
            const float pivotY = load<float>(s + 0x28u);
            const float right = load<float>(s + 0x1cu);
            const float originX = pivotX * scaleX;
            const float bottom = load<float>(s + 0x20u);
            const float originY = pivotY * scaleY;
            const float spanX = right - left;
            const float spanY = bottom - top;
            const uint32_t texture = load<uint32_t>(s + 0xcu);
            const float x = (left + pivotX) - originX;
            const float y = (top + pivotY) - originY;
            const float width = spanX * scaleX;
            const float height = spanY * scaleY;
            if (texture != 0u)
            {
                (void)Axl_SetRasterTextureState_C04711(sx212(texture), 0);
                Axl_SetRecordBytes_2cf4a0(r, g, b, a);
                const uint32_t pictureWidth = Axl_GetU16_54(gptr<void>(texture));
                const uint32_t pictureHeight = Axl_GetU16_56(gptr<void>(texture));
                Axl_SetRect(0, 0, static_cast<int32_t>(pictureWidth), static_cast<int32_t>(pictureHeight));
                Axl_SetRecordCorners4_2cf4a0(0u, x, y, x + width, y + height);
                tail = true;
            }
            else
            {
                Axl_SetRecordBytes_2cf4e0(r, g, b, a);
                Axl_SetRecordCorners4_2cf4e0(0u, x, y, x + width, y + height);
                (void)Axl_CopyFloatBlock3ToPacket();
            }
        }
    }
    if (tail)
        (void)Axl_CopyRecordTail_C04798();
}
#endif

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
// orig mugen-1 0x001bd480, eigou-1 0x001c2fa8, eigou-2 0x001be018; cluster C02770
// descriptive name: draws the sprite while the game's mode word is 3 and C02734 of the second entry of the global holder
// is not zero. Frame 0x10.
void Game_DrawSpriteInMode3_C02770(uint64_t unused0, uint64_t unused1, uint64_t unused2, gptr<void> sprite)
{
    (void)unused0;
    (void)unused1;
    (void)unused2;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kMode = 0x4f0u;
#else
    constexpr uint32_t kMode = 0x450u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t game = load<uint32_t>(kData_Ptr_Game_t212);
    if (load<uint32_t>(game + kMode) != 3u)
        return;
    const uint32_t holder = load<uint32_t>(kData_Ptr_ModelSet_t212);
    const uint32_t entries = load<uint32_t>(holder + 0xcu);
    if (Game_GetWord_C02734(gptr<void>(load<uint32_t>(entries + 0xcu))) != 0)
        Common_DrawSpriteObject_C00527(sprite);
}
#endif
GA2_END_DISC_NS
