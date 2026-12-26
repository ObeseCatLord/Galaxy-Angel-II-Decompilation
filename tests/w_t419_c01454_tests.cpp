#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t100.h"
#include "ga2/data_addr_wave_t122.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t owner=0x900000,framework=0x910000,input=0x920000,manager=0x930000;
constexpr uint32_t fade=0x940000,root=0x950000,child=0x960000,vtable=0x970000;
constexpr uint32_t scene=0x980000,sceneData=0x990000,items=0xb00000;
constexpr uint32_t frameworkSlots[]{0,0x2f01e4,0,0x2fe2e4,0x2f12a4};
constexpr uint32_t sceneSlots[]{0,0x2f01e8,0,0x2fe2e8,0x2f12a8};
constexpr uint32_t stageOff[]{0,0x9d9c,0,0xaeb0,0x9da0};
constexpr uint32_t clearOff[]{0,0x9d98,0,0xaeac,0x9d9c};
constexpr uint32_t selectOff[]{0,0x9d94,0,0xaea8,0x9d98};
constexpr uint32_t tableOff[]{0,0x7324,0,0x769c,0x7328};
void scene419(bool guest,uint32_t state,uint32_t busy)
{
    Env env; if (!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(frameworkSlots[GA2_DISC],framework); put32(framework+0x24,input);
    put32(kData_Ptr_2b68f4_t100,fade); put32(fade+4,busy);
    put32(kData_Ptr_2b6640_t122,root); put32(root,child); put32(child+0x34,vtable);
    put16(vtable+0x10,12); put32(vtable+0x14,stubAddress(0));
    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1c,sceneData);
    put32(owner+8,manager); put32(manager,manager); put32(owner+0x80,state); put32(owner+0x7c,2);
    const uint32_t count=GA2_DISC_IS(EIGOU_1)?5:6;
    const uint32_t first=GA2_DISC_IS(EIGOU_1)?0x30:0x2c;
    const uint32_t second=GA2_DISC_IS(EIGOU_1)?0x68:0x64;
    for (uint32_t i=0;i<count;++i) {
        put32(owner+first+4*i,items+0x100*i);
        put32(owner+second+4*i,items+0x100*(count+i));
        put32(items+0x100*i+0x10,0x40000003);
        put32(items+0x100*(count+i)+0x10,0x40000003);
    }
    put32(sceneData+stageOff[GA2_DISC],0x1234); put32(sceneData+clearOff[GA2_DISC],7);
    invoke<&CScene_Tutorial_vfn_2>(env,guest,kAddr_CScene_Tutorial_vfn_2,gptr<void>(owner),0.25f);
    for (uint32_t i=0;i<2*count;++i)
        GA2T_CHECK(get32(items+0x100*i+0x10)==(i%count==2?0x40000003u:3u));
    if (!busy && (state==1 || state==2)) {
        GA2T_CHECK(stubs().seen.size()==1);
        if (stubs().seen.size()==1) {
            GA2T_CHECK(stubs().seen[0].a0==child+12 && stubs().seen[0].a3==child);
            GA2T_CHECK(stubs().seen[0].a1==(state==1?11u:1u));
            GA2T_CHECK(stubs().seen[0].a2==(state==1?0u:2u));
        }
    } else GA2T_CHECK(stubs().seen.empty());
    if (!busy && state==1) {
        GA2T_CHECK(get32(sceneData+stageOff[GA2_DISC])==3);
        GA2T_CHECK(get32(sceneData+clearOff[GA2_DISC])==0);
        GA2T_CHECK(get32(sceneData+selectOff[GA2_DISC])==(GA2_DISC_IS(EIGOU_1)?4u:0x10003u));
        for (uint32_t i=0;i<6;++i) GA2T_CHECK(get32(sceneData+tableOff[GA2_DISC]+4*i)==2);
        GA2T_CHECK(get32(sceneData+tableOff[GA2_DISC]+4*0x19)==1);
        GA2T_CHECK(get32(sceneData+tableOff[GA2_DISC]+4*0x25)==1);
    } else GA2T_CHECK(get32(sceneData+stageOff[GA2_DISC])==0x1234);
    GA2T_CHECK(env.preserved());
}
}
int runW419C01454()
{
    const int before=::ga2test::counters().failures;
    for (bool guest : {false,true}) {
        scene419(guest,0,0); scene419(guest,1,1); scene419(guest,1,0); scene419(guest,2,0);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW419C01454);
}
GA2_END_DISC_NS
#endif
