#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
constexpr uint32_t kDerivedTable525[] = {0x002d5ac0u,0x002f2298u,0x002d7608u,0x003004d8u,0x002f3358u};
}

// orig zettai 0x2905b0, mugen-1 0x2acad8, mugen-2 0x2920c0, eigou-1 0x2bab20, eigou-2 0x2adb58; cluster C06509
// Install the derived camera table, run the CSLGCamera destructor, and release on bit zero.
void CHyperWeaponCamera_vfn_1(gptr<void> self, uint32_t flags)
{
    const uint32_t release = flags & 1u;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        ::ga2::store<uint32_t>(self.addr + 0xc8u, kDerivedTable525[GA2_DISC]);
        CSLGCamera_vfn_1(self, 0u);
    }
    if (release != 0u)
        (void)C00060(self);
}
GA2_END_DISC_NS
