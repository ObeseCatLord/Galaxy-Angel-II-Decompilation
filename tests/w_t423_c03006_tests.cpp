#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entries[]{0x1c23d0,0x1c69a8,0x1c3e70,0x1cdf98,0x1c7540};
constexpr uint32_t games[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t self=0x900000,owner=0x910000,info=0x920000;
constexpr uint32_t model=0x930000,anim=0x940000,child=0x950000,game=0x960000;
void move006(bool guest,float dt)
{
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x64,model); put32(model+4,anim); put32(self+0x68,info);
    put32(info+0x14,floatBitsOf(2.f)); put32(info+0x1c,floatBitsOf(10.f));
    put32(self+0x94,owner); put32(owner+0x168,1); put32(self+0x9c,child);
    put32(child+(GA2_FAMILY_IS(A)?0x234:0x244),1);
    put32(self+0x78,floatBitsOf(2.f)); put32(self+0x7c,floatBitsOf(3.f));
    put32(self+0x80,floatBitsOf(4.f)); put32(self+0x84,floatBitsOf(1.f));
    put32(games[GA2_DISC],game);
    put32(game+(GA2_DISC_IS(EIGOU_1)?0x4f0:GA2_FAMILY_IS(A)?0x448:0x450),4);
#if GA2_FAMILY_IS(A)
    put32(game+0x54c,1); put32(game+0x178,owner);
#else
    put32(game+0x17c,owner);
#endif
    env.prepare(); invoke<&C03006>(env,guest,entries[GA2_DISC],gptr<void>(self),dt);
    GA2T_CHECK(get32(self+0x6c)==floatBitsOf(2.f));
    GA2T_CHECK(get32(self+0x70)==floatBitsOf(3.f));
    GA2T_CHECK(get32(self+0x74)==floatBitsOf(4.f));
    GA2T_CHECK(get32(self+0x78)==floatBitsOf(2.f+dt));
    GA2T_CHECK(get32(self+0x90)==floatBitsOf(2.f*dt));
    GA2T_CHECK(get32(model+0x40)==floatBitsOf(2.f+dt));
    GA2T_CHECK(get32(model+0x44)==floatBitsOf(3.f));
    GA2T_CHECK(get32(model+0x48)==floatBitsOf(4.f));
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW423C03006()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { move006(guest,0.f); move006(guest,0.25f); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW423C03006);
}
GA2_END_DISC_NS
