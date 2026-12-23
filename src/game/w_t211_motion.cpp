// Wave t211, game: draw callbacks that move the sprite before painting it (C01019), and the sliding panels of the
// event screen (C03405, C03567, C03417). Names descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t211.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x0013c5b0, mugen-1 0x0013d708, mugen-2 0x0013d0f8, eigou-1 0x0013d388, eigou-2 0x0013e4d0; cluster C01019
// Shifts the sprite's quad by the object's entry and draws it. zettai: down a column of 40 (word +0x58); mugen-2: rows of
// 34 while +0x48 is 1, else 40 (word +0x5C); mugen-1 / eigou: the offset of the entry a table picks.
void Game_DrawMovedSprite_C01019(gptr<void> self, uint32_t unused_a1, uint32_t unused_a2, uint32_t unused_a3, gptr<void> sprite)
{
    (void)unused_a1, (void)unused_a2, (void)unused_a3;
    const uint32_t me = self.addr, s = sprite.addr;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
#if GA2_DISC_IS(ZETTAI)
    const uint32_t n = ::ga2::load<uint32_t>(me + 0x58u);
    const float second = ::ga2::load<float>(s + 0x18u);
    const float first = ::ga2::load<float>(s + 0x20u);
    const float shift = static_cast<float>(static_cast<int32_t>(n * 40u));
    ::ga2::store<float>(s + 0x20u, first + shift);
    ::ga2::store<float>(s + 0x18u, second + shift);
#elif GA2_DISC_IS(MUGEN_2)
    const uint32_t layout = ::ga2::load<uint32_t>(me + 0x48u);
    const uint32_t pitch = layout == 1u ? 0x22u : 0x28u;
    const uint32_t n = ::ga2::load<uint32_t>(me + 0x5cu);
    const float second = ::ga2::load<float>(s + 0x18u);
    const float first = ::ga2::load<float>(s + 0x20u);
    const float shift = static_cast<float>(static_cast<int32_t>(n * pitch));
    ::ga2::store<float>(s + 0x20u, first + shift);
    ::ga2::store<float>(s + 0x18u, second + shift);
#else
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t page = ::ga2::load<uint32_t>(me + 0x68u);
    const uint32_t cursor = ::ga2::load<uint32_t>(me + 0x7cu);
    constexpr uint32_t kPerPage = 5u, kX = 0x30u, kY = 0x34u;
#else
    const uint32_t page = ::ga2::load<uint32_t>(me + 0x80u);
    const uint32_t cursor = ::ga2::load<uint32_t>(me + 0x94u);
    constexpr uint32_t kPerPage = 6u, kX = 0x40u, kY = 0x44u;
#endif
    const float y1 = ::ga2::load<float>(s + 0x18u);
    const float y2 = ::ga2::load<float>(s + 0x20u);
    const float x1 = ::ga2::load<float>(s + 0x14u);
    const float x2 = ::ga2::load<float>(s + 0x1cu);
    const uint32_t entry = ::ga2::load<uint32_t>(kData_Tab_EntryByCursor_t211 + (page * kPerPage + cursor) * 4u);
    const uint32_t record = me + 0x8u + (entry << 3);
    const float dy = ::ga2::load<float>(record + kY);
    const float dx = ::ga2::load<float>(record + kX);
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::store<uint32_t>(s + 0x2cu, 0u);
#endif
    ::ga2::store<float>(s + 0x20u, y2 + dy);
    ::ga2::store<float>(s + 0x1cu, x2 + dx);
    ::ga2::store<float>(s + 0x18u, y1 + dy);
    ::ga2::store<float>(s + 0x14u, x1 + dx);
#if !GA2_DISC_IS(EIGOU_1)
    ::ga2::store<uint32_t>(s + 0x2cu, entry == 5u ? 0x40490fdau : 0u);
#endif
#endif
    Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x001d5ff8, mugen-1 0x001ee238, mugen-2 0x001d7aa0, eigou-1 0x001f82e8, eigou-2 0x001eee18; cluster C03405
// While bit 0 of word +0x48 is set, creates the 640x480 copy texture of the frame buffer at +0xC8.
void Game_CreateScreenCopyTexture_C03405(gptr<void> self)
{
    const uint32_t me = self.addr;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    if ((::ga2::load<uint32_t>(me + 0x48u) & 1u) == 0u)
        return;
    const uint32_t texture =
        AxlTexCreateFrameBufferCopyTexture(gptr<const char>(kData_Str_CopyTexName_t211), 1, 2u, 0x280u, 0x1e0u).addr;
    ::ga2::store<uint32_t>(me + 0xc8u, texture);
    Axl_SetOrClearBit34(gptr<void>(texture), 0);
}

// orig zettai 0x001dd5c8, mugen-1 0x001f5c50, mugen-2 0x001df070, eigou-1 0x002000a0, eigou-2 0x001f6830; cluster C03567
// Draws the texts of the four records 0xA0 apart from +0x50 at their positions.
void Game_DrawFourTexts_C03567(gptr<void> self)
{
    const uint32_t me = self.addr;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x28u, w114::kRa);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    for (uint32_t offset = 0x50u; offset < 0x50u + 4u * 0xa0u; offset += 0xa0u)
    {
        const uint32_t text = ::ga2::load<uint32_t>(me + offset);
        const float x = ::ga2::load<float>(me + 0x4u + offset);
        const float y = ::ga2::load<float>(me + 0x8u + offset);
        Game_DrawObjectText_C03282(gptr<const uint8_t>(text), 0u, x, y);
    }
}

