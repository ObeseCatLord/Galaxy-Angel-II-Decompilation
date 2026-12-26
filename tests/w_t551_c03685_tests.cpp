#include "ga2gen.h"
#include "ga2/data_addr_wave_t159.h"
#include "w_t181_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x910000u,outer=0x920000u,manager=0x930000u,head=0x940000u,node=0x950000u,
    axo=0x960000u,clump=0x970000u,atoms=0x980000u,path=0x990000u;
constexpr uint32_t managerSlots[]{0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
void setKey(uint32_t atomic,uint32_t data,int32_t key) {
    put32(atomic+0x10u,data); put32(data+4u,static_cast<uint32_t>(key));
}
void seed(bool longTail) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    std::memset(mem(self),0,0x400u); std::memset(mem(outer),0,0x20u);
    std::memset(mem(manager),0,0x40u); std::memset(mem(head),0,0x40u); std::memset(mem(node),0,0x80u);
    put32(managerSlots[GA2_DISC],outer); put32(outer+4u,manager);
    put32(manager+0xcu,1u); put32(manager+8u,head);
    put32(head+4u,node); put32(head+8u,node); put32(head+0xcu,node);
    put32(node+0x58u,axo); put32(node+0x51u,9u); std::memcpy(mem(node+0x10u),"scene.axo",9u);
    put32(node,1u); put32(node+4u,head);
    std::memcpy(mem(path),"scene.axo",10u);
    put32(axo+4u,clump); put32(clump+0x18u,atoms);
    const uint32_t count=longTail?65u:4u; put32(clump+0x1cu,count);
    put32(kData_Word_AtomicStride_t159,0x30u);
    if(longTail) {
        for(uint32_t i=0;i<count;++i) setKey(atoms+0x30u*i,0x9a0000u+0x10u*i,-1);
    } else {
        setKey(atoms,0x9a0000u,7); setKey(atoms+0x30u,0x9a0010u,157);
        setKey(atoms+0x60u,0x9a0020u,158); setKey(atoms+0x90u,0x9a0030u,-1);
    }
    stubs().reset();
}
void run(bool guest,bool longTail) {
    Env e; if(!e.ok) return; seed(longTail); e.prepare();
    put32(self+0x10u,0u);
    const uint64_t result=invoke<&C03685>(e,guest,kAddr_C03685,gptr<void>(self),static_cast<uint64_t>(path));
    GA2T_CHECK(result==1u && get32(self+0x10u)==axo);
    if(longTail) {
        GA2T_CHECK(get32(self+0x314u)==0x40u);
        GA2T_CHECK(get32(self+0x214u)==atoms && get32(self+0x214u+4u*63u)==atoms+0x30u*63u);
    } else {
        GA2T_CHECK(get32(self+0x14u+4u*7u)==atoms);
        GA2T_CHECK(get32(self+0x14u+4u*(15u*8u+7u))==atoms+0x30u);
        GA2T_CHECK(get32(self+0x214u)==atoms+0x60u && get32(self+0x218u)==atoms+0x90u);
        GA2T_CHECK(get32(self+0x314u)==2u);
    }
    GA2T_CHECK(::t115test::get(e.ctx,29u)==kStack);
    GA2T_CHECK(!guest || e.preserved());
}
}
int runW551C03685() { const int before=::ga2test::counters().failures; for(bool guest:{false,true}) { run(guest,false); run(guest,true); } return ::ga2test::counters().failures-before; }
GA2T_REGISTER(runW551C03685);
}
GA2_END_DISC_NS
