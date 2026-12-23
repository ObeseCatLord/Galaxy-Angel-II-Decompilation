// t222: the two centred text lines of a choice box (C01110), a delegate target of eigou-1 only.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t222.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

#if GA2_DISC_IS(EIGOU_1)
namespace
{
    // half away from zero, then cvt.w.s
    int32_t rounded222(float v) { return ::ga2::cvtWS(0.0f <= v ? v + 0.5f : v - 0.5f); }

    void draw222(uint32_t color, uint32_t text, gptr<void> params, int32_t dy)
    {
        const int32_t length = static_cast<int32_t>(Libc_strlen(gptr<const char>(text)));
        const int32_t x = rounded222(load<float>(params.addr + 0x14u));
        const int32_t left = static_cast<int32_t>(static_cast<uint32_t>(x) - static_cast<uint32_t>(length) * 5u + 8u);
        const int32_t y = static_cast<int32_t>(static_cast<uint32_t>(rounded222(load<float>(params.addr + 0x18u))) +
                                               static_cast<uint32_t>(dy));
        Common_DrawSjisTextNoOutline_C00288(0u, 0x14, color, gptr<const uint8_t>(text), static_cast<float>(left),
                                            static_cast<float>(y));
    }
}

// orig eigou-1 0x00142e30; cluster C01110
// Descriptive name: draws the number at self+0xa0 above, and below it the string of the current row (+0x98) and that
// number's column (six 0x20-byte names per number, at +0xc0; the row's word at +0xa4), both centred on the parameter
// block's +0x14 and white with the block's alpha (+0x13) halved. Frame 0x70: the buffers at +0 and +0x20.
void Game_DrawChoiceLabels_C01110(gptr<void> self, uint64_t, uint64_t, uint64_t, gptr<void> params)
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t sp = frame.addr(), object = self.addr;
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x48u, w114::kS1);
    w114::save(frame, 0x58u, w114::kS3);
    w114::save(frame, 0x50u, w114::kS2);
    w114::save(frame, 0x60u, w114::kRa);

    const uint32_t number = load<uint32_t>(object + 0xa0u);
    const uint32_t alpha = (static_cast<uint32_t>(load<uint8_t>(params.addr + 0x13u)) << 7u) / 0xffu;
    const uint32_t color = (alpha << 24u) | 0x808080u;
    (void)Libc_sprintf_C05663(gptr<char>(sp), gptr<const char>(kData_Str_CountFormat_t222),
                              static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(number))), 0x808080u,
                              static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(params.addr))), 0u, 0u, 0u,
                              0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    draw222(color, sp, params, -0x12);

    const uint32_t row = load<uint32_t>(object + 0x98u);
    const uint32_t current = load<uint32_t>(object + 0xa0u);
    const uint32_t column = load<uint32_t>(object + row * 4u + 0xa4u);
    const uint32_t name = object + 0xc0u + (current * 6u + column) * 0x20u;
    (void)Libc_sprintf_C05663(gptr<char>(sp + 0x20u), gptr<const char>(kData_Str_NameFormat_t222),
                              static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(name))),
                              static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(current))), 0u, 0u, 0u, 0u,
                              0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    draw222(color, sp + 0x20u, params, 8);
}
#endif
GA2_END_DISC_NS
