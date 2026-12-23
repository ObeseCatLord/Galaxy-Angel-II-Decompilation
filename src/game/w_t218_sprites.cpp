// t218: textured quads and point strips of game objects (bar, gauge, number, roll and fade strip drawing). Names are
// descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t189.h"
#include "ga2/data_addr_wave_t218.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "game/w_t35_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    using ::ga2::at;
    using ::ga2::load;
    using ::ga2::store;

    constexpr unsigned kS6_218s = 22u, kS7_218s = 23u, kFp_218s = 30u;

    uint64_t sx218s(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // swc1 $fN, offset($sp) of a prologue
    void saveFloat218(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        store<float>(frame.addr() + offset, ::ga2::g_env.ctx->f[number]);
    }

    // the compiler's unsigned word to float conversion (halves a value with the top bit set, then doubles)
    float unsignedToFloat218(uint32_t value)
    {
        if (static_cast<int32_t>(value) >= 0)
            return static_cast<float>(static_cast<int32_t>(value));
        const float half = static_cast<float>(static_cast<int32_t>((value >> 1) | (value & 1u)));
        return half + half;
    }

    float signedToFloat218(uint32_t value) { return static_cast<float>(static_cast<int32_t>(value)); }

    // (byte + 1) >> 1: a colour component in the range the GS modulates with
    uint32_t halved218(uint32_t component) { return (component + 1u) >> 1; }

    uint32_t textureWidth218(uint32_t texture) { return Axl_GetU16_54(gptr<void>(texture)); }
    uint32_t textureHeight218(uint32_t texture) { return Axl_GetU16_56(gptr<void>(texture)); }
}

// orig zettai 0x001bea68, mugen-1 0x001c25d0, mugen-2 0x001c0508, eigou-1 0x001c9bd0, eigou-2 0x001c3168; cluster C02948
// Descriptive name. Draws a gauge quad from the record (a3) at the position of the object (t0, floats at +0x70 and
// +0x74): +8 a blend number, +0xc the texture, +0x10..+0x13 the colour, +0x14..+0x3c the rectangles and scales. The
// vertical texture extent is scaled to the object's offset. Returns the record pointer of the last call.
gptr<void> Game_DrawGaugeQuad_C02948(uint32_t a0, uint32_t a1, uint32_t a2, gptr<void> record, gptr<void> object)
{
    (void)a0;
    (void)a1;
    (void)a2;
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x30u, kS6_218s);
    saveFloat218(frame, 0x70u, 26u);
    saveFloat218(frame, 0x68u, 25u);
    saveFloat218(frame, 0x60u, 24u);
    saveFloat218(frame, 0x50u, 22u);
    saveFloat218(frame, 0x48u, 21u);
    saveFloat218(frame, 0x40u, 20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x38u, w114::kRa);
    saveFloat218(frame, 0x58u, 23u);

    const uint32_t rec = record.addr;
    const uint32_t obj = object.addr + 0x60u;
    const float left = load<float>(rec + 0x14u);
    const float top = load<float>(rec + 0x18u);
    const float right = load<float>(rec + 0x1cu);
    const float bottom = load<float>(rec + 0x20u);
    const float width = right - left;
    const uint32_t c0 = load<uint8_t>(rec + 0x10u);
    const float height = bottom - top;
    const uint32_t c3 = load<uint8_t>(rec + 0x13u);
    const uint32_t c1 = load<uint8_t>(rec + 0x11u);
    const uint32_t blend = load<uint32_t>(rec + 0x8u);
    const uint32_t c2 = load<uint8_t>(rec + 0x12u);
    const float scaleX = load<float>(rec + 0x38u);
    const float scaleY = load<float>(rec + 0x3cu);
    const float offsetX = load<float>(rec + 0x24u);
    const float offsetY = load<float>(rec + 0x28u);
    const uint32_t colour = (c0 << 16) | (c3 << 24) | c2 | (c1 << 8);
    const float shiftX = offsetX * scaleX;
    const float shiftY = offsetY * scaleY;
    const float sizeX = width * scaleX;
    const float sizeY = height * scaleY;
    const float textureX = left + offsetX;
    float textureY = top + offsetY;

    const uint32_t mode = (blend << 4) & 0xf0u;
    if (mode == 0x20u)
        (void)Gs_SetAlphaPreset(0u, 2u);
    else if (mode == 0x10u)
        (void)Gs_SetAlphaPreset(0u, 1u);
    else if (mode != 0x30u)
        (void)Gs_SetAlphaPreset(0u, 0u);

    float u = textureX - shiftX;
    const float objectY = load<float>(obj + 0x14u);
    textureY = textureY - shiftY;
    const float objectX = load<float>(obj + 0x10u);
    const uint32_t texture = load<uint32_t>(rec + 0xcu);
    const uint32_t red = halved218((colour >> 16) & 0xffu);
    const uint32_t green = halved218((colour >> 8) & 0xffu);
    const uint32_t blue = halved218(colour & 0xffu);
    const uint32_t alpha = halved218(colour >> 24);
    textureY = textureY - 0.5f;
    u = u - 0.5f;
    (void)Axl_SetRasterTextureState_C04711(sx218s(texture), 0);
    Axl_SetRecordBytes_2cf4a0(red, green, blue, alpha);
    const float fullWidth = unsignedToFloat218(textureWidth218(texture));
    const float fullHeight = unsignedToFloat218(textureHeight218(texture));
    const float ratio = ::ga2::fdivS(fullHeight, sizeY);
    const float shifted = (objectX - textureY) * ratio;
    const float extent = objectY * ratio;
    if (0.0f < shifted)
        Axl_SetRectF(0.0f, shifted, fullWidth, extent);
    else
        Axl_SetRectF(0.0f, 0.0f, fullWidth, extent + shifted);
    Axl_SetRecordCorners4_2cf4a0(0u, u, objectX, u + sizeX, objectX + objectY);
    return Axl_CopyRecordTail_C04798();
}

