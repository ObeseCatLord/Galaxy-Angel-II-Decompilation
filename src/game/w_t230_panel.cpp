// t230: a number and a name on a panel (C06755), a textured rectangle with a given opacity (C03604) and a centred line of
// text (C02651). Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t230.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    inline uint64_t sxPanel230(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    inline void saveF230(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        store<float>(frame.addr() + offset, ::ga2::g_env.ctx->f[number]);
    }
}

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x00147418, mugen-1 0x0014a250, mugen-2 0x00147cc0, eigou-2 0x0014ae18; cluster C06755
// Descriptive name. Reached through the delegate C06267. The colour is the rectangle's byte +0x13 (0..128 of 255) as the
// alpha of 0x808080; at rect+0x14/+0x18 the number self+n plus one, then the name of that index (0x44 byte records, name at
// +4). The first is a formatted string on zettai and mugen-2 and a drawn number on mugen-1 and eigou-2.
void Game_DrawNumberedName_C06755(gptr<void> self, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> rect)
{
    (void)a1;
    (void)a2;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFrame = 0x40u, kS0At = 0x10u, kS1At = 0x18u, kS2At = 0x20u, kRaAt = 0x28u, kF20At = 0x30u;
#else
    (void)a3;
    constexpr uint32_t kFrame = 0x30u, kS0At = 0u, kS1At = 8u, kS2At = 0x10u, kRaAt = 0x18u, kF20At = 0x20u;
#endif
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kNumber = 0x90u, kNames = 0x9cu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kNumber = 0x8cu, kNames = 0x98u;
#else
    constexpr uint32_t kNumber = 0x90u, kNames = 0xa0u;
#endif
    ::ga2::GuestFrame frame(kFrame);
    w114::save(frame, kS1At, w114::kS1);
    w114::save(frame, kS2At, w114::kS2);
    w114::save(frame, kRaAt, w114::kRa);
    saveF230(frame, kF20At, 20u);
    w114::save(frame, kS0At, w114::kS0);
    const uint32_t s = self.addr, r = rect.addr;
    const uint32_t alpha = static_cast<uint32_t>(load<uint8_t>(r + 0x13u)) << 7;
    const uint32_t colour = ((alpha / 255u) << 24) | 0x00808080u;
    const float two = ::ga2::floatFromBits(0x40000000u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t shown = load<uint32_t>(s + kNumber) + 1u;
    const uint32_t text = frame.addr();
    (void)Libc_sprintf_C05663(gptr<char>(text), gptr<const char>(kData_Str_PanelNumber_t230), sxPanel230(shown), a3,
                              sxPanel230(r), 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    const float x = load<float>(r + 0x14u) + ::ga2::floatFromBits(0x41000000u);
    const float y = load<float>(r + 0x18u) + two;
    (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x14, colour, gptr<const uint8_t>(text), x, y);
#else
    const float x = load<float>(r + 0x14u) + ::ga2::floatFromBits(0x41f00000u);
    const float y = load<float>(r + 0x18u) + two;
    const uint32_t shown = load<uint32_t>(s + kNumber) + 1u;
    (void)Common_DrawNumber_C00281(0u, 0x14, colour, 5u, 0, static_cast<int32_t>(shown), x, y);
#endif
    const float left = load<float>(r + 0x14u);
    const uint32_t index = load<uint32_t>(s + kNumber);
    const float top = load<float>(r + 0x18u);
    const uint32_t name = load<uint32_t>(s + kNames) + index * 0x44u + 4u;
    (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x14, colour, gptr<const uint8_t>(name),
                                              left + ::ga2::floatFromBits(0x42300000u), top + two);
}
#endif

// orig zettai 0x001e0c08, mugen-1 0x001f9270, mugen-2 0x001e26b0, eigou-1 0x002039d8, eigou-2 0x001f9e50; cluster C03604
// Descriptive name. Draws the whole texture at (x, y) through record `target` with the opacity `opacity` (times 128,
// truncated); nothing when that is not positive. Frame 0x40: s0..s3 +0, ra +0x20, f20 +0x28, f21 +0x30, f22 +0x38.
void Game_DrawTextureFaded_C03604(gptr<void> texture, uint32_t target, float x, float y, float opacity)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    saveF230(frame, 0x38u, 22u);
    saveF230(frame, 0x30u, 21u);
    saveF230(frame, 0x28u, 20u);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t width = Axl_GetU16_54(texture);
    const uint32_t height = Axl_GetU16_56(texture);
    const int32_t level = ::ga2::cvtWS(opacity * ::ga2::floatFromBits(0x43000000u));
    if (level <= 0)
        return;
    (void)Axl_SetRasterTextureState_C04711(sxPanel230(texture.addr), 0);
    Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, static_cast<uint32_t>(level));
    Axl_SetRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
    const float right = x + static_cast<float>(static_cast<int32_t>(width));
    const float bottom = y + static_cast<float>(static_cast<int32_t>(height));
    Axl_SetRecordCorners4_2cf4a0(target, x, y, right, bottom);
    (void)Axl_CopyRecordTail_C04798();
}

// orig zettai 0x001a6b00, mugen-1 0x001b4450, mugen-2 0x001a85a0, eigou-1 0x001b9f08, eigou-2 0x001b4fe8; cluster C02651
// Descriptive name. The text of the object (C02174 of self+0x120) centred on the point of the rectangle block: x is
// +0x14 + +0x24 - +0x24 * +0x38 less a quarter of length * 16, y is +0x18 + +0x28 - +0x28 * +0x3c, both truncated.
// Frame 0x40: s0..s2 +0, ra +0x18, f20 +0x20, f21 +0x28, f22 +0x30, f23 +0x38.
void Game_DrawCentredName_C02651(uint32_t unk_a0, uint32_t unk_a1, uint32_t unk_a2, gptr<void> rect, gptr<void> self)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    const uint32_t s2 = self.addr + 0x60u;
    w114::save(frame, 0x18u, w114::kRa);
    saveF230(frame, 0x38u, 23u);
    saveF230(frame, 0x30u, 22u);
    saveF230(frame, 0x28u, 21u);
    saveF230(frame, 0x20u, 20u);
    const uint32_t r = rect.addr;
    const uint32_t measured = Game_GetWord164(gptr<void>(load<uint32_t>(s2 + 0xc0u)));
    const uint32_t length = Libc_strlen(gptr<const char>(measured));
    const float left = load<float>(r + 0x14u);
    const float scaleX = load<float>(r + 0x38u);
    const float offsetX = load<float>(r + 0x24u);
    const int32_t wide = static_cast<int32_t>(length << 4);
    const float offsetY = load<float>(r + 0x28u);
    const float scaleY = load<float>(r + 0x3cu);
    float x = left + offsetX;
    float y = load<float>(r + 0x18u);
    const float backX = offsetX * scaleX;
    const float backY = offsetY * scaleY;
    y = y + offsetY;
    const uint32_t text = Game_GetWord164(gptr<void>(load<uint32_t>(s2 + 0xc0u)));
    const int32_t half = (wide < 0 ? wide + 3 : wide) >> 2;
    x = x - backX;
    y = y - backY;
    const uint32_t column = static_cast<uint32_t>(::ga2::cvtWS(x)) - static_cast<uint32_t>(half);
    const int32_t row = ::ga2::cvtWS(y);
    (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x10, 0xffffffffu, gptr<const uint8_t>(text),
                                              static_cast<float>(static_cast<int32_t>(column)), static_cast<float>(row));
}
GA2_END_DISC_NS
