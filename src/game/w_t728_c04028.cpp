#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
// orig zettai 0x1fc5f0, mugen-1 0x215ba0, mugen-2 0x1fe098, eigou-1 0x222518, eigou-2 0x216900; cluster C04028
// Dispatch the event, then recursively visit its children when flag 2 is set.
void C04028(uint64_t owner, gptr<void> node, uint64_t skip, int64_t immediate)
{
    ::ga2::GuestFrame frame(0x30u);
    for(unsigned i=0;i<5u;++i)w114::save(frame,8u*i,16u+i);
    w114::save(frame,0x28u,w114::kRa);
    const uint16_t type=load<uint16_t>(node.addr+10u);
    switch(type){
    case 1u: C04033(owner,node,skip,immediate); break;
    case 2u: C04034(owner,node,skip,immediate); break;
    case 3u: C04036(owner,node,skip,immediate); break;
    default: C04038(owner,type,node,skip,immediate); break;
    }
    if(Game_HasFlag2At8_C04537(node)){
        const uint32_t head=node.addr+16u;
        for(uint32_t child=load<uint32_t>(head);child!=head;child=load<uint32_t>(child))
            C04028(owner,gptr<void>(child),skip,immediate);
    }
}
GA2_END_DISC_NS
