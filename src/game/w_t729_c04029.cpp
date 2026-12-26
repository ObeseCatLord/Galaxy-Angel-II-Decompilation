#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1fc700, mugen-1 0x215cb0, mugen-2 0x1fe1a8, eigou-1 0x222628, eigou-2 0x216a10; cluster C04029
// Restore the indexed event and its linked children with resource requests suppressed.
void C04029(gptr<void> self, int64_t index, int64_t immediate)
{
    ::ga2::GuestFrame frame(0x30u);
    for(unsigned i=0;i<4u;++i)w114::save(frame,8u*i,16u+i);
    w114::save(frame,0x20u,w114::kRa);
    if(index<0)return;
    const auto node=Common_ListNodeAt(gptr<void>(load<uint32_t>(self.addr+4u)),static_cast<uint32_t>(index));
    if(node){
        const uint16_t type=load<uint16_t>(node.addr+10u);
        switch(type){
        case 1u: C04033(self.addr,node,1u,immediate); break;
        case 2u: C04034(self.addr,node,1u,immediate); break;
        case 3u: C04036(self.addr,node,1u,immediate); break;
        default: C04038(self.addr,type,node,1u,immediate); break;
        }
        if(Game_HasFlag2At8_C04537(node)){
            const uint32_t head=node.addr+16u;
            for(uint32_t child=load<uint32_t>(head);child!=head;child=load<uint32_t>(child))
                C04028(self.addr,gptr<void>(child),1u,immediate);
        }
        if(!Game_GetWord_C04031(self))store<uint32_t>(self.addr+12u,1u);
    }
}
GA2_END_DISC_NS
