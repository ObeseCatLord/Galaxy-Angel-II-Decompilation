#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1fb768, mugen-1 0x214d18, mugen-2 0x1fd210, eigou-1 0x221690, eigou-2 0x215a78; cluster C04003
// Restore the first event and its linked children with resource requests suppressed.
void C04003(gptr<void> self, int64_t immediate)
{
    ::ga2::GuestFrame frame(0x30u);
    for(unsigned i=0;i<4u;++i)w114::save(frame,8u*i,16u+i);
    w114::save(frame,0x20u,w114::kRa);
    const auto node=Common_ListNodeAt(gptr<void>(load<uint32_t>(self.addr+4u)),0u);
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
    store<uint32_t>(self.addr+12u,0u);
}
GA2_END_DISC_NS
