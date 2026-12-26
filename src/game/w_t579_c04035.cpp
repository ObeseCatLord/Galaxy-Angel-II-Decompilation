#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1fc958, mugen-1 0x215f08, mugen-2 0x1fe400, eigou-1 0x222880, eigou-2 0x216c68; cluster C04035
// Append the base render record, dispatch the two selected records, clear the active ring entry, then advance the manager counter.
void C04035(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);

    const uint32_t aligned = Game_AlignedResourceSize_C03983(3u);
    Axl_AddListedRingNode_C04528(gptr<void>(load<uint32_t>(self.addr + 4u)), 3u, aligned);
    C03981(3u, gptr<void>(static_cast<uint32_t>(w114::reg(2u)) + 0x20u));
    C04037(self, 5u);
    C04037(self, 4u);
    Common_ClearActiveEntry(gptr<void>(load<uint32_t>(self.addr + 4u)));
    store<uint32_t>(self.addr + 0x10u, load<uint32_t>(self.addr + 0x10u) + 1u);
}
GA2_END_DISC_NS
#endif
