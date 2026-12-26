#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_n6_b.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace { constexpr uint32_t kArrayBase[]{0x9b0u,0xaa0u,0x9b0u,0xba0u,0xaa0u}; }
// orig zettai 0x179f50, mugen-1 0x184c48, mugen-2 0x17b9f0, eigou-1 0x188b68, eigou-2 0x185768; cluster C02064
// Load the resource, allocate and construct its claw object with the original arguments, then store it in the indexed slot.
void C02064(gptr<void> self, gptr<const char> path, uint32_t a2, uint32_t index)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x00u,w114::kS0); w114::save(frame,0x08u,w114::kS1); w114::save(frame,0x10u,w114::kS2);
    w114::save(frame,0x18u,w114::kS3); w114::save(frame,0x20u,w114::kS4); w114::save(frame,0x28u,w114::kS5); w114::save(frame,0x30u,w114::kRa);
    const uint32_t holder=load<uint32_t>(kData_ObjPtr_2b6640);
    const gptr<void> resource=C00419(gptr<void>(load<uint32_t>(holder+4u)),path,0u);
    const gptr<void> object=C00059(0x100u);
    Game_ConstructKungFuClaw_C03048(object,self.addr,a2,resource,index);
    store<uint32_t>(self.addr+kArrayBase[GA2_DISC]+index*4u,object.addr);
}
GA2_END_DISC_NS
