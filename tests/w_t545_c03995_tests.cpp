#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t104.h"

#include <array>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests { namespace {
using namespace ::t115test;
constexpr uint32_t owner=0x900000u;
constexpr uint32_t stateSlots[]{0x2cdb80u,0x2ea1b0u,0x2cf6a0u,0x2f82b0u,0x2eb260u};
constexpr uint32_t selectorTables[]{0x2cdb58u,0x2ea188u,0x2cf678u,0x2f8288u,0x2eb238u};
constexpr uint32_t fixedAligned[]{0x1d0u,0x1d0u,0x1d0u,0x1e0u,0x1d0u};

uint32_t alignedSize(uint32_t selector)
{
    switch(selector) {
    case 2u: return fixedAligned[GA2_DISC];
    case 3u: case 4u: case 13u: return 0x10u;
    case 6u: return 0x20u;
    default: return 0u;
    }
}
int32_t expected(uint32_t state,const std::array<uint32_t,9> &entries)
{
    const uint32_t mapped=state==2u?3u:state==4u?13u:14u;
    uint32_t total=alignedSize(mapped);
    if(total) total+=0x10u;
    for(uint32_t selector:entries) {
        const uint32_t size=alignedSize(selector);
        if(size) total+=size+0x10u;
    }
    return static_cast<int32_t>(total);
}
void runCase(bool guest,uint32_t state,const std::array<uint32_t,9> &entries)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(stateSlots[GA2_DISC],owner);
    put32(owner+0x4cu,state);
    for(uint32_t i=0;i<entries.size();++i) put32(selectorTables[GA2_DISC]+4u*i,entries[i]);
    const uint32_t entrySp=static_cast<uint32_t>(get(env.ctx,29u));
    const uint64_t s0=pattern(16u),s1=pattern(17u),s2=pattern(18u),ra=kReturn;
    const int32_t result=invoke<&C03995>(env,guest,kAddr_C03995);
    GA2T_CHECK(result==expected(state,entries));
    GA2T_CHECK(get(env.ctx,29u)==entrySp);
    GA2T_CHECK(get64(entrySp-0x20u)==s0 && get64(entrySp-0x18u)==s1);
    GA2T_CHECK(get64(entrySp-0x10u)==s2 && get64(entrySp-8u)==ra);
    GA2T_CHECK(env.preserved());
}
void cases(bool guest)
{
    runCase(guest,2u,{2u,3u,0u,4u,6u,13u,14u,15u,0u});
    runCase(guest,4u,{0u,0u,0u,0u,0u,0u,0u,0u,0u});
    runCase(guest,3u,{6u,6u,2u,2u,3u,4u,13u,14u,0u});
}
}
int runW545C03995(){ const int before=::ga2test::counters().failures; for(bool guest:{false,true}) cases(guest); return ::ga2test::counters().failures-before; }
GA2T_REGISTER(runW545C03995);
}
#endif
GA2_END_DISC_NS
