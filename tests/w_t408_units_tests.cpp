#include "ga2gen.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t unit=0x900000,game=0x910000,table=0x920000;
void setup408(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
void friend408(bool guest) {
    Env env; if(!env.ok) return; setup408(env);
    put32(unit+0x330,1); put32(unit+0x334,4); vtableSlot(unit+8,table,0x48,-8,stubAddress(0));
    invoke<&Game_UnitFriendUpdate_C07296>(env,guest,kAddr_Game_UnitFriendUpdate_C07296,gptr<void>(unit),0.25f);
    GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a0==unit-8 && stubs().seen[0].f12==floatBitsOf(0.25f));
    put32(unit+0x330,0); stubs().reset();
    invoke<&Game_UnitFriendUpdate_C07296>(env,guest,kAddr_Game_UnitFriendUpdate_C07296,gptr<void>(unit),0.25f);
    GA2T_CHECK(stubs().seen.empty()); GA2T_CHECK(!guest || env.preserved());
}
#endif
#if GA2_DISC_IS(EIGOU_1)
void friend408(bool guest) {
    Env env; if(!env.ok) return; setup408(env);
    put32(unit+0x350,1);
    for(uint32_t state:{4u,5u}) {
        stubs().reset(); put32(unit+0x354,state);
        vtableSlot(unit+8,table,state==4?0x50:0x58,-12,stubAddress(0));
        invoke<&Game_UnitFriendUpdate_C02119>(env,guest,kAddr_Game_UnitFriendUpdate_C02119,gptr<void>(unit),0.125f);
        GA2T_CHECK(stubs().seen.size()==1);
        if(stubs().seen.size()==1) {
            GA2T_CHECK(stubs().seen[0].a0==unit-12 && stubs().seen[0].a1==unit);
            GA2T_CHECK(stubs().seen[0].f12==floatBitsOf(0.125f));
        }
    }
    put32(unit+0x350,0); stubs().reset();
    invoke<&Game_UnitFriendUpdate_C02119>(env,guest,kAddr_Game_UnitFriendUpdate_C02119,gptr<void>(unit),0.125f);
    GA2T_CHECK(stubs().seen.empty()); GA2T_CHECK(!guest || env.preserved());
}
void enemy408(bool guest) {
    Env env; if(!env.ok) return; setup408(env);
    put32(0x2f7070,game); put32(unit+0x350,1); put32(unit+0x354,3);
    put32(unit+0x35c,7); put32(unit+0x720,8); put32(unit+0x360,0); put32(unit+0x238,0);
    invoke<&Game_UnitEnemyUpdate_C02134>(env,guest,kAddr_Game_UnitEnemyUpdate_C02134,gptr<void>(unit),0.25f);
    GA2T_CHECK(get32(unit+0x354)==0 && get32(unit+0x35c)==0 && get32(unit+0x720)==0 && get32(unit+0x360)==unit);
    put32(unit+0x354,4); vtableSlot(unit+8,table,0x50,-4,stubAddress(0)); stubs().reset();
    invoke<&Game_UnitEnemyUpdate_C02134>(env,guest,kAddr_Game_UnitEnemyUpdate_C02134,gptr<void>(unit),0.5f);
    GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a0==unit-4 && stubs().seen[0].f12==floatBitsOf(0.5f));
    GA2T_CHECK(!guest || env.preserved());
}
void enemyReset408(bool guest) {
    constexpr uint32_t selected=0x930000;
    Env env; if(!env.ok) return; setup408(env);
    put32(0x2f7070,game); put32(game+0x5fc,1); put32(game+0x17c,selected);
    put32(selected+0x360,unit); put32(selected+0x720,6);
    put32(unit+0x350,1); put32(unit+0x354,4); put32(unit+0x264,9); put32(unit+0x1b8,7);
    put32(unit+0x250,floatBitsOf(1.f)); put32(unit+0x258,floatBitsOf(3.f));
    invoke<&Game_UnitEnemyUpdate_C02134>(env,guest,kAddr_Game_UnitEnemyUpdate_C02134,gptr<void>(unit),0.25f);
    GA2T_CHECK(get32(unit+0x264)==0 && get32(unit+0x1b8)==0 && get32(unit+0x1d0)==0);
    GA2T_CHECK(get32(unit+0x254)==floatBitsOf(-1.f) && get32(unit+0x25c)==floatBitsOf(3.f));
    GA2T_CHECK(stubs().seen.empty() && (!guest || env.preserved()));
}
#endif
}
int runW408Units() {
    const int before=::ga2test::counters().failures;
#if !GA2_FAMILY_IS(A)
    for(bool guest:{false,true}) {
        friend408(guest);
#if GA2_DISC_IS(EIGOU_1)
        enemy408(guest); enemyReset408(guest);
#endif
    }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW408Units);
}
GA2_END_DISC_NS
