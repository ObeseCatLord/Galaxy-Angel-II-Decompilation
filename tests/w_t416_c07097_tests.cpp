#include "ga2gen.h"
#include "w_t115_support.h"

#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entry=GA2_DISC_IS(ZETTAI)?0x1b6c30:0x1b86d0;
constexpr uint32_t gate=GA2_DISC_IS(ZETTAI)?0x7eb554:0x7ed1e4;
constexpr uint32_t gameSlot=GA2_DISC_IS(ZETTAI)?0x2cca6c:0x2ce58c;
constexpr uint32_t rootSlot=GA2_DISC_IS(ZETTAI)?0x2b6640:0x2b8140;
constexpr uint32_t self=0x900000,owner=0x910000,model=0x920000,anim=0x930000;
constexpr uint32_t target=0x940000,game=0x950000,root=0x960000,table=0x970000,manager=0x980000;
void gate97(bool guest,uint32_t value)
{
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(gate,value); put32(self+0x74,0);
    env.prepare(); invoke<&C07097>(env,guest,entry,0.5f,gptr<void>(self));
    GA2T_CHECK(get32(self+0x74)==(value==2?1u:0u));
    GA2T_CHECK(get32(gate)==(value==2?2u:1u));
    GA2T_CHECK(!guest || env.preserved());
}
void display97(bool guest,uint32_t mode)
{
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x74,1); put32(self+0x78,1); put32(self+0x64,model);
    put32(model+4,anim); put32(anim,1); put32(self+0x68,owner); put32(owner+0x160,0);
    put32(self+0x6c,target); put32(target+0x180,floatBitsOf(100.f));
    put32(target+0x184,floatBitsOf(200.f)); put32(target+0x188,floatBitsOf(300.f));
    put32(gameSlot,game); put32(game+0x448,mode); put32(rootSlot,root);
    put32(root+0xc,table); put32(table+mode*4,manager);
    for(uint32_t i=0;i<4;++i) put32(manager+0x60+i*0x14,floatBitsOf(1.f));
    env.prepare(); invoke<&C07097>(env,guest,entry,0.25f,gptr<void>(self));
    GA2T_CHECK(get32(self+0x7c)==mode);
    if(mode) {
        GA2T_CHECK(get32(model+0x40)==floatBitsOf(100.f));
        GA2T_CHECK(get32(model+0x44)==floatBitsOf(200.f));
        GA2T_CHECK(get32(model+0x48)==floatBitsOf(300.f));
    } else {
        const float scale=floatOf(0x3a83126e);
        GA2T_CHECK(get32(model+0x40)==floatBitsOf(100.f*scale));
        GA2T_CHECK(get32(model+0x44)==0);
        GA2T_CHECK(get32(model+0x48)==floatBitsOf(300.f*scale));
    }
    GA2T_CHECK(get32(self+0x80)==0 && get32(self+0x84)==0 && get32(self+0x88)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void pulse97(bool guest,uint32_t prior,float time)
{
    constexpr uint32_t info=0x990000;
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x74,1); put32(self+0x78,1); put32(self+0x64,model);
    put32(model+4,anim); put32(anim,1); put32(anim+4,floatBitsOf(time));
    put32(self+0x68,owner); put32(owner+0x160,0); put32(owner+0x168,1);
    put32(self+0x6c,target); put32(self+0x70,info); put32(info+0x1c,15);
    put32(self+0x80,prior>=1); put32(self+0x84,prior>=2);
    put32(gameSlot,game); put32(game+0x448,0); put32(game+0x54c,1);
    put32(rootSlot,root); put32(root+0xc,table); put32(table,manager);
    for(uint32_t i=0;i<4;++i) put32(manager+0x60+i*0x14,floatBitsOf(1.f));
    env.prepare(); invoke<&C07097>(env,guest,entry,0.f,gptr<void>(self));
    GA2T_CHECK(get32(self+0x80)==(prior>=1 || time>=floatOf(0x40599999)));
    GA2T_CHECK(get32(self+0x84)==(prior>=2 || (prior==1 && time>=floatOf(0x408ccccc))));
    GA2T_CHECK(get32(self+0x88)==(prior==2 && time>=floatOf(0x40accccc)));
    GA2T_CHECK(!guest || env.preserved());
}

}
int runW416C07097()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        for(uint32_t gateValue:{0u,1u,2u,3u}) gate97(guest,gateValue);
        display97(guest,0); display97(guest,2);
        pulse97(guest,0,3.f); pulse97(guest,0,6.f);
        pulse97(guest,1,6.f); pulse97(guest,2,6.f);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW416C07097);
}
GA2_END_DISC_NS
#endif
