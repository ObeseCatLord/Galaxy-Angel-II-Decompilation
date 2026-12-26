// C01265 forwards its incoming motion arguments through the real C04058 path.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t103.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t108.h"
#include "ga2/data_addr_wave_t232.h"
#include "w_t115_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry517 = 0x149588u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry517 = 0x14c7f0u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry517 = 0x149df0u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry517 = 0x14dc90u;
#else
constexpr uint32_t kEntry517 = 0x14d408u;
#endif
constexpr uint32_t owner517=0x900000u, table517=0x910000u, manager517=0x920000u;
constexpr uint32_t event517=0x930000u, slots517=0x940000u, generations517=0x950000u;
constexpr uint32_t bgm517=0x960000u, name517=0x970000u, script517=0x980000u;
constexpr uint32_t objects517=0xa00000u, history517=0xb00000u, ring517=0xb10000u;
constexpr uint32_t window517=0xb20000u, scene517=0xb30000u, sceneData517=0xb40000u;
constexpr uint32_t sceneSlots517[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t bitOffsets517[]{0x134u,0x1804u,0x13cu,0x1b3cu,0x1808u};
uint32_t slotObject517(uint32_t i) { return objects517+0x4000u*i; }
uint32_t handle517(uint32_t i) { return 0x10000u+i; }

void setup517(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(kData_Ptr_StateOwner_t104,owner517);
    put32(kData_Ptr_HistoryMgr_t232,history517); put32(history517+4u,ring517); put32(history517+0x10u,19u);
    put32(kData_Ptr_EventMode_t104,event517); put32(kData_Ptr_2d4814_t103,event517);
    put32(kData_Ptr_RmbInfoWinMgr_t108,window517);
    put32(kData_Ptr_HandleTable_t104,table517); put32(kData_Ptr_InterfaceMgr_t104,manager517);
    put32(kData_Ptr_Bgm_t232,bgm517); put32(sceneSlots517[GA2_DISC],scene517);
    put32(scene517+0x1cu,sceneData517); put32(sceneData517+bitOffsets517[GA2_DISC],3u);
    put32(window517+0x74u,0xffffffffu);
    put32(table517+4u,slots517); put32(table517+8u,slots517+17u*4u); put32(table517+0x14u,generations517);
    for(uint32_t i=0;i<17u;++i) { put32(generations517+4u*i,1u); put32(slots517+4u*i,slotObject517(i)); }
    put32(event517+0x18u,handle517(7)); put32(event517+0x1cu,handle517(3)); put32(event517+0x20u,handle517(6));
    put32(event517+0x24u,handle517(4)); put32(event517+0x28u,handle517(5)); put32(event517+0x14u,handle517(1)); put32(event517+0x2cu,handle517(2));
    put32(manager517+4u,handle517(8)); put32(manager517+8u,handle517(9)); put32(manager517+12u,handle517(10));
    put32(manager517+16u,handle517(11)); put32(manager517+24u,handle517(12));
    for(uint32_t i=9;i<=12;++i) put32(manager517+4u+4u*i,handle517(i+4u));
    for(uint32_t i=0;i<8u;++i) put32(slotObject517(6)+0x50u+16u*i,0xffffffffu);
    for(uint32_t i=0;i<4u;++i) put32(slotObject517(5)+0x50u+i*0xa0u,0xa80000u+i*0x4000u);
    put32(slotObject517(8)+0x4cu,0x7cu);
    put32(script517+4u,0x123400u); put32(script517+8u,0x80u); put32(script517+0x34u,script517+0x34u);
    put32(event517+8u,script517); put32(event517+4u,3u);
    put32(slotObject517(15)+0x5cu,77u); put32(slotObject517(16)+0x5cu,88u); put32(owner517+0x50u,0x11223344u);
    std::memset(mem(name517),'x',32u);
    put32(slotObject517(8)+0x48u,3u); put32(script517+0x30u,1u);
}

void case517(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    setup517(env);
    invoke<&Game_CallC04058OnStateOwner_C01265>(env,guest,kEntry517,
        0x8877665544332211ull,gptr<const char>(name517),0x1122334455667788ull);
    GA2T_CHECK(get32(script517+0x30u)==0u);
    GA2T_CHECK((get32(slotObject517(8)+0x48u)&1u)==0u);
    GA2T_CHECK(get32(history517+0x10u)==0u);
    GA2T_CHECK((get32(event517+4u)&1u)==0u);
    GA2T_CHECK((get32(owner517+0x4cu)&1u)==1u);
    GA2T_CHECK(get32(owner517+0x50u)==0u);
    GA2T_CHECK(get32(kData_Ptr_2d4814_t103)==event517);
    GA2T_CHECK(env.preserved());
}
}

int runW517C01265()
{
    const int before=counters().failures;
    case517(false);
    case517(true);
    return counters().failures-before;
}
GA2T_REGISTER(runW517C01265);
}
GA2_END_DISC_NS
