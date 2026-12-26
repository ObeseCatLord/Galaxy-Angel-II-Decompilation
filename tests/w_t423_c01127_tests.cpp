#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t227.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entries[]{0x141df8,0x144120,0x142840,0x145228,0x144d70};
constexpr uint32_t banks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t self=0x900000,bank=0x910000,controls=0x920000,keys=0x930000;
constexpr uint32_t renderer=0x940000,cg=0x950000,child=0x960000,vtable=0x970000;
constexpr uint32_t rendererOff=GA2_DISC_IS(EIGOU_1)?0x120:0x10c;
void setup1127(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(banks[GA2_DISC],bank); put32(bank+0x24,controls); put32(controls+0x48,keys);
    put32(self+rendererOff,renderer); put32(renderer+0x4c,floatBitsOf(10.f));
    put32(renderer+0x50,floatBitsOf(1.f));
    put32(self+0x14,cg); put32(cg+8,4); put32(cg+0x10,4);
    env.prepare();
}
void inactive1127(bool guest,bool cgReady)
{
    Env env; if(!env.ok) return; setup1127(env);
    if(cgReady) put32(self+8,1); else { put32(self+8,1); put32(cg+0x10,0); }
    if(cgReady) put32(self+8,0);
    invoke<&COmakeGalleryPage_vfn_2>(env,guest,entries[GA2_DISC],gptr<void>(self),0.25f);
    GA2T_CHECK(get32(renderer+0x50)==floatBitsOf(1.f));
    GA2T_CHECK(stubs().seen.empty()); GA2T_CHECK(!guest || env.preserved());
}
void noInput1127(bool guest)
{
    Env env; if(!env.ok) return; setup1127(env);
    put32(self+8,1); put32(controls,child); vtableSlot(child,vtable,0x10,12,stubAddress(0));
    invoke<&COmakeGalleryPage_vfn_2>(env,guest,entries[GA2_DISC],gptr<void>(self),0.25f);
    GA2T_CHECK(get32(renderer+0x50)==floatBitsOf(1.25f));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1)
    const uint32_t masks[]{2,1,8,4};
#else
    const uint32_t masks[]{8,4};
#endif
    GA2T_CHECK(stubs().seen.size()==sizeof(masks)/sizeof(masks[0]));
    if(stubs().seen.size()==sizeof(masks)/sizeof(masks[0]))
        for(unsigned i=0;i<sizeof(masks)/sizeof(masks[0]);++i) {
            GA2T_CHECK(stubs().seen[i].a0==child+12);
            GA2T_CHECK(stubs().seen[i].a1==masks[i]);
        }
    GA2T_CHECK(!guest || env.preserved());
}
void transitioning1127(bool guest)
{
    Env env; if(!env.ok) return; setup1127(env);
    put32(self+8,1); put32(renderer,3);
    invoke<&COmakeGalleryPage_vfn_2>(env,guest,entries[GA2_DISC],gptr<void>(self),0.5f);
    GA2T_CHECK(get32(renderer)==3 && get32(renderer+0x50)==floatBitsOf(1.5f));
    GA2T_CHECK(stubs().seen.empty()); GA2T_CHECK(!guest || env.preserved());
}
void close1127(bool guest)
{
    constexpr uint32_t voiceManager=0x980000,busyVoice=0x990000,output=0x9a0000,list=0x9b0000;
    Env env; if(!env.ok) return; setup1127(env);
    put32(self+8,1); put32(self,output); put32(self+0x11c,list);
    put32(controls,child); vtableSlot(child,vtable,0x10,12,stubAddress(0));
    put32(keys+6*4,0x1234);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1)
    stubs().results[0]={0,0,0,0,1};
#else
    stubs().results[0]={0,0,1};
#endif
    put32(kData_Word_VoiceManager_t227,voiceManager); put32(busyVoice+8,1);
    for(uint32_t i=0;i<24;++i) put32(voiceManager+8+4*i,busyVoice);
    invoke<&COmakeGalleryPage_vfn_2>(env,guest,entries[GA2_DISC],gptr<void>(self),0.25f);
    constexpr uint32_t first=GA2_DISC_IS(EIGOU_1)?0x1c:0x18;
    GA2T_CHECK(get32(output+first)==2);
    GA2T_CHECK(get32(output+first+4)==(GA2_DISC_IS(EIGOU_1)?6u:GA2_DISC_IS(EIGOU_2)?3u:4u));
    GA2T_CHECK(get32(output+first+8)==0);
    GA2T_CHECK(get32(renderer+0x50)==floatBitsOf(1.25f));
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_DISC_IS(EIGOU_1)
void category1127(bool guest)
{
    constexpr uint32_t voiceManager=0x980000,busyVoice=0x990000;
    Env env; if(!env.ok) return; setup1127(env);
    put32(self+8,1); put32(self+0x104,7); put32(self+0x108,7);
    put32(controls,child); vtableSlot(child,vtable,0x10,12,stubAddress(0));
    stubs().results[0]={1};
    put32(kData_Word_VoiceManager_t227,voiceManager); put32(busyVoice+8,1);
    for(uint32_t i=0;i<24;++i) put32(voiceManager+8+4*i,busyVoice);
    invoke<&COmakeGalleryPage_vfn_2>(env,guest,entries[GA2_DISC],gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x104)==7 && get32(self+0x108)==0);
    GA2T_CHECK(stubs().seen.size()==1 && stubs().seen[0].a1==2);
    GA2T_CHECK(get32(renderer+0x50)==floatBitsOf(1.25f));
    GA2T_CHECK(!guest || env.preserved());
}
#endif

}
int runW423C01127()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        inactive1127(guest,false); inactive1127(guest,true);
        noInput1127(guest); transitioning1127(guest); close1127(guest);
#if GA2_DISC_IS(EIGOU_1)
        category1127(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW423C01127);
}
GA2_END_DISC_NS