// orig zettai 0x0014cfe0, mugen-1 0x00150570, mugen-2 0x0014d848, eigou-1 0x00151de0, eigou-2 0x00151188; cluster C01289
// Descriptive name. Draws the whole texture (a0) centred at (f12, f13), scaled by (f14, f15), with alpha f16 (1.0 is
// opaque); nothing when 128 * alpha truncates to 0 or less. Returns v0 as left: the texture height, else the record.
uint32_t Game_DrawCentredTexture_C01289(uint64_t texture, uint32_t context, float x, float y, float scaleX,
                                        float scaleY, float alpha)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    saveFloat218(frame, 0x50u, 25u);
    saveFloat218(frame, 0x48u, 24u);
    saveFloat218(frame, 0x40u, 23u);
    saveFloat218(frame, 0x38u, 22u);
    saveFloat218(frame, 0x28u, 20u);
    w114::save(frame, 0x20u, w114::kRa);
    saveFloat218(frame, 0x30u, 21u);

    const uint32_t texturePointer = static_cast<uint32_t>(texture);
    const uint32_t width = textureWidth218(texturePointer);
    const uint32_t height = textureHeight218(texturePointer);
    const int32_t opacity = ::ga2::cvtWS(alpha * 128.0f);
    if (opacity <= 0)
        return height;
    float halfWidth = signedToFloat218(width) * 0.5f;
    float halfHeight = signedToFloat218(height);
    (void)Axl_SetRasterTextureState_C04711(texture, 0);
    halfHeight = halfHeight * 0.5f;
    halfWidth = halfWidth * scaleX;
    Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, static_cast<uint32_t>(opacity));
    halfHeight = halfHeight * scaleY;
    Axl_SetRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
    Axl_SetRecordCorners4_2cf4a0(context, x - halfWidth, y - halfHeight, x + halfWidth, y + halfHeight);
    return Axl_CopyRecordTail_C04798().addr;
}

