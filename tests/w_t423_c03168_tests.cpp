#include "ga2gen.h"
#include "w_t115_support.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entries[]{0,0x1dee30,0,0x1e6910,0x1df9c8};
constexpr uint32_t games[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
constexpr uint32_t self=0x900000,owner=0x910000,target=0x920000,attachment=0x930000;
constexpr uint32_t vtable=0x940000,game=0x950000,map=0x960000;
void waiting168(bool guest,uint32_t state,int16_t adjustment=12)
{
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x68,owner); put32(self+0x78,state);
    put32(owner+(GA2_DISC_IS(EIGOU_1)?0x764:0x684),attachment);
    vtableSlot(attachment,vtable,0x38,adjustment,stubAddress(0)); stubs().results[0]={1};
    for(uint32_t off:{0x250u,0x254u,0x25cu,0x264u}) put32(owner+off,floatBitsOf(9.f));
    env.prepare(); invoke<&C03168>(env,guest,entries[GA2_DISC],gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x78)==state);
    GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1) {
        GA2T_CHECK(stubs().seen[0].a0==attachment+static_cast<uint32_t>(adjustment));
        GA2T_CHECK(stubs().seen[0].a1==attachment);
        GA2T_CHECK(stubs().seen[0].a2==pattern(6));
        GA2T_CHECK(stubs().seen[0].a3==pattern(7));
    }
    if(state==0 && GA2_DISC_IS(EIGOU_1))
        for(uint32_t off:{0x250u,0x254u,0x25cu,0x264u}) GA2T_CHECK(get32(owner+off)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void movement168(bool guest)
{
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x78,1); put32(self+0x68,owner); put32(self+0x6c,target); put32(self+0x70,target);
    put32(self+0x84,floatBitsOf(10.f)); put32(owner+0x190,floatBitsOf(3.f));
    put32(owner+(GA2_DISC_IS(EIGOU_1)?0x3a0:0x380),1);
    put32(games[GA2_DISC],game); put32(game+(GA2_DISC_IS(EIGOU_1)?0x5c0:0x520),map);
    env.prepare(); invoke<&C03168>(env,guest,entries[GA2_DISC],gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x78)==1); GA2T_CHECK(get32(self+0x7c)==floatBitsOf(0.25f));
    GA2T_CHECK(get32(self+0x80)==floatBitsOf(3.f));
    GA2T_CHECK(get32(owner+(GA2_DISC_IS(EIGOU_1)?0x3a0:0x380))==0);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW423C03168()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { waiting168(guest,0); waiting168(guest,2); waiting168(guest,0,-16); movement168(guest); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW423C03168);
}
GA2_END_DISC_NS
#endif
