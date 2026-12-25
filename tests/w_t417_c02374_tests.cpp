#include "ga2gen.h"
#include "ga2/data_addr_wave_t197.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
#if !GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, owner=0x910000, target=0x920000, config=0x930000, game=0x940000;
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0xf0,owner); put32(self+0xf4,target); put32(self+0x64,config);
    put32(kData_Ptr_ModelOwner_t197,game);
#if GA2_DISC_IS(EIGOU_1)
    put32(game+0x4f0,4);
#else
    put32(game+0x450,4);
#endif
    put32(owner+0x168,1); put32(game+0x17c,owner);
    put32(self+0xec,floatBitsOf(5.f)); put32(self+0xe8,floatBitsOf(2.f));
}
void move(bool guest,bool special)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x70,floatBitsOf(1.f)); put32(self+0x74,floatBitsOf(2.f));
    put32(self+0x78,floatBitsOf(3.f)); put32(self+0x7c,floatBitsOf(1.f));
    put32(self+0xd0,floatBitsOf(2.f)); put32(self+0xdc,floatBitsOf(2.f));
    put32(target+0x190,floatBitsOf(11.5f)); put32(target+0x194,floatBitsOf(2.f));
    put32(target+0x198,floatBitsOf(3.f)); put32(target+0x19c,floatBitsOf(1.f));
    put32(config+0x1c,floatBitsOf(4.f));
    if(special) {
        constexpr uint32_t selected=0x950000;
        put32(game+0x180,selected);
#if GA2_DISC_IS(EIGOU_1)
        put32(game+0x5fc,2); put32(selected+0x3ec,1); put32(selected+0x360,owner);
        put32(owner+0x3ec,1); put32(selected+0xd74,1); put32(config+0x44,floatBitsOf(6.f));
#else
        put32(game+0x554,2); put32(selected+0x3bc,1); put32(selected+0x340,owner);
        put32(owner+0x3bc,1); put32(selected+0xc74,1); put32(config+0x40,floatBitsOf(6.f));
#endif
    }
    invoke<&C02374>(env,guest,kAddr_C02374,gptr<void>(self),uint64_t(0),0.25f);
    GA2T_CHECK(get32(self+0xc4)==floatBitsOf(1.f));
    GA2T_CHECK(get32(self+0x70)==floatBitsOf(1.5f) && get32(self+0xb0)==floatBitsOf(1.5f));
    GA2T_CHECK(get32(self+0xd0)==floatBitsOf(special?6.5f:4.5f));
    GA2T_CHECK(get32(self+0xe8)==floatBitsOf(1.75f) && get32(self+0xfc)==0);
    GA2T_CHECK(get32(self+0xc0)==floatBitsOf(1.f) && get32(self+0xf8)==0x3f860a91u);
    GA2T_CHECK(!guest || env.preserved());
}
void fading(bool guest,uint32_t state)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0xfc,state); put32(self+0xec,floatBitsOf(3.f));
    put32(self+0xf8,floatBitsOf(7.f)); put32(self+0xc0,floatBitsOf(2.f));
    invoke<&C02374>(env,guest,kAddr_C02374,gptr<void>(self),uint64_t(0),0.25f);
    GA2T_CHECK(get32(self+0xe8)==floatBitsOf(1.75f) && get32(self+0xfc)==state);
    if(state==1) GA2T_CHECK(get32(self+0xf8)==0 && get32(self+0xc0)==floatBitsOf(5.f));
    else GA2T_CHECK(get32(self+0xf8)==floatBitsOf(7.f) && get32(self+0xc0)==floatBitsOf(2.f));
    GA2T_CHECK(stubs().seen.empty() && (!guest || env.preserved()));
}
}
#endif
int runW417C02374()
{
    const int before=::ga2test::counters().failures;
#if !GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) { move(guest,false); move(guest,true); fading(guest,1); fading(guest,2); }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW417C02374);
}
GA2_END_DISC_NS