// orig zettai 0x001a5870, mugen-1 0x001b3258, mugen-2 0x001a7310, eigou-1 0x001b8d10, eigou-2 0x001b3df0; cluster C02642
// Descriptive name. Draws the remaining part of a shrinking bar: `kind` 10..12 selects which count/total pair of the
// owner (object +0x120) gives the fraction f = 1 - count / total; a full bar (f == 1) draws nothing. The record (a3) is
// updated (+0x1c). Below 0.9 and for kind 12 the record's colour is used; otherwise the flashing colour (a global word
// that is stepped on zettai and mugen-2, a word of the game holder elsewhere). Without a texture the quad is flat.
void Game_DrawRemainderBar_C02642(uint32_t a0, uint32_t a1, int64_t kind, gptr<void> record, gptr<void> object)
{
    (void)a0;
    (void)a1;
    // +0: kind 10's total, count and flag word; then kind 11's and 12's
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t total10 = 0x1ccu, count10 = 0x1d0u, flag10 = 0x1d4u, total11 = 0x1d8u, count11 = 0x1dcu,
                       flag11 = 0x1e0u, total12 = 0x1e4u, count12 = 0x1e8u, flag12 = 0x1ecu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t total10 = 0x200u, count10 = 0x208u, flag10 = 0x214u, total11 = 0x218u, count11 = 0x21cu,
                       flag11 = 0x220u, total12 = 0x224u, count12 = 0x228u, flag12 = 0x22cu;
#else
    constexpr uint32_t total10 = 0x200u, count10 = 0x204u, flag10 = 0x208u, total11 = 0x20cu, count11 = 0x210u,
                       flag11 = 0x214u, total12 = 0x218u, count12 = 0x21cu, flag12 = 0x220u;
#endif
    bool textured = false;
    {
        ::ga2::GuestFrame frame(0x50u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x28u, w114::kRa);
        saveFloat218(frame, 0x48u, 23u);
        saveFloat218(frame, 0x40u, 22u);
        saveFloat218(frame, 0x38u, 21u);
        saveFloat218(frame, 0x30u, 20u);

        float fraction = 1.0f;
        const uint32_t owner = at<uint32_t>(object.addr + 0x120u);
        if (owner != 0u)
        {
            uint32_t total = 0u, count = 0u, flag = 0u;
            if (kind == 10)
            {
                total = total10;
                count = count10;
                flag = flag10;
            }
            else if (kind == 11)
            {
                total = total11;
                count = count11;
                flag = flag11;
            }
            else if (kind == 12)
            {
                total = total12;
                count = count12;
                flag = flag12;
            }
            if (flag != 0u && at<uint32_t>(owner + flag) != 0u)
            {
                const float all = signedToFloat218(at<uint32_t>(owner + total));
                const float done = signedToFloat218(at<uint32_t>(owner + count));
                fraction = fraction - ::ga2::fdivS(done, all);
            }
        }
        if (fraction == 1.0f)
            return;

        const uint32_t rec = record.addr;
        float right = load<float>(rec + 0x1cu);
        const float left = load<float>(rec + 0x14u);
        float cut = right - left;
        float top = load<float>(rec + 0x18u);
        const bool low = fraction < ::ga2::floatFromBits(0x3f666666u);
        const float offsetX = load<float>(rec + 0x24u);
        const float bottom = load<float>(rec + 0x20u);
        float x = left + offsetX;
        const float scaleX = load<float>(rec + 0x38u);
        cut = cut * fraction;
        const float offsetY = load<float>(rec + 0x28u);
        float height = bottom - top;
        const float scaleY = load<float>(rec + 0x3cu);
        const float shiftX = offsetX * scaleX;
        const float shiftY = offsetY * scaleY;
        right = right - cut;
        height = height * scaleY;
        top = top + offsetY;
        float width = right - left;
        store<float>(rec + 0x1cu, right);
        width = width * scaleX;

        uint32_t colour;
        if (low || kind == 12)
        {
            const uint32_t c0 = load<uint8_t>(rec + 0x10u);
            const uint32_t c3 = load<uint8_t>(rec + 0x13u);
            const uint32_t c1 = load<uint8_t>(rec + 0x11u);
            const uint32_t c2 = load<uint8_t>(rec + 0x12u);
            colour = (c0 << 16) | (c3 << 24) | c2 | (c1 << 8);
        }
        else
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            // the colour steps through ff00ffff -> ffff00ff -> ffffff00 -> ffffffff -> ff00ffff
            const uint32_t current = load<uint32_t>(kData_Word_FlashColour_t218);
            if (current == 0xffff00ffu)
                store<uint32_t>(kData_Word_FlashColour_t218, 0xffffff00u);
            else if (current == 0xffffff00u)
                store<uint32_t>(kData_Word_FlashColour_t218, 0xffffffffu);
            else if (current == 0xffffffffu)
                store<uint32_t>(kData_Word_FlashColour_t218, 0xff00ffffu);
            else if (current == 0xff00ffffu)
                store<uint32_t>(kData_Word_FlashColour_t218, 0xffff00ffu);
            colour = load<uint32_t>(kData_Word_FlashColour_t218);
#else
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t holderColour = 0x504u;
#else
            constexpr uint32_t holderColour = 0x464u;
#endif
            colour = load<uint32_t>(at<uint32_t>(kData_GamePtr_t189) + holderColour);
#endif
        }

        const uint32_t texture = load<uint32_t>(rec + 0xcu);
        const uint32_t red = halved218((colour >> 16) & 0xffu);
        const uint32_t green = halved218((colour >> 8) & 0xffu);
        const uint32_t blue = halved218(colour & 0xffu);
        const uint32_t alpha = halved218(colour >> 24);
        const float y = top - shiftY;
        x = x - shiftX;
        if (texture != 0u)
        {
            (void)Axl_SetRasterTextureState_C04711(sx218s(texture), 0);
            Axl_SetRecordBytes_2cf4a0(red, green, blue, alpha);
            const uint32_t fullWidth = textureWidth218(texture);
            const uint32_t fullHeight = textureHeight218(texture);
            Axl_SetRect(0, 0, static_cast<int32_t>(fullWidth), static_cast<int32_t>(fullHeight));
            Axl_SetRecordCorners4_2cf4a0(0u, x, y, x + width, y + height);
            textured = true;
        }
        else
        {
            Axl_SetRecordBytes_2cf4e0(red, green, blue, alpha);
            Axl_SetRecordCorners4_2cf4e0(0u, x, y, x + width, y + height);
            (void)Axl_CopyFloatBlock3ToPacket();
        }
    }
    // the textured path ends with a jump to C04798, after the frame is gone
    if (textured)
        (void)Axl_CopyRecordTail_C04798();
}

