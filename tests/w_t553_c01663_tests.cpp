#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr;
constexpr uint32_t self=0x910000u,outer=0x920000u,manager=0x930000u,headA=0x940000u,nodeA=0x941000u,
    headM=0x942000u,nodeM=0x943000u,axo=0x950000u,model=0x960000u,clump=0x970000u,
    framework=0x980000u,anim1=0x990000u,anim2=0x9a0000u,motion=0x9b0000u;
constexpr uint32_t managerSlots[]{0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
constexpr uint32_t fwSlots[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t resourceLists[]{0x590u,0x640u,0x590u,0x704u,0x640u};
constexpr uint32_t animationLists[]{0x5b0u,0x660u,0x5b0u,0x724u,0x660u};
constexpr uint32_t motionLists[]{0x5a0u,0x650u,0x5a0u,0x714u,0x650u};
void str(uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1u); }
void entry(uint32_t root,uint32_t head,uint32_t node,uint32_t value,const char *key) {
    put32(root+8u,head); put32(root+0xcu,1u); put32(head+4u,node); put32(head+8u,node); put32(head+0xcu,node);
    put32(node,1u); put32(node+4u,head); put32(node+0x58u,value);
    const uint32_t len=static_cast<uint32_t>(std::strlen(key)); std::memcpy(mem(node+0x10u),key,len); *mem(node+0x51u)=static_cast<uint8_t>(len);
}
void list(uint32_t base,uint32_t cell,uint32_t capacity) { put32(base+8u,cell); put32(base+0xcu,cell+capacity*4u); }
void setup(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); std::memset(mem(self),0,0x800u); std::memset(mem(manager),0,0x40u);
    put32(managerSlots[GA2_DISC],outer); put32(outer+4u,manager);
    str(0x9c0000u,"anim.axo"); str(0x9c0100u,"motion.mdl");
    entry(manager,headA,nodeA,axo,"anim.axo"); entry(manager+0x14u,headM,nodeM,model,"motion.mdl");
    put32(axo+4u,clump); put32(clump+8u,0u); put32(clump+0x14u,0u);
    put32(model,motion); put32(motion+0x10u,0x5f544d41u); put32(motion+0x14u,1u);
    put32(fwSlots[GA2_DISC],framework); put32(framework+0x2cu,0x9d0000u);
    put32(framework+0x30u,stubAddress(0));
    list(self+resourceLists[GA2_DISC],0x9e0000u,2u);
    list(self+animationLists[GA2_DISC],0x9e0100u,2u);
    list(self+motionLists[GA2_DISC],0x9e0200u,2u);
    for(uint32_t p:{0x9e0004u,0x9e0104u,0x9e0204u}) put32(p,0xfeedfaceu);
    stubs().reset(); stubs().results[0]={anim1,anim2};
}
void run(bool guest) {
    Env e; if(!e.ok) return; setup(e);
    invoke<&C01663>(e,guest,kAddr_C01663,gptr<void>(self),0x9c0000u,0x9c0100u);
    GA2T_CHECK(get32(0x9e0000u)==axo && get32(0x9e0100u)==anim1);
    GA2T_CHECK(get32(0x9e0200u)==model && get32(anim1+0x1cu)==motion);
    invoke<&C01663>(e,guest,kAddr_C01663,gptr<void>(self),0x9c0000u,0u);
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(0x9e0004u)==0u && get32(0x9e0104u)==0u);
    GA2T_CHECK(get32(0x9e0204u)==0u && get32(self+motionLists[GA2_DISC]+8u)==0x9e0208u);
#else
    GA2T_CHECK(get32(0x9e0004u)==axo && get32(0x9e0104u)==anim2);
    GA2T_CHECK(get32(0x9e0204u)==0xfeedfaceu && get32(self+motionLists[GA2_DISC]+8u)==0x9e0204u);
#endif
    GA2T_CHECK(get32(self+resourceLists[GA2_DISC]+8u)==0x9e0008u);
    GA2T_CHECK(get32(self+animationLists[GA2_DISC]+8u)==0x9e0108u);
    GA2T_CHECK(::t115test::get(e.ctx,29u)==kStack && (!guest || e.preserved()));
}
}
int runW553C01663(){const int before=::ga2test::counters().failures;for(bool guest:{false,true})run(guest);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW553C01663);
}
GA2_END_DISC_NS
