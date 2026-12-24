// Synthetic unit update cases for t405.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
#if GA2_DISC_IS(EIGOU_1)
void friendUpdate405(bool guest,uint32_t state)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    constexpr uint32_t self=0x900000, sub=0x910000, table=0x920000, result=0x930000;
    put32(self+0x354,state); put32(self+0xb58,0x12345678);
    // The friend-specific update is inactive; the base update calls this slot.
    put32(self+0x160,0); put32(self+0x184,0); put32(self+0x764,sub);
    vtableSlot(sub,table,0x60,4,stubAddress(0)); stubs().results[0]={result}; put32(result,0x55667788);
    invoke<&CUnitFriend_vfn_2_C02118>(env,guest,kAddr_CUnitFriend_vfn_2_C02118,::ga2::gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0xb58)==(state==4 || state==5?1u:0u));
    GA2T_CHECK(get32(result)==0 && stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a0==sub+4);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW405Friend()
{
    const int before=::ga2test::counters().failures;
#if GA2_DISC_IS(EIGOU_1)
    for(bool guest:{false,true}) for(uint32_t state:{0u,3u,4u,5u,6u,0xffffffffu}) friendUpdate405(guest,state);
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW405Friend);
}
GA2_END_DISC_NS

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
#if GA2_FAMILY_IS(A)
using namespace ::t115test;
void crest405(bool guest)
{
    constexpr uint32_t self=0x900000, table=0x920000, animator=0x930000, animTable=0x940000;
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    put32(self+8,table);
    for(uint32_t slot:{0x40u,0x48u,0x50u}) { put16(table+slot,4); put32(table+slot+4,stubAddress(0)); }
    auto update=[&] { env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f); invoke<&CUnitCrestPC_vfn_4>(env,guest,kAddr_CUnitCrestPC_vfn_4,::ga2::gptr<void>(self),0.25f); };
    put32(self+0x2f4,2); update(); GA2T_CHECK(stubs().seen.empty());
    put32(self+0x2f0,1);
    for(uint32_t state:{2u,3u,5u}) {
        stubs().reset(); put32(self+0x2f4,state); put32(self+0x1dc,0); update();
        GA2T_CHECK(stubs().seen.size()==1);
        if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a0==self+4 && stubs().seen[0].f12==floatBitsOf(0.25f));
    }
    stubs().reset(); put32(self+0x2f4,3); put32(self+0x1dc,1); put32(self+0x970,3); put32(self+0x624,animator);
    vtableSlot(animator,animTable,0x38,8,stubAddress(1)); stubs().results[1]={1}; update();
    GA2T_CHECK(stubs().seen.size()==2 && get32(self+0x970)==3);
    if(stubs().seen.size()==2) GA2T_CHECK(stubs().seen[1].a0==animator+8);
    stubs().reset(); put32(self+0x970,3); put16(animTable+0x28,12); put32(animTable+0x2c,stubAddress(2));
    stubs().results[1]={0}; update();
    GA2T_CHECK(get32(self+0x970)==0 && stubs().seen.size()==3);
    if(stubs().seen.size()==3) GA2T_CHECK(stubs().seen[2].a0==animator+12 && stubs().seen[2].a1==0);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW405Crest()
{
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    crest405(false); crest405(true);
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW405Crest);
}
GA2_END_DISC_NS