// orig zettai 0x001427b0, mugen-1 0x00144ad8, mugen-2 0x001430f0, eigou-1 0x00145b78, eigou-2 0x00145620; cluster C01129
// Descriptive name. Draws the sprite object `sprite` (t0) and, when the glyph record for code `code` (a3) of the object's
// current font has a number of at least 2, its two glyph textures, at (+10, +9) and (+35, +9) from the sprite, with the
// sprite's alpha.
void Game_DrawSpriteGlyphs_C01129(gptr<void> self, uint32_t a1, uint32_t a2, uint32_t code, gptr<void> sprite)
{
    (void)a1;
    (void)a2;
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kRa);
    saveFloat218(frame, 0x50u, 24u);
    saveFloat218(frame, 0x48u, 23u);
    saveFloat218(frame, 0x40u, 22u);
    saveFloat218(frame, 0x38u, 21u);
    saveFloat218(frame, 0x30u, 20u);

    const uint32_t object = self.addr;
    const uint32_t record = sprite.addr;
    if (load<uint8_t>(record + 0x13u) == 0u)
        return;
    Common_DrawSpriteObject_C00527(sprite);
    const uint32_t glyph = code - 0x1au;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t textureTable = 0xd0u;
    const uint32_t row = at<uint32_t>(object + 0x10cu);
    const uint32_t holder = at<uint32_t>(object + 0x11cu);
    const uint32_t opacityByte = load<uint8_t>(record + 0x13u);
    const uint32_t glyphs = at<uint32_t>(holder + 0x34u);
    const uint32_t entry = glyphs + (row * 6u + glyph) * 0x150u;
