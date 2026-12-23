// t219: a fading backdrop with scan lines.
#include "ga2gen.h"

#include "common/w_t219_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using w219::toFloat;

// orig zettai 0x001dbde0, mugen-1 0x001f4480, mugen-2 0x001dd888, eigou-1 0x001fe7b8, eigou-2 0x001f5060; cluster C03531
// descriptive name: a gradient of screen width from the row (+0x20) - (+0x24) to the row +0x20, then 4-pixel dark lines
// every 8 rows down the screen. The line draws pass four vertices and only fill two: the second sprite is read from the
// register save area of the frame (+0xa0 .. +0xcf), as the original does. Returns 0. Frame 0xd0: the draw offsets at +0,
// the vertices (0x18 bytes: x, y, z, colour, u, v) at +0x10 and +0x70.
int32_t Game_DrawScanlineBackdrop_C03531(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xd0u);
    w114::save(frame, 0xa0u, w114::kS0);
    w114::save(frame, 0xa8u, w114::kS1);
    w114::save(frame, 0xb0u, w114::kS2);
    w114::save(frame, 0xb8u, w114::kS3);
    w114::save(frame, 0xc0u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t object = self.addr;
    const uint32_t screen = Axl_GetStateMember().addr;
    (void)Axl_GetScaledPair(0u, gptr<float>(sp), gptr<float>(sp + 4u));
    (void)Gs_SetAlphaPreset(0u, 0u);
    const float fade = load<float>(object + 0x24u);
    const float base = load<float>(object + 0x20u);
    const float upper = base - fade;
    constexpr uint32_t kOpaque = 0x10000000u;
    const auto zero = [sp](uint32_t offset) { store<uint32_t>(sp + offset, 0u); };
    const auto width = [screen]() { return toFloat(static_cast<int64_t>(load<int32_t>(screen + 8u))); };
    zero(0x1cu);
    zero(0x10u);
    zero(0x18u);
    zero(0x20u);
    store<float>(sp + 0x14u, upper);
    zero(0x24u);
    const float right = width();
    zero(0x34u);
    store<uint32_t>(sp + 0x4cu, kOpaque);
    store<float>(sp + 0x28u, right);
    const float rightAgain = width();
    store<float>(sp + 0x2cu, upper);
    zero(0x30u);
    zero(0x38u);
    zero(0x3cu);
    zero(0x40u);
    store<float>(sp + 0x44u, base);
    zero(0x48u);
    zero(0x50u);
    zero(0x54u);
    store<float>(sp + 0x58u, rightAgain);
    store<float>(sp + 0x5cu, base);
    store<uint32_t>(sp + 0x64u, kOpaque);
    zero(0x60u);
    zero(0x68u);
    zero(0x6cu);
    const auto draw = [sp](uint32_t prim, uint32_t vertices) {
        const float x = load<float>(sp);
        const float y = load<float>(sp + 4u);
        Common_DrawVertices(prim, gptr<void>(sp + vertices), 4, x, y);
    };
    draw(0x4cu, 0x10u);
    zero(0x80u);
    zero(0x84u);
    zero(0x98u);
    zero(0x9cu);
    zero(0x70u);
    const float lineRight = width();
    constexpr uint32_t kLine = 0x10ff0000u;
    store<uint32_t>(sp + 0x7cu, kLine);
    store<uint32_t>(sp + 0x94u, kLine);
    store<float>(sp + 0x88u, lineRight);
    store<float>(sp + 0x8cu, 480.0f);
    zero(0x78u);
    zero(0x90u);
    zero(0x74u);
    draw(0x4eu, 0x70u);
    store<uint32_t>(sp + 0x7cu, 0x08000000u);
    store<uint32_t>(sp + 0x94u, 0x08000000u);
    if (load<uint32_t>(screen + 0xcu) == 0u)
        return 0;
    uint32_t row = 0u;
    do
    {
        const uint32_t end = row + 4u;
        const float top = toFloat(static_cast<int64_t>(static_cast<int32_t>(row)));
        row += 8u;
        store<float>(sp + 0x74u, top);
        store<float>(sp + 0x8cu, toFloat(static_cast<int64_t>(static_cast<int32_t>(end))));
        draw(0x4eu, 0x70u);
    } while (row < load<uint32_t>(screen + 0xcu));
    return 0;
}

GA2_END_DISC_NS
