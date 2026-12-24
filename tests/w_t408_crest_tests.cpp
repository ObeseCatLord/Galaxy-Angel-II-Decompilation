#include "ga2gen.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
#if !GA2_FAMILY_IS(A)
constexpr uint32_t unit=0x900000,unitTable=0x910000,animator=0x920000,animTable=0x930000;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t active=0x350,state=0x354,health=0x21c,animatorOff=0x764,animation=0xb50;
constexpr uint32_t slot4=0x50,slot5=0x58;
#else
constexpr uint32_t active=0x330,state=0x334,health=0x210,animatorOff=0x684,animation=0xa50;
constexpr uint32_t slot4=0x48,slot5=0x50;
#endif
void setupCrest408(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(unit+active,1); put32(unit+animatorOff,animator);
    vtableSlot(unit+8,unitTable,slot4,-8,stubAddress(0));
    vtableSlot(unit+8,unitTable,slot5,4,stubAddress(0));
    vtableSlot(animator,animTable,0x38,-4,stubAddress(1));
    vtableSlot(animator,animTable,0x28,12,stubAddress(2));
}
void crest408(bool guest,uint32_t action,uint32_t initialAnimation,uint64_t ready,uint32_t expectedAnimation) {
    Env env; if(!env.ok) return; setupCrest408(env);
    put32(unit+state,action); put32(unit+health,1); put32(unit+animation,initialAnimation);
    stubs().results[1]={ready};
    invoke<&Game_UnitCrestPCUpdate_C01974>(env,guest,kAddr_Game_UnitCrestPCUpdate_C01974,gptr<void>(unit),0.25f);
    GA2T_CHECK(get32(unit+animation)==expectedAnimation);
    GA2T_CHECK(stubs().seen.size()==(expectedAnimation==initialAnimation?2u:3u));
    if(stubs().seen.size()>=2) {
        GA2T_CHECK(stubs().seen[0].a0==(action==4?unit-8:unit+4));
        GA2T_CHECK(stubs().seen[0].f12==floatBitsOf(0.25f));
        GA2T_CHECK(stubs().seen[1].a0==animator-4 && stubs().seen[1].a1==animator);
    }
    if(stubs().seen.size()==3) {
        GA2T_CHECK(stubs().seen[2].a0==animator+12 && stubs().seen[2].a1==expectedAnimation);
        GA2T_CHECK(stubs().seen[2].a2==animator);
    }
    GA2T_CHECK(!guest || env.preserved());
}
void crestInactive408(bool guest) {
    Env env; if(!env.ok) return; setupCrest408(env);
    put32(unit+active,0); put32(unit+state,4); put32(unit+animation,3);
    invoke<&Game_UnitCrestPCUpdate_C01974>(env,guest,kAddr_Game_UnitCrestPCUpdate_C01974,gptr<void>(unit),1.f);
    GA2T_CHECK(stubs().seen.empty() && get32(unit+animation)==3);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW408Crest() {
    const int before=::ga2test::counters().failures;
#if !GA2_FAMILY_IS(A)
    for(bool guest:{false,true}) {
        crestInactive408(guest);
        crest408(guest,4,1,0,2);
        crest408(guest,5,3,0,0);
        crest408(guest,5,3,1,3);
    }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW408Crest);
}
GA2_END_DISC_NS
