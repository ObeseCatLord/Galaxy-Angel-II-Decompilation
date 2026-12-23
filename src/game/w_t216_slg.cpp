// t216: the value column of the unit status panel of the battle screen. Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x0018a878, mugen-1 0x00197e28, mugen-2 0x0018c318, eigou-1 0x0019d4e8, eigou-2 0x00198998; cluster C02309
// For an object in state 5 with a unit, draws the value of line 0x29..0x2d right of the rectangle: two yes/no labels, the
// unit's flag label (with its narrow form), a percentage made of two digit strings (written over a copy of the template
// on line 0x2c, over the template itself on line 0x2d), or the label of the scene's global word when the unit's word is 3.
// The text is moved left by a quarter of its width. eigou-1 writes a dash for units with bit 7 of +0x17c (not when the label is drawn). Frame 0x70
// (0x90 on eigou-1): the strings at +0, saves from +0x10 (+0x30).
void Game_DrawUnitStatusValue_C02309(uint64_t unk_a0, uint64_t unk_a1, int32_t line, gptr<void> rect, gptr<void> object)
{
    (void)unk_a0;
    (void)unk_a1;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFrame = 0x90u, kSave = 0x30u;
#else
    constexpr uint32_t kFrame = 0x70u, kSave = 0x10u;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kYes = 0x1f4u, kNo = 0x1f8u, kFlag = 0x1f0u, kRate = 0x998u, kMode = 0x168u, kModeRate = 0x990u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kYes = 0x238u, kNo = 0x23cu, kFlag = 0x230u, kRate = 0xb78u, kMode = 0x170u, kModeRate = 0xb70u;
    constexpr uint32_t kLabels = 0xf00u, kBits = 0x17cu;
#else
    constexpr uint32_t kYes = 0x22cu, kNo = 0x230u, kFlag = 0x224u, kRate = 0xa78u, kMode = 0x170u, kModeRate = 0xa70u;
    constexpr uint32_t kLabels = 0xd14u;
#endif
    ::ga2::GuestFrame frame(kFrame);
    const uint32_t sp = frame.addr();
    for (uint32_t i = 0; i < 6u; ++i)
        w114::save(frame, kSave + 8u * i, w114::kS0 + i);
    w114::save(frame, kSave + 0x30u, w114::kRa);
    store<float>(sp + kSave + 0x50u, ::ga2::g_env.ctx->f[23]);
    store<float>(sp + kSave + 0x48u, ::ga2::g_env.ctx->f[22]);
    store<float>(sp + kSave + 0x40u, ::ga2::g_env.ctx->f[21]);
    store<float>(sp + kSave + 0x38u, ::ga2::g_env.ctx->f[20]);
    const uint32_t panel = object.addr + 0x60u;
    if (load<uint32_t>(panel + 0x2cu) != 5u)
        return;
    const uint32_t unit = load<uint32_t>(panel + 0x40u);
    if (unit == 0u)
        return;
    const float a = load<float>(rect.addr + 0x24u), b = load<float>(rect.addr + 0x28u), c = load<float>(rect.addr + 0x3cu),
                d = load<float>(rect.addr + 0x14u), e = load<float>(rect.addr + 0x18u), g = load<float>(rect.addr + 0x38u);
    const float liftY = b * c;
    const float right = d + a;
    const float bottom = e + b;
    const float liftX = a * g;
    const uint32_t which = static_cast<uint32_t>(line) - 0x29u;
    if (which >= 5u)
        return;

    // the text at (right - liftX - a quarter of `wide`, rounded toward zero, bottom - liftY)
    const auto draw = [&](uint32_t text, uint32_t wide, bool narrow) {
        const int32_t x = ::ga2::cvtWS(right - liftX);
        const int32_t y = ::ga2::cvtWS(bottom - liftY);
        const int32_t width = static_cast<int32_t>(wide);
        const int32_t quarter = (width < 0 ? static_cast<int32_t>(wide + 3u) : width) >> 2;
        const float left = static_cast<float>(static_cast<int32_t>(static_cast<uint32_t>(x) - static_cast<uint32_t>(quarter)));
        const float top = static_cast<float>(y);
        if (narrow)
            (void)Common_DrawSjisTextNarrow_C00289(0u, 0x10, 0xffffffffu, gptr<const uint8_t>(text), left, top);
        else
            (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x10, 0xffffffffu, gptr<const uint8_t>(text), left, top);
    };
    const auto length = [](uint32_t text) { return Libc_strlen(gptr<const char>(text)); };
    const auto tables = [] { return load<uint32_t>(kData_Ptr_GameTables_t216); };
    // two characters of the digit table for the tens of the word at `value` and two for its units
    const auto percent = [&](uint32_t value, uint32_t out) {
        const int32_t first = load<int32_t>(value) / 10;
        (void)Libc_strncpy(gptr<char>(out),
                           gptr<const char>(load<uint32_t>(kData_Table_SlgDigits_t216 + (static_cast<uint32_t>(first) << 2))),
                           2u);
        const int32_t whole = load<int32_t>(value);
        const int32_t tens = whole / 10;
        const uint32_t rest = static_cast<uint32_t>(whole) - static_cast<uint32_t>(tens) * 10u;
        (void)Libc_strncpy(gptr<char>(out + 2u), gptr<const char>(load<uint32_t>(kData_Table_SlgDigits_t216 + (rest << 2))),
                           2u);
    };
#if GA2_DISC_IS(EIGOU_1)
    // the dash of a unit whose values are hidden, copied to the frame
    const auto dash = [&](uint32_t out) {
        const uint32_t source = kData_Str_SlgPercent_t216 + 8u;
        const uint8_t c0 = load<uint8_t>(source), c1 = load<uint8_t>(source + 1u), c2 = load<uint8_t>(source + 2u);
        store<uint8_t>(out, c0);
        store<uint8_t>(out + 1u, c1);
        store<uint8_t>(out + 2u, c2);
        draw(out, length(out) * 16u, false);
    };
#endif

    switch (which)
    {
    case 0:
    case 1:
    {
        const uint32_t set = load<uint32_t>(unit + (which == 0u ? kYes : kNo)) != 0u ? 4u : 0u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t text = load<uint32_t>(kData_Table_SlgLabels_t216 + set);
#else
        const uint32_t text = load<uint32_t>(set + tables() + kLabels);
#endif
        draw(text, length(text) * 16u, false);
        break;
    }
    case 2:
    {
        const uint32_t set = load<uint32_t>(unit + kFlag) != 0u ? 1u : 0u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t text = load<uint32_t>(kData_Table_SlgLabels_t216 + 8u + set * 4u);
#else
        const uint32_t text = load<uint32_t>(set * 4u + tables() + kLabels + 8u);
#endif
        const uint32_t size = length(text);
        if (set == 0u)
            draw(text, size * 16u, false);
        else
            draw(text, size * 12u, true);
        break;
    }
    case 3:
    {
#if GA2_DISC_IS(EIGOU_1)
        if ((load<uint32_t>(unit + kBits) & 0x80u) != 0u)
        {
            dash(sp + 0x10u);
            break;
        }
#endif
        // the template's seven bytes to the frame
        uint8_t copy[7];
        for (uint32_t i = 0; i < 7u; ++i)
            copy[i] = load<uint8_t>(kData_Str_SlgPercent_t216 + i);
        for (uint32_t i = 0; i < 7u; ++i)
            store<uint8_t>(sp + i, copy[i]);
        const uint32_t size = length(sp);
        percent(unit + kRate, sp);
        draw(sp, size * 16u, false);
        break;
    }
    default:
    {
        if (load<uint32_t>(unit + kMode) == 3u)
        {
            const uint32_t set = Game_GetSceneSaveLoadGlobalWord() < 1u ? 1u : 0u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            const uint32_t text = load<uint32_t>(kData_Table_SlgLabels_t216 + 0x10u + set * 4u);
#else
            const uint32_t text = load<uint32_t>(set * 4u + tables() + kLabels + 0x10u);
#endif
            draw(text, length(text) * 12u, true);
            break;
        }
#if GA2_DISC_IS(EIGOU_1)
        if ((load<uint32_t>(unit + kBits) & 0x80u) != 0u)
        {
            dash(sp + 0x20u);
            break;
        }
#endif
        // the template itself is rewritten
        const uint32_t text = kData_Str_SlgPercent_t216;
        const uint32_t size = length(text);
        percent(unit + kModeRate, text);
        draw(text, size * 16u, false);
        break;
    }
    }
}
GA2_END_DISC_NS
