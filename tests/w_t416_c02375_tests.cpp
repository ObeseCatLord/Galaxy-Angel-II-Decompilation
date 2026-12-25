#include "ga2gen.h"
#include "w_t115_support.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entries[]{0,0x1a1200,0,0x1a6708,0x1a1d88};
constexpr uint32_t games[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
constexpr uint32_t self=0x900000,owner=0x910000,target=0x920000,info=0x930000,game=0x940000;
void state375(bool guest,int state,float initial=1.f)
{
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(games[GA2_DISC],game); put32(game+(GA2_DISC_IS(EIGOU_1)?0x4f0:0x450),4);
    put32(self+0xfc,state); put32(self+0xe8,floatBitsOf(initial));
    put32(self+0xec,floatBitsOf(2.f)); put32(self+0xc0,floatBitsOf(1.f));
    put32(self+0x64,info); put32(info+0x1c,floatBitsOf(4.f));
    put32(self+0xf0,owner); put32(self+0xf4,target);
    put32(self+0xd0,floatBitsOf(4.f)); put32(target+0x190,floatBitsOf(10.f));
    env.prepare(); invoke<&C02375>(env,guest,entries[GA2_DISC],0.25f,gptr<void>(self),uint64_t(0));
    if(state==0 && initial==0.25f) {
        GA2T_CHECK(get32(self+0xfc)==2);
        GA2T_CHECK(get32(self+0xe8)==floatBitsOf(0.5f));
        GA2T_CHECK(get32(self+0xec)==floatBitsOf(0.5f));
        GA2T_CHECK(!guest || env.preserved());
        return;
    }
    GA2T_CHECK(get32(self+0xe8)==floatBitsOf(0.75f));
    GA2T_CHECK(get32(self+0xfc)==static_cast<uint32_t>(state));
    if(state==0) {
        GA2T_CHECK(get32(self+0x70)==floatBitsOf(1.f));
        GA2T_CHECK(get32(self+0xc4)==0);
        GA2T_CHECK(get32(self+0xc0)==0x3f4ccccc);
        GA2T_CHECK(get32(self+0xd0)==floatBitsOf(4.f));
    } else if(state==1) {
        GA2T_CHECK(get32(self+0xc0)==floatBitsOf(5.f));
        GA2T_CHECK(get32(self+0xf8)==0);
    } else GA2T_CHECK(get32(self+0xc0)==floatBitsOf(1.f));
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW416C02375()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        for(int state:{0,1,2}) state375(guest,state);
        state375(guest,0,0.25f);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW416C02375);
}
GA2_END_DISC_NS
#endif
