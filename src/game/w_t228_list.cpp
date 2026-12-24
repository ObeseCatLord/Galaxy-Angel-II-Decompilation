// orig zettai 0x00144cb8, mugen-2 0x001455d8; cluster C06746
// Drawing of the two list screens with notice panels: the arrows that show there is more above or below, the panels in
// the visible span, the record lines of the current page and the counters (C06746 and its sibling C01147).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t228.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx228l(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // the screen's own virtual function at table +0x28: not 0 means nothing to draw
    bool skipped228(gptr<void> self)
    {
        const uint32_t slot = load<uint32_t>(self.addr + 0x10u) + 0x28u;
        const uint32_t target = self.addr + static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(slot)));
        return ::ga2::call<uint32_t(uint32_t)>(load<uint32_t>(slot + 4u), target) != 0u;
    }

    // one arrow: the texture at (x, y), top to bottom or flipped
    void drawArrow228(uint32_t sp, uint32_t texture, float x, float y, bool flipped, float alpha)
    {
        const float width = static_cast<float>(Axl_GetU16_54(gptr<void>(texture)));
        const float height = static_cast<float>(Axl_GetU16_56(gptr<void>(texture)));
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Axl_SetRasterTextureState_C04711(sx228l(texture), 0);
        store<float>(sp, alpha);
        Common_DrawTexturedSprite_C00198(1u, x, y, width + x, height + y, 0.0f, flipped ? height : 0.0f, width,
                                         flipped ? 0.0f : height, alpha);
    }

    // the panel colour: grey with the alpha byte 128 * alpha (the unsigned conversion of the program)
    uint32_t textColor228(float alpha)
    {
        const float level = alpha * 128.0f;
        const float high = ::ga2::floatFromBits(0x4f000000u);
        uint32_t value;
        if (high <= level)
            value = static_cast<uint32_t>(::ga2::cvtWS(level - high)) | 0x80000000u;
        else
            value = static_cast<uint32_t>(::ga2::cvtWS(level));
        return (value << 24) | 0x808080u;
    }
}

