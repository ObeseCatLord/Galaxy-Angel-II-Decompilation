#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
constexpr uint32_t kDerivedTable526[] = {0x002d5b30u,0x002f2308u,0x002d7678u,0x00300548u,0x002f33c8u};
}

// orig zettai 0x2906f0, mugen-1 0x2acc18, mugen-2 0x292200, eigou-1 0x2bac60, eigou-2 0x2adc98; cluster C06514
// Install the derived camera table, run the CSLGCamera destructor, and release on bit zero.
void CDemoViewCamera_vfn_1(gptr<void> self, uint32_t flags)
{
    const uint32_t release = flags & 1u;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        ::ga2::store<uint32_t>(self.addr + 0xc8u, kDerivedTable526[GA2_DISC]);
        CSLGCamera_vfn_1(self, 0u);
    }
    if (release != 0u)
        (void)C00060(self);
}
GA2_END_DISC_NS
