// CFramework construction (source-name string common/framework.cpp, RTTI vtable in db/vtables.tsv).
#include "ga2gen.h"
#include "w_t300_framework_math.h"
#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t vtbl300[]{0x2d3d68u,0x2f0368u,0x2d5868u,0x2fe468u,0x2f1428u};
    constexpr uint32_t heap300[]{0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
    constexpr uint32_t alloc300[]{0x2d9bd0u,0x2f63c0u,0x2db750u,0x304640u,0x2f74c0u};
    constexpr uint32_t fmt300[]{0x2d9bb0u,0x2f63d8u,0x2db730u,0x304658u,0x2f74d8u};
    constexpr uint32_t func300[]{0x2d9ba0u,0x2f63b0u,0x2db720u,0x304630u,0x2f74b0u};
    constexpr uint32_t expr300[]{0x2d9be8u,0x2f63f8u,0x2db768u,0x304678u,0x2f74f8u};
    constexpr uint32_t releaseA300[]{0x1023e8u,0x102448u,0x102470u,0x102448u,0x102448u};
    constexpr uint32_t releaseB300[]{0x102410u,0x102470u,0x102498u,0x102470u,0x102470u};
}

// orig zettai 0x112b28, mugen-1 0x112b90, mugen-2 0x112ba8, eigou-1 0x112b90, eigou-2 0x112b90; cluster C00296
// Construct the framework, including display, record and controller storage.
void CFramework_Init_C00296(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x80u);
    for (uint32_t i=0;i<5u;++i) w114::save(frame,0x50u+8u*i,16u+i);
    w114::save(frame,0x78u,31u);
    const uint32_t d=GA2_DISC;
    constexpr uint32_t count=GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) ? 4u : 6u;
    store<uint32_t>(self.addr+0x1cu,count);
    store<uint32_t>(self.addr,vtbl300[d]);
    store<uint32_t>(self.addr+0x18u,0u);
    (void)Common_ExchangeWord20AndSetAxlWord(self,1u);
    C00625();
    constexpr uint32_t dimensions=GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) ? 0xb4u : 0xb8u;
    store<uint32_t>(self.addr+dimensions,0x280u);
    store<uint32_t>(self.addr+dimensions+4u,0x1e0u);
    store<uint32_t>(self.addr+dimensions+8u,0x280u);
    store<uint32_t>(self.addr+dimensions+12u,0x1c0u);
    store<uint32_t>(self.addr+0x2cu,heap300[d]);
    store<uint32_t>(self.addr+0x30u,releaseA300[d]);
    store<uint32_t>(self.addr+0x34u,releaseB300[d]);
    const uint32_t desc=frame.addr();
    store<uint32_t>(desc,0x1cu); store<uint32_t>(desc+4u,0u);
    store<uint32_t>(desc+8u,0x280u); store<uint32_t>(desc+0xcu,0x1e0u);
    store<uint32_t>(desc+0x10u,0x31u); store<uint32_t>(desc+0x14u,2u);
    store<uint32_t>(desc+0x18u,0x280u); store<uint32_t>(desc+0x1cu,0x1c0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t buffers[]{0x4e92c0u,0u,0x4eaf40u,0u,0u};
    const uint32_t buffer=buffers[d];
#else
    const uint32_t buffer=C00022(gptr<void>(heap300[d]),0x300000u,0x40u,
        gptr<const char>(alloc300[d]),gptr<const char>(alloc300[d]),0x100u).addr;
    store<uint32_t>(self.addr+0x38u,buffer);
#endif
    if (!Axl_InitDisplaySystem_C04830(gptr<const void>(desc),buffer,0x300000u))
    {
        trap::assertionFailed({fmt300[d],alloc300[d],count==4u ? 0x103u : 0x104u,func300[d],expr300[d]},
                              kAddr_CFramework_Init_C00296+(count==4u ? 0xf8u : 0x118u));
    }
    Common_RestartTimerState_C04580(0u);
    (void)Common_CreateTexManager_C00304(self);
    (void)Common_StartThread_C00942(8);
    const float frequency=Axl_GetFloat_2ceef0();
    store<float>(self.addr+8u,::ga2::fdivS(1.0f,frequency));
    const uint32_t records=C00061(0x148u).addr;
    store<uint32_t>(records,4u);
    for (uint32_t i=0;i<4u;++i) Common_ClearWords16AndFlag(gptr<void>(records+8u+i*0x50u));
    store<uint32_t>(self.addr+0x24u,records+8u);
    const uint32_t controllers=C00061(0x10u).addr;
    Common_InitCDeviceControllerVtbl(gptr<void>(controllers));
    Common_InitCDeviceControllerVtbl(gptr<void>(controllers+8u));
    store<uint32_t>(self.addr+0x28u,controllers);
    Common_SetWord4(gptr<void>(controllers),0u);
    Common_SetWord4(gptr<void>(controllers+8u),1u);
    (void)Game_InitVoiceSystem_C00620(gptr<void>(self.addr+0x2cu),0u);
    Common_InitRecords_C00158();
    if (Sce_CdReadClock_C05221(frame.ptr<void>(0x40u))==1 && !load<uint8_t>(frame.addr()+0x40u))
    {
        const uint32_t year=load<uint8_t>(frame.addr()+0x41u);
        const uint32_t month=load<uint8_t>(frame.addr()+0x42u);
        const uint32_t day=load<uint8_t>(frame.addr()+0x43u);
        const uint32_t seed=t300framework::clockSeed(year,month,day);
        Common_SeedRandomState(seed);
        Axl_SeedGlobalRandomState(seed);
    }
    else
    {
        Common_SeedRandomState(1u);
        Axl_SeedGlobalRandomState(1u);
    }
    Common_CreateTexturePairOnce_C00283();
    constexpr uint32_t first[]{0x2cede0u,0x2eb3e0u,0x2d08e0u,0x2f94e0u,0x2ec4a0u};
    Axl_RegisterEntry_C04728(first[d]);
    Axl_RegisterEntry_C04728(first[d]+0x80u);
}
GA2_END_DISC_NS
