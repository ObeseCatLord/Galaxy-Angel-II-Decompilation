// t234: the releases of the model effect classes: list entry and object at +0x60, then their clumps.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t234.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kClumps234 = 0x5c0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kClumps234 = 0x734u;
#else
    constexpr uint32_t kClumps234 = 0x670u;
#endif

    uint64_t sx234(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // Frame 0x10: s0 +0, ra +8.
    void saveFrame234(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kRa);
    }

    // The word at `block` leaves the list of the model system's +4 word, and the object it names is deleted through its
    // vtable (+0x1c, slot +8) with flags 3; a2 keeps the object.
    void dropObject234(uint32_t block)
    {
        const uint32_t key = load<uint32_t>(block);
        Common_RemoveWordFromList28_C00429(gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_ModelSystem_t234) + 4u)), key);
        const uint32_t object = load<uint32_t>(block);
        if (object != 0u)
        {
            const uint32_t slot = load<uint32_t>(object + 0x1cu) + 8u;
            const int32_t adjust = load<int16_t>(slot);
            const uint32_t function = load<uint32_t>(slot + 4u);
            ::ga2::call<void(uint32_t, uint64_t, uint64_t)>(function, object + static_cast<uint32_t>(adjust), 3u, sx234(object));
        }
    }

    // Releases the parts of the clump word at `at` from the game's clump list (the game pointer is read here).
    void releaseClump234(uint32_t at)
    {
        const uint32_t clump = load<uint32_t>(at);
        Common_ReleaseClumpParts_C00646(gptr<void>(load<uint32_t>(kData_Ptr_Game_t234) + kClumps234), gptr<void>(clump));
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // Frame 0x20: s0 +0, s1 +8, ra +0x10. The object and the clumps +0x64 and +0x68.
    void releaseTwoClumps234(uint32_t self)
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t block = self + 0x60u;
        dropObject234(block);
        releaseClump234(block + 4u);
        releaseClump234(block + 8u);
    }
#endif
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00198208, mugen-2 0x00199ca8; cluster C06989
// Deletes the object of +0x60; when the word +0x168 of the record of +0x68 equals the game's word +0x544, the record's
// word +0x364 is cleared; then the clump of +0x64 is released.
void Game_ReleaseModelEffect_C06989(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    saveFrame234(frame);
    const uint32_t block = self.addr + 0x60u;
    dropObject234(block);
    const uint32_t record = load<uint32_t>(block + 8u);
    const uint32_t game = load<uint32_t>(kData_Ptr_Game_t234);
    if (load<uint32_t>(record + 0x168u) == load<uint32_t>(game + 0x544u))
        store<uint32_t>(record + 0x364u, 0u);
    releaseClump234(block + 4u);
}

// orig zettai 0x0019b3a8, mugen-2 0x0019ce48; cluster C07009
// Deletes the object of +0x60, releases the clump of +0x64 and lowers the effect count; returns the new count.
int32_t Game_ReleaseCountedModelEffect_C07009(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    saveFrame234(frame);
    const uint32_t block = self.addr + 0x60u;
    dropObject234(block);
    releaseClump234(block + 4u);
    const uint32_t count = load<uint32_t>(kData_Word_ModelCount_t234) - 1u;
    store<uint32_t>(kData_Word_ModelCount_t234, count);
    return static_cast<int32_t>(count);
}

// orig zettai 0x001afa38, mugen-2 0x001b14d8; cluster C07045
// Deletes the object of +0x60 and releases the clumps of +0x64 and +0x68.
void Game_ReleasePairModelEffect_C07045(gptr<void> self) { releaseTwoClumps234(self.addr); }

// orig zettai 0x001b24e0, mugen-2 0x001b3f80; cluster C07069
// The same release for the second copy of the class.
void Game_ReleasePairModelEffect_C07069(gptr<void> self) { releaseTwoClumps234(self.addr); }

// orig zettai 0x001b4ec0, mugen-2 0x001b6960; cluster C07081
// The same release for the third copy of the class.
void Game_ReleasePairModelEffect_C07081(gptr<void> self) { releaseTwoClumps234(self.addr); }

#else
// orig mugen-1 0x00195158, eigou-1 0x0019a808, eigou-2 0x00195cb8; cluster C02246
// Deletes the object of +0x60, queues the tree of the word of +0x114, lowers the count +0xa94 (eigou-1 +0xb94) of the
// record of +0x70 and releases the clump of +0x64.
void Game_ReleaseModelEffectAndTree_C02246(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    saveFrame234(frame);
    const uint32_t block = self.addr + 0x60u;
    dropObject234(block);
    Common_QueueTreeOfWord30_C00090(gptr<void>(load<uint32_t>(block + 0xb4u)));
    const uint32_t record = load<uint32_t>(block + 0x10u);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCountAt = 0xb94u;
#else
    constexpr uint32_t kCountAt = 0xa94u;
#endif
    store<uint32_t>(record + kCountAt, load<uint32_t>(record + kCountAt) - 1u);
    releaseClump234(block + 4u);
}

// orig mugen-1 0x001a6250, eigou-1 0x001ab7f0, eigou-2 0x001a6dd8; cluster C02414
// Deletes the object of +0x60; unless the kind word +0x16c of the record of +0x68 is 0xa (eigou-1 0x14), clears its word
// +0x3bc (eigou-1 +0x3ec); then releases the clump of +0x64.
void Game_ReleaseModelEffectAndRecord_C02414(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    saveFrame234(frame);
    const uint32_t block = self.addr + 0x60u;
    dropObject234(block);
    const uint32_t record = load<uint32_t>(block + 8u);
#if GA2_DISC_IS(EIGOU_1)
    if (load<uint32_t>(record + 0x16cu) != 0x14u)
        store<uint32_t>(record + 0x3ecu, 0u);
#else
    if (load<uint32_t>(record + 0x16cu) != 0xau)
        store<uint32_t>(record + 0x3bcu, 0u);
#endif
    releaseClump234(block + 4u);
}

// orig mugen-1 0x001a90a0, eigou-1 0x001ae640, eigou-2 0x001a9c28; cluster C02458
// Deletes the object of +0x60, releases the clump of +0x64 and lowers the effect count; returns the new count.
int32_t Game_ReleaseCountedModelEffect_C02458(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    saveFrame234(frame);
    const uint32_t block = self.addr + 0x60u;
    dropObject234(block);
    releaseClump234(block + 4u);
    const uint32_t count = load<uint32_t>(kData_Word_ModelCount_t234) - 1u;
    store<uint32_t>(kData_Word_ModelCount_t234, count);
    return static_cast<int32_t>(count);
}

// orig mugen-1 0x001d5480, eigou-1 0x001dcc70, eigou-2 0x001d6018; cluster C03101
// Deletes the object of +0x60, calls C01910 on the word of +0x118 when set, releases the clump of +0x64 and the heap
// block of +0x140.
uint64_t Game_ReleaseModelEffectAndBlock_C03101(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    saveFrame234(frame);
    const uint32_t block = self.addr + 0x60u;
    dropObject234(block);
    const uint32_t flagged = load<uint32_t>(block + 0xb8u);
    if (flagged != 0u)
        (void)Game_SetTwoWordsOne_C01910(gptr<void>(flagged));
    releaseClump234(block + 4u);
    return C00060(gptr<void>(load<uint32_t>(block + 0xe0u)));
}
#endif
GA2_END_DISC_NS
