#include "ga2gen.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if !GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, model=0x910000, info=0x920000, owner=0x930000;
constexpr uint32_t target=0x940000, game=0x950000, vectors=0x960000, markers=0x970000;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t gameMode=0x4f0, active=0x3ec, health=0x208, ownerTime=0xb84, ownerScale=0x2d8;
#else
constexpr uint32_t gameMode=0x450, active=0x3bc, health=0x204, ownerTime=0xa84, ownerScale=0x2c4;
#endif
void setup413(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(kData_Ptr_Game_t200,game); put32(game+gameMode,4); put32(game+0x178,owner);
    put32(self+0x64,model); put32(self+0xd4,info); put32(self+0xd8,owner);
    put32(self+0xdc,target); put32(self+0xe0,vectors); put32(self+0xe4,markers);
    put32(self+0xfc,1); put32(self+0xd0,floatBitsOf(8.f));
    put32(self+0xc0,floatBitsOf(1.f)); put32(vectors,floatBitsOf(10.f));
    put32(target+active,1); put32(target+health,10); put32(owner+ownerScale,floatBitsOf(1.f));
    put32(owner+ownerTime+4,floatBitsOf(1.f)); put32(info+0x34,floatBitsOf(30.f));
    put32(info+0xc4,floatBitsOf(10.f));
    for(uint32_t i=0;i<4;++i) put32(self+0x80+i*0x14,floatBitsOf(1.f));
}
void delayed413(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup413(env);
    put32(self+0xf4,floatBitsOf(0.125f)); put32(self+0x70,floatBitsOf(9.f));
    put32(model+0x10,0x12345678);
    invoke<&C03138>(env,guest,kAddr_C03138,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0xf4)==floatBitsOf(-0.125f));
    GA2T_CHECK(get32(self+0x70)==floatBitsOf(9.f) && get32(model+0x10)==0x12345678);
    GA2T_CHECK(!guest || env.preserved());
}
void movement413(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup413(env);
    invoke<&C03138>(env,guest,kAddr_C03138,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x70)==floatBitsOf(2.f));
    GA2T_CHECK(get32(model+0x40)==floatBitsOf(2.f));
    GA2T_CHECK(get32(self+0x100)==floatBitsOf(0.25f) && get32(self+0xf0)==0);
    GA2T_CHECK(get32(self+0xe8)==0 && get32(self+0xec)==0);
    GA2T_CHECK(!guest || env.preserved());
#if GA2_DISC_IS(MUGEN_1)
    // Use distinguishable quiet NaNs to check the destination of each position add.
    setup413(env);
    for(unsigned i=0;i<3;++i) {
        put32(self+0x70+4*i,0xffc00011u);
        put32(self+0xc0+4*i,0x7fc00022u);
    }
    invoke<&C03138>(env,guest,kAddr_C03138,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x70)==0xffc00011u && get32(self+0x74)==0xffc00011u);
    GA2T_CHECK(get32(self+0x78)==0x7fc00022u && (!guest || env.preserved()));
#endif
}
}
#endif
int runW413C03138()
{
    const int before=::ga2test::counters().failures;
#if !GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) { delayed413(guest); movement413(guest); }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW413C03138);
}
GA2_END_DISC_NS
