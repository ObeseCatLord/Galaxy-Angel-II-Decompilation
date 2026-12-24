#include "ga2gen.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
#if !GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000,target=0x910000,game=0x920000;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t gameSlot=0x2f7070, targetOff=0x360, activeOff=0x3ec, health=0x208, life=0x21c;
constexpr uint32_t fallback=0xb7c,status=0x354,aux=0x720,reset=0x240,animation=0xb50,finished=0xd74,reached=0xda0,previous=0xd80;
#else
constexpr uint32_t gameSlot=GA2_DISC_IS(MUGEN_1)?0x2e8fbc:0x2ea06c, targetOff=0x340,activeOff=0x3bc,health=0x204,life=0x210;
constexpr uint32_t fallback=0xa7c,status=0x334,aux=0x648,reset=0x234,animation=0xa50,finished=0xc74,reached=0xca0,previous=0xc80;
#endif
void invalid409(bool guest,bool useFallback,bool alive)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); put32(gameSlot,game);
    put32(self+fallback,useFallback); put32(self+targetOff+4,target);
    put32(self+status,7); put32(self+status+8,8); put32(self+targetOff+8,9);
    put32(self+aux,9); put32(self+life,alive?1:0); put32(self+reset,4);
    invoke<&C01975>(env,guest,kAddr_C01975,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+status)==(useFallback?4u:0u));
    GA2T_CHECK(get32(self+targetOff)==(useFallback?target:self));
    GA2T_CHECK(get32(self+aux)==(!useFallback && alive?9u:0u));
    GA2T_CHECK(get32(self+reset)==0 && (!guest || env.preserved()));
}
void live409(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(gameSlot,game); put32(self+targetOff,target); put32(target+activeOff,1);
    put32(target+health,5); put32(self+life,1); put32(self+fallback,1);
#if GA2_DISC_IS(EIGOU_1)
    put32(target+0x184,1); put32(target+0x16c,0x14);
#else
    put32(target+0x16c,0xa);
#endif
    put32(self+animation,3); put32(self+aux,3); put32(self+finished,1); put32(self+reached,4);
    invoke<&C01975>(env,guest,kAddr_C01975,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+previous)==3 && get32(self+aux)==0);
    GA2T_CHECK(get32(self+finished)==0 && get32(self+reached)==0);
    GA2T_CHECK(get32(self+targetOff)==target && (!guest || env.preserved()));
}
}
#endif
int runW409Crest()
{
    const int before=::ga2test::counters().failures;
#if !GA2_FAMILY_IS(A)
    for(bool guest:{false,true}) { invalid409(guest,false,true); invalid409(guest,false,false); invalid409(guest,true,true); live409(guest); }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW409Crest);
}
GA2_END_DISC_NS
