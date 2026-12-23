// t216: text drawing of menus, unit labels and the adventure choice list. Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/fpu.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    float bitsT216(uint32_t bits)
    {
        float f;
        std::memcpy(&f, &bits, 4);
        return f;
    }
    void saveF216(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        store<float>(frame.addr() + offset, ::ga2::g_env.ctx->f[number]);
    }

    // The rectangle of the two unit labels: the text's right edge and top line, each the sum of two fields minus a
    // scaled one, every term rounded up by 0.001 before truncation.
    struct Corner216
    {
        uint32_t x, y;
    };
    Corner216 cornerT216(uint32_t rect)
    {
        const float a = load<float>(rect + 0x14u), b = load<float>(rect + 0x24u), c = load<float>(rect + 0x38u),
                    d = load<float>(rect + 0x28u), e = load<float>(rect + 0x3cu), g = load<float>(rect + 0x18u);
        const float nudge = bitsT216(0x3a83126eu);
        const float right = (a + b) + nudge;
        const float scaledX = (b * c) + nudge;
        const float scaledY = (d * e) + nudge;
        const float bottom = (g + d) + nudge;
        return {static_cast<uint32_t>(::ga2::cvtWS(right)) - static_cast<uint32_t>(::ga2::cvtWS(scaledX)),
                static_cast<uint32_t>(::ga2::cvtWS(bottom)) - static_cast<uint32_t>(::ga2::cvtWS(scaledY))};
    }
    // Half of a pixel width (16 per byte of the string), rounded toward zero as the original's quarter is.
    uint32_t quarterT216(uint32_t bytes)
    {
        const int32_t wide = static_cast<int32_t>(bytes << 4);
        return static_cast<uint32_t>((wide < 0 ? static_cast<int32_t>(bytes * 16u + 3u) : wide) >> 2);
    }
    void labelT216(uint32_t x, uint32_t y, uint32_t text)
    {
        (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x10, 0xffffffffu, gptr<const uint8_t>(text),
                                                  static_cast<float>(static_cast<int32_t>(x)),
                                                  static_cast<float>(static_cast<int32_t>(y)));
    }
}

// orig zettai 0x0014d890, mugen-1 0x00150db8, mugen-2 0x0014e0f8, eigou-1 0x00152628, eigou-2 0x001519d0; cluster C01300
// Draws the text of the current row (1..6) of the menu, its left edge at the position's x minus a quarter of 18 times
// its length. The position is the fifth argument. Frame 0x20: s0 at +0, s1 at +8, ra at +0x10.
void Game_DrawMenuRowText_C01300(gptr<void> self, uint64_t unk_a1, uint64_t unk_a2, uint64_t unk_a3, gptr<void> position)
{
    (void)unk_a1;
    (void)unk_a2;
    (void)unk_a3;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCurrent = 0x174u, kRow = 0xe0u, kLine = 0xf8u, kText = 0x2e0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCurrent = 0x1acu, kRow = 0x100u, kLine = 0x118u, kText = 0x294u;
#else
    constexpr uint32_t kCurrent = 0x19cu, kRow = 0xf0u, kLine = 0x108u, kText = 0x310u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t object = self.addr;
    const uint32_t slot = (load<uint32_t>(object + kCurrent) << 2) + object;
    const uint32_t row = load<uint32_t>(slot + kRow) - 1u;
    const uint32_t line = load<uint32_t>(slot + kLine);
    if (row >= 6u)
        return;
    const uint32_t text = object + (row << 6) + (line << 5) + kText;
    const uint32_t length = Libc_strlen(gptr<const char>(text));
    const float x = load<float>(position.addr + 0x14u);
    const float y = load<float>(position.addr + 0x18u);
    const float width = static_cast<float>(static_cast<int32_t>(length * 18u));
    const float quarter = (width * 0.5f) * 0.5f;
    (void)Common_DrawSjisTextNoOutline_C00288(0x00ffffffu, 0x12, 0xffffffffu, gptr<const uint8_t>(text),
                                              static_cast<float>(::ga2::cvtWS(x - quarter)),
                                              static_cast<float>(::ga2::cvtWS(y)));
}

