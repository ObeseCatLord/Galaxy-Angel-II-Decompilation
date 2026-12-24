// Wave t264: entries and adapters.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/guest.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x212970, mugen-1 0x22c1a0, mugen-2 0x214420, eigou-1 0x238ea0, eigou-2 0x22d210; cluster C04301
int32_t Game_FlushSoundEntry_C04301(uint64_t mode)
{
    { ::ga2::GuestFrame frame(0x10u); w114::save(frame, 0u, w114::kRa); }
    return Game_SoundFlushIOPCommand_C04241(mode);
}

// orig zettai 0x2983c0, mugen-1 0x2b4878, mugen-2 0x299ed0, eigou-1 0x2c28e8, eigou-2 0x2b58f8; cluster C06655
uint32_t Common_StringSlotsDifferent_C06655(uint64_t slotA, uint64_t slotB)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return Common_StringSlotsEqual_C05571(slotA, slotB) ^ 1u;
}

GA2_END_DISC_NS
