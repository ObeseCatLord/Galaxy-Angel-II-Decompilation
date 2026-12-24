// C03800 resolves the first interface handle and resets the selected object.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t104.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
void reset406(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t owner=0x900000, table=0x910000, manager=0x920000;
    constexpr uint32_t slots=0x930000, generations=0x940000, image=0x950000, panel=0x960000;
    constexpr uint32_t slotOffset=GA2_FAMILY_IS(A)?0x84:GA2_DISC_IS(EIGOU_1)?0xb0:0x88;
    constexpr uint32_t imageState=GA2_FAMILY_IS(A)?0x60:0x5c;
    put32(kData_Ptr_HandleTable_t104,table); put32(kData_Ptr_InterfaceMgr_t104,manager);
    put32(table+4,slots); put32(table+8,slots+12); put32(table+0x14,generations);
    put32(manager+4,0x10000); put32(manager+0xc,0x10001); put32(manager+0x10,0x10002);
    put32(generations,1); put32(generations+4,1); put32(generations+8,1);
    put32(slots,owner); put32(slots+4,image); put32(slots+8,panel);
    put32(image+imageState,1); put32(panel+0x58,1);
    put32(owner+0x48,0x7c); put32(owner+0x4c,3); put32(owner+slotOffset,0x105);
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    const auto result=invoke<&C03800>(env,guest,kAddr_C03800);
    GA2T_CHECK(result==0);
    GA2T_CHECK(get32(owner+0x48)==0x40 && get32(owner+0x4c)==0);
    GA2T_CHECK(get32(owner+slotOffset)==(GA2_DISC_IS(EIGOU_1)?0x105u:0u));
    GA2T_CHECK(get32(image+imageState)==0 && get32(panel+0x58)==0);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW406Interface()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) reset406(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW406Interface);
}
GA2_END_DISC_NS
