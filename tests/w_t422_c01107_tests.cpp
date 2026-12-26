#include "ga2gen.h"
#include "ga2/data_addr_wave_t227.h"
#include "ga2/data_addr_wave_t422.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_DISC_IS(EIGOU_1)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, scene=0x910000, root=0x920000, ctrl=0x930000;
constexpr uint32_t framework=0x940000, input=0x950000, keys=0x960000, child=0x970000, vt=0x980000;
constexpr uint32_t first=0x990000, second=0x9a0000, desc=0x9b0000, voice=0x9c0000, busy=0x9d0000;
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(kData_Ptr_ChapterScene_t422,scene); put32(scene+0x1c,root); put32(root+0xc,0x200000);
    put32(kData_Ptr_ChapterFramework_t422,framework); put32(framework+0x24,input); put32(input+0x48,keys);
    put32(self+8,1); put32(self+0xb60,ctrl); put32(self+0x14,first); put32(self+0x18,second);
    put32(first+8,4); put32(first+0x28,desc); put32(second+8,4); put32(second+0x28,desc);
    put32(kData_Word_VoiceManager_t227,voice); put32(busy+8,1);
    for(uint32_t i=0;i<24;++i) put32(voice+8+4*i,busy);
}
void inactive422(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+8,0); put32(kData_Ptr_ChapterScene_t422,0); put32(self+0xdc,7);
    invoke<&COmakeChapterSelectPage_vfn_2>(env,guest,kAddr_COmakeChapterSelectPage_vfn_2,gptr<void>(self));
    GA2T_CHECK(get32(self+0xdc)==7 && get32(kData_Ptr_ChapterScene_t422)==0 && stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
void ready422(bool guest,bool ready)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(first+0x10,ready?4:0);
    invoke<&COmakeChapterSelectPage_vfn_2>(env,guest,kAddr_COmakeChapterSelectPage_vfn_2,gptr<void>(self));
    GA2T_CHECK(get32(self+0xdc)==(ready?1u:0u));
    GA2T_CHECK(get32(root+0xc)==0x200000 && stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
void navigate422(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0xdc,1); put32(self+0x94,0);
    put32(input,child); put32(child,vt); put16(vt+0x20,0x10); put32(vt+0x24,stubAddress(0));
    put32(keys+4,0x1234); stubs().results[0]={1};
    invoke<&COmakeChapterSelectPage_vfn_2>(env,guest,kAddr_COmakeChapterSelectPage_vfn_2,gptr<void>(self));
    GA2T_CHECK(get32(self+0x94)==2 && get32(self+0xdc)==1);
    GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a0==child+0x10 && stubs().seen[0].a1==0x1234);
    GA2T_CHECK(!guest || env.preserved());
}
void closePanel422(bool guest,bool busyPanel)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0xdc,3); put32(second+0x10,busyPanel?0x100u:0u);
    invoke<&COmakeChapterSelectPage_vfn_2>(env,guest,kAddr_COmakeChapterSelectPage_vfn_2,gptr<void>(self));
    GA2T_CHECK(get32(self+0xdc)==(busyPanel?3u:1u));
    if(!busyPanel) {
        GA2T_CHECK((get32(first+0x10)&0x20000000u)!=0);
        GA2T_CHECK((get32(second+0x10)&0x20000000u)==0);
    }
    GA2T_CHECK(stubs().seen.empty() && (!guest || env.preserved()));
}
}
#endif
int runW422C01107()
{
    const int before=::ga2test::counters().failures;
#if GA2_DISC_IS(EIGOU_1)
    for(bool guest : {false,true}) { inactive422(guest); ready422(guest,false); ready422(guest,true); navigate422(guest); closePanel422(guest,false); closePanel422(guest,true); }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW422C01107);
}
GA2_END_DISC_NS
