#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "w_t104_singletons.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1de980, mugen-1 0x1f6e48, mugen-2 0x1e0428, eigou-1 0x201298, eigou-2 0x1f7a28; cluster C03591
// Change the interface enable bit and propagate it to the event objects.
void C03591(gptr<void> self, uint64_t enabled)
{
    ::ga2::GuestFrame frame(0x30);
    for (unsigned i=0;i<5;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x28,31);
    const uint32_t bits=load<uint32_t>(self.addr+0x48);
    store<uint32_t>(self.addr+0x48,enabled?bits|2u:bits&~2u);
    if (!enabled && load<uint32_t>(self.addr+0x4c)==3)
        store<uint32_t>(self.addr+0x4c,1);
    C03592(self,0,0);
    const auto table=t104::handleTable();
    const auto event=t104::eventMode();
    const uint32_t eventHandle=Game_GetTableWord14(event,0);
    C03384(gptr<void>(HandleTable_GetValue(table,eventHandle)),enabled);
    const auto nextTable=t104::handleTable();
    const auto manager=t104::interfaceMgr();
    const uint32_t interfaceHandle=Game_GetTableWord4OrDefault(manager,5);
    Game_SetBit0OfWord48_C03657(gptr<void>(HandleTable_GetValue(nextTable,interfaceHandle)),static_cast<int64_t>(enabled));
}

// orig zettai 0x1e0fc0, mugen-1 0x1f9628, mugen-2 0x1e2a68, eigou-1 0x203db0, eigou-2 0x1fa208; cluster C03611
// Release the selected slot and flagged event entries, then suppress the interface.
void C03611(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30);
    for (unsigned i=0;i<4;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x20,31);
    Game_ReleaseSlot84(self);
    const auto table=t104::handleTable();
    const auto event=t104::eventMode();
    const uint32_t handle=Game_GetTableWord14(event,3);
    Game_ReleaseFlaggedSlots_C04142(gptr<void>(HandleTable_GetValue(table,handle)));
    store<uint32_t>(self.addr+0x48,load<uint32_t>(self.addr+0x48)|0x40u);
    C03592(self,0,0);
}

// orig zettai 0x1e1098, mugen-1 0x1f9700, mugen-2 0x1e2b40, eigou-1 0x203e88, eigou-2 0x1fa2e0; cluster C03612
// Clear the event suppression flag and reset the stored word.
void C03612(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,31);
    constexpr uint32_t offset=GA2_FAMILY_IS(A)?0x678u:GA2_DISC_IS(EIGOU_1)?0x6a4u:0x67cu;
    store<uint32_t>(self.addr+offset,0);
    const uint32_t bits=load<uint32_t>(self.addr+0x48);
    const uint32_t state=load<uint32_t>(self.addr+0x4c);
    store<uint32_t>(self.addr+0x48,bits&~0x40u);
    if (state==3) store<uint32_t>(self.addr+0x4c,1);
    C03592(self,0,0);
}
GA2_END_DISC_NS
