// Event interface hide and immediate-reset paths using synthetic handle slots.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t20.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void event394(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t owner=0x900000, table=0x910000, manager=0x920000;
    constexpr uint32_t slots=0x930000, generations=0x940000;
    constexpr uint32_t image=0x950000, panel=0x960000, effect=0x970000;
    constexpr uint32_t imageState=GA2_FAMILY_IS(A)?0x60:0x5c;
    constexpr uint32_t shift=GA2_DISC_IS(EIGOU_1)?0x18:0;
    put32(kData_Ptr_HandleTable_t104,table); put32(kData_Ptr_InterfaceMgr_t104,manager);
    put32(table+4,slots); put32(table+8,slots+12); put32(table+0x14,generations);
    for (uint32_t i=0;i<3;++i) { put32(manager+4*(i+3),0x10000+i); put32(generations+4*i,1); }
    put32(slots,image); put32(slots+4,panel); put32(slots+8,effect);
    // The suppression flag hides both interface pieces without touching the effect.
    put32(owner+0x48,0x40); put32(image+imageState,1); put32(panel+0x58,1);
    put32(effect+0x1a8+shift,0xfeed);
    env.prepare(); invoke<&C03592>(env,guest,kAddr_C03592,gptr<void>(owner),int64_t(0),int64_t(1));
    GA2T_CHECK(get32(image+imageState)==0 && get32(panel+0x58)==0);
    GA2T_CHECK(get32(effect+0x1a8+shift)==0xfeed);
    GA2T_CHECK(!guest || env.preserved());
    // Bit 1 suppresses the panel; immediate timing clears the selected effect.
    put32(owner+0x48,0x12); put32(image+imageState,1); put32(panel+0x58,1);
    put32(effect+0xe0+shift,0xffffffff); put32(effect+0x1a8+shift,9);
    env.prepare(); invoke<&C03592>(env,guest,kAddr_C03592,gptr<void>(owner),int64_t(0),int64_t(1));
    GA2T_CHECK(get32(image+imageState)==0 && get32(panel+0x58)==0);
    GA2T_CHECK(get32(effect+0x1a8+shift)==0 && get32(effect+0xe0+shift)==0xffffffff);
    GA2T_CHECK(!guest || env.preserved());

    // Exercise both lazy constructors with a real synthetic default heap. Empty
    // interface handles resolve to zero, so neither hide operation changes an object.
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t heaps[]{0x2b6420,0x2d2920,0x2b7f20,0x2e09a0,0x2d39a0};
    seedHeap(heaps[GA2_DISC],0xa00000,0x20000);
    put32(owner+0x48,0x40);
    env.prepare(); invoke<&C03592>(env,guest,kAddr_C03592,gptr<void>(owner),int64_t(0),int64_t(0));
    const uint32_t createdTable=get32(kData_Ptr_HandleTable_t104);
    const uint32_t createdManager=get32(kData_Ptr_InterfaceMgr_t104);
    GA2T_CHECK(createdTable!=0 && createdManager!=0);
    if (createdTable && createdManager) {
        GA2T_CHECK(get32(createdTable+4)!=0 && get32(createdTable+0x14)!=0 && get32(createdTable+0x24)!=0);
        GA2T_CHECK(get32(createdManager)==kData_Vtbl_CIntefaceMgr_2d6150);
        GA2T_CHECK(get32(createdManager+4)==0 && get32(createdManager+0x40)==0);
#if GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(get32(createdManager+0x44)==0);
#endif
    }
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW394Event()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) event394(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW394Event);
}
GA2_END_DISC_NS
