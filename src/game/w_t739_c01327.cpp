// C01327: primary entry tail-transfers to C01316; the adjacent +0x18 entry
// releases scene-owned nodes through C01317 and conditionally tail-calls C00060.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x14f800, mugen-1 0x153148, mugen-2 0x150068,
// eigou-1 0x154ca0, eigou-2 0x153d60; C01316 tail transfer.
void C01327(gptr<void> self)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame,0u,w114::kRa);
    }
    C01316(self);
}

namespace
{
uint64_t C01327DeleteEntry(gptr<void> self, uint64_t flags)
{
    const uint32_t deleteFlag = static_cast<uint32_t>(flags) & 1u;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);

        C01317(self);
    }
    if (deleteFlag != 0u)
        return C00060(self);
    return 0u;
}
}

// Kept externally addressable for the t115 guest-entry fixture at entry+0x18.
uint64_t C01327Delete(gptr<void> self, uint64_t flags)
{
    return C01327DeleteEntry(self, flags);
}
GA2_END_DISC_NS
