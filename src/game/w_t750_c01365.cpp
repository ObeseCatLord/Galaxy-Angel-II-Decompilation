#include "ga2gen.h"
#include <cstdint>
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1576a8, eigou-1 0x159658, eigou-2 0x158518; cluster C01365
// Store the supplied owner, clear the scene flag, then tail-transfer to C01340.
void C01365(gptr<void> self, uint32_t owner, uint32_t mode)
{
    constexpr uint32_t reset[]={0xce8u,0xe24u,0xce8u,0x1090u,0xe28u};
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame,0u,31u);
        store<uint32_t>(self.addr, owner);
        store<uint32_t>(self.addr + reset[GA2_DISC], 0u);
    }
    C01340(self, mode);
}
#endif

GA2_END_DISC_NS
