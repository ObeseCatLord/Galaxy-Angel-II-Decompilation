#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object=0x900000, owner=0x910000, target=0x920000;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t busy=0x338, active=0x364, health=0x1d0, position=0x180;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t busy=0x378, active=0x3bc, health=0x204, position=0x190;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t busy=0x338, active=0x364, health=0x1d0, position=0x180;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t busy=0x398, active=0x3ec, health=0x208, position=0x190;
#else
constexpr uint32_t busy=0x378, active=0x3bc, health=0x204, position=0x190;
#endif
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(object+0x48,owner); put32(object+0x4c,target); put32(owner+busy,9);
    put32(target+active,1); put32(target+health,10);
    put32(target+position,floatBitsOf(3.f)); put32(target+position+0x0c,floatBitsOf(1.f));
    put32(object+0xa8,floatBitsOf(2.f)); put32(object+0xa4,floatBitsOf(100.f));
    put32(object+0xe0+0x0c,floatBitsOf(1.f)); put32(object+0xf0,floatBitsOf(1.f));
    put32(object+0xfc,floatBitsOf(1.f)); put32(object+0xd0,floatBitsOf(-1.f));
    for(uint32_t i=0;i<4;++i) put32(object+0x60+i*0x14,floatBitsOf(1.f));
}
void lostTarget(bool guest,bool nullTarget)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    if(nullTarget) put32(object+0x4c,0); else put32(target+active,0);
    put32(object+0x90,0x12345678); put32(object+0x94,0x87654321);
    put32(object+0x98,0x11223344); put32(object+0x9c,0xaabbccdd);
    put32(object+0xac,floatBitsOf(0.75f));
    invoke<&C03042>(env,guest,kAddr_C03042,gptr<void>(object),0.25f);
    GA2T_CHECK(get32(owner+busy)==0 && get32(object+0xa0)==4 && get32(object+0xac)==0);
    for(uint32_t i=0;i<4;++i) GA2T_CHECK(get32(object+0xc0+4*i)==get32(object+0x90+4*i));
    GA2T_CHECK(!guest || env.preserved());
}
// On each disc the integer save area starts 0x90 below the incoming stack pointer.
void overlappingBusyFlag()
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return;
    for(unsigned slot=0;slot<9;++slot) {
        setup(env);
        const unsigned reg=slot==8?30:16+slot;
        const uint32_t offset=(slot&1)*4;
        const uint32_t destination=kStack-0x90+8*slot+offset;
        put32(object+0x48,destination-busy);
        put32(object+0x4c,0);
        invoke<&C03042>(env,true,kAddr_C03042,gptr<void>(object),0.25f);
        const uint64_t keep=offset?0xffffffffull:0xffffffff00000000ull;
        GA2T_CHECK(get(env.ctx,reg)==(pattern(reg)&keep));
        GA2T_CHECK(get32(destination)==0 && get32(object+0xa0)==4);
        GA2T_CHECK(get(env.ctx,29)==kStack && env.ctx.pc==kReturn);
    }
}
void moving(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(object+0xac,floatBitsOf(1.f));
    invoke<&C03042>(env,guest,kAddr_C03042,gptr<void>(object),0.f);
    GA2T_CHECK(get32(object+0x90)==floatBitsOf(1.5f));
    GA2T_CHECK(get32(object+0xac)==floatBitsOf(1.f) && get32(owner+busy)==0);
    GA2T_CHECK(get32(object+0x4c)==target);
    GA2T_CHECK(!guest || env.preserved());
}
void arrival(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(object+0xa8,floatBitsOf(1.f)); put32(object+0xac,floatBitsOf(0.9f));
    put32(object+0xb4,0);
    invoke<&C03042>(env,guest,kAddr_C03042,gptr<void>(object),0.25f);
    GA2T_CHECK(get32(object+0xa0)==3 && get32(object+0xac)==0);
    GA2T_CHECK(get32(object+0xa4)==floatBitsOf(2.f));
    GA2T_CHECK(get32(object+0x4c)==target && get32(owner+busy)==0);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW413C03042()
{
    const int before=::ga2test::counters().failures;
    overlappingBusyFlag();
    for(bool guest : {false,true}) { lostTarget(guest,true); lostTarget(guest,false); moving(guest); arrival(guest); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW413C03042);
}
GA2_END_DISC_NS
