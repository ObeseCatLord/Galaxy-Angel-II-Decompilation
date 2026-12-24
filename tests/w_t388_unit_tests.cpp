// Synthetic inactive unit dispatch and directional rejection.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t59.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void unit388(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t object=0x900000, sub=0x910000, vtable=0x920000, result=0x930000;
    constexpr uint32_t subOffset=GA2_DISC_IS(EIGOU_1)?0x764:GA2_FAMILY_IS(A)?0x624:0x684;
    constexpr uint32_t enabled=GA2_DISC_IS(EIGOU_1)?0x184:GA2_FAMILY_IS(A)?0x178:0x180;
    put32(object+enabled,0); put32(object+subOffset,sub);
    vtableSlot(sub,vtable,0x60,-8,stubAddress(0));
    stubs().reset(); stubs().results[0]={result}; put32(result,0x12345678);
#if GA2_DISC_IS(EIGOU_1)
    put32(kData_Flag_C02200,0);
    put32(object+0x974+0x1c,1);
#endif
    env.prepare();
    invoke<&CUnit_vfn_2>(env,guest,kAddr_CUnit_vfn_2,gptr<void>(object),0.25f);
    GA2T_CHECK(get32(result)==0);
    GA2T_CHECK(stubs().seen.size()==1 && stubs().seen[0].a0==sub-8);
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK((get32(object+0x974+0x1c)&1u)==0);
#endif
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void emitter388(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t object=0x900000, source=0x910000, emitter=0x920000;
    constexpr uint32_t config=0x930000, matrix=0x940000;
    put32(emitter+4,matrix); put32(emitter+0x10,floatBitsOf(3.0f));
    put32(matrix+0x00,floatBitsOf(1.0f)); put32(matrix+0x14,floatBitsOf(1.0f));
    put32(matrix+0x28,floatBitsOf(1.0f)); put32(matrix+0x3c,floatBitsOf(1.0f));
    put32(source+0x198,floatBitsOf(-4.0f));
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.0f,0.0f,0.0f,0.0f);
    invoke<&C02161>(env,guest,kAddr_C02161,gptr<void>(object),gptr<void>(source),gptr<void>(emitter),gptr<void>(config));
    GA2T_CHECK(get32(emitter+0x10)==floatBitsOf(3.0f));
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW388Unit()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        unit388(guest);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        emitter388(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW388Unit);
}
GA2_END_DISC_NS
