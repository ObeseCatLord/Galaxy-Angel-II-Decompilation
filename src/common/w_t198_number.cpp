// t198: draws a decimal number with the digit glyphs of a texture.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x001117a8, mugen-1 0x00111810, mugen-2 0x00111828, eigou-1 0x00111810, eigou-2 0x00111810; cluster C00281
// Descriptive name: draws |value| right to left with at least `minDigits` digits, 18 units high texels scaled by
// size / 18; `flags` bit 4 adds a separator every three digits, bits 0..1 place the number (0: it starts at x, 2: centred
// on x, 1 and 3: it ends at x). `colour` is the corner word, the third argument is not read. A negative value gets a minus
// sign. Returns the width the digits and separators were laid out for, times the scale. A glyph entry is 12 bytes
// {u, v, width}: 12 is the separator, 13 the minus sign, 16 + d the digit d. Frame 0xa0: the colour, the value and the
// separator flag at +0, +4, +8, s0..s7 and fp +0x10..+0x50, ra +0x58, f20..f26 +0x60..+0x90.
float Common_DrawNumber_C00281(uint32_t colour, int32_t size, uint32_t unused, uint32_t flags, int32_t minDigits,
                               int32_t value, float x, float y)
{
    (void)unused;
    using ::ga2::load;
    ::ga2::GuestFrame frame(0xa0u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 0x10u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x50u, 30u);
    w114::save(frame, 0x58u, w114::kRa);
    for (uint32_t i = 0; i < 7u; ++i)
        ::ga2::store<float>(frame.addr() + 0x60u + 8u * i, ::ga2::g_env.ctx->f[20u + i]);
    ::ga2::store<uint32_t>(frame.addr() + 4u, static_cast<uint32_t>(value));
    ::ga2::store<uint32_t>(frame.addr(), colour);

    const float scale = static_cast<float>(size) / 18.0f;
    int32_t rest = value < 0 ? static_cast<int32_t>(0u - static_cast<uint32_t>(value)) : value;
    int32_t digits = 1;
    if (!(rest < 10))
    {
        uint32_t bound = 10u;
        do
        {
            bound *= 10u;
            ++digits;
        } while (!(rest < static_cast<int32_t>(bound)));
    }
    if (minDigits > 0 && digits < minDigits)
        digits = minDigits;

    const uint32_t table = kData_Tab_NumberGlyphs_t198;
    uint32_t separator = load<uint32_t>(table + 0x98u) + 1u;
    const uint32_t tens = static_cast<uint32_t>(digits) * 10u;
    uint32_t width = rest < 0 ? tens + 9u : tens - 1u;
    const uint32_t grouped = flags & 0x10u;
    ::ga2::store<uint32_t>(frame.addr() + 8u, grouped);
    if (grouped != 0u)
        width += static_cast<uint32_t>((digits - 1) / 3) * separator;

    const uint32_t align = flags & 3u;
    const float total = static_cast<float>(static_cast<int32_t>(width));
    if (align == 0u)
        x = x + total * scale;
    else if (align == 2u)
        x = x + total * scale * 0.5f;

    (void)Axl_SetRasterTextureState_C04711(
        static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(kData_Ptr_NumberTexture_t198))), 0);

    // the glyph whose entry is at `entry`, its left edge at `left`
    const auto glyph = [&](uint32_t entry, float left, bool digit, uint32_t &glyphWidth) {
        const uint32_t w = load<uint32_t>(entry + 8u);
        const uint32_t u = load<uint32_t>(entry);
        const uint32_t v = load<uint32_t>(entry + 4u);
        glyphWidth = w;
        const auto wide = [](uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); };
        const uint64_t clamp = (wide(u) << 4) | (wide(v + 0x11u) << 34) | (wide(u + w - 1u) << 14) | 0xau | (wide(v) << 24);
        if (digit)
            left = left + static_cast<float>(static_cast<int32_t>(9u - w)) * 0.5f * scale;
        (void)Gs_SetClamp(0u, clamp);
        Axl_SetRect(static_cast<int32_t>(u), static_cast<int32_t>(v), static_cast<int32_t>(w), 0x12);
        const float right = left + static_cast<float>(static_cast<int32_t>(w)) * scale;
        Axl_SetRecordCorners4_2cf4a0(load<uint32_t>(frame.addr()), left, y, right, y + scale * 18.0f);
        (void)Axl_CopyRecordTail_C04798();
    };

    for (int32_t i = 0; i < digits; ++i)
    {
        const int32_t digit = rest % 10;
        rest = rest / 10;
        if (load<uint32_t>(frame.addr() + 8u) != 0u && i != 0 && i % 3 == 0)
        {
            const uint32_t entry = table + 0x90u;
            const uint32_t w = load<uint32_t>(entry + 8u);
            const float left = x - static_cast<float>(static_cast<int32_t>(w)) * scale;
            uint32_t drawn = 0u;
            glyph(entry, left, false, drawn);
            x = x - static_cast<float>(static_cast<int32_t>(drawn + 1u)) * scale;
        }
        uint32_t drawn = 0u;
        glyph(table + static_cast<uint32_t>(digit + 0x10) * 12u, x - scale * 9.0f, true, drawn);
        x = x - scale * 10.0f;
    }
    if (load<int32_t>(frame.addr() + 4u) < 0)
    {
        uint32_t drawn = 0u;
        glyph(table + 0x9cu, x - scale * 9.0f, true, drawn);
    }
    return total * scale;
}
GA2_END_DISC_NS