// orig zettai 0x001d6bf0, mugen-1 0x001ef208, mugen-2 0x001d8698, eigou-1 0x001f92c8, eigou-2 0x001efde8; cluster C03417
// AdvMode::CEventCharaMgr, slot 2: steps every panel of the two rows of characters (two panels a character) and takes
// apart a panel whose record has bit 0 of its first word clear: CG node, two child panels, then the pool block.
void AdvMode_CEventCharaMgr_vfn_2(gptr<void> self, float dt)
{
    const uint32_t me = self.addr;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kRow = 48u, kCount = 6u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kRow = 32u, kCount = 4u;
#else
    constexpr uint32_t kRow = 24u, kCount = 3u;
#endif
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x38u, 23u);
    w114::save(frame, 0x28u, w114::kS5);
    ::ga2::store<float>(frame.addr() + 0x48u, ::ga2::g_env.ctx->f[20]);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x40u, w114::kRa);
    const gptr<void> pool(kData_PanelPool_t211);
    (void)Axl_GetWord_0C(pool);
    (void)Axl_GetWord_08(pool);
    for (uint32_t row = 0u; row < 2u; ++row)
    {
        for (uint32_t chara = 0u; chara < kCount; ++chara)
        {
            uint32_t slot = me + row * kRow + chara * 8u + 0x50u;
            for (int layer = 0; layer < 2; ++layer, slot += 4u)
            {
                const uint32_t panel = ::ga2::load<uint32_t>(slot);
                if (panel == 0u)
                    continue;
                Game_StepSlidingPanel_C03410(gptr<void>(panel), dt);
                const uint32_t record = ::ga2::load<uint32_t>(slot);
                if ((::ga2::load<uint32_t>(record) & 1u) != 0u)
                    continue;
                const uint32_t node = ::ga2::load<uint32_t>(record + 0x18u);
                if (node != 0u)
                    Common_ReleaseCgNode_C00549(gptr<void>(::ga2::load<uint32_t>(record + 0x4u)), gptr<void>(node));
                const uint32_t first = ::ga2::load<uint32_t>(record + 0x10u);
                if (first != 0u)
                    Game_DestroyPanel_C03311(gptr<void>(first), 3u);
                const uint32_t second = ::ga2::load<uint32_t>(record + 0x14u);
                if (second != 0u)
                    Game_DestroyPanel_C03311(gptr<void>(second), 3u);
                ::ga2::store<uint32_t>(record + 0x18u, 0u);
                ::ga2::store<uint32_t>(record + 0x10u, 0u);
                ::ga2::store<uint32_t>(record + 0x14u, 0u);
                AxlFixedMemPool_Free(pool, gptr<void>(record));
                ::ga2::store<uint32_t>(slot, 0u);
            }
        }
    }
}

GA2_END_DISC_NS