#include "ga2/data_addr_wave_t207.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
#if !GA2_FAMILY_IS(A)
using namespace ::t115test;
void panel405(bool guest,uint32_t mode)
{
    constexpr uint32_t self=0x900000, game=0x910000, lists=0x940000;
    constexpr uint32_t gameSlots[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
    constexpr uint32_t indirect[]{0x104,0x108,0xd0,0xd4,0xfc,0x100};
    constexpr uint32_t direct[]{0x60,0x84,0xac,0xd8};
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(gameSlots[GA2_DISC],game);
    put32(game+(GA2_DISC_IS(EIGOU_1)?0x4f0:0x450),mode);
    put32(kData_Word_BankNone_t207,0x55667788);
    put32(self+0x130,0x55667788); put32(self+0x134,0x55667788);
    for(uint32_t off:direct) put32(self+off+0x1c,0x101);
    for(uint32_t i=0;i<6;++i) { put32(self+indirect[i],lists+0x100*i); put32(lists+0x100*i+0x1c,0x101); }
    invoke<&C02694>(env,guest,kAddr_C02694,::ga2::gptr<void>(self),0.25f);
    for(uint32_t off:direct) GA2T_CHECK(get32(self+off+0x1c)==(mode<6?0x100u:0x101u));
    for(uint32_t i=0;i<6;++i) GA2T_CHECK(get32(lists+0x100*i+0x1c)==(mode<6?0x100u:0x101u));
    GA2T_CHECK(get32(self+0x130)==0x55667788 && get32(self+0x134)==0x55667788);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW405Panel()
{
    const int before=::ga2test::counters().failures;
#if !GA2_FAMILY_IS(A)
    for(bool guest:{false,true}) for(uint32_t mode:{0u,1u,3u,4u,5u,6u,0xffffffffu}) panel405(guest,mode);
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW405Panel);
}
GA2_END_DISC_NS

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
#if GA2_FAMILY_IS(A)
using namespace ::t115test;
void friendStep405(bool guest)
{
    constexpr uint32_t self=0x900000, table=0x910000, target=0x920000, anchor=0x930000, game=0x940000, candidate=0x950000;
    constexpr uint32_t gameSlot=GA2_DISC_IS(ZETTAI)?0x2cca6c:0x2ce58c;
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    auto update=[&] { env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f); invoke<&CUnitFriend_vfn_4>(env,guest,kAddr_CUnitFriend_vfn_4,::ga2::gptr<void>(self),0.25f); };
    put32(gameSlot,game); vtableSlot(self+8,table,0x28,8,stubAddress(0));
    put32(self+0x2f0,0); put32(self+0x2f4,2); update(); GA2T_CHECK(stubs().seen.empty());
    put32(self+0x2f0,1);
    for(uint32_t state:{2u,4u,5u}) {
        stubs().reset(); put32(self+0x2f4,state); put32(self+0x2f8,7); put32(self+0x2fc,0); put32(self+0x300,0); put32(self+0x1fc,9);
        update();
        GA2T_CHECK(get32(self+0x2f4)==0 && get32(self+0x2f8)==0 && get32(self+0x1fc)==(state==4?9u:0u));
        GA2T_CHECK(get32(self+0x2fc)==self && get32(self+0x300)==self && stubs().seen.empty());
    }
    stubs().reset(); put32(self+0x2f4,4); put32(self+0x168,0); put32(self+0x364,1); put32(self+0x1d0,1);
    put32(self+0x300,anchor); put32(anchor+0x364,1); put32(anchor+0x1d0,1);
    put32(self+0x2fc,target); put32(target+0x168,1); put32(target+0x1dc,0); put32(target+0x2f8,7);
    update();
    GA2T_CHECK(get32(target+0x2f4)==6 && get32(target+0x2f8)==0);
    GA2T_CHECK(get32(target+0x2fc)==self && get32(target+0x300)==self);
    GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a0==self+8 && stubs().seen[0].f12==floatBitsOf(0.25f));
    // Range 1 permits a range-10 candidate when the selected anchor marks its slot.
    stubs().reset(); put32(self+0x168,1); put32(self+0x2f4,4); put32(self+0x2fc,target); put32(self+0x300,anchor);
    put32(game+0x174+3*4,candidate); put32(candidate+0x168,10); put32(candidate+0x364,1); put32(candidate+0x1d0,5);
    put32(candidate+0x680,floatBitsOf(1.f)); put32(candidate+0x180,floatBitsOf(3.f)); put32(candidate+0x184,floatBitsOf(4.f));
    put32(anchor+0x374+3*4,1); put32(self+0x34c,floatBitsOf(6.f)); put32(self+0x304,0);
    update();
    GA2T_CHECK(get32(self+0x2fc)==candidate && get32(self+0x304)==1);
    GA2T_CHECK(floatBitsOf(env.ctx.vu0_q)==floatBitsOf(5.f) && stubs().seen.size()==1);
    // A live target in state 2 reaches its virtual update; an inactive target in
    // state 5 changes back to state 4 after that update.
    stubs().reset(); put32(self+0x2f4,2); put32(self+0x2fc,candidate); update();
    GA2T_CHECK(get32(self+0x2f4)==2 && stubs().seen.size()==1);
    stubs().reset(); put32(self+0x2f4,5); put32(self+0x2fc,target); put32(target+0x364,0);
    put32(self+0x300,anchor); put32(self+0x304,7); update();
    GA2T_CHECK(get32(self+0x2f4)==4 && get32(self+0x2fc)==anchor && get32(self+0x304)==0);
    GA2T_CHECK(stubs().seen.size()==1);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW405FriendStep()
{
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    friendStep405(false); friendStep405(true);
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW405FriendStep);
}
GA2_END_DISC_NS
