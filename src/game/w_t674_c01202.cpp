#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
using ::ga2::gptr;
using ::ga2::store;

// orig eigou-1 0x14b4a8; cluster C01202
// Initialize the Omake sound test fields and tail-dispatch its indexed-data initializer.
void C01202(gptr<void> self, uint32_t first, uint32_t second, gptr<::ga2::types::CIdxRead> reader)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame,0u,w114::kRa);
        store<uint32_t>(self.addr,first);
        store<uint32_t>(self.addr+4u,second);
        store<uint32_t>(self.addr+8u,0u);
        store<uint32_t>(self.addr+0x0cu,0u);
        store<uint32_t>(self.addr+0x10u,0x2fedb0u);
        store<uint32_t>(self.addr+0x5cu,1u);
    }
    C01131(self,reader);
}
#endif
GA2_END_DISC_NS
