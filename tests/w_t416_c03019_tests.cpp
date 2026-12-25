#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entries[]{0x1c3a70,0x1c80d8,0x1c5510,0x1cf700,0x1c8c70};
constexpr uint32_t gameSlots[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t self=0x900000,owner=0x910000,target=0x920000,info=0x930000;
constexpr uint32_t model=0x940000,child=0x950000,game=0x960000;
void inactive3019(bool guest)
{
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0xdc,owner); put32(self+0xb0,floatBitsOf(9.f));
    put32(self+0xd4,floatBitsOf(2.f)); put32(owner+0x160,0);
    env.prepare(); invoke<&C03019>(env,guest,entries[GA2_DISC],0.25f,gptr<void>(self));
    GA2T_CHECK(get32(self+0xb0)==floatBitsOf(9.f));
    GA2T_CHECK(get32(self+0xd4)==floatBitsOf(2.f));
    GA2T_CHECK(!guest || env.preserved());
}
void flight3019(bool guest,bool steer)
{
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0xdc,owner); put32(owner+0x160,1); put32(owner+0x168,1);
    put32(self+0xe0,target); put32(self+0xe4,info); put32(info+0x28,floatBitsOf(3.f));
    put32(info+0x30,floatBitsOf(5.f)); put32(info+0x34,floatBitsOf(1.f));
    put32(target+(GA2_FAMILY_IS(A)?0x180:0x190),floatBitsOf(100.f));
    put32(self+0x64,model); put32(self+0xe8,child);
    put32(child+(GA2_FAMILY_IS(A)?0x234:0x244),1);
    put32(self+0x90,floatBitsOf(1.f)); put32(self+0xd0,floatBitsOf(4.f));
    put32(self+0xb0,floatBitsOf(10.f)); put32(self+0xd4,floatBitsOf(steer?0.f:2.5f));
    for(uint32_t i=0;i<4;++i) put32(self+0x70+i*0x14,floatBitsOf(1.f));
    put32(gameSlots[GA2_DISC],game);
    put32(game+(GA2_DISC_IS(EIGOU_1)?0x4f0:GA2_FAMILY_IS(A)?0x448:0x450),4);
#if GA2_FAMILY_IS(A)
    put32(game+0x54c,1); put32(game+0x178,owner);
#else
    put32(game+0x17c,owner);
#endif
    env.prepare(); invoke<&C03019>(env,guest,entries[GA2_DISC],0.25f,gptr<void>(self));
    GA2T_CHECK(get32(self+0xc0)==floatBitsOf(10.f));
    GA2T_CHECK(get32(self+0xb0)==floatBitsOf(11.f));
    GA2T_CHECK(get32(self+0xa0)==floatBitsOf(11.f));
    GA2T_CHECK(get32(self+0xd4)==floatBitsOf(steer?0.25f:2.75f));
    GA2T_CHECK(get32(self+0xd0)==floatBitsOf(4.f));
    GA2T_CHECK(get32(self+0x100)==0);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW416C03019()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { inactive3019(guest); flight3019(guest,false); flight3019(guest,true); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW416C03019);
}
GA2_END_DISC_NS
