// Restore panel slots and their state flags.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x1efee0, eigou-1 0x1fa038, eigou-2 0x1f0ac0; cluster C03425
// Retire the old panel slots, restore each entry, then apply its ordering and flags.
void C03425(gptr<void> self,gptr<void> records)
{
    ::ga2::GuestFrame frame(0x30);
    for(unsigned i=0;i<4;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x20,31);
    constexpr uint32_t count=GA2_DISC_IS(EIGOU_1)?6:4;
    for(uint32_t i=0;i<count-1;++i) Game_RetirePanelSlot_C03421(self,i,0);
    for(uint32_t i=0;i<count;++i) {
        const uint32_t entry=records.addr+8*i;
        const int32_t type=load<int16_t>(entry+4);
        if(type<0) continue;
        const int32_t key=load<int32_t>(entry);
        C03420(self,i,static_cast<uint64_t>(static_cast<int64_t>(type)),static_cast<uint64_t>(static_cast<int64_t>(key)),0,0);
    }
    for(uint32_t i=0;i<count;++i) {
        const uint32_t entry=records.addr+8*i;
        if(load<int16_t>(entry+4)<0) continue;
        const uint32_t effect=load<uint32_t>(self.addr+0x50+8*i);
        (void)Common_ReinsertSortedNodeIfAny(gptr<void>(load<uint32_t>(effect+4)),gptr<void>(load<uint32_t>(effect+0x18)),
                                               static_cast<uint32_t>(load<uint8_t>(entry+6))+0x4b0,0);
        if((load<uint8_t>(entry+7)&1) && load<uint32_t>(effect+0x10))
            Game_SetBit1OfWord0AndTimer(gptr<void>(load<uint32_t>(effect+0x10)),1,1);
        if((load<uint8_t>(entry+7)&2) && load<uint32_t>(effect+0x10))
            Game_SetBit4OfWord0AndTimer(gptr<void>(load<uint32_t>(effect+0x10)),1,1);
        if((load<uint8_t>(entry+7)&4) && load<uint32_t>(effect+0x10))
            Game_SetObjectWordBit2_C03319(gptr<void>(load<uint32_t>(effect+0x10)),1);
#if GA2_DISC_IS(EIGOU_1)
        if((load<uint8_t>(entry+7)&8) && load<uint32_t>(effect+0x10))
            Game_C03322(gptr<void>(load<uint32_t>(effect+0x10)),1);
        if(load<uint8_t>(entry+7)&0x10) store<uint32_t>(effect+0x70,1);
#endif
    }
}
#endif
GA2_END_DISC_NS