// orig zettai 0x0018bc40, mugen-1 0x00199198, mugen-2 0x0018d6e0, eigou-1 0x0019e8f8, eigou-2 0x00199d20; cluster C02317
// Draws the name of the unit at +0xa0 (its word +0x164) centred a quarter of its width left of the rectangle's point.
// Frame 0x30: s0..s4 at +0..+0x20, ra at +0x28.
void Game_DrawUnitNameLabel_C02317(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, gptr<void> rect, gptr<void> object)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 5u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x28u, w114::kRa);
    const uint32_t unit = object.addr + 0x60u;
    const uint32_t name = Game_GetWord164(gptr<void>(load<uint32_t>(unit + 0x40u)));
    const uint32_t length = Libc_strlen(gptr<const char>(name));
    const Corner216 corner = cornerT216(rect.addr);
    const uint32_t text = Game_GetWord164(gptr<void>(load<uint32_t>(unit + 0x40u)));
    labelT216(corner.x - quarterT216(length), corner.y, text);
}

// orig zettai 0x0018bd48, mugen-1 0x001992a0, mugen-2 0x0018d7e8, eigou-1 0x0019ea00, eigou-2 0x00199e28; cluster C02318
// As above with the name of the unit's kind (its word +0x2f4, 10 without a unit) from the program's name table (in the
// game tables on the later discs). Frame 0x20: s0 at +0, s1 at +8, ra at +0x10.
void Game_DrawUnitKindLabel_C02318(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, gptr<void> rect, gptr<void> object)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t unit = load<uint32_t>(object.addr + 0xa0u);
    uint32_t kind = 10u;
    if (unit != 0u)
        kind = Game_GetWord2F4(gptr<void>(unit));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t name = load<uint32_t>(kData_Table_SlgNames_t216 + (kind << 2));
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kNames = 0xed0u;
#else
    constexpr uint32_t kNames = 0xce4u;
#endif
    const uint32_t name = load<uint32_t>((kind << 2) + load<uint32_t>(kData_Ptr_GameTables_t216) + kNames);
#endif
    const uint32_t length = Libc_strlen(gptr<const char>(name));
    const Corner216 corner = cornerT216(rect.addr);
    labelT216(corner.x - quarterT216(length), corner.y, name);
}

// orig zettai 0x001de088, mugen-1 0x001f6540, mugen-2 0x001dfb30, eigou-1 0x00200990, eigou-2 0x001f7120; cluster C03586
// Draws up to `lines` lines of the SJIS text at (x, y), 22 pixels apart. A line ends at a newline or the end of the
// text and is cut after 44 bytes. Returns the number of lines drawn. Frame 0xb0: the line at +0, the colour at +0x40,
// x at +0x44, s0..s7 +0x50..+0x88, fp +0x90, ra +0x98, f20 +0xa0.
int32_t Game_DrawTextLines_C03586(uint32_t color, int64_t lines, gptr<const uint8_t> text, float x, float y)
{
    ::ga2::GuestFrame frame(0xb0u);
    const uint32_t sp = frame.addr();
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 0x50u + 8u * i, w114::kS0 + i);
    saveF216(frame, 0xa0u, 20u);
    w114::save(frame, 0x90u, 30u);
    w114::save(frame, 0x98u, w114::kRa);
    store<uint32_t>(sp + 0x40u, color);
    int32_t drawn = 0;
    if (lines <= 0)
        return drawn;
    store<int32_t>(sp + 0x44u, ::ga2::cvtWS(x));
    uint32_t offset = 0u;
    int64_t seen = 0;
    float top = y;
    for (;;)
    {
        const uint32_t start = text.addr + offset;
        uint32_t at = start;
        uint32_t length;
        for (;;)
        {
            const int8_t c = load<int8_t>(at);
            length = at - start;
            if (c == 0)
                break;
            if (Sjis_IsLeadByte(static_cast<uint32_t>(static_cast<int32_t>(c))) != 0u)
            {
                at += 2u;
                continue;
            }
            const int8_t again = load<int8_t>(at);
            at += 1u;
            if (again == 10)
                break;
        }
        const uint32_t take = static_cast<int32_t>(length) < 0x2d ? length : 0x2cu;
        (void)Libc_memcpy(gptr<void>(sp), gptr<const void>(start), take);
        const int32_t row = ::ga2::cvtWS(top);
        const float left = static_cast<float>(load<int32_t>(sp + 0x44u));
        const uint32_t drawColor = load<uint32_t>(sp + 0x40u);
        store<uint8_t>(sp + take, 0u);
        offset += take;
        ++drawn;
        (void)Common_DrawSjisTextNoOutline_C00288(0x00ffffffu, 0x12, drawColor, gptr<const uint8_t>(sp), left,
                                                  static_cast<float>(row));
        const int8_t next = load<int8_t>(text.addr + offset);
        ++seen;
        if (next == 0)
            break;
        if (next == 10)
            offset += 1u;
        top = top + 22.0f;
        if (seen >= lines)
            break;
    }
    return drawn;
}

