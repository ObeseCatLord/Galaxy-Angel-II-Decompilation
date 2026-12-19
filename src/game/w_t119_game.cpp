// t119, game: C03962 (flag bit 1 set or cleared, then two refreshes), C01470 (release the object at +0x160 through the owner at
// the global pointer) and C02218 (a state-gated probe of the sub-object at +0x6B0 / +0x790; not on zettai and mugen-2).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t119.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x001f8670, mugen-1 0x00211c28, mugen-2 0x001fa118, eigou-1 0x0021e2c0, eigou-2 0x00212988; cluster C03962
// Descriptive name: sets (on != 0, the whole register) or clears bit 1 of the flag word at +4, then runs Game_SetRaNodeAndInterfaceFlags_C03941
// and Game_UpdateCgDisplayFromFlags_C03936 on the object (the sibling of C03964, which toggles bit 3). The original's
// frame is 0x10 bytes (s0 at 0, ra at 8).
void Game_SetFlag2AndRefresh_C03962(gptr<void> self, uint64_t on)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    const uint32_t flags = field<uint32_t>(self, 4u);
    field<uint32_t>(self, 4u) = (on != 0u) ? (flags | 2u) : (flags & 0xfffffffdu);
    Game_SetRaNodeAndInterfaceFlags_C03941(self);
    Game_UpdateCgDisplayFromFlags_C03936(self);
}

// orig zettai 0x00156618, mugen-1 0x0015c2a8, mugen-2 0x001580b0, eigou-1 0x0015e310, eigou-2 0x0015ccd8; cluster C01470
// Descriptive name: when the word at +0x160 is not zero, Common_RemoveWordAndRelease_C00426 is called with the object
// (the word at +4 of the structure the global pointer kData_Ptr_2b6640_t119 names) and that word (sign-extended) as the
// second argument, and the word is then cleared. The original's frame is 0x10 bytes (s0 at 0, ra at 8).
void Game_ReleaseWord160_C01470(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    const int32_t word = field<int32_t>(self, 0x160u);
    if (word == 0)
        return;
    const uint32_t owner = at<uint32_t>(at<uint32_t>(kData_Ptr_2b6640_t119) + 4u);
    Common_RemoveWordAndRelease_C00426(gptr<void>(owner), static_cast<uint64_t>(static_cast<int64_t>(word)));
    field<uint32_t>(self, 0x160u) = 0u;
}

// orig mugen-1 0x00192820, eigou-1 0x00197ea8, eigou-2 0x00193380; cluster C02218 (not on zettai, mugen-2)
// Descriptive name: when the state word at +0x16C equals 10 (0x14 on eigou-1) the result is Game_ProbeNearestHit_C02335 on
// the sub-object at self + 0x6B0 (+0x790 on eigou-1; the whole register plus the offset) with the probe argument (a1) passed
// through untouched; any other state gives 0. The original's frame is 0x10 bytes (ra at 0).
uint32_t Game_ProbeIfState_C02218(uint64_t self, gptr<void> probe)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
#if GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kState = 0x14;
    constexpr uint64_t kSub = 0x790u;
#else
    constexpr int32_t kState = 10;
    constexpr uint64_t kSub = 0x6B0u;
#endif
    if (at<int32_t>(static_cast<uint32_t>(self) + 0x16Cu) != kState)
        return 0u;
    return Game_ProbeNearestHit_C02335(self + kSub, probe);
}
GA2_END_DISC_NS
