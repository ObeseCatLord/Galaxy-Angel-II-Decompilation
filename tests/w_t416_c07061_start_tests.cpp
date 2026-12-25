// The C07061 gate is factored out so it can be checked before integration.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "game/w_t416_c07061_start.h"

#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void gate416(uint32_t live,uint32_t kind,uint32_t repeated,uint32_t playing,
             float initial,float timer,float dt,bool proceeds,float expectedDelay,float expectedTimer)
{
    constexpr uint32_t self=0x900000,owner=0x910000,params=0x920000;
    constexpr uint32_t model=0x930000,animation=0x940000;
    Env env; if (!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x70,owner); put32(owner+0x160,live); put32(owner+0x338,1);
    put32(self+0x74,params); put32(params+4,kind);
    put32(self+0xe4,repeated); put32(self+0xe8,floatBitsOf(initial));
    put32(self+0xec,floatBitsOf(timer)); put32(self+0x68,model);
    put32(model+4,animation); put32(animation,playing);
    env.prepare();
    GA2T_CHECK(effect416::readyToUpdate(gptr<void>(self),dt)==proceeds);
    GA2T_CHECK(get32(self+0xe8)==floatBitsOf(expectedDelay));
    GA2T_CHECK(get32(self+0xec)==floatBitsOf(expectedTimer));
    GA2T_CHECK(get32(self+0xe4)==repeated);
}
void flight416(uint32_t mode)
{
    constexpr uint32_t self=0x900000,model=0x910000,game=0x920000;
    Env env; if (!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x68,model); put32(game+0x448,mode);
    for (uint32_t i=0;i<4;++i) put32(self+0x80+i*0x14,floatBitsOf(1.f));
    put32(self+0xc0,floatBitsOf(100.f)); put32(self+0xc4,floatBitsOf(200.f));
    put32(self+0xc8,floatBitsOf(300.f)); put32(self+0xd0,floatBitsOf(4.f));
    put32(self+0xd4,floatBitsOf(-8.f)); put32(self+0xd8,floatBitsOf(12.f));
    env.prepare();
    effect416::advanceFlight(gptr<void>(self),0.5f,gptr<void>(game));
    GA2T_CHECK(get32(self+0xc0)==floatBitsOf(102.f));
    GA2T_CHECK(get32(self+0xc4)==floatBitsOf(196.f));
    GA2T_CHECK(get32(self+0xc8)==floatBitsOf(306.f));
    GA2T_CHECK(get32(self+0xf8)==mode);
    if (mode) {
        GA2T_CHECK(get32(model+0x40)==floatBitsOf(102.f));
        GA2T_CHECK(get32(model+0x44)==floatBitsOf(196.f));
        GA2T_CHECK(get32(model+0x48)==floatBitsOf(306.f));
    } else {
        const float scale=floatOf(0x3a83126e);
        GA2T_CHECK(get32(model+0x40)==floatBitsOf(102.f*scale));
        GA2T_CHECK(get32(model+0x44)==0);
        GA2T_CHECK(get32(model+0x48)==floatBitsOf(306.f*scale));
    }
}
// Run the registered routine through its call-in entry on both discs.
void entry416(bool guest,uint32_t state,float duration)
{
    constexpr uint32_t self=0x900000,owner=0x910000,params=0x920000;
    constexpr uint32_t flight=0x930000,flightAnim=0x940000,third=0x950000;
    constexpr uint32_t thirdAnim=0x960000,matrix=0x970000,game=0x980000;
    constexpr uint32_t entry=GA2_DISC_IS(ZETTAI)?0x1b0e88:0x1b2928;
    constexpr uint32_t gamePtr=GA2_DISC_IS(ZETTAI)?0x2cca6c:0x2ce58c;
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x70,owner); put32(owner+0x160,1); put32(owner+0x338,1);
    put32(owner+0x168,1); put32(self+0x74,params); put32(params+4,7);
    put32(params+8,matrix); put32(params+0x14,floatBitsOf(duration));
    put32(params+0x20,floatBitsOf(2.f)); put32(self+0x68,flight);
    put32(flight+4,flightAnim); put32(self+0x6c,third); put32(third+4,thirdAnim);
    put32(self+0xdc,state); put32(self+0xe4,1);
    put32(gamePtr,game); put32(game+0x448,4); put32(game+0x54c,1);
    put32(game+0x178,owner);
    for(uint32_t i=0;i<4;++i) {
        put32(matrix+i*0x14,floatBitsOf(1.f));
        put32(self+0x80+i*0x14,floatBitsOf(1.f));
    }
    put32(matrix+0x30,floatBitsOf(10.f)); put32(matrix+0x34,floatBitsOf(20.f));
    put32(matrix+0x38,floatBitsOf(30.f));
    put32(self+0xc0,floatBitsOf(100.f)); put32(self+0xc4,floatBitsOf(200.f));
    put32(self+0xc8,floatBitsOf(300.f)); put32(self+0xd0,floatBitsOf(4.f));
    put32(self+0xd4,floatBitsOf(-8.f)); put32(self+0xd8,floatBitsOf(12.f));
    env.prepare(); invoke<&C07061>(env,guest,entry,0.25f,gptr<void>(self));
    GA2T_CHECK(!guest || env.preserved());
    if(state==0) {
        GA2T_CHECK(get32(self+0xdc)==1);
        GA2T_CHECK(get32(self+0xc0)==floatBitsOf(10.f));
        GA2T_CHECK(get32(self+0xc4)==floatBitsOf(20.f));
        GA2T_CHECK(get32(self+0xc8)==floatBitsOf(30.f));
        GA2T_CHECK(get32(flight+0x40)==floatBitsOf(10.f));
    } else {
        GA2T_CHECK(get32(self+0xc0)==floatBitsOf(101.f));
        GA2T_CHECK(get32(self+0xc4)==floatBitsOf(198.f));
        GA2T_CHECK(get32(self+0xc8)==floatBitsOf(303.f));
        GA2T_CHECK(get32(flight+0x40)==floatBitsOf(101.f));
        GA2T_CHECK(get32(self+0xf0)==floatBitsOf(0.5f));
        GA2T_CHECK(get32(self+0xdc)==(duration<=0.5f?4u:2u));
    }
}

}
int runW416C07061Gate()
{
    const int before=::ga2test::counters().failures;
    // Zettai 1b0ed4-1b0f20 / Mugen-2 1b2974-1b29c0.
    gate416(0,0x23f1,0,0,0.25f,0.f,0.25f,false,0.25f,0.f);
    gate416(1,0x23f1,0,0,0.f,0.f,0.25f,false,0.25f,0.f);
    gate416(1,0x23f1,0,0,0.25f,0.f,0.25f,true,0.5f,0.f);
    // 23f0 uses the separate timer only while animation bit 0 is clear.
    gate416(1,0x23f0,1,0,0.f,0.25f,0.25f,true,0.f,0.5f);
    gate416(1,0x23f0,1,1,0.f,0.25f,0.25f,true,0.f,0.25f);
    // For 23f1, an active animation cancels this frame's delay increment.
    gate416(1,0x23f1,1,1,0.5f,0.f,0.25f,true,0.5f,0.f);
    flight416(0); flight416(2);
    for(bool guest:{false,true}) {
        entry416(guest,0,10.f); entry416(guest,2,10.f); entry416(guest,2,0.5f);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW416C07061Gate);
}
GA2_END_DISC_NS
#endif
