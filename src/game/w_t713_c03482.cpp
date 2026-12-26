#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1d8bc8, mugen-1 0x1f1268, mugen-2 0x1da670, eigou-1 0x1fb5a0, eigou-2 0x1f1e48; cluster C03482
// Construct a group 22 task, install the derived tables and initialize both resource vectors.
void C03482(gptr<void> self, gptr<void> manager)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x28u,w114::kS1);
    w114::save(frame,0x20u,w114::kS0);
    w114::save(frame,0x30u,w114::kRa);
    Common_ConstructTaskBase_C00086(self,22u,0u);
    constexpr uint32_t tables[]={0x2d5db0u,0x2f25c8u,0x2d78f8u,0x300808u,0x2f3688u};
    const uint32_t v=tables[GA2_DISC],s=self.addr;
    store<uint32_t>(s+0x24u,v+0x40u);
    store<uint32_t>(s+8u,v);
    store<uint32_t>(s+0x2cu,v+0x28u);
    store<uint32_t>(s+0x48u,manager.addr);
    for(uint32_t off:{0x198u,0x1a8u,0x190u,0x194u,0x1a0u,0x1a4u})
        store<uint32_t>(s+off,0u);
    C03484(self);
}
GA2_END_DISC_NS