// orig zettai 0x001de2f0, mugen-1 0x001f67a8, mugen-2 0x001dfd98, eigou-1 0x00200bf8, eigou-2 0x001f7388; cluster C03588
// Draws the choice window: with a choice selected (+0x98 not negative) its backdrop texture, then every line (mark and
// text, 0x41 bytes each), the selected one bright. mugen-1 and eigou reset the alpha preset first. Frame 0x50: s0..s7
// +0..+0x38, ra +0x40, f20 +0x48.
void Game_DrawChoiceList_C03588(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSelected = 0x98u, kCount = 0x9cu, kHeight = 0x668u, kLines = 0x4d4u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSelected = 0xc4u, kCount = 0xc8u, kHeight = 0x694u, kLines = 0x500u;
#else
    constexpr uint32_t kSelected = 0x9cu, kCount = 0xa0u, kHeight = 0x66cu, kLines = 0x4d8u;
#endif
    ::ga2::GuestFrame frame(0x50u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x40u, w114::kRa);
    saveF216(frame, 0x48u, 20u);
    const uint32_t object = self.addr;
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    (void)Gs_SetAlphaPreset(0u, 0u);
#endif
    if (load<int32_t>(object + kSelected) >= 0)
    {
        const uint32_t texture = load<uint32_t>(object + 0x68u);
        const float top = load<float>(object + kHeight);
        const uint32_t width = Axl_GetU16_54(gptr<void>(texture));
        const uint32_t height = Axl_GetU16_56(gptr<void>(texture));
        (void)Axl_SetRasterTextureState_C04711(
            static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(texture))), 0);
        Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, 0x80u);
        Axl_SetRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
        const float right = static_cast<float>(static_cast<int32_t>(width)) + 113.0f;
        const float bottom = top + static_cast<float>(static_cast<int32_t>(height));
        Axl_SetRecordCorners4_2cf4a0(0x00ffffffu, 113.0f, top, right, bottom);
        (void)Axl_CopyRecordTail_C04798();
    }
    const int32_t count = load<int32_t>(object + kCount);
    int32_t line = static_cast<int32_t>(load<uint32_t>(kData_Table_AdvLineTop_t216 + (static_cast<uint32_t>(count) << 2)));
    if (count <= 0)
        return;
    uint32_t text = object + kLines;
    uint32_t index = 0u;
    do
    {
        const float top = static_cast<float>(line);
        line = static_cast<int32_t>(static_cast<uint32_t>(line) + 0x20u);
        const uint32_t color =
            (load<uint32_t>(object + kSelected) ^ index) != 0u ? 0x80000000u : 0x80808080u;
        ++index;
        (void)Common_DrawSjisTextNoOutline_C00288(0x00ffffffu, 0x12, color, gptr<const uint8_t>(kData_Str_AdvLine_t216),
                                                  129.0f, top);
        (void)Common_DrawSjisTextNoOutline_C00288(0x00ffffffu, 0x12, color, gptr<const uint8_t>(text), 155.0f, top);
        text += 0x41u;
    } while (static_cast<int32_t>(index) < load<int32_t>(object + kCount));
}
GA2_END_DISC_NS
