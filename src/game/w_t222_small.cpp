// t222: the state query of the flagged sound manager (C03845).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t222.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

// orig zettai 0x001ef7d0, mugen-1 0x00208900, mugen-2 0x001f1288, eigou-1 0x00214f28, eigou-2 0x00209660; cluster C03845
// Only the fourth argument is read: non-zero gives 4. Otherwise, for the manager in the global word: 0 while bit 2 of its
// flag word is clear, 1 while bit 3 is clear, and else it stops the flagged sound and returns 0. Frame 0x10: s0 +0, ra +8.
uint32_t Game_C03845(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, uint64_t unk_a3)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    if (unk_a3 != 0u)
        return 4u;
    const uint32_t word = kData_Ptr_FlaggedSound_t222;
#if GA2_DISC_IS(ZETTAI)
    if (Common_GetBit2OfWord7878(gptr<void>(load<uint32_t>(word))) == 0u)
        return 0u;
    if (Common_GetBit3OfWord7878(gptr<void>(load<uint32_t>(word))) == 0u)
        return 1u;
    (void)Common_StopFlaggedSound_C06705(gptr<void>(load<uint32_t>(word)));
#else
    if (Common_C00699(gptr<void>(load<uint32_t>(word))) == 0u)
        return 0u;
    if (Common_C00698(gptr<void>(load<uint32_t>(word))) == 0u)
        return 1u;
    (void)Common_StopFlaggedSound_C00700(gptr<void>(load<uint32_t>(word)));
#endif
    return 0u;
}
GA2_END_DISC_NS
