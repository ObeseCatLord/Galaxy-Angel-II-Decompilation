#include "ga2gen.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_n5_d.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, game=0x910000, unit=0x920000, target=0x930000, child=0x940000, table=0x950000, axes=0x960000;
void camera(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    const float coefficients[]={2.7557319e-06f,-1.984127e-04f,8.3333333e-03f,-1.6666667e-01f};
    for(unsigned i=0;i<4;++i) put32(kData_AxlSinCoefs+4*i,floatBitsOf(coefficients[i]));
    put32(kData_Ptr_GameSystem_t196,game);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t selected=0x544, tableOffset=0x174, busy=0x338, unitTarget=0x2fc, model=0x624, pos=0x180, factor=0xad8;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t selected=0x5fc, tableOffset=0x178, busy=0x398, unitTarget=0x360, model=0x764, pos=0x190, factor=0xda8;
#else
    constexpr uint32_t selected=0x554, tableOffset=0x178, busy=0x378, unitTarget=0x340, model=0x684, pos=0x190, factor=0xca8;
#endif
    put32(game+selected,1); put32(game+tableOffset+4,unit); put32(unit+busy,1); put32(unit+unitTarget,target); put32(unit+model,child);
    put32(unit+factor,floatBitsOf(0.5f));
    const float origin[]={10.f,20.f,30.f,1.f}, goal[]={30.f,40.f,50.f,1.f};
    for(unsigned i=0;i<4;++i) { put32(unit+pos+4*i,floatBitsOf(origin[i])); put32(target+pos+4*i,floatBitsOf(goal[i])); }
    put32(axes,floatBitsOf(1.f)); put32(axes+0x14,floatBitsOf(1.f));
    vtableSlot(child,table,0x78,0,stubAddress(0)); stubs().results[0]={axes,axes,axes};
#if !GA2_FAMILY_IS(A)
#if GA2_DISC_IS(EIGOU_1)
    put32(unit+0xd58,0x12345678); put32(unit+0xd6c,0x11223344);
#else
    put32(unit+0xc58,0x12345678); put32(unit+0xc6c,0x11223344);
#endif
#endif
    invoke<&CHyperWeaponCamera_vfn_2>(env,guest,kAddr_CHyperWeaponCamera_vfn_2,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x160)==floatBitsOf(20.f) && get32(self+0x164)==floatBitsOf(30.f) && get32(self+0x168)==floatBitsOf(40.f));
    GA2T_CHECK(get32(self)==floatBitsOf(10.f) && get32(self+4)==floatBitsOf(20.f) && get32(self+8)==floatBitsOf(30.f));
    GA2T_CHECK(stubs().seen.size()==3);
    for(const auto &call:stubs().seen) GA2T_CHECK(call.a0==child);
#if !GA2_FAMILY_IS(A)
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(unit+0xd54)==0x12345678 && get32(unit+0xd68)==0x11223344);
#else
    GA2T_CHECK(get32(unit+0xc54)==0x12345678 && get32(unit+0xc68)==0x11223344);
#endif
#endif
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW424C02744()
{
    const int before=::ga2test::counters().failures;
    for(bool guest : {false,true}) camera(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW424C02744);
}
GA2_END_DISC_NS
