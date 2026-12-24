// C03609 flag reset, slot release, and downstream visibility updates.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t104.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void reset400(bool guest,uint64_t release)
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
    put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,generations);
    put32(manager+0xc,0x10000); put32(manager+0x10,0x10001);
    put32(generations,1); put32(generations+4,1); put32(slots,image); put32(slots+4,panel);
    put32(image+imageState,1); put32(panel+0x58,1);
    put32(owner+0x48,0x7c); put32(owner+0x4c,3); put32(owner+slotOffset,0x105);
    env.prepare();
    invoke<&C03609>(env,guest,kAddr_C03609,gptr<void>(owner),int64_t(1),release);
    GA2T_CHECK(get32(owner+0x48)==0x40 && get32(owner+0x4c)==0);
    GA2T_CHECK(get32(owner+slotOffset)==(GA2_DISC_IS(EIGOU_1) && release==0 ? 0x105u : 0u));
    GA2T_CHECK(get32(image+imageState)==0 && get32(panel+0x58)==0);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW400Event()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) for (uint64_t release:{0ull,0x100000000ull}) reset400(guest,release);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW400Event);
}
GA2_END_DISC_NS
