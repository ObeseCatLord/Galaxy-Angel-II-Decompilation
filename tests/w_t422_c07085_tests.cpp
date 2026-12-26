#include "ga2gen.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, model=0x910000, anim=0x920000, owner=0x930000, game=0x940000;
constexpr uint32_t table=0x950000, slots=0x960000, generations=0x970000, node=0x980000, object=0x990000, vt=0x9a0000;
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x64,model); put32(model+4,anim); put32(model+8,0); put32(anim,1);
    put32(self+0x68,owner); put32(self+0x74,1); put32(owner+0x160,1); put32(owner+0x338,0x1234);
    put32(kData_Ptr_Game_t200,game); put32(game+0x448,1); put32(game+0x54c,1);
    for(uint32_t i=0;i<4;++i) put32(owner+0x710+i*0x14,floatBitsOf(1.f));
    put32(owner+0x180,floatBitsOf(2.f)); put32(owner+0x184,floatBitsOf(3.f)); put32(owner+0x188,floatBitsOf(4.f));
    put32(kData_Ptr_HandleTable_t104,table); put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,generations);
    put32(slots,node); put32(slots+4,object); put32(generations,0x40); put32(generations+4,0x41);
    put32(self+0x30,0x00400000); put32(node+0x30,0x00410001);
    put32(object+8,vt); put16(vt+0x18,0x20); put32(vt+0x1c,stubAddress(0));
}
void delay422(bool guest,bool active)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(owner+0x160,active?1:0); put32(self+0x70,floatBitsOf(1.75f)); put32(model+0x10,0x12345678);
    invoke<&C07085>(env,guest,kAddr_C07085,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x70)==floatBitsOf(active?2.f:1.75f));
    GA2T_CHECK(get32(model+0x10)==0x12345678 && stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
void active422(bool guest,bool small,bool expired,bool blocked)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x70,floatBitsOf(2.f)); put32(self+0x6c,expired?1:0);
    put32(owner+0x24c,blocked?1:0); put32(game+0x448,small?0:1); put32(anim,expired?0:1);
    invoke<&C07085>(env,guest,kAddr_C07085,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x70)==floatBitsOf(2.25f));
    GA2T_CHECK(get32(self+0x6c)==1 && get32(self+0x78)==(small?0u:1u));
    if(small) {
        GA2T_CHECK(get32(model+0x10)==0x3a83126e && get32(model+0x24)==0x3a83126e);
        GA2T_CHECK(get32(model+0x44)==0);
    } else {
        GA2T_CHECK(get32(model+0x40)==floatBitsOf(2.f));
        GA2T_CHECK(get32(model+0x44)==floatBitsOf(3.f));
        GA2T_CHECK(get32(model+0x48)==floatBitsOf(4.f));
    }
    const bool queued=expired && !blocked;
    GA2T_CHECK(get32(owner+0x338)==(queued?0u:0x1234u));
    GA2T_CHECK(stubs().seen.size()==(queued?1u:0u));
    if(queued && stubs().seen.size()==1) {
        GA2T_CHECK(stubs().seen[0].a0==object+0x20);
        GA2T_CHECK(stubs().seen[0].f20==0x3f000014u);
    }
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif
int runW422C07085()
{
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) {
        delay422(guest,false); delay422(guest,true);
        for(bool small : {false,true}) {
            active422(guest,small,false,false); active422(guest,small,true,false); active422(guest,small,true,true);
        }
    }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW422C07085);
}
GA2_END_DISC_NS
