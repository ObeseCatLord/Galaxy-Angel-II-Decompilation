#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;
// orig zettai 0x147720, mugen-1 0x14a498, mugen-2 0x147fc8, eigou-1 0x14b7c8, eigou-2 0x14b060; cluster C01213
// Initialize the display header, then tail-call the indexed row loader with the original stack.
void C01213(gptr<void> self, uint32_t owner, gptr<void> manager, gptr<::ga2::types::CIdxRead> reader)
{
    constexpr uint32_t tables[]={0x2d4618u,0x2f0c68u,0x2d6118u,0x2fed68u,0x2f1d28u};
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame,0u,w114::kRa);
        store<uint32_t>(self.addr,owner);
        store<uint32_t>(self.addr+16u,tables[GA2_DISC]);
        store<uint32_t>(self.addr+4u,manager.addr);
        store<uint32_t>(self.addr+8u,0u);
        store<uint32_t>(self.addr+12u,0u);
    }
    C01139(self,reader);
}
GA2_END_DISC_NS
