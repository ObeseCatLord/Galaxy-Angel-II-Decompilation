#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1fb980, mugen-1 0x214f30, mugen-2 0x1fd428, eigou-1 0x2218a8, eigou-2 0x215c90; cluster C04005
// Advance the manager counter, append its base render record, dispatch the eight selected records, then clear the active ring entry.
void C04005(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);

    store<uint32_t>(self.addr + 0x10u, load<uint32_t>(self.addr + 0x10u) + 1u);
    const uint32_t aligned = Game_AlignedResourceSize_C03983(2u);
    Axl_AddListedRingNode_C04528(gptr<void>(load<uint32_t>(self.addr + 4u)), 2u, aligned);
    C03981(2u, gptr<void>(static_cast<uint32_t>(w114::reg(2u)) + 0x20u));
    constexpr uint32_t selectors[] = {5u, 11u, 10u, 6u, 7u, 8u, 9u, 4u};
    for (const uint32_t selector : selectors)
        C04037(self, selector);
    Common_ClearActiveEntry(gptr<void>(load<uint32_t>(self.addr + 4u)));
}
GA2_END_DISC_NS
#endif
