#include "ga2gen.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t42.h"
#include "ga2/bits.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, controller=0x910000, input=0x920000, child=0x930000, table=0x940000, entries=0x950000;
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(kData_Ptr_StateOwner_t104,controller); put32(kData_Word_C03854Source,0xffffffffu);
    put32(self+0x88,0xffffffffu); put32(self+0x70,input); put32(self+0x74,floatBitsOf(8.f));
    put32(input+0x48,entries);
}
void lockedClamp(bool guest,bool high)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(controller+0x48,1); put32(self+0x78,1);
    put32(self+0x50,floatBitsOf(high?100.f:-100.f)); put32(self+0x58,floatBitsOf(high?100.f:-100.f)); put32(self+0x60,2);
    invoke<&AdvMode_CRamblingPointer_vfn_2>(env,guest,kAddr_AdvMode_CRamblingPointer_vfn_2,gptr<void>(self),0.5f);
    GA2T_CHECK(get32(self+0x50)==(high?0x41cf3333u:floatBitsOf(-26.f)));
    GA2T_CHECK(get32(self+0x58)==(high?0x411e6666u:floatBitsOf(-10.f)));
    GA2T_CHECK(get32(self+0x54)==floatBitsOf(-40.f));
    GA2T_CHECK(stubs().seen.empty() && (!guest || env.preserved()));
}
void digitalMovement(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x78,1); put32(self+0x50,floatBitsOf(1.f)); put32(self+0x58,floatBitsOf(3.f)); put32(self+0x60,2);
    put32(input,child); vtableSlot(child,table,8,0,stubAddress(0));
    vtableSlot(child,table,0x40,0,stubAddress(1)); vtableSlot(child,table,0x10,0,stubAddress(2));
    stubs().results[0]={1,0,0}; stubs().results[1]={128,128}; stubs().results[2]={0,0};
    invoke<&AdvMode_CRamblingPointer_vfn_2>(env,guest,kAddr_AdvMode_CRamblingPointer_vfn_2,gptr<void>(self),0.5f);
    GA2T_CHECK(get32(self+0x50)==floatBitsOf(1.f) && get32(self+0x58)==floatBitsOf(7.f));
    GA2T_CHECK(get32(self+0x54)==floatBitsOf(-40.f) && get32(self+0x60)==2);
    GA2T_CHECK(stubs().seen.size()==7);
    if(stubs().seen.size()==7) {
        const uint64_t expected[]={0x1000,0x8000,0x2000,6,7,8,2};
        for(unsigned i=0;i<7;++i) GA2T_CHECK(stubs().seen[i].a0==child && stubs().seen[i].a1==expected[i]);
    }
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW424C03855()
{
    const int before=::ga2test::counters().failures;
    for(bool guest : {false,true}) { lockedClamp(guest,false); lockedClamp(guest,true); digitalMovement(guest); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW424C03855);
}
GA2_END_DISC_NS
