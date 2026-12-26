// Synthetic direct and guest tests for all reachable CUnitFriend vfn_9 state routes.
#include "ga2gen.h"
#include "w_t115_support.h"

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x00940000u, active=0x00950000u, vtable=0x00960000u;
constexpr uint32_t next=0x00970000u;

void prepareLive(Env &env)
{
    clearArena(); env.prepare();
    put32(self+0x360u,active);
    put32(active+0x184u,1u);
    put32(active+0x3ecu,1u);
    put32(active+0x208u,1u);
    put32(self+0x21cu,1u);
    put32(self+8u,vtable);
    put16(vtable+0x28u,static_cast<uint16_t>(-4));
    put32(vtable+0x2cu,stubAddress(0));
    // C02164 exits at its empty vector before dereferencing its target fields.
    put32(self+0x3dcu,0x00980000u);
    put32(self+0x3e0u,0x00980000u);
}

void stopped(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena(); env.prepare();
    put32(self+0x360u,0u); put32(self+0xb58u,0u);
    put32(self+0x238u,0u); put32(self+0x354u,9u); put32(self+0x35cu,8u);
    put32(self+0x720u,7u); put32(self+0x240u,6u);
    invoke<&CUnitFriend_vfn_9>(env,guest,kAddr_CUnitFriend_vfn_9,0.25f,gptr<void>(self));
    GA2T_CHECK(get32(self+0x354u)==0u && get32(self+0x35cu)==0u);
    GA2T_CHECK(get32(self+0x720u)==0u && get32(self+0x240u)==0u);
    GA2T_CHECK(get32(self+0x360u)==self);
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(env.preserved());
}

void advance(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena(); env.prepare();
    put32(self+0x360u,0u); put32(self+0xb58u,0x00990000u);
    put32(self+0x364u,next); put32(self+0x354u,1u); put32(self+0x240u,2u); put32(self+0x720u,3u);
    invoke<&CUnitFriend_vfn_9>(env,guest,kAddr_CUnitFriend_vfn_9,0.5f,gptr<void>(self));
    GA2T_CHECK(get32(self+0x354u)==4u && get32(self+0x360u)==next);
    GA2T_CHECK(get32(self+0x240u)==0u && get32(self+0x720u)==0u);
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(env.preserved());
}

void blocked(bool guest)
{
    Env env; if(!env.ok) return;
    prepareLive(env);
    put32(self+0x22cu,1u); put32(self+0x230u,1u);
    put32(self+0x224u,4u); put32(self+0x228u,4u); put32(self+0xb58u,0u);
    invoke<&CUnitFriend_vfn_9>(env,guest,kAddr_CUnitFriend_vfn_9,0.75f,gptr<void>(self));
    GA2T_CHECK(get32(self+0x354u)==3u);
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(env.preserved());
}

void liveCallback(bool guest)
{
    Env env; if(!env.ok) return;
    prepareLive(env);
    put32(self+0x22cu,0u); put32(self+0x230u,1u);
    invoke<&CUnitFriend_vfn_9>(env,guest,kAddr_CUnitFriend_vfn_9,1.25f,gptr<void>(self));
    GA2T_CHECK(stubs().seen.size()==1u);
    if(!stubs().seen.empty()) {
        GA2T_CHECK(stubs().seen[0].a0==self-4u);
        GA2T_CHECK(stubs().seen[0].f12==floatBitsOf(1.25f));
        GA2T_CHECK(stubs().seen[0].sp==kStack-0x20u-(stubs().seen[0].ra==0x10u?kCalloutGap:0u));
        GA2T_CHECK(get64(kStack-0x18u)==kReturn);
    }
    GA2T_CHECK(env.preserved());
}

void activeIsSelf(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena(); env.prepare();
    put32(self+0x360u,self); put32(self+0xb58u,0u);
    put32(self+0x354u,9u); put32(self+0x35cu,8u); put32(self+0x720u,7u);
    invoke<&CUnitFriend_vfn_9>(env,guest,kAddr_CUnitFriend_vfn_9,0.5f,gptr<void>(self));
    GA2T_CHECK(get32(self+0x354u)==0u && get32(self+0x35cu)==0u);
    GA2T_CHECK(get32(self+0x720u)==0u && get32(self+0x360u)==self);
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(env.preserved());
}
}

int runW471C02113()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        stopped(guest); advance(guest); blocked(guest); liveCallback(guest); activeIsSelf(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW471C02113);
}
GA2_END_DISC_NS
#endif
