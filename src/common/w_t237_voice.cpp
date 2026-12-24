// t237: helpers around the voice entry slots (start, release, flag passes) and the music switch at full volume.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t237.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    int64_t sx237v(uint32_t v) { return static_cast<int64_t>(static_cast<int32_t>(v)); }
    gptr<void> voiceManager237() { return gptr<void>(load<uint32_t>(kData_Word_VoiceManager_t237)); }

    // The angle loops: a negative value has 360 added until it is not negative, any other value has 360 subtracted while
    // it is not below 360. The compares see the whole register, the sums are 32-bit and sign-extended.
    int64_t wrapAngle237(int64_t angle)
    {
        if (angle < 0)
        {
            do
                angle = sx237v(static_cast<uint32_t>(angle) + 360u);
            while (angle < 0);
        }
        while (!(angle < 360))
            angle = sx237v(static_cast<uint32_t>(angle) - 360u);
        return angle;
    }
}

// orig zettai 0x001283c0, mugen-1 0x00128960, mugen-2 0x001287f0, eigou-1 0x00128ac0, eigou-2 0x00128960; cluster C00695
// Switches the music to entry `index` with both volumes 0x3fff (tail call to this disc's switch function; the flag moves
// from a2 to t0). Frame 0x10: ra +0, popped before the jump.
int32_t Game_SwitchBgmAtFullVolume_C00695(gptr<void> self, int64_t index, uint64_t once, float fadeOut, float fadeIn)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kRa);
    }
#if GA2_DISC_IS(ZETTAI)
    return Game_SwitchBgmEntry_C06701(self, index, 0x3fffu, 0x3fffu, once, fadeOut, fadeIn);
#else
    return Game_SwitchBgmEntry_C00696(self, index, 0x3fffu, 0x3fffu, once, fadeOut, fadeIn);
#endif
}

// orig zettai 0x0012f510, mugen-1 0x0012fd88, mugen-2 0x0012fbd0, eigou-1 0x0012fee8, eigou-2 0x0012fd88; cluster C00831
// Starts the voice entry of the slot when its clip (+0x10) is not -1, else releases it. Returns the slot's word read
// again (0 for an empty slot). Frame 0x10: s0 +0, ra +8.
int32_t Game_UpdateVoiceSlot_C00831(gptr<void> slot)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t entry = load<uint32_t>(slot.addr);
    if (entry == 0u)
        return 0;
    if (load<uint32_t>(entry + 0x10u) != 0xffffffffu)
        (void)Game_PlayVoiceEntry_C00806(voiceManager237(), slot);
    else
        (void)Game_ReleaseVoiceEntry_C00807(voiceManager237(), slot, 0u);
    return static_cast<int32_t>(load<uint32_t>(slot.addr));
}

// orig zettai 0x0012f578, mugen-1 0x0012fdf0, mugen-2 0x0012fc38, eigou-1 0x0012ff50, eigou-2 0x0012fdf0; cluster C00832
// For an entry marked paused (bit 1) sends SCREAM command 0x10 for its handle; then clears bits 1 and 2. Frame 0x10:
// s0 +0, ra +8. The leaves behind it in the cluster's range are not referenced.
void Game_ResumeVoiceSlot_C00832(gptr<void> slot)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t entry = load<uint32_t>(slot.addr);
    if (entry == 0u)
        return;
    if ((load<uint32_t>(entry) & 2u) != 0u)
        (void)Sce_ScreamCommand10_C05421(load<uint32_t>(entry + 4u));
    store<uint32_t>(entry, load<uint32_t>(entry) & 0xfffffff9u);
}

// orig zettai 0x0012ec20, mugen-1 0x0012f498, mugen-2 0x0012f2e0, eigou-1 0x0012f5f8, eigou-2 0x0012f498; cluster C00815
// A playing entry (state +8 not 0, and not 5 unless bit 8 of the flags) is sent SCREAM command 0xF and marked paused
// (bit 1); another is marked bit 2. Frame 0x10: s0 +0, ra +8.
void Game_PauseVoiceSlot_C00815(gptr<void> slot)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t entry = load<uint32_t>(slot.addr);
    if (entry == 0u)
        return;
    bool playing = false;
    if (load<uint32_t>(entry + 8u) != 0u)
        playing = load<uint32_t>(entry + 8u) != 5u || (load<uint32_t>(entry) & 0x100u) != 0u;
    uint32_t mark = 4u;
    if (playing)
    {
        (void)Sce_ScreamCommandF_C05420(load<uint32_t>(entry + 4u));
        mark = 2u;
    }
    store<uint32_t>(entry, load<uint32_t>(entry) | mark);
}

// orig zettai 0x0012eae0, mugen-1 0x0012f358, mugen-2 0x0012f1a0, eigou-1 0x0012f4b8, eigou-2 0x0012f358; cluster C00814
// Starts a sound on the voice slot: an empty slot acquires an entry first, a taken one has the words +0x10..+0x20
// written into its entry and is started. A clip of -1 releases the slot instead. The angle is wrapped into 0..359.
// Returns the slot's word, 0 when nothing could be acquired. Frame 0x40: s0..s5 +0..0x28, ra +0x30.
int32_t Game_StartVoiceSlot_C00814(gptr<void> slot, int64_t clip, uint64_t a2, int64_t angle, uint64_t t0, uint64_t t1)
{
    ::ga2::GuestFrame frame(0x40u);
    for (uint32_t i = 0; i < 6u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x30u, w114::kRa);
    angle = wrapAngle237(angle);
    const uint32_t s = slot.addr;
    if (load<uint32_t>(s) == 0u)
    {
        if (Common_PoolAcquireEntry(voiceManager237(), slot, static_cast<uint32_t>(clip), static_cast<uint32_t>(a2),
                                    static_cast<uint32_t>(angle), static_cast<uint32_t>(t0),
                                    static_cast<uint32_t>(t1)) == 0)
            return 0;
        if (load<uint32_t>(s) == 0u)
            return 0;
    }
    const uint32_t entry = load<uint32_t>(s);
    if (clip != -1)
    {
        store<uint32_t>(entry + 0x10u, static_cast<uint32_t>(clip));
        store<uint32_t>(entry + 0x14u, static_cast<uint32_t>(a2));
        store<uint32_t>(entry + 0x18u, static_cast<uint32_t>(angle));
        store<uint32_t>(entry + 0x1cu, static_cast<uint32_t>(t0));
        store<uint32_t>(entry + 0x20u, static_cast<uint32_t>(t1));
        (void)Game_PlayVoiceEntry_C00806(voiceManager237(), slot);
    }
    else
        (void)Game_ReleaseVoiceEntry_C00807(voiceManager237(), slot, 0u);
    return static_cast<int32_t>(load<uint32_t>(s));
}
GA2_END_DISC_NS
