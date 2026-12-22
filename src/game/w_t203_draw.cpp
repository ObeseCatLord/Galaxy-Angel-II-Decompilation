// Drawing routines of wave t203: a textured rectangle, the direction line between two points and outlined text.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t203.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "runtime/ga2_abi.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    void saveFloat203(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        store<float>(frame.addr() + offset, ::ga2::g_env.ctx->f[number]);
    }
}

// orig zettai 0x0019f6b8, mugen-1 0x001ad408, mugen-2 0x001a1158, eigou-1 0x001b2e88, eigou-2 0x001adf90; cluster C02543
// Draws the sprite record `self` with `texture`: its four bytes +0x10 (halved, rounding up) are the record colour, the
// rectangle +0x14..+0x20 is moved to +0x18/+0x1c... and scaled by +0x38/+0x3c around the anchor +0x24/+0x28, and the
// scissor is the texture's size. Frame 0x50: s0..s4 +0..+0x20, ra +0x28, f20..f23 +0x30..+0x48.
void Game_DrawScaledSprite_C02543(gptr<const void> self, gptr<void> texture)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kRa);
    saveFloat203(frame, 0x48u, 23u);
    w114::save(frame, 0x00u, w114::kS0);
    saveFloat203(frame, 0x40u, 22u);
    saveFloat203(frame, 0x38u, 21u);
    saveFloat203(frame, 0x30u, 20u);
    const uint32_t object = self.addr;
    const auto half = [object](uint32_t off) { return (static_cast<uint32_t>(load<uint8_t>(object + off)) + 1u) >> 1; };
    const uint32_t first = half(0x10u), fourth = half(0x13u), second = half(0x11u), third = half(0x12u);
    const float scaleX = load<float>(object + 0x38u), left = load<float>(object + 0x18u);
    const float scaleY = load<float>(object + 0x3cu), anchorX = load<float>(object + 0x24u);
    const float anchorY = load<float>(object + 0x28u), u = load<float>(object + 0x14u);
    const float v = load<float>(object + 0x1cu), right = load<float>(object + 0x20u);
    const float offsetX = anchorX * scaleX;
    float y = left + anchorY;
    const float offsetY = anchorY * scaleY;
    float height = right - left;
    float width = v - u;
    float x = u + anchorX;
    x = x - offsetX;
    y = y - offsetY;
    width = width * scaleX;
    height = height * scaleY;
    (void)Axl_SetRasterTextureState_C04711(texture.addr, 0);
    Axl_SetRecordBytes_2cf4a0(first, second, third, fourth);
    const uint32_t textureWidth = Axl_GetU16_54(texture);
    const uint32_t textureHeight = Axl_GetU16_56(texture);
    Axl_SetRect(0, 0, static_cast<int32_t>(textureWidth), static_cast<int32_t>(textureHeight));
    Axl_SetRecordCorners4_2cf4a0(0u, x, y, x + width, y + height);
    (void)Axl_CopyRecordTail_C04798();
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kManager203 = 0x500u;
#else
    constexpr uint32_t kManager203 = 0x460u;
#endif

    // The line sprite object +0x60 of `self`, from the centre (cx, cy) towards (x, y): hidden while +0x64 is 0 or the
    // reach (distance plus `extra`) is below 24; otherwise turned to the direction, stretched to the reach and faded in
    // over 24..48. Frame 0x60: the integer part +0, the sprite's point count +4, s0 +0x10, s1 +0x18, ra +0x20,
    // f20..f25 +0x28..+0x50.
    void directionLine203(uint32_t self, float x, float y, float cx, float cy, float extra)
    {
        ::ga2::GuestFrame frame(0x60u);
        saveFloat203(frame, 0x50u, 25u);
        saveFloat203(frame, 0x48u, 24u);
        saveFloat203(frame, 0x30u, 21u);
        saveFloat203(frame, 0x28u, 20u);
        w114::save(frame, 0x18u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS0);
        w114::save(frame, 0x20u, w114::kRa);
        saveFloat203(frame, 0x40u, 23u);
        saveFloat203(frame, 0x38u, 22u);
        const uint32_t sprite = self + 0x60u;
        const float dx = x - cx, dy = y - cy;
        const float reach = std::sqrt(std::fabs(dx * dx + dy * dy)) + extra;
        const auto manager = [] {
            return gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_PointSprites_t203) + kManager203));
        };
        const auto object = [sprite] { return gptr<void>(load<uint32_t>(sprite)); };
        if (load<uint32_t>(sprite + 4u) == 0u || !(24.0f <= reach))
        {
            (void)Cg_SetVisible(manager(), object(), 0);
            return;
        }
        (void)Cg_SetVisible(manager(), object(), 1);
        const float fullTurn = ::ga2::floatFromBits(0x40c90fdau), halfTurn = ::ga2::floatFromBits(0x40490fdau);
        const float turns = ::ga2::fdivS(-Libc_Atan2fWrapper_C05484(dx, dy), fullTurn);
        float angle = Libc_modff(turns, gptr<float>(frame.addr())) * fullTurn;
        if (halfTurn < angle)
            angle = angle - fullTurn;
        else if (angle <= -halfTurn)
            angle = angle + fullTurn;
        angle = Axl_WrapAngle(angle);
        float fade = 1.0f;
        if (reach <= 48.0f)
            fade = ::ga2::fdivS(reach - 24.0f, 24.0f);
        const uint32_t data = Cg_GetData(manager(), object(), gptr<uint32_t>(frame.addr() + 4u)).addr;
        const float inset = fade * 32.0f, width = fade * 8.0f + 8.0f;
        store<float>(data + 0x4cu, reach);
        const float near = reach - inset;
        const uint32_t count = load<uint32_t>(frame.addr() + 4u);
        store<float>(data + 0x40u, near);
        store<float>(data + 0x3cu, width);
        store<float>(data + 0x1cu, near);
        store<float>(data + 0x28u, near);
        store<float>(data + 0x34u, near);
        store<float>(data + 0x30u, -width);
        Common_FlipAndDrawPoints_C00584(manager().addr, object().addr,
                                        static_cast<int64_t>(static_cast<int32_t>(count)));
        (void)Cg_SetFloats54(0.0f, 0.0f, angle, manager(), object());
        (void)Cg_SetPosition(cx, cy, manager(), object());
    }
}

