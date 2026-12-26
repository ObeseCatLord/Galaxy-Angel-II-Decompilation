#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace { constexpr uint32_t kOwnerSlot609[5]={0x002b6640u,0x002d2b40u,0x002b8140u,0x002e0bc0u,0x002d3bc0u}; }
// orig zettai 0x188398, mugen-1 0x195888, mugen-2 0x189e38, eigou-1 0x19af38, eigou-2 0x1963e8; cluster C02257
// Clear the model slots, load each input path in reverse order, initialize every returned model, and clear the trailing word.
void C02257(gptr<void> self, gptr<gptr<const char>> paths, int32_t count)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x00u,w114::kS0); w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2); w114::save(frame,0x18u,w114::kS3);
    w114::save(frame,0x20u,w114::kS4); w114::save(frame,0x28u,w114::kS5); w114::save(frame,0x30u,w114::kRa);
    for(uint32_t i=0;i<9u;++i) store<uint32_t>(self.addr+0x80u-i*4u,0u);
    int32_t i=static_cast<int32_t>(static_cast<uint32_t>(count)-1u);
    while(i>=0)
    {
        const uint32_t holder=load<uint32_t>(kOwnerSlot609[GA2_DISC]);
        const uint32_t owner=load<uint32_t>(holder+4u);
        const uint32_t path=load<uint32_t>(paths.addr+static_cast<uint32_t>(i)*4u);
        const gptr<void> model=C00419(gptr<void>(owner),gptr<const char>(path),1u);
        store<uint32_t>(self.addr+0x60u+static_cast<uint32_t>(i)*4u,model.addr);
        store<uint32_t>(model.addr+0x7cu,0u); store<uint32_t>(model.addr+0x18u,1u);
        store<uint32_t>(model.addr+0x64u,0u); store<uint32_t>(model.addr+0x68u,0u);
        store<uint32_t>(model.addr+0x70u,0u); store<uint32_t>(model.addr+0x74u,0u); store<uint32_t>(model.addr+0x78u,0u);
        store<uint32_t>(model.addr+0xe0u,0u); store<uint32_t>(model.addr+0xe4u,0u); store<uint32_t>(model.addr+0xe8u,1u);
        store<uint32_t>(model.addr+0x14u,0u);
        --i;
    }
    store<uint32_t>(self.addr+0x84u,0u);
}
GA2_END_DISC_NS
