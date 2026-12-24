// Restore background models from a compact record list.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
// orig zettai 0x1d51e8, mugen-1 0x1ed420, mugen-2 0x1d6c90, eigou-1 0x1f74d0, eigou-2 0x1ee000; cluster C03378
// Clear both model slots, then apply each valid record in order.
void C03378(gptr<void> self,gptr<void> records)
{
    ::ga2::GuestFrame frame(0x50);
    for(unsigned i=0;i<8;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x40,30); w114::save(frame,0x48,31);
    for(uint32_t slot=0;slot<2;++slot) {
        const uint32_t address=self.addr+0x94+4*slot;
        const uint32_t old=load<uint32_t>(address);
        if(old) { Game_DeleteBgModel_C03358(gptr<void>(old),3); store<uint32_t>(address,0); }
    }
    for(int32_t i=0;i<load<int32_t>(records.addr);++i) {
        const uint32_t entry=records.addr+4+8u*static_cast<uint32_t>(i);
        const int32_t slot=load<int16_t>(entry);
        const int32_t index=load<int16_t>(entry+2);
        const uint32_t key=load<uint32_t>(entry+4);
        if(static_cast<uint64_t>(static_cast<int64_t>(slot))>=2u) continue;
        const uint32_t address=self.addr+0x94+4u*static_cast<uint32_t>(slot);
        const uint32_t old=load<uint32_t>(address);
        if(old) { Game_DeleteBgModel_C03358(gptr<void>(old),3); store<uint32_t>(address,0); }
        if(Game_IsIndexBelowCount2CD9C4(index)) {
            const uint32_t model=C00059(0x80).addr;
            Game_InitIdentityBlock(gptr<void>(model));
            store<uint32_t>(address,model);
            C03359(gptr<void>(model),index);
            (void)Game_ReplaceSortedNode_C03360(gptr<void>(load<uint32_t>(address)),gptr<void>(load<uint32_t>(self.addr+0x4c)),key);
        }
        Game_UpdateInterfaceCg_C03371(self);
    }
}
GA2_END_DISC_NS