// orig mugen-1 0x001b1348, eigou-1 0x001b6e10, eigou-2 0x001b1ee0; cluster C02605
// See directionLine203.
void Game_UpdateDirectionLineA_C02605(gptr<void> self, float x, float y, float cx, float cy, float extra)
{
    directionLine203(self.addr, x, y, cx, cy, extra);
}

// orig mugen-1 0x001b1bd8, eigou-1 0x001b76a0, eigou-2 0x001b2770; cluster C02614
// The same code as C02605, used by another object.
void Game_UpdateDirectionLineB_C02614(gptr<void> self, float x, float y, float cx, float cy, float extra)
{
    directionLine203(self.addr, x, y, cx, cy, extra);
}
#endif

// orig zettai 0x00110fd0, mugen-1 0x00111038, mugen-2 0x00111050, eigou-1 0x00111038, eigou-2 0x00111038; cluster C00277
// Draws the shift-JIS string `text` at (x, y) in `color`. flags bits 0-1: 1 right aligned, 2 centred on x; bit 2:
// proportional advances (at least half the size); bit 3: four outline copies in `outline`, one unit off diagonally.
// Returns the last draw's end minus the start x, 0 for an empty string. Frame 0x80: s0..s7 +0..+0x38, ra +0x40,
// f20..f26 +0x48..+0x78.
float Common_DrawAlignedSjisText_C00277(uint32_t target, int32_t size, uint32_t color, uint32_t outline,
                                        uint32_t flags, gptr<const uint8_t> text, float x, float y)
{
    ::ga2::GuestFrame frame(0x80u);
    for (const unsigned number : {0u, 5u, 1u, 2u, 3u, 4u, 6u, 7u})
        w114::save(frame, 8u * number, w114::kS0 + number);
    saveFloat203(frame, 0x70u, 25u);
    saveFloat203(frame, 0x68u, 24u);
    w114::save(frame, 0x40u, w114::kRa);
    saveFloat203(frame, 0x78u, 26u);
    saveFloat203(frame, 0x60u, 23u);
    saveFloat203(frame, 0x58u, 22u);
    saveFloat203(frame, 0x50u, 21u);
    saveFloat203(frame, 0x48u, 20u);
    const uint32_t string = text.addr;
    const int32_t proportional = static_cast<int32_t>((static_cast<int32_t>(flags) >> 2) & 1);
    const uint32_t alignment = flags & 3u;
    if (load<int8_t>(string) == 0)
        return 0.0f;
    Axl_SetRect(0, 0, 0x18, 0x18);
    if (alignment != 0u)
    {
        const float height = static_cast<float>(size);
        const float unit = height * ::ga2::floatFromBits(0x3d638e38u);
        float width = 0.0f;
        uint32_t at = string;
        while (load<int8_t>(at) != 0)
        {
            const uint32_t code = load<uint8_t>(at);
            if (code - 0x81u < 0x1fu || code - 0xe0u < 0x1du)
            {
                width = width + height;
                at += 2u;
            }
            else
            {
                const uint32_t printable = static_cast<uint32_t>(static_cast<int32_t>(load<int8_t>(at)));
                uint32_t advance = 10u;
                if (printable - 0x21u < 0x5eu)
                    advance = load<uint32_t>(kData_Table_GlyphAdvance_t203 + (printable - 0x20u) * 12u) + 1u;
                const float scaled = static_cast<float>(static_cast<int32_t>(advance)) * unit;
                const float least = height * 0.5f;
                if (proportional != 0 && scaled < least)
                    width = width + least;
                else
                    width = width + scaled;
                at += 1u;
            }
            if (load<int8_t>(at) != 0)
                ::ga2::abi::spin();
        }
        if (alignment == 1u)
            x = x - width;
        else if (alignment == 2u)
            x = x - width * 0.5f;
    }
    const float start = x;
    const auto draw = [&](uint32_t tint, float atX, float atY) {
        return Common_DrawSjisText_C00276(target, size, tint, proportional, text, atX, atY);
    };
    if ((flags & 8u) != 0u)
    {
        const float east = x + 1.0f, south = y + 1.0f, north = y - 1.0f, west = x - 1.0f;
        (void)draw(outline, east, south);
        (void)draw(outline, east, north);
        (void)draw(outline, west, south);
        (void)draw(outline, west, north);
    }
    return draw(color, x, y) - start;
}
GA2_END_DISC_NS
