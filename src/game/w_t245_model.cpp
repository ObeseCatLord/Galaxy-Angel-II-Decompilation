// Model collection and resource cache callbacks.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t1.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    void saveFrame(const ::ga2::GuestFrame &frame, unsigned saved)
    {
        for (unsigned i = 0; i < saved; ++i)
            w114::save(frame, 8u * i, w114::kS0 + i);
        w114::save(frame, 8u * saved, w114::kRa);
    }
    // The indexed mode table has no data object in the address database.
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kModeTable = 0x2e33c0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kModeTable = 0x3008f0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kModeTable = 0x2e5060u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kModeTable = 0x30ee90u;
#else
    constexpr uint32_t kModeTable = 0x301d20u;
#endif
    uint64_t signedWord(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x16b440, mugen-1 0x175e60, mugen-2 0x16cee0, eigou-1 0x179b20, eigou-2 0x176980; cluster C01842
// Signed stick ramp with the two single precision constants loaded by the caller.
float Game_RampStickAxis_C01842(int32_t x)
{
    return Common_RampAroundCentre(x, 0x28, 0x10, ::ga2::floatFromBits(0x3b03126eu), ::ga2::floatFromBits(0x3d54fdf3u));
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1812c0, eigou-1 0x1851a0, eigou-2 0x181de0; cluster C01983
// Clears the two CG lists and resets the collection state.
void Game_ResetCollection_C01983(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    saveFrame(frame, 1u);
    const uint32_t p = self.addr;
    if (load<uint32_t>(p + 0x170u) == 4u)
        Game_UpdateSlotObjectsAndQueueTrees_C01669(signedWord(load<uint32_t>(kData_GamePtr_2cca6c)), 1u);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t first = 0xdc0u, second = 0xde4u, state = 0xdbcu, end = 0xe08u, start = 0xdb8u;
#else
    constexpr uint32_t first = 0xcc0u, second = 0xce4u, state = 0xcbcu, end = 0xd08u, start = 0xcb8u;
#endif
    Game_SetCgListVisible(gptr<void>(p + first), 0);
    Game_SetCgListVisible(gptr<void>(p + second), 0);
    store<uint32_t>(p + state, 1u);
    store<uint32_t>(p + end, 0u);
    store<uint32_t>(p + start, 0u);
}

#endif

// orig zettai 0x1a5128, mugen-1 0x1b2b00, mugen-2 0x1a6bc8, eigou-1 0x1b85b8, eigou-2 0x1b3698; cluster C02635
// Same signed stick ramp as C01842.
float Game_RampStickAxis_C02635(int32_t x)
{
    return Common_RampAroundCentre(x, 0x28, 0x10, ::ga2::floatFromBits(0x3b03126eu), ::ga2::floatFromBits(0x3d54fdf3u));
}

// orig zettai 0x1a6cc8, mugen-1 0x1b4620, mugen-2 0x1a8768, eigou-1 0x1ba0d8, eigou-2 0x1b51b8; cluster C02653
// Draw the sprite when the collection mode maps to the supplied value.
void Game_DrawSpriteForMode_C02653(uint64_t a0, uint64_t a1, uint64_t value, gptr<void> sprite, gptr<void> object)
{
    ::ga2::GuestFrame frame(0x20u);
    saveFrame(frame, 2u);
    (void)a0;
    (void)a1;
    const uint32_t unit = load<uint32_t>(object.addr + 0x120u);
    uint32_t mode = 10u;
    if (unit != 0u)
        mode = Game_GetWord2F4(gptr<void>(unit));
    const uint32_t mapped = load<uint32_t>(kModeTable + mode * 4u);
    if (signedWord(mapped) == value)
        Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x1a6d30, mugen-1 0x1b4688, mugen-2 0x1a87d0, eigou-1 0x1ba140, eigou-2 0x1b5220; cluster C02654
// Release five range records and the optional texture.
void Game_ReleaseCollection_C02654(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    saveFrame(frame, 2u);
    for (uint32_t off = 0x60u; off <= 0xf0u; off += 0x24u)
        (void)Game_ReleaseRangeStorage_C01627(gptr<void>(self.addr + off));
    const uint32_t texture = load<uint32_t>(self.addr + 0x124u);
    if (texture != 0u)
        (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
}

// orig zettai 0x1bdef8, mugen-1 0x1c10a8, mugen-2 0x1bf998, eigou-1 0x1c8320, eigou-2 0x1c1c40; cluster C02884
// Copy the first three table floats to the collection's destination.
uint64_t Game_CopyTablePosition_C02884(gptr<uint32_t> self)
{
    ::ga2::GuestFrame frame(0x20u);
    saveFrame(frame, 2u);
    const uint32_t collection = load<uint32_t>(kData_ObjPtr_2b6640);
    const uint32_t dest = load<uint32_t>(load<uint32_t>(collection + 0xcu));
    for (int32_t i = 0; i < 3; ++i)
        store<float>(dest + static_cast<uint32_t>(i) * 4u, Common_GetTableFloat(self, i));
    return 0u;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1c1918, eigou-1 0x1c8b90, eigou-2 0x1c24b0; cluster C02920
// Seek to table word 1 when table float 0 is at most the collection limit.
uint64_t Game_SeekStreamToTableWordIfFloatLe_C02920(gptr<uint32_t> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    ::ga2::store<float>(frame.addr() + 0x10u, ::ga2::g_env.ctx->f[20]);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t offset = 0xba4u;
#else
    constexpr uint32_t offset = 0xa98u;
#endif
    const float limit = load<float>(load<uint32_t>(kData_GamePtr_2cca6c) + offset);
    const float value = Common_GetTableFloat(self, 0);
    if (value <= limit)
    {
        const uint32_t word = Common_GetTableWord(self, 1);
        Common_SeekStream(self, static_cast<int32_t>(word));
    }
    return 0u;
}
#endif

// orig zettai 0x1bf318, mugen-1 0x1c2db0, mugen-2 0x1c0db8, eigou-1 0x1ca350, eigou-2 0x1c3948; cluster C02953
// Draw the sprite, then update the two collection position floats.
void Game_DrawAndUpdateCollectionPosition_C02953(uint64_t a0, uint64_t a1, uint64_t a2, gptr<void> sprite, gptr<void> object)
{
    ::ga2::GuestFrame frame(0x20u);
    saveFrame(frame, 2u);
    (void)a0;
    (void)a1;
    (void)a2;
    Common_DrawSpriteObject_C00527(sprite);
    const uint32_t p = sprite.addr, dest = object.addr + 0x60u;
    const float x = load<float>(p + 0x18u), y = load<float>(p + 0x28u), scale = load<float>(p + 0x3cu);
    store<float>(dest + 0x10u, (x + y) - y * scale);
    const float z = load<float>(p + 0x20u), x2 = load<float>(p + 0x18u), scale2 = load<float>(p + 0x3cu);
    store<float>(dest + 0x14u, (z - x2) * scale2);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1c8ac0, mugen-2 0x1ca560; cluster C07173
// Remove the collection entry, release its adjusted virtual object and release the clump parts.
void Game_ReleaseCollectionParts_C07173(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    saveFrame(frame, 1u);
    const uint32_t p = self.addr;
    Common_RemoveWordFromList28_C00429(gptr<void>(load<uint32_t>(load<uint32_t>(kData_ObjPtr_2b6640) + 4u)), load<uint32_t>(p + 0x60u));
    const uint32_t item = load<uint32_t>(p + 0x60u);
    if (item != 0u)
    {
        const uint32_t table = load<uint32_t>(item + 0x1cu) + 8u;
        const int32_t adjust = load<int16_t>(table);
        const uint32_t fn = load<uint32_t>(table + 4u);
        // The delay slot adjusts a0 while a2 still holds the original object.
        ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(fn, signedWord(item + static_cast<uint32_t>(adjust)), 3u,
                                                       signedWord(item));
    }
    Common_ReleaseClumpParts_C00646(gptr<void>(load<uint32_t>(kData_GamePtr_2cca6c) + 0x5c0u), gptr<void>(load<uint32_t>(p + 0x64u)));
}
#endif
GA2_END_DISC_NS
