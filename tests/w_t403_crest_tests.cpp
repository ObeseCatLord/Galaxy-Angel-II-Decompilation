#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, target=0x910000, anim=0x920000, table=0x930000;
void resetTarget(bool guest, bool fallback)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(self+0x99c,fallback); put32(self+0x300,target);
    put32(self+0x2f4,7); put32(self+0x2f8,8); put32(self+0x5ec,9); put32(self+0x1fc,10);
    invoke<&C06856>(env,guest,kAddr_C06856,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x2f4)==(fallback?4u:0u));
    GA2T_CHECK(get32(self+0x2f8)==(fallback?8u:0u));
    GA2T_CHECK(get32(self+0x2fc)==(fallback?target:self));
    GA2T_CHECK(get32(self+0x5ec)==0 && get32(self+0x1fc)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void animationQuery(bool guest, bool transition)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(self+0x2fc,target); put32(target+0x364,1); put32(target+0x1d0,10);
    put32(self+0x1dc,10); put32(target+0x168,10);
    put32(self+0x970,1); put32(self+0x624,anim);
    put32(self+0x1ec,1); put32(self+0x1f0,1); put32(self+0x1e4,4); put32(self+0x1e8,4);
    vtableSlot(anim,table,0x38,-8,stubAddress(0));
    vtableSlot(anim,table,0x28,-12,stubAddress(1));
    stubs().results[0]={transition?0u:1u}; stubs().peekAddress=self+0x970;
    invoke<&C06856>(env,guest,kAddr_C06856,gptr<void>(self),0.25f);
    GA2T_CHECK(stubs().seen.size()==(transition?2u:1u));
    if(!stubs().seen.empty()) {
        GA2T_CHECK(stubs().seen[0].a0==anim-8 && stubs().seen[0].a1==anim);
        GA2T_CHECK(stubs().seen[0].peek==1 && stubs().seen[0].f21==0x3e800000);
    }
    if(transition && stubs().seen.size()==2) {
        GA2T_CHECK(stubs().seen[1].stub==1 && stubs().seen[1].a0==anim-12);
        GA2T_CHECK(stubs().seen[1].a1==2 && stubs().seen[1].a2==anim);
        GA2T_CHECK(stubs().seen[1].peek==2);
    }
    GA2T_CHECK(get32(self+0x970)==(transition?2u:1u) && get32(self+0x2f4)==3);
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif
int runW403Crest()
{
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) { resetTarget(guest,false); resetTarget(guest,true); animationQuery(guest,false); animationQuery(guest,true); }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW403Crest);
}
GA2_END_DISC_NS
