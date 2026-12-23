// t223: a draw callback that swaps a sprite's texture for a glow texture during the first part of an animation.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t223.h"

#include <cstdint>

#include "ga2/assert_trap.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_FAMILY_IS(A) // zettai and mugen-2 only
namespace
{
    // The animation's progress, 99 * done / total + 1, from the two words of the object's animation record. `branch` is
    // the offset in the function of the beql whose delay slot holds the divide trap.
    int32_t progress223(uint32_t object, uint32_t totalOffset, uint32_t doneOffset, uint32_t branch)
    {
        const uint32_t record = load<uint32_t>(object + 0xdcu);
        const uint32_t done = load<uint32_t>(record + doneOffset);
        const int32_t total = load<int32_t>(record + totalOffset);
        const int32_t scaled = static_cast<int32_t>(done * 99u);
        if (total == 0)
            trap::breakAt(kAddr_Game_DrawGlowSprite_C07020 + branch + 4u, kAddr_Game_DrawGlowSprite_C07020 + branch);
        return static_cast<int32_t>(static_cast<uint32_t>(trap::divLo(scaled, total)) + 1u);
    }

    // While the progress is under 31 the sprite gets the object's glow texture (its own is kept); afterwards the kept
    // texture is put back as long as the flag is set.
    void swapTexture223(uint32_t sprite, uint32_t object, int32_t progress, uint32_t flag, uint32_t saved, uint32_t glow)
    {
        if (progress < 0x1f)
        {
            store<uint32_t>(flag, 1u);
            store<uint32_t>(saved, load<uint32_t>(sprite + 0xcu));
            store<uint32_t>(sprite + 0xcu, load<uint32_t>(object + glow));
        }
        else if (load<uint32_t>(flag) != 0u)
        {
            store<uint32_t>(sprite + 0xcu, load<uint32_t>(saved));
        }
    }
}

// orig zettai 0x001a8da8, mugen-2 0x001aa848; cluster C07020
// Mode (the whole register) 0x10 or 0x11: swaps or restores the texture by the progress of one of two animations and
// draws. Modes 0x12 and 0x13: draw only while that progress is under 11. Other modes: nothing. Frame 0x10.
void Game_DrawGlowSprite_C07020(uint64_t unused_a0, uint64_t unused_a1, int64_t mode, gptr<void> sprite, gptr<void> object)
{
    (void)unused_a0, (void)unused_a1;
    const uint32_t at = sprite.addr;
    const uint32_t base = object.addr + 0x60u;
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kRa);
        if (mode == 0x10)
        {
            const int32_t progress = progress223(base, 0x1ccu, 0x1d0u, 0x64u);
            swapTexture223(at, base, progress, kData_Word_GlowOn_t223, kData_Word_GlowSaved_t223, 0xe8u);
        }
        else if (mode == 0x11)
        {
            const int32_t progress = progress223(base, 0x1d8u, 0x1dcu, 0xecu);
            swapTexture223(at, base, progress, kData_Word_GlowOnSecond_t223, kData_Word_GlowSavedSecond_t223, 0xecu);
        }
        else if (mode == 0x12)
        {
            if (!(progress223(base, 0x1ccu, 0x1d0u, 0x174u) < 0xb))
                return;
        }
        else if (mode == 0x13)
        {
            if (progress223(base, 0x1d8u, 0x1dcu, 0x1bcu) < 0xb)
                Common_DrawSpriteObject_C00527(sprite);
            return;
        }
        else
            return;
    }
    Common_DrawSpriteObject_C00527(sprite);
}
#endif

#if !GA2_FAMILY_IS(A) // mugen-1 and the eigou discs only
namespace
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kDoneA223 = 0x208u, kTotalB223 = 0x218u, kDoneB223 = 0x21cu, kSavedA223 = 0xc64u;
#else
    constexpr uint32_t kDoneA223 = 0x204u, kTotalB223 = 0x20cu, kDoneB223 = 0x210u, kSavedA223 = 0xb64u;
#endif

    // The sprite gets the unit's glow texture (the word behind `saved`), its own being kept in `saved`.
    void glowStart223(uint32_t sprite, uint32_t unit, uint32_t saved)
    {
        const uint32_t kept = unit + saved;
        const uint32_t own = load<uint32_t>(sprite + 0xcu);
        const uint32_t glow = load<uint32_t>(kept + 4u);
        store<uint32_t>(kept, own);
        store<uint32_t>(sprite + 0xcu, glow);
    }
}

// orig mugen-1 0x001b6680, eigou-1 0x001bc138, eigou-2 0x001b7218; cluster C02677
// Mode (the whole register) 0x10 or 0x11: swaps or restores the texture by the progress of the unit's first or second
// gauge and draws. Modes 0x12 and 0x13: draw only while that progress is under 11. Other modes: nothing. Both
// progresses (99 * done / total + 1) are worked out first; only the first divide has a zero check. Frame 0x20.
void Game_DrawUnitGlowSprite_C02677(uint64_t unused_a0, uint64_t unused_a1, int64_t mode, gptr<void> sprite, gptr<void> object)
{
    (void)unused_a0, (void)unused_a1;
    const uint32_t at = sprite.addr;
    const uint32_t block = object.addr + 0x60u;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t unit = load<uint32_t>(block + 0xacu);
        const int32_t totalA = load<int32_t>(unit + 0x200u);
        const uint32_t doneA = load<uint32_t>(unit + kDoneA223);
        if (totalA == 0)
            trap::breakAt(kAddr_Game_DrawUnitGlowSprite_C02677 + 0x30u, kAddr_Game_DrawUnitGlowSprite_C02677 + 0x2cu);
        const uint32_t doneB = load<uint32_t>(unit + kDoneB223);
        const int32_t totalB = load<int32_t>(unit + kTotalB223);
        const int32_t a = static_cast<int32_t>(
            static_cast<uint32_t>(trap::divLo(static_cast<int32_t>(doneA * 99u), totalA)) + 1u);
        const int32_t b = static_cast<int32_t>(
            static_cast<uint32_t>(trap::divLo(static_cast<int32_t>(doneB * 99u), totalB)) + 1u);
        if (mode == 0x10)
        {
            if (a < 0x1f)
            {
                Game_C01994(gptr<void>(unit), 1);
                glowStart223(at, load<uint32_t>(block + 0xacu), kSavedA223);
            }
            else if (Game_GetBit5OfWordB60C60(gptr<void>(unit)) != 0u)
                store<uint32_t>(at + 0xcu, load<uint32_t>(load<uint32_t>(block + 0xacu) + kSavedA223));
        }
        else if (mode == 0x11)
        {
            if (b < 0x1f)
            {
                Game_C01996(gptr<void>(unit), 1);
                glowStart223(at, load<uint32_t>(block + 0xacu), kSavedA223 + 8u);
            }
            else if (C01997(gptr<void>(unit)) != 0u)
                store<uint32_t>(at + 0xcu, load<uint32_t>(load<uint32_t>(block + 0xacu) + kSavedA223 + 8u));
        }
        else if (mode == 0x12)
        {
            if (!(a < 0xb))
                return;
        }
        else if (mode == 0x13)
        {
            if (b < 0xb)
                Common_DrawSpriteObject_C00527(sprite);
            return;
        }
        else
            return;
    }
    Common_DrawSpriteObject_C00527(sprite);
}
#endif
GA2_END_DISC_NS
