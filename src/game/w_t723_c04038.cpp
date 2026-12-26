#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
// orig zettai 0x1fcb78, mugen-1 0x216128, mugen-2 0x1fe620, eigou-1 0x222aa0, eigou-2 0x216e88; cluster C04038
// Copy the eleven event mappings to the stack and dispatch the first matching selector.
void C04038(uint64_t, int64_t key, gptr<void> record, uint64_t skip, int64_t immediate)
{
    constexpr uint32_t tables[]={0x2e5f88u,0x303718u,0x2e7c28u,0x311f58u,0x304b98u};
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame,0x60u,w114::kRa);
    const uint32_t sp=frame.addr();
    for(uint32_t i=0;i<88u;i+=8u)
        ::ga2::store<uint64_t>(sp+i,::ga2::load<uint64_t>(tables[GA2_DISC]+i));
    uint32_t selector=14u;
    for(uint32_t i=0;i<88u;i+=8u){
        if(::ga2::load<int32_t>(sp+i)==key){
            selector=::ga2::load<uint32_t>(sp+i+4u);
            break;
        }
    }
    C03982(selector,gptr<void>(record.addr+16u),skip,immediate);
}
GA2_END_DISC_NS
