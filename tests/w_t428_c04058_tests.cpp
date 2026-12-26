// Existing event-mode path through C04058's C++ and guest entry points.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t103.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t108.h"
#include "ga2/data_addr_wave_t232.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t owner=0x900000, table=0x910000, manager=0x920000, event=0x930000;
constexpr uint32_t slots=0x940000, generations=0x950000, bgm=0x960000;
constexpr uint32_t script=0x980000, objects=0xa00000, history=0xb00000, ring=0xb10000;
constexpr uint32_t window=0xb20000, scene=0xb30000, sceneData=0xb40000;
constexpr uint32_t sceneSlots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t bitOffsets[]{0x134,0x1804,0x13c,0x1b3c,0x1808};
uint32_t slotObject(uint32_t i) { return objects+0x4000u*i; }
uint32_t handle(uint32_t i) { return 0x10000u+i; }

void setup(bool guest)
{
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(kData_Ptr_HistoryMgr_t232,history); put32(history+4,ring); put32(history+0x10,19);
    put32(kData_Ptr_EventMode_t104,event); put32(kData_Ptr_2d4814_t103,event);
    put32(kData_Ptr_RmbInfoWinMgr_t108,window);
    put32(kData_Ptr_HandleTable_t104,table); put32(kData_Ptr_InterfaceMgr_t104,manager);
    put32(kData_Ptr_Bgm_t232,bgm); put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1c,sceneData);
    put32(sceneData+bitOffsets[GA2_DISC],3); put32(window+0x74,0xffffffffu);
    put32(table+4,slots); put32(table+8,slots+17u*4u); put32(table+0x14,generations);
    for(uint32_t i=0;i<17;++i) { put32(generations+4u*i,1); put32(slots+4u*i,slotObject(i)); }
    put32(event+0x18,handle(7)); put32(event+0x1c,handle(3)); put32(event+0x20,handle(6));
    put32(event+0x24,handle(4)); put32(event+0x28,handle(5)); put32(event+0x14,handle(1)); put32(event+0x2c,handle(2));
    put32(manager+4,handle(8)); put32(manager+8,handle(9)); put32(manager+12,handle(10));
    put32(manager+16,handle(11)); put32(manager+24,handle(12));
    for(uint32_t i=9;i<=12;++i) put32(manager+4u+4u*i,handle(i+4u));
    for(uint32_t i=0;i<8;++i) put32(slotObject(6)+0x50u+16u*i,0xffffffffu);
    for(uint32_t i=0;i<4;++i) put32(slotObject(5)+0x50u+i*0xa0u,0xa80000u+i*0x4000u);
    put32(slotObject(8)+0x4c,0x7c);
    put32(event+8,script); put32(script+4,0x123400); put32(script+8,0x80);
    put32(script+0x34,script+0x34); put32(event+4,3);
    put32(slotObject(15)+0x5c,77); put32(slotObject(16)+0x5c,88); put32(owner+0x50,0x11223344);
    // C04045 resets the player. Exercise the subsequent motion request with
    // a name that exceeds the loader limit without reading an external file.
    std::memset(mem(0x970000u), 'x', 32u);
    put32(slotObject(8) + 0x48u, 3u);
    put32(script+0x30,1);
    invoke<&C04058>(env,guest,kAddr_C04058,gptr<void>(owner),gptr<const char>(0x970000u),0x1122334455667788ull);
    GA2T_CHECK(get32(script+0x30)==0);
    GA2T_CHECK((get32(slotObject(8)+0x48u)&1u)==0u);
    GA2T_CHECK(get32(history+0x10)==0);
    GA2T_CHECK((get32(event+4)&1u)==0);
    GA2T_CHECK((get32(owner+0x4c)&1u)==1u);
    GA2T_CHECK(get32(owner+0x50)==0);
    GA2T_CHECK(get32(kData_Ptr_2d4814_t103)==event);
    GA2T_CHECK(env.preserved());
}
}
int runW428C04058Tests()
{
    const int before=::ga2test::counters().failures;
    setup(false); setup(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW428C04058Tests);
}
GA2_END_DISC_NS
