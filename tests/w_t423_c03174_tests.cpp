#include "ga2gen.h"
#include "ga2/data_addr_n1.h"
#include "w_t115_support.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entries[]{0,0x1df5e8,0,0x1e70e8,0x1e0180};
constexpr uint32_t games[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
constexpr uint32_t self=0x900000,record=0x910000,owner=0x920000,target=0x930000;
constexpr uint32_t params=0x940000,shot=0x950000,game=0x960000;
void flight174(bool guest,bool active,bool nearTarget=false)
{
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0xb8,record); put32(record+0x28,owner); put32(owner+0x160,active?1:0);
    put32(owner+0x168,1); put32(record+0x2c,target); put32(record+0x30,params);
    put32(params+0x34,floatBitsOf(100.f)); put32(record+0x20,floatBitsOf(4.f));
    put32(target+0x190,floatBitsOf(10.f)); put32(self+0x90,floatBitsOf(1.f));
    if(nearTarget) {
        // After the first step the target is two units up. The first matrix row points along Z.
        put32(target+0x190,floatBitsOf(1.f)); put32(target+0x194,floatBitsOf(2.f));
        put32(self+0x78,floatBitsOf(-1.f)); put32(self+0x84,floatBitsOf(1.f));
    }
    put32(self+0xb0,shot); put32(shot+0x244,1);
    put32(games[GA2_DISC],game); put32(game+(GA2_DISC_IS(EIGOU_1)?0x4f0:0x450),4);
    put32(game+0x17c,owner);
    put32(kData_AxlBss+0x1da0,0); put32(kData_AxlBss+0x1da8,0);
    env.prepare(); invoke<&C03174>(env,guest,entries[GA2_DISC],gptr<void>(self),0.25f);
    GA2T_CHECK(get32(record)==floatBitsOf(active?1.f:0.f));
    GA2T_CHECK(get32(record+0x10)==0);
    GA2T_CHECK(get32(record+0x24)==floatBitsOf(active?0.25f:0.f));
    GA2T_CHECK(get32(record+0x54)==(active?1u:0u));
    if(active) GA2T_CHECK(get32(self+0xb4)==floatBitsOf(-0.25f));
    GA2T_CHECK(get32(kData_AxlBss+0x1da0)==(nearTarget?1u:0u));
    if(nearTarget) GA2T_CHECK(floatOf(get32(self+0x94))>0.99f);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW423C03174()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { flight174(guest,false); flight174(guest,true); flight174(guest,true,true); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW423C03174);
}
GA2_END_DISC_NS
#endif