#else
    constexpr uint32_t textureTable = 0xc0u;
    const uint32_t row = at<uint32_t>(object + 0xf8u);
    const uint32_t page = at<uint32_t>(object + 0xf4u);
    const uint32_t holder = at<uint32_t>(object + 0x108u) + (page << 4);
    const uint32_t glyphs = at<uint32_t>(holder + 0x14u);
    const uint32_t opacityByte = load<uint8_t>(record + 0x13u);
    const uint32_t entry = glyphs + (row * 6u + glyph) * 0x12cu;
#endif
    const float opacity = ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(opacityByte)), 255.0f);
    if (load<int16_t>(entry + 4u) < 2)
        return;

    const uint32_t textures = object + 0xcu + textureTable;
    float x = 0.0f, y = 0.0f;
    for (uint32_t digit = 0u; digit < 2u; ++digit)
    {
        const int32_t number = load<int16_t>(entry + (digit == 0u ? 6u : 4u));
        float baseX = load<float>(record + 0x14u);
        float baseY = 0.0f;
        if (digit == 0u)
            baseY = load<float>(record + 0x18u);
        const uint32_t texture = at<uint32_t>(textures + (static_cast<uint32_t>(number) << 2));
        if (digit == 0u)
        {
            x = baseX + 10.0f;
            y = baseY + 9.0f;
        }
        else
            x = baseX + 35.0f;
        const float width = unsignedToFloat218(textureWidth218(texture));
        const float height = unsignedToFloat218(textureHeight218(texture));
        const float scaled = opacity * 128.0f;
        // float to unsigned word
        uint32_t alpha;
        if (2147483648.0f <= scaled)
            alpha = static_cast<uint32_t>(::ga2::cvtWS(scaled - 2147483648.0f)) | 0x80000000u;
        else
            alpha = static_cast<uint32_t>(::ga2::cvtWS(scaled));
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Axl_SetRasterTextureState_C04711(sx218s(texture), 0);
        Axl_SetRectF(0.0f, 0.0f, width, height);
        Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, alpha & 0xffu);
        Axl_SetRecordCorners4_2cf4a0(0u, x, y, x + width, y + height);
        (void)Axl_CopyRecordTail_C04798();
    }
}

// orig zettai 0x001f1e48, mugen-1 0x0020b270, mugen-2 0x001f3900, eigou-1 0x00217898, eigou-2 0x0020bfd0; cluster C03891
// Descriptive name. Draws line segments of a scrolled point set as one primitive: the points (0x60 bytes each, the vector
// at self+0x1610) whose height equals -20 * layer are joined to their higher numbered neighbours (ids at +0x30, count at
// +0x2c, number at +0x20), then the path of self+0x1744 entries (indices from self+0x1644) is drawn over it.
uint64_t Game_DrawMapLines_C03891(gptr<void> self, int32_t layer)
{
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x78u, kS7_218s);
    w114::save(frame, 0x48u, w114::kS1);
    w114::save(frame, 0x50u, w114::kS2);
    w114::save(frame, 0x58u, w114::kS3);
    w114::save(frame, 0x60u, w114::kS4);
    w114::save(frame, 0x68u, w114::kS5);
    w114::save(frame, 0x70u, kS6_218s);
    w114::save(frame, 0x80u, w114::kRa);
    saveFloat218(frame, 0x88u, 20u);

    (void)Gs_SetZStateContext(0u, 0u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 1u);
    t35vu::makeIdentity(frame.addr());
    AxlAddMatrix(1u, gptr<float>(frame.addr()));
    (void)Axl_SetRenderParam7_C04746(sx218s(at<uint32_t>(kData_Ptr_RenderParam_t189)));
    const uint32_t points = self.addr + 0x1610u;
    Axl_ClearFlag(1);
    Axl_ClearFlag(3);
    Axl_ClearFlag(5);
    Axl_ClearFlag(6);
    Axl_ClearFlag(7);
    Axl_ClearFlag(8);
    Axl_ClearFlag(2);
    Axl_SetFlag(4);
    Axl_BeginPrimitive_C04761(2u);
    Axl_SetVec4(0.0f, 0.0f, 255.0f, 128.0f);