#if GA2_FAMILY_IS(A)
// The list screen of zettai and mugen-2.
void Game_DrawPagedRecordScreen_C06746(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t sp = frame.addr(), object = self.addr;
    w114::save(frame, 0x28u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x38u, w114::kS3);
    w114::save(frame, 0x40u, w114::kS4);
    w114::save(frame, 0x48u, w114::kS5);
    w114::save(frame, 0x50u, w114::kRa);
    store<uint32_t>(sp + 0x68u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[22]));
    store<uint32_t>(sp + 0x60u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[21]));
    store<uint32_t>(sp + 0x58u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    if (skipped228(self))
        return;

    const uint32_t panels = load<uint32_t>(object + 0x58u);
    const int32_t first = static_cast<int32_t>(load<uint32_t>(object + 0x44u));
    const float alpha = load<float>(panels + 0x68u);
    if (first > 0)
        drawArrow228(sp, load<uint32_t>(object + 0x34u), 200.0f, 87.0f, false, alpha);
    if (static_cast<int32_t>(load<uint32_t>(object + 0x44u) + 7u) < static_cast<int32_t>(load<uint32_t>(object + 0x40u)))
        drawArrow228(sp, load<uint32_t>(object + 0x34u), 200.0f, 449.0f, true, alpha);

    (void)Unknown_C04634(0u, gptr<void>(sp + 0x10u));
    (void)Gs_SetScissor(0u, 0u, 0x27fu, 0x67u, 0x1c4u);
    if (static_cast<int32_t>(load<uint32_t>(object + 0x40u)) > 0)
    {
        int32_t i = 0;
        uint32_t offset = 0u;
        do
        {
            const uint32_t entry = load<uint32_t>(object + 0x58u) + offset;
            uint32_t texture;
            if (load<uint32_t>(entry) != 0u)
                texture = load<uint32_t>(load<uint32_t>(kData_Ptr_PanelTextures_t228) + 8u);
            else if (load<uint32_t>(entry + 8u) != 0u || load<uint32_t>(entry + 0xcu) != 0u)
                texture = load<uint32_t>(load<uint32_t>(kData_Ptr_PanelTextures_t228));
            else
                texture = load<uint32_t>(load<uint32_t>(kData_Ptr_PanelTextures_t228) + 4u);
            const float height = static_cast<float>(Axl_GetU16_56(gptr<void>(texture)));
            const float y = load<float>(entry + 0x5cu);
            if (!(y + height <= 103.0f) && !(451.0f <= y))
                Game_DrawNoticePanel_C06744(gptr<void>(load<uint32_t>(object + 0x58u) + offset));
            ++i;
            offset += 0x7cu;
        } while (i < static_cast<int32_t>(load<uint32_t>(object + 0x40u)));
    }
    (void)Gs_SetScissorValue(0u, load<uint64_t>(sp + 0x10u));
    if (alpha == 0.0f)
        return;

    const uint32_t color = textColor228(alpha);
    uint32_t page = load<uint32_t>(object + 0x3cu);
    uint32_t records = load<uint32_t>(object + 0x64u);
    float y = 238.0f;
    for (uint32_t k = 0; k < 3u; ++k)
    {
        const uint32_t line = page * 0x9cu + k * 0x16u + records + 0x14u;
        if (load<int8_t>(line) != 0)
        {
            (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x10, color, gptr<const uint8_t>(line), 444.0f, y);
            page = load<uint32_t>(object + 0x3cu);
            records = load<uint32_t>(object + 0x64u);
        }
        y += 23.0f;
    }
    y = 314.0f;
    for (uint32_t k = 0; k < 3u; ++k)
    {
        if (k != 0u)
        {
            page = load<uint32_t>(object + 0x3cu);
            records = load<uint32_t>(object + 0x64u);
        }
        const uint32_t line = page * 0x9cu + k * 0x16u + records + 0x56u;
        if (load<int8_t>(line) != 0)
            (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x10, color, gptr<const uint8_t>(line), 444.0f, y);
        y += 23.0f;
    }
    (void)Common_DrawNumber_C00281(0u, 0x14, 0x80808080u, 0x11u, 0,
                                   static_cast<int32_t>(load<uint32_t>(object + 0x5cu)), 604.0f, 430.0f);
}
#else
#if GA2_DISC_IS(EIGOU_1)
namespace
{
    constexpr uint32_t kPanels = 0xf8u, kCount = 0xe0u, kFirst = 0xe4u, kPage = 0xdcu, kRecords = 0x108u, kBest = 0x100u,
                       kShown = 0xfcu, kStride = 0xbcu, kLine = 0x1au, kLeft = 0x1cu, kRight = 0x6au;
}
#elif GA2_DISC_IS(EIGOU_2)
namespace
{
    constexpr uint32_t kPanels = 0xd8u, kCount = 0xc0u, kFirst = 0xc4u, kPage = 0xbcu, kRecords = 0xe8u, kBest = 0xe0u,
                       kShown = 0xdcu, kStride = 0xb8u, kLine = 0x1au, kLeft = 0x18u, kRight = 0x66u;
}
#else
namespace
{
    constexpr uint32_t kPanels = 0xd8u, kCount = 0xc0u, kFirst = 0xc4u, kPage = 0xbcu, kRecords = 0xe8u, kBest = 0xe0u,
                       kShown = 0xdcu, kStride = 0xa0u, kLine = 0x16u, kLeft = 0x18u, kRight = 0x5au;
}
#endif

