#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
constexpr uint32_t kDerivedTable522[] = {0x002d59b8u,0x002f2190u,0x002d7500u,0x003003d0u,0x002f3250u};
}

// orig zettai 0x2902a8, mugen-1 0x2ac7e0, mugen-2 0x291db8, eigou-1 0x2ba828, eigou-2 0x2ad860; cluster C06499
// Install the derived camera table, run the CSLGCamera destructor, and release on bit zero.
void CRearViewCamera_vfn_1(gptr<void> self, uint32_t flags)
{
    const uint32_t release = flags & 1u;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        ::ga2::store<uint32_t>(self.addr + 0xc8u, kDerivedTable522[GA2_DISC]);
        CSLGCamera_vfn_1(self, 0u);
    }
    if (release != 0u)
        (void)C00060(self);
}
GA2_END_DISC_NS
