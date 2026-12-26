#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t104_singletons.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t108.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t20.h"
#include "ga2/data_addr_wave_t28.h"
#include "ga2/data_addr_wave_t232.h"
#include "ga2/data_addr_n6_b.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t frameworkSlots[]={0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t galaxySlots[]={0,0x2f01e8,0,0x2fe2e8,0x2f12a8};
constexpr uint32_t sceneAdvTables[]={0x2d4880,0x2f0ed0,0x2d6380,0x2ff060,0x2f1f90};
uint32_t framework424()
{
    const uint32_t slot=frameworkSlots[GA2_DISC];
    uint32_t object=load<uint32_t>(slot);
    if(!object) { object=C00059(0xc8).addr; CFramework_Init_C00296(gptr<void>(object)); store<uint32_t>(slot,object); }
    return object;
}
#if !GA2_FAMILY_IS(A)
uint32_t galaxy424()
{
    const uint32_t slot=galaxySlots[GA2_DISC];
    uint32_t object=load<uint32_t>(slot);
    if(!object) { object=C00059(0x20).addr; Game_InitGalaxyScene_C00986(gptr<void>(object)); store<uint32_t>(slot,object); }
    return object;
}
void saveInterfaceFlags424()
{
    for(unsigned index=0;index<2;++index) {
        const uint32_t record=load<uint32_t>(galaxy424()+0x1c);
        const uint32_t table=t104::handleTable().addr;
        const uint32_t manager=t104::interfaceMgr().addr;
        const uint32_t handle=Game_GetTableWord4OrDefault(gptr<void>(manager),0);
        const uint32_t object=HandleTable_GetValue(gptr<void>(table),handle);
        const uint32_t value=index?Game_GetBit8OfWord48(gptr<void>(object)):Game_GetWord48Bit1_C03606(gptr<void>(object));
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t offset=index?0xaeb4:0xaeb8;
#elif GA2_DISC_IS(EIGOU_2)
        const uint32_t offset=index?0x9da4:0x9da8;
#else
        const uint32_t offset=index?0x9da0:0x9da4;
#endif
        store<uint32_t>(record+offset,value);
    }
}
#endif
void releaseGlobal424(uint32_t address)
{
    const uint32_t object=load<uint32_t>(address);
    if(!object) return;
    const uint32_t slot=load<uint32_t>(object)+8;
    const int32_t adjust=load<int16_t>(slot);
    ::ga2::call<void(gptr<void>,uint64_t,uint64_t)>(load<uint32_t>(slot+4),gptr<void>(object+static_cast<uint32_t>(adjust)),3,static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(object))));
    store<uint32_t>(address,0);
}
}
// orig zettai 0x148ae0, mugen-1 0x14b978, mugen-2 0x149348, eigou-1 0x14ccc0, eigou-2 0x14c500; cluster C01254
// Release the Adv scene's shared resources and restore its base vtable.
// UNVERIFIED: nonempty sound, allocator and destructor paths await integrated tests.
uint64_t CScene_Adv_vfn_7(gptr<void> self,uint64_t flags)
{
    {
        ::ga2::GuestFrame frame(0x50);
        for(unsigned i=0;i<8;++i) w114::save(frame,8*i,16+i);
#if GA2_FAMILY_IS(A)
        w114::save(frame,0x40,31);
#else
        w114::save(frame,0x40,30); w114::save(frame,0x48,31);
#endif
        store<uint32_t>(self.addr+4,sceneAdvTables[GA2_DISC]);
#if !GA2_FAMILY_IS(A)
        saveInterfaceFlags424();
#endif
        C03242();
        (void)Common_QueueWord30HandleNode_C00089(gptr<void>(load<uint32_t>(kData_Ptr_StateOwner_t104)));
        (void)C00788(gptr<void>(load<uint32_t>(kData_ElemVecPtr_2b694c)),1,0);
#if GA2_DISC_IS(EIGOU_1)
        (void)C00788(gptr<void>(load<uint32_t>(kData_ElemVecPtr_2b694c)),2,0);
        Common_RequestVoice_C00664(gptr<void>(load<uint32_t>(kData_Ptr_ActivateSlotMgr_t104)),0,4,0xf5c,0,0,1);
#elif GA2_FAMILY_IS(A)
        (void)Common_PlayOrStopSound_C06696(load<uint32_t>(kData_Ptr_ActivateSlotMgr_t104),0,1,0,0,0,0);
#else
        (void)Common_PlayOrStopSound_C06696(load<uint32_t>(kData_Ptr_ActivateSlotMgr_t104),0,4,0xf5c,0,0,1);
#endif
        (void)C00662(gptr<void>(load<uint32_t>(kData_Ptr_ActivateSlotMgr_t104)));
        Common_ReleaseGlobalRecord_C00680();
        const uint32_t managers=kData_Ptr_RmbInfoWinMgr_t108;
        releaseGlobal424(managers); releaseGlobal424(managers+4); releaseGlobal424(managers+8);
#if !GA2_FAMILY_IS(A)
        releaseGlobal424(kData_Ptr_InterfaceMgr_t104);
#endif
        releaseGlobal424(managers+12);
#if GA2_FAMILY_IS(A)
        releaseGlobal424(managers+16);
#endif
        for(uint32_t offset : {0x14u,0x18u}) {
            if(load<uint32_t>(self.addr+offset)!=load<uint32_t>(kData_Word_7eb3b0)) {
                (void)Common_QueueHandleObjectNode_C00098(t104::handleTable(),load<uint32_t>(self.addr+offset));
                store<uint32_t>(self.addr+offset,load<uint32_t>(kData_Word_7eb3b0));
            }
        }
        Common_DrainPendingList_C00085(t104::handleTable());
        Common_ReplaceSlotObject_C00464(gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_ModelSystem_t197)+0xc)),2,gptr<void>(0));
        for(uint32_t offset : {0xcu,0x10u}) {
            const uint32_t child=load<uint32_t>(self.addr+offset);
            if(child) { Common_DeleteCgNodeList_C00578(gptr<void>(child),3); store<uint32_t>(self.addr+offset,0); }
        }
        Common_DropSharedTexture_C00286();
        (void)Common_ExchangeWord1C(gptr<void>(framework424()),load<uint32_t>(self.addr+0x1c));
        store<uint32_t>(self.addr+4,kData_Vt_Scene_t232);
    }
    return (flags&1u)?C00060(self):0;
}
GA2_END_DISC_NS
