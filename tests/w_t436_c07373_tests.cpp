#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t108.h"
#include "ga2/data_addr_wave_t232.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_DISC_IS(EIGOU_2)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000u, table=0x910000u, manager=0x920000u, event=0x930000u;
constexpr uint32_t slots=0x940000u, generations=0x950000u, bgm=0x960000u;
constexpr uint32_t stateOwner=0x970000u;
constexpr uint32_t script=0x980000u, objects=0xa00000u, history=0xb00000u, ring=0xb10000u;
constexpr uint32_t window=0xb20000u, scene=0xb30000u, sceneData=0xb40000u;
constexpr uint32_t db=0xb50000u, root=0xb51000u, entry=0xb52000u, record=0xb53000u;
constexpr uint32_t handle(uint32_t i) { return 0x10000u+i; }
constexpr uint32_t slotObject(uint32_t i) { return objects+0x4000u*i; }

void runCase(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(kData_Ptr_HistoryMgr_t232,history); put32(history+4,ring); put32(history+0x10,19);
    put32(kData_Ptr_EventMode_t104,event); put32(kData_Ptr_RmbInfoWinMgr_t108,window);
    put32(kData_Ptr_HandleTable_t104,table); put32(kData_Ptr_InterfaceMgr_t104,manager);
    put32(kData_Ptr_Bgm_t232,bgm); put32(kData_Ptr_StateOwner_t104,stateOwner);
    put32(0x2f12a8u,scene); put32(scene+0x1c,sceneData);
    put32(sceneData+0x1808u,3u); put32(sceneData+0x7328u+0x18u*4u,7u);
    put32(window+0x74,0xffffffffu);
    put32(table+4,slots); put32(table+8,slots+17u*4u); put32(table+0x14,generations);
    for (uint32_t i=0;i<17;++i) { put32(generations+4u*i,1); put32(slots+4u*i,slotObject(i)); }
    put32(event+0x18,handle(7)); put32(event+0x1c,handle(3));
    put32(event+0x20,handle(6)); put32(event+0x24,handle(4)); put32(event+0x28,handle(5));
    put32(event+0x14,handle(1)); put32(event+0x2c,handle(2)); put32(event+8,script); put32(event+4,3);
    put32(manager+4,handle(8)); put32(manager+8,handle(9)); put32(manager+12,handle(10));
    put32(manager+16,handle(11)); put32(manager+24,handle(12));
    for (uint32_t i=9;i<=12;++i) put32(manager+4u+4u*i,handle(i+4));
    for (uint32_t i=0;i<8;++i) put32(slotObject(6)+0x50u+16u*i,0xffffffffu);
    for (uint32_t i=0;i<4;++i) put32(slotObject(5)+0x50u+i*0xa0u,0xa80000u+i*0x4000u);
    put32(slotObject(8)+0x4c,0x7cu);
    put32(slotObject(15)+0x5c,77u); put32(slotObject(16)+0x5c,88u);
    put32(script+4,0x123400u); put32(script+8,0x80u); put32(script+0x34,script+0x34);
    put32(0x2f1f30u,db); put32(db+0x14c,root);
    put32(root+4,entry); put32(root+8,entry+0x38u);
    put32(entry,3); put32(entry+4,7); put32(entry+0xc,record); put32(entry+0x10,record+0x24u);
    put32(record,2); put32(record+4,0x12345678u);
    put32(self+0x50,0x11223344u); put32(self+0x54,99u); put32(self+0x58,0xdeadbeefu);
    put32(stateOwner+0x54,99u); put32(stateOwner+0x58,0xdeadbeefu);

    invoke<&C07373>(env,guest,kAddr_C07373,gptr<void>(self));
    GA2T_CHECK(get32(history+0x10)==0);
    GA2T_CHECK((get32(event+4)&1u)==0 && get32(event+0x30)==floatBitsOf(-1.f));
    GA2T_CHECK(get32(script+0x5c)==0xffffffffu && get32(script+0x10)==0x123480u);
    GA2T_CHECK(get32(self+0x50)==0);
    GA2T_CHECK(get32(sceneData+0x1808u)==1u);
    GA2T_CHECK(get32(slotObject(15)+0x5c)==0u && get32(slotObject(16)+0x5c)==88u);
    GA2T_CHECK(get32(stateOwner+0x54)==4u && get32(stateOwner+0x58)==0x12345678u);
    GA2T_CHECK(get32(self+0x54)==99u && get32(self+0x58)==0xdeadbeefu);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW436C07373()
{
    const int before=::ga2test::counters().failures;
    runCase(false);
    runCase(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW436C07373);
#else
int runW436C07373() { return 0; }
GA2T_REGISTER(runW436C07373);
#endif
}
GA2_END_DISC_NS