// orig mugen-1 0x001479a8, eigou-1 0x00148850, eigou-2 0x001484e8; cluster C01147
// The list screen of mugen-1 and eigou: C06746 with other positions, two more counters and the best-time number.
void Game_DrawPagedScoreScreen_C01147(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr(), object = self.addr;
    w114::save(frame, 0x28u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x38u, w114::kS3);
    w114::save(frame, 0x40u, w114::kRa);
    store<uint32_t>(sp + 0x58u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[22]));
    store<uint32_t>(sp + 0x50u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[21]));
    store<uint32_t>(sp + 0x48u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    if (skipped228(self))
        return;

    const float alpha = load<float>(load<uint32_t>(object + kPanels) + 0x78u);
    (void)Unknown_C04634(0u, gptr<void>(sp + 0x10u));
    (void)Gs_SetScissor(0u, 0u, 0x27fu, 0x5fu, 0x116u);
    if (static_cast<int32_t>(load<uint32_t>(object + kCount)) > 0)
    {
        int32_t i = 0;
        uint32_t offset = 0u;
        do
        {
            if (Game_IsSpanInRange_C01136(gptr<void>(load<uint32_t>(object + kPanels) + offset), 103.0f, 451.0f) != 0)
                Game_DrawNoticePanel_C01137(gptr<void>(load<uint32_t>(object + kPanels) + offset));
            ++i;
            offset += 0x8cu;
        } while (i < static_cast<int32_t>(load<uint32_t>(object + kCount)));
    }
    (void)Gs_SetScissorValue(0u, load<uint64_t>(sp + 0x10u));

    if (static_cast<int32_t>(load<uint32_t>(object + kFirst)) > 0)
        drawArrow228(sp, load<uint32_t>(object + 0x4cu), 305.0f, 83.0f, false, alpha);
    if (static_cast<int32_t>(load<uint32_t>(object + kFirst) + 4u) < static_cast<int32_t>(load<uint32_t>(object + kCount)))
        drawArrow228(sp, load<uint32_t>(object + 0x4cu), 305.0f, 275.0f, true, alpha);
    if (alpha == 0.0f)
        return;

    const uint32_t color = textColor228(alpha);
    uint32_t page = load<uint32_t>(object + kPage);
    uint32_t records = load<uint32_t>(object + kRecords);
    float y = 360.0f;
    for (uint32_t k = 0; k < 3u; ++k)
    {
        const uint32_t line = page * kStride + k * kLine + records + kLeft;
        if (load<int8_t>(line) != 0)
        {
            (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x10, color, gptr<const uint8_t>(line), 198.0f, y);
            page = load<uint32_t>(object + kPage);
            records = load<uint32_t>(object + kRecords);
        }
        y += 23.0f;
    }
    y = 360.0f;
    for (uint32_t k = 0; k < 3u; ++k)
    {
        if (k != 0u)
        {
            page = load<uint32_t>(object + kPage);
            records = load<uint32_t>(object + kRecords);
        }
        const uint32_t line = page * kStride + k * kLine + records + kRight;
        if (load<int8_t>(line) != 0)
            (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x10, color, gptr<const uint8_t>(line), 416.0f, y);
        y += 23.0f;
    }

    const uint32_t best = load<uint32_t>(object + kBest);
    if (best != 0xffffffffu)
    {
        const uint32_t high = best / 10000u;
        const uint32_t units = best % 10u;
        const uint32_t tens = (best - high * 10000u) / 10u;
        const R5900Context *const ctx = ::ga2::g_env.ctx;
        if (static_cast<int32_t>(high) > 0)
        {
            store<uint32_t>(sp, units);
            (void)Common_DrawAlignedSjisTextFormatted_C00280(
                0u, 0x10, color, 0u, 1u, gptr<const char>(kData_Str_ScoreLong_t228), sx228l(high), sx228l(tens), 449.0f,
                59.0f, ctx->f[14], ctx->f[15], ctx->f[16], ctx->f[17], ctx->f[18], ctx->f[19]);
        }
        else
        {
            (void)Common_DrawAlignedSjisTextFormatted_C00280(
                0u, 0x10, color, 0u, 1u, gptr<const char>(kData_Str_ScoreLong_t228 + 0x10u), sx228l(tens), sx228l(units), 449.0f,
                59.0f, ctx->f[14], ctx->f[15], ctx->f[16], ctx->f[17], ctx->f[18], ctx->f[19]);
        }
    }
    (void)Common_DrawNumber_C00281(0u, 0x10, 0x80808080u, 0x11u, 0,
                                   static_cast<int32_t>(load<uint32_t>(object + kShown)), 600.0f, 59.0f);
}
#endif
GA2_END_DISC_NS
