// t241: removes the interrupt handlers C04579 (w_t175_intr.cpp) installs. The name is descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t175.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx241i(int32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(v)); }
}

// orig zettai 0x00224310, mugen-1 0x0023dd68, mugen-2 0x00225dc0, eigou-1 0x0024aa68, eigou-2 0x0023edd8; cluster C04578
// Removes the DMA channel 1 handler (id at +0x80 of the state, -1 afterwards) and the GS interrupt handler (id at +0x84;
// GS IMR bit 9 is set first; -1 afterwards), each only when its id is not negative. Frame 0x10: s0 +0, ra +8.
void Common_RemoveDmacAndGsHandlers_C04578()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t state = kData_Obj_VideoIntrState_t175;
    const int32_t dmac = load<int32_t>(state + 0x80u);
    if (dmac >= 0)
    {
        (void)RemoveDmacHandler(1u, sx241i(dmac));
        store<int32_t>(state + 0x80u, -1);
    }
    if (load<int32_t>(state + 0x84u) >= 0)
    {
        const uint64_t imr = Sce_GetGsImr_C05127();
        (void)Sce_SwapGsImr_C05126(imr | 0x200ull);
        (void)RemoveIntcHandler(0u, sx241i(load<int32_t>(state + 0x84u)));
        store<int32_t>(state + 0x84u, -1);
    }
}
GA2_END_DISC_NS
