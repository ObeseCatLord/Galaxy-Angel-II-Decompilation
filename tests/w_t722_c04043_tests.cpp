#include "ga2gen.h"
#include "ga2/data_addr_wave_t177.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;

void exercise722(bool guest, unsigned scenario)
{
    constexpr uint32_t entry[]={0x1fd478u,0x216ae0u,0x1fef20u,0x223518u,0x2178c0u};
    constexpr uint32_t first[]={0x2b68f0u,0x2d2df0u,0x2b83f0u,0x2e0e70u,0x2d3e70u};
    constexpr uint32_t tail[]={0x7840u,0xab80u,0x8380u,0xd880u,0xab80u};
    constexpr uint32_t root[]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
    constexpr uint32_t slot[]={0x2d4818u,0x2f0e6cu,0x2d6318u,0x2feffcu,0x2f1f2cu};
    constexpr uint32_t self=0x900000u,one=0x910000u,two=0x920000u,history=0x930000u,
                       base=0x940000u,obj=0x950000u,table=0x960000u;
    Env e; GA2T_CHECK(e.ok); if(!e.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    put32(first[GA2_DISC],one);put32(first[GA2_DISC]+4u,two);
    put32(one+tail[GA2_DISC],scenario==1?1u:0xffffffffu);
    put32(two+4u,scenario==2?1u:0u);
    put32(root[GA2_DISC],base);put32(base,obj);
    vtableSlot(obj+0x34u,table,0x10u,-8,stubAddress(0));
    put32(slot[GA2_DISC],history);put32(history+4u,history+0x100u);
    put32(history+0x12cu,8u);put32(history+0x138u,3u);
    put32(kData_TextWindowWordA_t177,1u);put32(kData_TextWindowWordB_t177,0u);
    put32(self+0x48u,scenario==0?0u:scenario==4?4u:scenario==5?6u:2u);
    put32(self+0x4cu,47u);put32(self+0x54u,99u);
    invoke<&AdvMode_CAdvCtrl_vfn_2>(e,guest,entry[GA2_DISC],gptr<void>(self));
    const bool alt=scenario==4 && GA2_DISC_IS(EIGOU_2);
    const bool called=scenario==3 || scenario==5 || alt;
    const bool queued=scenario==0 || (scenario==4 && !alt);
    GA2T_CHECK(get32(self+0x54u)==(queued?0u:99u));
    GA2T_CHECK(get32(self+0x4cu)==(called?0u:47u));
    GA2T_CHECK(stubs().seen.size()==(called?1u:0u));
    if(called && !stubs().seen.empty()){
        auto &call=stubs().seen.front();
        GA2T_CHECK(call.a0==obj-8u && call.a1==(alt?10u:1u) && call.a2==(alt?3u:0u));
    }
    GA2T_CHECK(get64(kStack-32u)==pattern(16u) && get64(kStack-24u)==pattern(17u));
    GA2T_CHECK(get64(kStack-16u)==kReturn && e.preserved());
}
}
int runW722C04043(){
    int before=::ga2test::counters().failures;
    for(bool guest:{false,true})for(unsigned i=0;i<6;++i)exercise722(guest,i);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW722C04043);
}
GA2_END_DISC_NS