#if GA2_DISC_IS(EIGOU_1)
    C04767(0.0f, 1.0f, 0.0f);
#else
    Unknown_C07250(0.0f, 1.0f, 0.0f);
#endif

    const auto addPoint = [](uint32_t point) {
        (void)Axl_AddChunkPoint_C04765(load<float>(point + 0x10u), load<float>(point + 0x14u),
                                       load<float>(point + 0x18u));
    };

    const uint32_t begin = at<uint32_t>(points + 4u);
    const uint32_t end = at<uint32_t>(points + 8u);
    // divide by 0x60: shift by 5, then multiply by the inverse of 3
    const int32_t count = static_cast<int32_t>(
        static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 5) * 0xaaaaaaabu);
    const float height = static_cast<float>(layer) * -20.0f;
    if (count > 0)
    {
        int32_t left = count;
        uint32_t offset = 0u;
        do
        {
            const uint32_t point = at<uint32_t>(points + 4u) + offset;
            if (load<float>(point + 0x14u) == height)
            {
                int32_t links = at<int32_t>(point + 0x2cu);
                if (links > 0)
                {
                    int32_t k = 0;
                    uint32_t link = point + 0x30u;
                    do
                    {
                        const uint32_t other = at<uint32_t>(link);
                        link += 4u;
                        if (at<int32_t>(point + 0x20u) < at<int32_t>(other + 0x20u))
                        {
                            addPoint(point);
                            addPoint(other);
                            links = at<int32_t>(point + 0x2cu);
                        }
                        ++k;
                    } while (k < links);
                }
            }
            --left;
            offset += 0x60u;
        } while (left != 0);
    }

    const int32_t path = at<int32_t>(self.addr + 0x1744u);
    if (path >= 2)
    {
        Axl_SetVec4(255.0f, 0.0f, 0.0f, 128.0f);
        int32_t left = path - 1;
        if (left > 0)
        {
            uint32_t cursor = self.addr + 0x1648u;
            do
            {
                const uint32_t from = at<uint32_t>(cursor - 4u);
                const uint32_t base = at<uint32_t>(points + 4u);
                const uint32_t to = at<uint32_t>(cursor);
                cursor += 4u;
                const uint32_t first = base + from * 0x60u;
                const uint32_t second = base + to * 0x60u;
                if (load<float>(first + 0x14u) == height)
                {
                    addPoint(first);
                    addPoint(second);
                }
                --left;
            } while (left != 0);
        }
    }
    return Axl_CountAndFlush_C04764();
}

