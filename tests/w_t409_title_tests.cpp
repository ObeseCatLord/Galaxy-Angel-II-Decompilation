#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t117.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, scene=0x910000, data=0x920000, list=0x930000, part=0x940000, fixed=0x950000, blend=0x960000;
constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
void title409(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
#if GA2_FAMILY_IS(A)
    constexpr uint32_t mode=0x68,count=0x7c,index=0x88,items=0x80,fixedOff=0x84;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t mode=0x88,count=0xa0,index=0xac,items=0xa4,fixedOff=0xa8;
#else
    constexpr uint32_t mode=0xa0,count=0xb8,index=0xc4,items=0xbc,fixedOff=0xc0;
#endif
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,data);
    put32(self+count,3); put32(self+items,list); put32(list,part); put32(self+fixedOff,fixed);
    put32(kData_Fade_C01021,blend);
#if GA2_DISC_IS(EIGOU_2)
    put32(0x2da59c,1);
#endif
    invoke<&CScene_Title_vfn_4>(env,guest,kAddr_CScene_Title_vfn_4,gptr<void>(self));
    GA2T_CHECK(get32(self+8)==1 && get32(self+mode)==(GA2_DISC_IS(MUGEN_2)?2u:1u));
    GA2T_CHECK(get32(self+index)==0 && get32(blend)==1);
    GA2T_CHECK((get32(part+0x10)&0x20000000u)!=0 && (get32(fixed+0x10)&0x20000000u)!=0);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW409Title()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) title409(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW409Title);
}
GA2_END_DISC_NS
