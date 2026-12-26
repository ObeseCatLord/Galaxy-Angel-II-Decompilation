#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x19f130, mugen-1 0x1ace90, mugen-2 0x1a0bd0, eigou-1 0x1b2910, eigou-2 0x1ada18; cluster C02529
// Looks up the signed key in the owner's map; the header maps to texture zero, otherwise the found node's +0x14 word is forwarded.
gptr<void> C02529(gptr<void> owner,uint64_t displayOwner,uint32_t lookupKey,uint64_t arg,uint64_t key)
{
    ::ga2::GuestFrame frame(0xa0u);
    w114::save(frame,0x70u,w114::kS0); w114::save(frame,0x78u,w114::kS1);
    w114::save(frame,0x80u,w114::kS2); w114::save(frame,0x88u,w114::kS3);
    w114::save(frame,0x90u,w114::kS4); w114::save(frame,0x98u,w114::kRa);
    const uint32_t tree=owner.addr+0x160u;
    store<uint32_t>(frame.addr(),lookupKey);
    (void)Game_IntMapFindNode_C06483(frame.addr()+0x50u,gptr<void>(tree),gptr<const int32_t>(frame.addr()));
    const uint32_t node=load<uint32_t>(frame.addr()+0x50u);
    const uint32_t header=load<uint32_t>(tree+4u);
    uint32_t texture=0u;
    if(node!=header) texture=load<uint32_t>(node+0x14u);
    return C02530(owner,displayOwner,texture,static_cast<uint32_t>(arg),key);
}
GA2_END_DISC_NS
