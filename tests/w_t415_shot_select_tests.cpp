#include "ga2gen.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_t115_support.h"
#include "game/w_t415_shot_select.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
constexpr uint32_t self=0x900000, params=0x910000, game=0x920000, record=0x930000, owner=0x940000;
void selection415(uint32_t shift,bool selected)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(kData_Ptr_Game_t200,game); put32(game+0x544,1); put32(game+0x178,record);
    put32(record+0x364,1); put32(record+0x2fc,owner); put32(record+0xaac,7); put32(owner+0x364,1);
    put32(self+0x64+shift,params); put32(self+0x80+shift,selected?owner:0);
    put32(self+0x94+shift,3); put32(self+0x90+shift,9); put32(self+0xa0+shift,0x1234);
    uint32_t result=0xffffffffu, state=0xffffffffu;
    const uint32_t config=t415::selectShotParameters(self,shift,result,state);
    GA2T_CHECK(config==params+(selected?0x20u:8u));
    GA2T_CHECK(result==(selected?7u:0u) && state==3);
    GA2T_CHECK(get32(self+0x90+shift)==3 && get32(self+0xa0+shift)==0);
}
}
#endif
int runW415ShotSelect()
{
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    // C06955 zettai 0x191208-0x191238; C06967 0x194ea8-0x194ed8.
    for(uint32_t shift : {0u,4u}) for(bool selected : {false,true}) selection415(shift,selected);
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW415ShotSelect);
}
GA2_END_DISC_NS
