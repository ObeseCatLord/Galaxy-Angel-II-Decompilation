// t238: the releases of the model effect classes (list entry and object at +0x60, then clumps) and one effect model update.
// Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "game/w_t233_vcall.h"
#include "ga2/data_addr_wave_t238.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kClumps238 = 0x5c0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kClumps238 = 0x734u;
#else
    constexpr uint32_t kClumps238 = 0x670u;
#endif

    // Frame 0x10: s0 +0, ra +8.
    void saveFrame238(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kRa);
    }

    // The word at `block` leaves the list of the model system's +4 word, and the object it names is deleted through its
    // vtable (+0x1c, slot +8) with flags 3; a2 keeps the object.
    void dropObject238(uint32_t block)
    {
        const uint32_t key = at<uint32_t>(block);
        Common_RemoveWordFromList28_C00429(gptr<void>(at<uint32_t>(at<uint32_t>(kData_Ptr_ModelSystem_t238) + 4u)), key);
        const uint32_t object = at<uint32_t>(block);
        if (object != 0u)
            t233::destroy3(object, 0x1cu);
    }

    // Releases the parts of the clump word at `word` from the game's clump list (the game pointer is read here).
    void releaseClump238(uint32_t word)
    {
        const uint32_t clump = at<uint32_t>(word);
        Common_ReleaseClumpParts_C00646(gptr<void>(at<uint32_t>(kData_Ptr_Game_t238) + kClumps238), gptr<void>(clump));
    }
}

// orig zettai 0x001c29e8, mugen-1 0x001c6fd0, mugen-2 0x001c4488, eigou-1 0x001ce5e8, eigou-2 0x001c7b68; cluster C03008
// Deletes the object of +0x60, releases the clump of +0x64, then C01910 on the word of +0x9c, whose result is returned.
int32_t Game_ReleaseShotModel_C03008(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    saveFrame238(frame);
    const uint32_t block = self.addr + 0x60u;
    dropObject238(block);
    releaseClump238(block + 4u);
    return Game_SetTwoWordsOne_C01910(gptr<void>(at<uint32_t>(block + 0x3cu)));
}

// orig zettai 0x001c46d0, mugen-1 0x001c8db0, mugen-2 0x001c6170, eigou-1 0x001d03e8, eigou-2 0x001c9948; cluster C03021
// Deletes the object of +0x60, calls C01910 on the word of +0xe8, then releases the clump of +0x64.
void Game_ReleaseShotModel_C03021(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    saveFrame238(frame);
    const uint32_t block = self.addr + 0x60u;
    dropObject238(block);
    (void)Game_SetTwoWordsOne_C01910(gptr<void>(at<uint32_t>(block + 0x88u)));
    releaseClump238(block + 4u);
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x001d7968, eigou-1 0x001df238, eigou-2 0x001d8500; cluster C03125
// Deletes the object of +0x60, calls C01910 on the word of +0xb0, releases the clump of +0x64 and the heap block of +0xbc; v0 is
// C00060's result.
uint64_t Game_ReleaseModelEffectAndBlock_C03125(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    saveFrame238(frame);
    const uint32_t block = self.addr + 0x60u;
    dropObject238(block);
    (void)Game_SetTwoWordsOne_C01910(gptr<void>(at<uint32_t>(block + 0x50u)));
    const uint32_t pool = at<uint32_t>(kData_Ptr_Game_t238) + kClumps238;
    const uint32_t clump = at<uint32_t>(block + 4u);
    Common_ReleaseClumpParts_C00646(gptr<void>(pool), gptr<void>(clump));
    // With a null payload C00024 leaves v0 untouched. C00646 either kept the LUI
    // of the game pointer or tail-called C04826, which left the new free count.
    const uint32_t payload = at<uint32_t>(block + 0x5cu);
    if (payload == 0u)
    {
        const uint32_t prior = clump ? at<uint32_t>(pool + 0xcu) : ((kData_Ptr_Game_t238 + 0x8000u) & 0xffff0000u);
        (void)C00060(gptr<void>(payload));
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(prior)));
    }
    return C00060(gptr<void>(payload));
}

// orig mugen-1 0x001a9420, eigou-1 0x001ae9c0, eigou-2 0x001a9fa8; cluster C02461
// While the game word +0xbac (eigou-1 +0xd98) is 0, advances the model of +0x64 by dt and its frames; when the bit 0 of word 0 of
// the model's +4 object is clear, queues the tree of self (tail call). Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Game_UpdateEffectModel_C02461(gptr<void> self, float dt)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kPaused = 0xd98u;
#else
    constexpr uint32_t kPaused = 0xbacu;
#endif
    bool finished;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t block = self.addr + 0x60u;
        if (at<uint32_t>(at<uint32_t>(kData_Ptr_Game_t238) + kPaused) == 0u)
        {
            EffectModelAnimUpdate(gptr<void>(at<uint32_t>(block + 4u)), dt);
            Common_UpdateObjectFrames(gptr<void>(at<uint32_t>(block + 4u)));
        }
        const uint32_t model = at<uint32_t>(block + 4u);
        finished = Axl_GetBit0OfWord0(gptr<void>(at<uint32_t>(model + 4u))) == 0u;
    }
    if (finished)
        Common_QueueTreeOfWord30_C00090(self);
}
#else
// orig zettai 0x001b7778, mugen-2 0x001b9218; cluster C07099
// Deletes the object of +0x60 and, when the word +0x74 is 1, releases the clump of +0x64.
void Game_ReleaseCounterModel_C07099(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    saveFrame238(frame);
    const uint32_t block = self.addr + 0x60u;
    dropObject238(block);
    if (at<uint32_t>(block + 0x14u) == 1u)
        releaseClump238(block + 4u);
}

// orig zettai 0x001b8b20, mugen-2 0x001ba5c0; cluster C07105
// Deletes the object of +0x60, calls C01910 on the word of +0x134 when it is set, then releases the clump of +0x64.
void Game_ReleaseModelEffect_C07105(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    saveFrame238(frame);
    const uint32_t block = self.addr + 0x60u;
    dropObject238(block);
    const uint32_t flagged = at<uint32_t>(block + 0xd4u);
    if (flagged != 0u)
        (void)Game_SetTwoWordsOne_C01910(gptr<void>(flagged));
    releaseClump238(block + 4u);
}
#endif
GA2_END_DISC_NS
