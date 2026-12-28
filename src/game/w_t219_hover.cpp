// t219: a sprite button: places it by its state, tests the cursor against it and draws it.
#include "ga2gen.h"

#include "common/w_t219_support.h"
#include "ga2/data_addr_wave_t219.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x001a7b00, mugen-1 0x001b5460, mugen-2 0x001a95a0, eigou-1 0x001baf18, eigou-2 0x001b5ff8; cluster C02671
// descriptive name: for the states 0x14, 0x15 and 0x2b computes a rectangle from the sprite's four corner words (and for
// 0x15 picks its texture by a byte of a table word), and draws the sprite when the 64 x 64 cursor box of `owner` misses
// it (state 0x2b also wants the owner's two counters to agree; that draw is a tail call).
void Game_DrawHoverSprite_C02671(uint64_t unused0, uint64_t unused1, int64_t state, gptr<void> sprite, gptr<void> owner)
{
    (void)unused0;
    (void)unused1;
    const uint32_t object = sprite.addr;
    const uint32_t cursor = owner.addr + 0x60u;
    bool tail = false;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x28u, w114::kRa);
        float width = 0.0f, height = 0.0f, left = 0.0f, top = 0.0f;
        if (state == 0x14)
        {
            left = load<float>(object + 0x14u) + 10.0f;
            top = load<float>(object + 0x18u) + 2.0f;
            const float right = load<float>(object + 0x1cu);
            const float scaleY = load<float>(object + 0x3cu);
            const float bottom = load<float>(object + 0x20u);
            const float dx = right - left;
            const float scaleX = load<float>(object + 0x38u);
            const float dy = bottom - top;
            width = dx * scaleX;
            height = dy * scaleY;
        }
        else if (state == 0x15)
        {
#if !GA2_FAMILY_IS(A)
            const uint32_t table = load<uint32_t>(cursor + 0xacu);
#if GA2_DISC_IS(MUGEN_1)
            const uint32_t holder = load<uint32_t>(kData_Word_ModeObject_t219);
            const int32_t index = load<int32_t>(holder + 0x554u);
            const uint32_t entry = Game_GetTableWord178(gptr<void>(holder), index);
            const uint32_t pick = static_cast<uint32_t>(load<uint8_t>(entry + 0x668u)) * 4u + table + 0xaa8u;
#elif GA2_DISC_IS(EIGOU_1)
            const uint32_t holder = load<uint32_t>(kData_Word_ModeObject_t219);
            const int32_t index = load<int32_t>(holder + 0x5fcu);
            const uint32_t entry = Game_GetTableWord174(gptr<void>(holder), index);
            const uint32_t pick = static_cast<uint32_t>(load<uint8_t>(entry + 0x748u)) * 4u + table + 0xba8u;
#else
            const uint32_t holder = load<uint32_t>(kData_Word_ModeObject_t219);
            const int32_t index = load<int32_t>(holder + 0x554u);
            const uint32_t entry = Game_GetTableWord178(gptr<void>(holder), index);
            const uint32_t pick = static_cast<uint32_t>(load<uint8_t>(entry + 0x668u)) * 4u + table + 0xaa8u;
#endif
#else
            const uint32_t holder = load<uint32_t>(kData_Word_ModeObject_t219);
            const int32_t index = load<int32_t>(holder + 0x544u);
            const uint32_t entry = Game_GetTableWord174(gptr<void>(holder), index);
#endif
            left = load<float>(object + 0x14u) - 2.0f;
            const float bottom = load<float>(object + 0x20u) + 10.0f;
            top = load<float>(object + 0x18u) - 12.0f;
            const float right = load<float>(object + 0x1cu) + 2.0f;
            const float scaleX = load<float>(object + 0x38u);
#if GA2_FAMILY_IS(A)
            const uint32_t pick = kData_Table_HoverTextures_t219 + (load<uint32_t>(entry + 0x608u) & 5u) * 4u;
#endif
            const float scaleY = load<float>(object + 0x3cu);
            const float dy = bottom - top;
            const float dx = right - left;
            const uint32_t texture = load<uint32_t>(pick);
            height = dy * scaleY;
            store<uint32_t>(object + 0xcu, texture);
            width = dx * scaleX;
        }
        else if (state == 0x2b)
        {
            left = load<float>(object + 0x14u) - 4.0f;
            top = load<float>(object + 0x18u) - 12.0f;
            const float right = load<float>(object + 0x1cu) + 4.0f;
            const float scaleX = load<float>(object + 0x38u);
            const float bottom = load<float>(object + 0x20u) + 10.0f;
            const float scaleY = load<float>(object + 0x3cu);
            const float dx = right - left;
            const float dy = bottom - top;
            width = dx * scaleX;
            height = dy * scaleY;
        }
#if !GA2_FAMILY_IS(A)
        constexpr uint32_t kCursorX = 0xb0u;
#else
        constexpr uint32_t kCursorX = 0xe0u;
#endif
        const float cursorX = load<float>(cursor + kCursorX);
        bool touching = false;
        if (left <= cursorX + 64.0f && cursorX <= left + width)
        {
            const float cursorY = load<float>(cursor + kCursorX + 4u);
            touching = top <= cursorY + 64.0f && cursorY <= top + height;
        }
        // The final branch-likely clears the draw flag only on inclusive overlap.
        if (touching)
            return;
        if (state != 0x2b)
        {
            Common_DrawSpriteObject_C00527(sprite);
            return;
        }
#if !GA2_FAMILY_IS(A)
        const uint32_t counters = load<uint32_t>(cursor + 0xacu);
#if GA2_DISC_IS(EIGOU_1)
        const int32_t first = load<int32_t>(counters + 0x224u);
        const int32_t second = load<int32_t>(counters + 0x228u);
#else
        const int32_t first = load<int32_t>(counters + 0x218u);
        const int32_t second = load<int32_t>(counters + 0x21cu);
#endif
        tail = !(second < first);
#else
        const uint32_t counters = load<uint32_t>(cursor + 0xdcu);
        const uint32_t first = load<uint32_t>(counters + 0x1e4u);
        const uint32_t second = load<uint32_t>(counters + 0x1e8u);
        tail = second == first;
#endif
    }
    if (tail)
        Common_DrawSpriteObject_C00527(sprite);
}

GA2_END_DISC_NS
