#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t104.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t bgmSlots[]={0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
constexpr uint32_t resourceSlots[]={0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
void resetEvent406(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t owner=0x900000, table=0x910000, manager=0x920000, event=0x930000;
    constexpr uint32_t slots=0x940000, generations=0x950000, bgm=0x960000, db=0x970000, objects=0xa00000;
    put32(kData_Ptr_HandleTable_t104,table); put32(kData_Ptr_InterfaceMgr_t104,manager);
    put32(kData_Ptr_EventMode_t104,event); put32(bgmSlots[GA2_DISC],bgm); put32(resourceSlots[GA2_DISC],db);
    put32(table+4,slots); put32(table+8,slots+13*4); put32(table+0x14,generations);
    for (uint32_t i=0;i<13;++i) {
        put32(generations+4*i,1); put32(slots+4*i,objects+0x4000*i);
    }
    const auto handle=[](uint32_t i) { return 0x10000u+i; };
    put32(owner+0x18,handle(0)); put32(owner+0x14,handle(1)); put32(owner+0x2c,handle(2));
    put32(event+0x14+4*1,handle(7)); put32(event+0x14+4*2,handle(3));
    put32(event+0x14+4*3,handle(6)); put32(event+0x14+4*4,handle(4)); put32(event+0x14+4*5,handle(5));
    put32(manager+4,handle(8)); put32(manager+8,handle(9));
    put32(manager+12,handle(10)); put32(manager+16,handle(11)); put32(manager+24,handle(12));
    for (uint32_t i=0;i<8;++i) put32(objects+6*0x4000+0x50+16*i,0xffffffffu);
    for (uint32_t i=0;i<4;++i) {
        const uint32_t text=0xa40000+i*0x4000;
        put32(objects+5*0x4000+0x50+i*0xa0,text);
        put32(text+0x1c08,9); put32(text+0x1c0c,7);
    }
    put32(objects+8*0x4000+0x48,0x7c); put32(objects+8*0x4000+0x4c,3);
    put32(owner+0x30,floatBitsOf(2.f)); put32(owner+0xb0,4); put32(owner+0xb4,7);
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    invoke<&C03709>(env,guest,kAddr_C03709,gptr<void>(owner));
    GA2T_CHECK(get32(owner+0x30)==floatBitsOf(-1.f));
    GA2T_CHECK(get32(owner+0xb0)==0xffffffffu && get32(owner+0xb4)==0);
    GA2T_CHECK((get32(objects+8*0x4000+0x48)&0x3c)==0);
    for (uint32_t i=0;i<4;++i) {
        const uint32_t text=0xa40000+i*0x4000;
        GA2T_CHECK(get32(text+0x1c08)==0 && get32(text+0x1c0c)==0);
    }
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW406EventReset()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) resetEvent406(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW406EventReset);
}
GA2_END_DISC_NS
