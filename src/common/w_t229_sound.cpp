// t229: the sound slot allocator and three sound commands (the command buffer of t185/t194).
#include "ga2gen.h"

#include "common/w_t194_sound.h"
#include "ga2/data_addr_wave_t229.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using namespace w194snd;

// orig zettai 0x00212eb8, mugen-1 0x0022c6e8, mugen-2 0x00214968, eigou-1 0x002393e8, eigou-2 0x0022d758; cluster C04308
// Takes the first free slot (state byte 0) of first..last whose bit is set in the two mask words (slots 0..23, 24..47),
// marks it 3 and returns it. -2: first is not below 0x30; -3: last below first or not below 0x30; -1: none.
// Both arguments are tested as whole registers. Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_SoundAllocSlot_C04308(int64_t first, int64_t last)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    if (static_cast<uint64_t>(first) >= 0x30u)
        return -2;
    if (last < first)
        return -3;
    if (!(last < 0x30))
        return -3;
    (void)C04410();
    for (int32_t slot = static_cast<int32_t>(first); !(last < slot); ++slot)
    {
        const uint32_t state = kData_Tab_SndSlotState_t229 + static_cast<uint32_t>(slot);
        if (::ga2::load<uint8_t>(state) != 0u)
            continue;
        const bool low = slot < 0x18;
        const uint32_t mask = ::ga2::load<uint32_t>(kData_Word_SndSlotMask_t229 + (low ? 0u : 4u));
        if (((mask >> (low ? slot : slot - 0x18)) & 1u) == 0u)
            continue;
        ::ga2::store<uint8_t>(state, 3u);
        (void)release();
        return slot;
    }
    (void)release();
    return -1;
}

// orig zettai 0x00214278, mugen-1 0x0022daa8, mugen-2 0x00215d28, eigou-1 0x0023a7a8, eigou-2 0x0022eb18; cluster C04340
// Command 0x3f with one halfword, for voices below 0x30 (whole register, unsigned); returns 0, else -1.
// Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_SoundCommand3F_C04340(uint64_t voice)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    if (voice >= 0x30u)
        return -1;
    (void)C04410();
    start(0x3fu);
    add(static_cast<uint32_t>(voice));
    (void)Game_SoundEndCommand_C04224();
    (void)release();
    return 0;
}

// orig zettai 0x002155c0, mugen-1 0x0022edf0, mugen-2 0x00217070, eigou-1 0x0023baf0, eigou-2 0x0022fe60; cluster C04364
// Command 0x28 with one word (two halfwords). Returns C04409's result (tail jump). Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_SoundCommand28_C04364(uint32_t value)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        (void)C04410();
        start(0x28u);
        add32(value);
        (void)Game_SoundEndCommand_C04224();
    }
    return release();
}

// orig zettai 0x00215df0, mugen-1 0x0022f620, mugen-2 0x002178a0, eigou-1 0x0023c320, eigou-2 0x00230690; cluster C04377
// Command 0x55 with one halfword. Returns C04409's result (tail jump). Frame 0x20: s0 +0, s1 +8, ra +0x10.
// The cluster's last 0x20 bytes are an unreferenced slot-free test, not part of this function.
int32_t Game_SoundCommand55_C04377(uint32_t value)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        (void)C04410();
        start(0x55u);
        add(value);
        (void)Game_SoundEndCommand_C04224();
    }
    return release();
}

GA2_END_DISC_NS
