#include "ga2gen.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t unit=0x900000,target=0x910000,game=0x920000,vt=0x930000;
void setup402(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
#if GA2_DISC_IS(EIGOU_1)
void attack402(bool guest) {
    Env env; if(!env.ok) return; setup402(env);
    put32(unit+0x360,target); put32(target+0x184,1); put32(target+0x3ec,1); put32(target+0x208,5);
    put32(unit+0x21c,1); put32(unit+0x22c,1); put32(unit+0x230,1); put32(unit+0x224,4); put32(unit+0x228,4);
    invoke<&CUnitEnemy_vfn_9>(env,guest,kAddr_CUnitEnemy_vfn_9,gptr<void>(unit),0.25f);
    GA2T_CHECK(get32(unit+0x354)==3 && stubs().seen.empty());
    put32(unit+0x228,3); vtableSlot(unit+8,vt,0x28,-8,stubAddress(0));
    invoke<&CUnitEnemy_vfn_9>(env,guest,kAddr_CUnitEnemy_vfn_9,gptr<void>(unit),0.25f);
    GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0)==unit-8 && stubs().seen[0].f12==floatBitsOf(0.25f));
    put32(target+0x184,0); put32(unit+0x238,0); put32(unit+0x35c,5); put32(unit+0x720,9); put32(unit+0x240,7);
    invoke<&CUnitEnemy_vfn_9>(env,guest,kAddr_CUnitEnemy_vfn_9,gptr<void>(unit),0.25f);
    GA2T_CHECK(get32(unit+0x354)==0 && get32(unit+0x35c)==0 && get32(unit+0x720)==0);
    GA2T_CHECK(get32(unit+0x360)==unit && get32(unit+0x240)==0);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
void enemy402(bool guest) {
    Env env; if(!env.ok) return; setup402(env);
    put32(GA2_DISC_IS(MUGEN_1)?0x2e8fbc:0x2ea06c,game);
    put32(unit+0x330,1); put32(unit+0x334,3); put32(unit+0x340,target);
    put32(unit+0x33c,4); put32(unit+0x234,5); put32(unit+0x22c,0);
    invoke<&Game_UnitEnemyUpdate_C07297>(env,guest,kAddr_Game_UnitEnemyUpdate_C07297,gptr<void>(unit),0.25f);
    GA2T_CHECK(get32(unit+0x334)==0 && get32(unit+0x33c)==0 && get32(unit+0x340)==unit && get32(unit+0x234)==0);
    put32(unit+0x330,0); put32(unit+0x334,8);
    invoke<&Game_UnitEnemyUpdate_C07297>(env,guest,kAddr_Game_UnitEnemyUpdate_C07297,gptr<void>(unit),0.25f);
    GA2T_CHECK(get32(unit+0x334)==8);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
#if GA2_FAMILY_IS(A)
void crest402(bool guest) {
    Env env; if(!env.ok) return; setup402(env);
    put32(unit+0x2f0,1); put32(unit+0x2f4,2); put32(unit+0x1dc,0);
    vtableSlot(unit+8,vt,0x40,-12,stubAddress(0));
    invoke<&Game_UnitCrestUpdate_C06854>(env,guest,kAddr_Game_UnitCrestUpdate_C06854,gptr<void>(unit),0.25f);
    GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0)==unit-12 && stubs().seen[0].f12==floatBitsOf(0.25f));
    put32(unit+0x2f0,0); stubs().reset();
    invoke<&Game_UnitCrestUpdate_C06854>(env,guest,kAddr_Game_UnitCrestUpdate_C06854,gptr<void>(unit),0.25f);
    GA2T_CHECK(stubs().seen.empty()); GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW402Unit() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
#if GA2_DISC_IS(EIGOU_1)
        attack402(guest);
#elif GA2_FAMILY_IS(B)
        enemy402(guest);
#else
        crest402(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW402Unit);
}
GA2_END_DISC_NS
