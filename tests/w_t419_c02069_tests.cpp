#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t53.h"
#include "ga2/data_addr_wave_t196.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t owner=0x900000,target=0x910000,record=0x920000;
constexpr uint32_t system=0x930000,bank=0x940000,matrix=0x950000;
constexpr uint32_t object=0x960000,vtable=0x970000,voice=0x980000;
constexpr uint32_t voiceSlots[]={0x2ccfac,0x2e952c,0x2ceacc,0x2f75dc,0x2ea5dc};
#if GA2_FAMILY_IS(A)
constexpr uint32_t listOff=0x9b0,targetOff=0x2fc,timeOff=0x9c4,stateOff=0x970,phaseOff=0x9c0,callbackOff=0x624;
constexpr uint32_t bankTable=0x800,recordSize=0x14;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t listOff=0xba0,targetOff=0x360,timeOff=0xbb4,stateOff=0xb50,phaseOff=0xbb0,callbackOff=0x764;
constexpr uint32_t bankTable=0xea4,recordSize=0x18;
#else
constexpr uint32_t listOff=0xaa0,targetOff=0x340,timeOff=0xab4,stateOff=0xa50,phaseOff=0xab0,callbackOff=0x684;
constexpr uint32_t bankTable=0xcb8,recordSize=0x18;
#endif
void prepare419(Env &env,uint32_t count,int32_t kind)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(owner+listOff+4,record); put32(owner+listOff+8,record+count*recordSize);
    put32(owner+targetOff,target); put32(owner+timeOff,floatBitsOf(0.5f));
    put32(kData_Ptr_GameSystem_t196,system); put32(system+bankTable,bank);
    put32(voiceSlots[GA2_DISC],voice); put32(record+4,matrix); put32(record+8,0);
    put32(bank+4,static_cast<uint32_t>(kind)); put32(record+0x10,floatBitsOf(2.f));
#if GA2_FAMILY_IS(A)
    put32(target+0x168,10); put32(target+0x680,floatBitsOf(0.f));
#else
    put32(target+0x16c,GA2_DISC_IS(EIGOU_1)?0x14:0x0a);
    put32(target+(GA2_DISC_IS(EIGOU_1)?0x7c0:0x6e0),floatBitsOf(0.f));
#endif
    put32(kData_Param_C02066_SPATTACK_MAX_TIME,floatBitsOf(100.f));
}
void empty419(bool guest)
{
    Env env; if (!env.ok) return; prepare419(env,0,4);
    put32(kData_Param_C02066_SPATTACK_MAX_TIME,floatBitsOf(1.f));
    invoke<&C02069>(env,guest,kAddr_C02069,gptr<void>(owner),0.25f);
    GA2T_CHECK(get32(owner+timeOff)==floatBitsOf(0.75f));
    GA2T_CHECK(get32(owner+stateOff)==0 && get32(owner+phaseOff)==0);
    GA2T_CHECK(env.preserved());
}
void timer419(bool guest,int32_t kind,float lower,float upper,float expected)
{
    Env env; if (!env.ok) return; prepare419(env,1,kind);
    if (kind==4) {
        put32(bank+0x10,floatBitsOf(upper)); put32(bank+0x14,floatBitsOf(lower));
    } else {
        put32(bank+0xc,floatBitsOf(upper)); put32(bank+0x10,floatBitsOf(lower));
    }
    invoke<&C02069>(env,guest,kAddr_C02069,gptr<void>(owner),0.25f);
    GA2T_CHECK(get32(owner+timeOff)==floatBitsOf(0.75f));
    GA2T_CHECK(get32(record+0x10)==floatBitsOf(expected));
    GA2T_CHECK(env.preserved());
}
void transition419(bool guest,uint32_t count)
{
    Env env; if (!env.ok) return; prepare419(env,count,3);
    put32(kData_Param_C02066_SPATTACK_MAX_TIME,floatBitsOf(0.5f));
    put32(owner+callbackOff,object); vtableSlot(object,vtable,0x28,12,stubAddress(0));
    invoke<&C02069>(env,guest,kAddr_C02069,gptr<void>(owner),0.25f);
    GA2T_CHECK(get32(owner+timeOff)==floatBitsOf(0.f));
    GA2T_CHECK(get32(owner+stateOff)==3 && get32(owner+phaseOff)==3);
    GA2T_CHECK(stubs().seen.size()==1);
    if (stubs().seen.size()==1) {
        GA2T_CHECK(stubs().seen[0].a0==object+12);
        GA2T_CHECK(stubs().seen[0].a1==3 && stubs().seen[0].a2==object);
    }
    GA2T_CHECK(env.preserved());
}
}
int runW419C02069()
{
    const int before=::ga2test::counters().failures;
    for (bool guest : {false,true}) {
        empty419(guest);
        timer419(guest,4,-10.f,10.f,1.75f);
        timer419(guest,6,5.f,10.f,2.f);
        timer419(guest,7,5.f,10.f,1.75f);
        transition419(guest,0);
        transition419(guest,1);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW419C02069);
}
GA2_END_DISC_NS
