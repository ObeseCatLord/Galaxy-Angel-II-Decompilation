// Reset an event-mode object's panel, timers and associated interface state.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t104.h"
#include "common/w_t114_frame.h"
#include "w_t104_singletons.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1e7500, mugen-1 0x1ffbe0, mugen-2 0x1e8fa8, eigou-1 0x20a568, eigou-2 0x2007e0; cluster C03710
void C03710(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0x00,16); w114::save(frame,0x08,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19); w114::save(frame,0x20,31);
    const uint32_t initialTable=load<uint32_t>(kData_Ptr_HandleTable_t104);
    store<uint32_t>(self.addr+4,load<uint32_t>(self.addr+4)&~1u);
    const auto table=initialTable ? gptr<void>(initialTable) : t104::handleTable();
    const uint32_t panel=HandleTable_GetValue(table,load<uint32_t>(self.addr+0x18));
    Game_RetirePanelSlots_C03461(gptr<void>(panel),1);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t pending=0x114, cg1=0x7c, cg2=0x8c, slot=0x10c, index=0xec;
#else
    constexpr uint32_t pending=0xf0, cg1=0x78, cg2=0x88, slot=0xe8, index=0xc8;
#endif
    store<uint32_t>(self.addr+pending,0);
    Game_ClearFloatsAndSetRaHandleNodePairs_C03733(self);
    (void)Game_HideCgAndSetFloatC100(gptr<void>(self.addr+cg1));
    (void)Game_HideCgAndClearMode(gptr<void>(self.addr+cg2));
    const int32_t slotId=load<int32_t>(self.addr+slot);
    store<uint32_t>(self.addr+index,0xffffffffu);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(self.addr+0x134,0xbf800000u);
#else
    store<uint32_t>(self.addr+0x30,0xbf800000u);
#endif
    store<uint32_t>(self.addr+0xb0,0xffffffffu);
    store<uint32_t>(self.addr+0xb8,0); store<uint32_t>(self.addr+0xb4,0);
    store<uint32_t>(self.addr+0xc0,0xffffffffu);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(self.addr+0xc8,0);
#endif
    store<uint32_t>(self.addr+0xbc,0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(self.addr+0x30,0xbf800000u);
    store<uint32_t>(self.addr+0x120,0); store<uint32_t>(self.addr+0x124,0);
    store<uint32_t>(self.addr+0x128,0xbf800000u); store<uint32_t>(self.addr+0x12c,0);
#endif
    if (slotId!=0) {
        Common_ActivateSlot(gptr<void>(load<uint32_t>(kData_Ptr_ActivateSlotMgr_t104)),slotId);
        store<uint32_t>(self.addr+slot,0);
    }
    const auto table2=t104::handleTable();
    const auto manager=t104::interfaceMgr();
    const uint32_t handle=Game_GetTableWord4OrDefault(manager,0);
    const uint32_t dialog=HandleTable_GetValue(table2,handle);
    C03609(gptr<void>(dialog),1,1);
}
GA2_END_DISC_NS
