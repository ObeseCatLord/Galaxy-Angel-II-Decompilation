#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t104.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void event401(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    constexpr uint32_t owner=0x900000, table=0x910000, manager=0x920000, event=0x930000;
    constexpr uint32_t slots=0x940000, generations=0x950000, objects=0x960000;
    constexpr uint32_t image=objects+0x1000, panel=objects+0x2000, effect=objects+0x3000;
    constexpr uint32_t scene=objects+0x4000, flag=objects+0x5000, flagged=objects+0x6000;
    put32(kData_Ptr_HandleTable_t104,table); put32(kData_Ptr_InterfaceMgr_t104,manager);
    put32(kData_Ptr_EventMode_t104,event);
    put32(table+4,slots); put32(table+8,slots+32); put32(table+0x14,generations);
    for (uint32_t i=0;i<8;++i) put32(generations+4*i,1);
    put32(slots,objects); put32(slots+4,image); put32(slots+8,panel); put32(slots+12,effect);
    put32(slots+16,scene); put32(slots+20,flag); put32(slots+24,flagged);
    put32(manager+8,0x10000); put32(manager+12,0x10001); put32(manager+16,0x10002);
    put32(manager+20,0x10003); put32(manager+24,0x10005);
    put32(event+0x14,0x10004); put32(event+0x20,0x10006);
    put32(objects+0x70,0xffffffffu);
    put32(owner+0x48,0x40); put32(owner+0x4c,3);
    invoke<&C03591>(env,guest,kAddr_C03591,gptr<void>(owner),uint64_t(0x100000000ull));
    GA2T_CHECK((get32(owner+0x48)&0x42)==0x42 && get32(owner+0x4c)==3);
    GA2T_CHECK((get32(scene+0x48)&4)!=0 && (get32(flag+0x48)&1)!=0);
    invoke<&C03591>(env,guest,kAddr_C03591,gptr<void>(owner),uint64_t(0));
    GA2T_CHECK((get32(owner+0x48)&0x42)==0x40 && get32(owner+0x4c)==1);
    GA2T_CHECK((get32(scene+0x48)&4)==0 && (get32(flag+0x48)&1)==0);
    put32(flagged+0x4c,4); put32(flagged+0x50,7); put32(flagged+0x58,0);
    put32(owner+0x48,0);
    invoke<&C03611>(env,guest,kAddr_C03611,gptr<void>(owner));
    GA2T_CHECK((get32(owner+0x48)&0x40)!=0);
    GA2T_CHECK(get32(flagged+0x4c)==0 && get32(flagged+0x50)==0xffffffffu);
    constexpr uint32_t reset=GA2_FAMILY_IS(A)?0x678u:GA2_DISC_IS(EIGOU_1)?0x6a4u:0x67cu;
    put32(owner+reset,0x12345678); put32(owner+0x4c,3);
    invoke<&C03612>(env,guest,kAddr_C03612,gptr<void>(owner));
    GA2T_CHECK(get32(owner+reset)==0 && (get32(owner+0x48)&0x40)==0 && get32(owner+0x4c)==1);
    put32(owner+reset,8); put32(owner+0x4c,9);
    invoke<&C03612>(env,guest,kAddr_C03612,gptr<void>(owner));
    GA2T_CHECK(get32(owner+reset)==0 && get32(owner+0x4c)==9);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW401Event()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) event401(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW401Event);
}
GA2_END_DISC_NS
