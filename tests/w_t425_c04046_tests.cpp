#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t108.h"
#include "ga2/data_addr_wave_t232.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t owner=0x900000,table=0x910000,manager=0x920000,event=0x930000;
constexpr uint32_t slots=0x940000,generations=0x950000,bgm=0x960000;
constexpr uint32_t script=0x980000,objects=0xa00000,history=0xb00000,ring=0xb10000;
constexpr uint32_t window=0xb20000,scene=0xb30000,sceneData=0xb40000;
constexpr uint32_t sceneSlots[]={0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t bitOffsets[]={0x134,0x1804,0x13c,0x1b3c,0x1808};
constexpr uint32_t slotObject(uint32_t i) { return objects+0x4000*i; }
constexpr uint32_t handle(uint32_t i) { return 0x10000u+i; }
void reset4046(bool guest)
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
    put32(kData_Ptr_Bgm_t232,bgm); put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1c,sceneData);
    put32(sceneData+bitOffsets[GA2_DISC],3); put32(window+0x74,0xffffffffu);
    put32(table+4,slots); put32(table+8,slots+17*4); put32(table+0x14,generations);
    for (uint32_t i=0;i<17;++i) { put32(generations+4*i,1); put32(slots+4*i,slotObject(i)); }
    put32(event+0x18,handle(7)); put32(event+0x1c,handle(3));
    put32(event+0x20,handle(6)); put32(event+0x24,handle(4)); put32(event+0x28,handle(5));
    put32(event+0x14,handle(1)); put32(event+0x2c,handle(2));
    put32(manager+4,handle(8)); put32(manager+8,handle(9)); put32(manager+12,handle(10));
    put32(manager+16,handle(11)); put32(manager+24,handle(12));
    for (uint32_t i=9;i<=12;++i) put32(manager+4+4*i,handle(i+4));
    for (uint32_t i=0;i<8;++i) put32(slotObject(6)+0x50+16*i,0xffffffffu);
    for (uint32_t i=0;i<4;++i) put32(slotObject(5)+0x50+i*0xa0,0xa80000+i*0x4000);
    put32(slotObject(8)+0x4c,0x7c);
    put32(event+8,script); put32(script+4,0x123400); put32(script+8,0x80);
    put32(script+0x34,script+0x34); put32(event+4,3);
    put32(slotObject(15)+0x5c,77); put32(slotObject(16)+0x5c,88);
    put32(owner+0x50,0x11223344);
    constexpr uint32_t dbs[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
    constexpr uint32_t db = 0xb60000, root = 0xb61000;
    put32(dbs[GA2_DISC], db);
    put32(db + 0x14c, root);
    put32(root + 4u, 0xb62000u);
    put32(root + 8u, 0xb62000u); // Empty effect table.
    const uint32_t state = sceneData + bitOffsets[GA2_DISC];
    constexpr uint32_t halves = GA2_DISC_IS(EIGOU_1) ? 0x5c80u : 0x5c40u;
    put32(state + halves, 0xdeadbeefu);
#if !GA2_FAMILY_IS(A)
    constexpr uint32_t clearOffset = GA2_DISC_IS(EIGOU_1) ? 0xaea4u :
                                     GA2_DISC_IS(MUGEN_1) ? 0x9d90u : 0x9d94u;
    put32(sceneData + clearOffset, 42u);
#endif
    invoke<&Game_ResetGalaxyScene_C04046>(env,guest,kAddr_Game_ResetGalaxyScene_C04046,gptr<void>(owner));
    GA2T_CHECK(get32(state + halves) == 0x00010001u);
#if !GA2_FAMILY_IS(A)
    GA2T_CHECK(get32(sceneData + clearOffset) == 0u);
#endif
#if GA2_DISC_IS(EIGOU_2)
    GA2T_CHECK(get32(sceneData + 0x7328u + 0x18u * 4u) == 6u);
#endif
    GA2T_CHECK(get32(history+0x10)==0);
    GA2T_CHECK((get32(event+4)&1u)==0 && get32(event+0x30)==floatBitsOf(-1.f));
    GA2T_CHECK(get32(script+0x5c)==0xffffffffu && get32(script+0x10)==0x123480);
    GA2T_CHECK(get32(sceneData+bitOffsets[GA2_DISC])==1);
    GA2T_CHECK(get32(slotObject(15)+0x5c)==(GA2_DISC_IS(EIGOU_1)?77u:0u));
    GA2T_CHECK(get32(slotObject(16)+0x5c)==(GA2_DISC_IS(EIGOU_1)?0u:88u));
    GA2T_CHECK(get32(owner+0x50)==0);
    GA2T_CHECK(env.preserved());
}
}
int runW425C04046()
{
    const int before=::ga2test::counters().failures;
    reset4046(false); reset4046(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW425C04046);
}
GA2_END_DISC_NS
