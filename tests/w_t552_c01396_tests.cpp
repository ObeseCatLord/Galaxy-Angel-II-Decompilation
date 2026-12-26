#include "ga2gen.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t182.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr;
constexpr uint32_t self=0x910000u,outer=0x920000u,manager=0x930000u,headA=0x940000u,nodeA=0x941000u,
    headM=0x942000u,nodeM=0x943000u,axo=0x950000u,model=0x960000u,clump=0x970000u,
    framework=0x980000u,pool0=0xa00000u,pool1=0xa80000u,anim=0xb80000u;
constexpr uint32_t fwSlots[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t managerSlots[]{0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
constexpr uint32_t axoPath[]{0x2de8f0u,0x2fb450u,0x2e04a0u,0x309840u,0x2fc870u};
constexpr uint32_t modelPath[]{0x2de910u,0x2fb470u,0x2e04c0u,0x309860u,0x2fc890u};
void str(uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1u); }
void mapEntry(uint32_t root,uint32_t header,uint32_t node,uint32_t value,const char *key) {
    put32(root+8u,header); put32(root+0xcu,1u);
    put32(header+4u,node); put32(header+8u,node); put32(header+0xcu,node);
    put32(node,1u); put32(node+4u,header); put32(node+0x58u,value);
    const uint32_t n=static_cast<uint32_t>(std::strlen(key)); std::memcpy(mem(node+0x10u),key,n); *mem(node+0x51u)=static_cast<uint8_t>(n);
}
void setup(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); std::memset(mem(self),0,0x700u); std::memset(mem(manager),0,0x40u);
    put32(managerSlots[GA2_DISC],outer); put32(outer+4u,manager);
    str(axoPath[GA2_DISC],"scene.axo"); str(modelPath[GA2_DISC],"scene.mdl");
    mapEntry(manager,headA,nodeA,axo,"scene.axo");
    mapEntry(manager+0x14u,headM,nodeM,model,"scene.mdl");
    put32(nodeA+0x58u,axo); put32(nodeM+0x58u,model);
    put32(axo+4u,clump); put32(clump+8u,0u); put32(clump+0x14u,0u);
    put32(model,0x990000u); put32(0x990000u+0x10u,0x5f544d41u); put32(0x990000u+0x14u,1u);
    put32(fwSlots[GA2_DISC],framework); put32(framework+0x2cu,0x9a0000u); put32(framework+0x30u,stubAddress(0));
    put32(kData_Word_2cf7a4,0x20u); put32(kData_Word_2cf78c,0x30u);
    seedHeap(kData_Obj_DefaultHeap,0xc80000u,0x400u);
    stubs().reset(); stubs().results[0]={pool0,pool1,anim};
}
void run(bool guest) {
    Env e; if(!e.ok) return; setup(e);
    const uint64_t before=floatBitsOf(e.ctx.f[20]);
    invoke<&CScene_3DEffectTest_vfn_1>(e,guest,kAddr_CScene_3DEffectTest_vfn_1,gptr<void>(self));
    GA2T_CHECK(get32(self+0x38u)==0u && get32(self+0x3cu)==axo && get32(self+0x40u)==model);
    GA2T_CHECK(get32(self+0x44u)==anim && get32(self+0x48u)!=0u);
    GA2T_CHECK(get32(anim)==3u && get32(anim+4u)==0u && get32(anim+0x1cu)==0x990000u);
    GA2T_CHECK(floatBitsOf(e.ctx.f[20])==before);
    GA2T_CHECK(::t115test::get(e.ctx,29u)==kStack && (!guest || e.preserved()));
}
}
int runW552C01396(){const int before=::ga2test::counters().failures;for(bool guest:{false,true})run(guest);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW552C01396);
}
GA2_END_DISC_NS
