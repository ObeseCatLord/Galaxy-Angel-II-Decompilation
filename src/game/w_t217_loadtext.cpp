// t217: the text of the save and load slots (name, then two groups of three lines).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // The window's text origin: base +0x14/+0x18, size +0x24/+0x28, anchor +0x38/+0x3c. Every conversion is made on
    // its own, the difference in whole numbers.
    struct Origin217
    {
        int32_t baseX, shiftX, shiftY, baseY;
    };
    Origin217 origin217(uint32_t window, float inset)
    {
        const float x = load<float>(window + 0x14u);
        const float width = load<float>(window + 0x24u);
        const float y = load<float>(window + 0x18u);
        const float height = load<float>(window + 0x28u);
        const float anchorX = load<float>(window + 0x38u);
        const float anchorY = load<float>(window + 0x3cu);
        const float left = (x + width) - inset; // the subtraction exists on the eigou discs only (inset 9)
        return Origin217{::ga2::cvtWS(left), ::ga2::cvtWS(width * anchorX), ::ga2::cvtWS(height * anchorY),
                         ::ga2::cvtWS(y + height)};
    }
    int32_t sub217(int32_t a, int32_t b) { return static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(b)); }
    int32_t add217(int32_t a, int32_t b) { return static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b)); }

    // Three strings at item +first, +first+4, +first+8 on lines 0x13 apart; a null one leaves its line empty.
    void drawLines217(uint32_t window, uint32_t item, uint32_t first)
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x20u, w114::kRa);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        store<uint32_t>(frame.addr() + 0x28u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
#endif
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        constexpr float kInset = 9.0f;
#else
        constexpr float kInset = 0.0f;
#endif
        uint32_t slot = item + first;
        int32_t row = 0;
        for (int i = 0; i < 3; ++i, slot += 4u, row += 0x13)
        {
            const uint32_t text = load<uint32_t>(slot);
            if (text == 0u)
                continue;
            const Origin217 o = origin217(window, kInset);
            const float y = static_cast<float>(add217(sub217(o.baseY, o.shiftY), row));
            const float x = static_cast<float>(sub217(o.baseX, o.shiftX));
            (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x13, 0xffffffffu, gptr<const uint8_t>{text}, x, y);
        }
    }
}

// orig zettai 0x00155fe0, mugen-1 0x00159f50, mugen-2 0x001568d8, eigou-1 0x0015bf18, eigou-2 0x0015adc0; cluster C01431
// Draws the string at item +0x3c, centred in a 21 character field of 0x13 pixel cells (a quarter of the pixels of the
// free cells, rounded toward zero). a0 to a2 are not read. Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Game_DrawSlotTitle_C01431(uint32_t unused0, uint32_t unused1, uint32_t unused2, gptr<void> window, gptr<void> item)
{
    (void)unused0;
    (void)unused1;
    (void)unused2;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t text = load<uint32_t>(item.addr + 0x3cu);
    if (text == 0u)
        return;
    const uint32_t length = Libc_strlen(gptr<const char>{text});
    const uint32_t cells = (0x15u - length) * 0x13u;
    int32_t pixels = static_cast<int32_t>(cells);
    if (pixels < 0)
        pixels = static_cast<int32_t>(cells + 3u);
    pixels >>= 2;
    const Origin217 o = origin217(window.addr, 0.0f);
    const float x = static_cast<float>(add217(sub217(o.baseX, o.shiftX), pixels));
    const float y = static_cast<float>(sub217(o.baseY, o.shiftY));
    (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x13, 0xffffffffu,
                                              gptr<const uint8_t>{load<uint32_t>(item.addr + 0x3cu)}, x, y);
}

// orig zettai 0x001560b8, mugen-1 0x0015a028, mugen-2 0x001569b0, eigou-1 0x0015bff0, eigou-2 0x0015ae98; cluster C01432
// Draws the three lines at item +0x40. The eigou discs start 9 pixels further left (and save f20 at +0x28).
// Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
void Game_DrawSlotLines40_C01432(uint32_t unused0, uint32_t unused1, uint32_t unused2, gptr<void> window,
                                 gptr<void> item)
{
    (void)unused0;
    (void)unused1;
    (void)unused2;
    drawLines217(window.addr, item.addr, 0x40u);
}

// orig zettai 0x00156190, mugen-1 0x0015a100, mugen-2 0x00156a88, eigou-1 0x0015c0e0, eigou-2 0x0015af88; cluster C01433
// The same for the three lines at item +0x4c.
void Game_DrawSlotLines4C_C01433(uint32_t unused0, uint32_t unused1, uint32_t unused2, gptr<void> window,
                                 gptr<void> item)
{
    (void)unused0;
    (void)unused1;
    (void)unused2;
    drawLines217(window.addr, item.addr, 0x4cu);
}
GA2_END_DISC_NS