// orig zettai 0x0022e3b0, mugen-1 0x00247e08, mugen-2 0x0022fe60, eigou-1 0x00254b08, eigou-2 0x00248e78; cluster C04696
// Descriptive name. Draws one 2 pixel strip per message line from (x, y) on, coloured by the line's state (flags +4,
// start time +0x10 of 16 byte entries from the first to the last line number). A strip is drawn when the next line has
// another state or has flag 2; while fading (states 1 and 3) the colour moves from the previous entry of a five colour
// table over 60 ticks. The last strip takes its colour unmixed. Returns v0 as left.
uint32_t Game_DrawMessageStrips_C04696(uint32_t x, uint32_t y)
{
    constexpr uint32_t duration = 0x3cu;
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kS1);
    w114::save(frame, 0x40u, w114::kS4);
    w114::save(frame, 0x48u, w114::kS5);
    w114::save(frame, 0x50u, kS6_218s);
    w114::save(frame, 0x58u, kS7_218s);
    w114::save(frame, 0x60u, kFp_218s);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x38u, w114::kS3);
    w114::save(frame, 0x68u, w114::kRa);
    const uint32_t colours = frame.addr();
    {
        uint8_t copy[20];
        for (uint32_t i = 0; i < 20u; ++i)
            copy[i] = load<uint8_t>(kData_Vec_StripColours_t218 + i);
        for (uint32_t i = 0; i < 20u; ++i)
            store<uint8_t>(colours + i, copy[i]);
    }
    const uint32_t now = Axl_GetStateWord40();
    const uint32_t list = kData_Obj_MessageLines_t218;

    int32_t previous = -1; // t0: the state of the line before
    uint32_t elapsed = 0u; // fp
    uint32_t before = 0u;  // t6: fp as it was at the end of that line
    uint32_t yNext = y;    // s5
    uint32_t yStart = y;   // s6
    int32_t line = load<int16_t>(list + 0x2004u);

    const auto draw = [&](uint32_t r, uint32_t g, uint32_t b, uint32_t a) {
        Axl_SetRecordBytes_2cf4e0(r, g, b, a);
        Axl_SetRecordCentered4_2cf4e0(x, yStart, x + 0x20u, yNext, 0x00ffffffu);
        yStart = yNext;
        return Axl_CopyFloatBlock3ToPacket().addr;
    };
    const auto component = [](uint32_t address) { return static_cast<uint32_t>(load<uint8_t>(address)); };

    if (line < load<int16_t>(list + 0x200au))
    {
        uint32_t time = list + (static_cast<uint32_t>(line) << 4) + 0x10u;
        do
        {
            const uint32_t entry = list + (static_cast<uint32_t>(line) << 4);
            const uint32_t flags = at<uint32_t>(entry + 4u);
            int32_t state = 0;
            if ((flags & 4u) != 0u)
            {
                const uint32_t start = at<uint32_t>(time);
                if (!(now < start))
                {
                    const uint32_t age = now - start;
                    if (!(duration < age))
                    {
                        elapsed = age;
                        state = 1;
                    }
                }
            }
            else if ((flags & 1u) == 0u)
                state = 4;
            else
            {
                state = 2;
                const uint32_t start = at<uint32_t>(time);
                if (!(now < start))
                {
                    const uint32_t age = now - start;
                    if (!(duration < age))
                    {
                        elapsed = age;
                        state = 3;
                    }
                }
            }
            if (previous >= 0 && (previous != state || (flags & 2u) != 0u))
            {
                const uint32_t c = colours + (static_cast<uint32_t>(previous) << 2);
                if (previous == 1 || previous == 3)
                {
                    // previous colour + (this - previous) * t / 60, in the original's signed arithmetic
                    uint32_t mixed[4];
                    for (uint32_t k = 0; k < 4u; ++k)
                    {
                        const uint32_t from = component(c + k);
                        const uint32_t to = component(c - 4u + k);
                        const int32_t product = static_cast<int32_t>((to - from) * before);
                        mixed[k] = static_cast<uint32_t>(product / static_cast<int32_t>(duration)) + from;
                    }
                    (void)draw(mixed[0], mixed[1], mixed[2], mixed[3]);
                }
                else
                    (void)draw(component(c), component(c + 1u), component(c + 2u), component(c + 3u));
            }
            ++line;
            previous = state;
            before = elapsed;
            yNext += 2u;
            time += 0x10u;
        } while (line < load<int16_t>(list + 0x200au));
    }
    if (previous < 0)
        return 1u;
    const uint32_t c = colours + (static_cast<uint32_t>(previous) << 2);
    return draw(component(c), component(c + 1u), component(c + 2u), component(c + 3u));
}

GA2_END_DISC_NS
