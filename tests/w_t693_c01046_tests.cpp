#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t115test;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t sceneSlots[]={0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t stateSlots[]={0x2bceac,0x2d93ac,0x2be9ac,0x2e742c,0x2da454};
constexpr uint32_t voiceSlots[]={0x2b68e0,0x2d2de0,0x2b83e0,0x2e0e60,0x2d3e60};
constexpr uint32_t blendSlots[]={0x2b68f4,0x2d2df4,0x2b83f4,0x2e0e74,0x2d3e74};
constexpr uint32_t entry[]={0x13df48,0x13fef0,0x13eaf8,0x13fb00,0x140d20};
constexpr uint32_t offsets[]={0x8b3c,0x9d85,0x8b44,0xae98,0x9d89};
constexpr uint32_t copyCount=GA2_FAMILY_IS(A)?9u:11u;
constexpr uint32_t obj=0xb00000u, state=0xb10000u, scene=0xb20000u;
constexpr uint32_t voice=0xb30000u, blend=0xb40000u, panelA=0xb50000u, panelB=0xb51000u;
constexpr uint32_t methodsA=0xb52000u, methodsB=0xb53000u;

void setup(Env &env)
{
    env.prepare();stubs().reset();
    seedHeap(kData_Heap_Default,0xa00000u,0x40000u);
 constexpr uint32_t kPool=0xc00000u,kSlots=0xc02000u,kTags=0xc02100u,kFree=0xc02200u;
            std::memset(mem(kPool), 0, 0x4000u);
            put32(kPool + 4u, kSlots);
            put32(kPool + 8u, kSlots + 0x10u);
            put32(kPool + 0x14u, kTags);
            put32(kPool + 0x18u, kTags + 0x10u);
            put32(kPool + 0x20u, kFree);
            put32(kPool + 0x24u, kFree);
            put32(kPool + 0x28u, kFree + 0x10u);
            put32(kPool + 0x2cu, kFree + 0x20u);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);

    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1cu,0xb60000u);
    for(uint32_t i=0;i<copyCount;++i) store<uint8_t>(0xb60000u+offsets[GA2_DISC]+i,static_cast<uint8_t>(0x40u+i));
    put32(stateSlots[GA2_DISC],state);
    put32(state,panelA); put32(state+4u,panelB); put32(state+8u,panelA); put32(state+0xcu,panelB);
    put32(panelA+8u,0u); put32(panelB+8u,0u);
    vtableSlot(panelA+0x18u,methodsA,0x10u,4,stubAddress(0));
    vtableSlot(panelA+0x18u,methodsA,0x18u,8,stubAddress(1));
    vtableSlot(panelA+0x18u,methodsA,0x30u,12,stubAddress(2));
    vtableSlot(panelB+0x18u,methodsB,0x10u,-4,stubAddress(0));
    vtableSlot(panelB+0x18u,methodsB,0x18u,-8,stubAddress(1));
    vtableSlot(panelB+0x18u,methodsB,0x30u,-12,stubAddress(2));
    put32(voiceSlots[GA2_DISC],voice); put32(voice+0xa4u,1u);
    put32(blendSlots[GA2_DISC],blend);
    put32(obj+8u,0u);
}
void run(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    setup(env);
    invoke<&CScene_Config_vfn_1>(env,guest,entry[GA2_DISC],gptr<void>(obj));
    GA2T_CHECK(get32(obj+8u)==0u);
    for(uint32_t i=0;i<copyCount;++i) GA2T_CHECK(load<uint8_t>(obj+0x2cu+i)==static_cast<uint8_t>(0x40u+i));
    GA2T_CHECK(get32(obj+0xcu)!=0u&&get32(obj+0x10u)!=0u);
    GA2T_CHECK(get32(obj+0x14u)==0u&&get32(obj+0x18u)==0u);
    GA2T_CHECK(get32(obj+0x1cu)==0u&&get32(obj+0x20u)==0u&&get32(obj+0x24u)==0xbf800000u);
    GA2T_CHECK(get32(panelA)==obj+0x2cu&&get32(panelB)==obj+0x2cu);
    GA2T_CHECK(get32(panelB+0x10u)==0x20000000u && get32(panelA+0x10u)==0u);
    GA2T_CHECK(stubs().seen.size()==5u);
    if(stubs().seen.size()==5u) {
        GA2T_CHECK(stubs().seen[0].stub==0&&stubs().seen[1].stub==0);
        GA2T_CHECK(stubs().seen[2].stub==1&&stubs().seen[3].stub==2&&stubs().seen[4].stub==2);
    }
    GA2T_CHECK(get64(kStack-0x10u)==kReturn&&env.preserved());
}
}}
namespace tests { int runW693C01046(){const int before=::ga2test::counters().failures;
run(false);run(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW693C01046); }
GA2_END_DISC_NS
