#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t117.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t frameworkSlots[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t object=0x900000, framework=0x910000, list=0x920000, fade=0x930000, root=0x940000, child=0x950000, table=0x960000;
void loading409(bool guest,uint32_t phase)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(frameworkSlots[GA2_DISC],framework); put32(framework+0x24,0x970000);
    put32(object+8,list); put32(list,list); put32(object+0x28,phase);
    put32(kData_Fade_C01021,fade); put32(kData_Object_C01021,root); put32(root,child);
    put32(child+0x34,table); put16(table+0x18,static_cast<uint16_t>(-8)); put32(table+0x1c,stubAddress(0));
    invoke<&CScene_SlgNowLoading_vfn_2>(env,guest,kAddr_CScene_SlgNowLoading_vfn_2,gptr<void>(object),0.25f);
    if(phase==8) {
        GA2T_CHECK(get32(object+0x28)==9);
        GA2T_CHECK(get32(fade)==2 && get32(fade+4)==1 && get32(fade+8)==0x80000000u);
        GA2T_CHECK(get32(fade+0xc)==0x3e4cccccu && get32(fade+0x10)==0);
        GA2T_CHECK(stubs().seen.empty());
    } else if(phase==9) {
        GA2T_CHECK(get32(object+0x28)==9 && stubs().seen.size()==1);
        if(stubs().seen.size()==1) {
            GA2T_CHECK(stubs().seen[0].a0==child-8 && stubs().seen[0].a1==3);
            GA2T_CHECK(stubs().seen[0].a2==0 && stubs().seen[0].a3==0);
        }
    } else GA2T_CHECK(get32(object+0x28)==phase && stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW409Loading()
{
    const int before=::ga2test::counters().failures;
    for(bool guest : {false,true}) for(uint32_t phase : {8u,9u,10u}) loading409(guest,phase);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW409Loading);
}
GA2_END_DISC_NS
