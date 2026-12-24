// Wave t335: replace a background model and update the interface.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

// orig zettai 0x1d5d58, mugen-1 0x1edf98, mugen-2 0x1d7800, eigou-1 0x1f8048, eigou-2 0x1eeb78; cluster C03397
// Delete the old model in the slot and, when the index exists, install its replacement.
void Game_SetBackgroundModel_C03397(gptr<void> self,uint64_t slot,int64_t index,uint32_t key)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x00u,16u);
    w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,18u);
    w114::save(frame,0x18u,19u);
    w114::save(frame,0x20u,20u);
    w114::save(frame,0x28u,31u);
    if(slot>=2u) return;
    Game_DeleteBgModelAt_C03399(self,slot);
    if(Game_IsIndexBelowCount2CD9C4(index)!=0u) {
        const uint32_t model=C00059(0x80u).addr;
        Game_InitIdentityBlock(gptr<void>(model));
        const uint32_t slotAddress=self.addr+0x94u+static_cast<uint32_t>(slot)*4u;
        ::ga2::store<uint32_t>(slotAddress,model);
        C03359(gptr<void>(model),index);
        (void)Game_ReplaceSortedNode_C03360(gptr<void>(load<uint32_t>(slotAddress)),
            gptr<void>(load<uint32_t>(self.addr+0x4cu)),key);
    }
    Game_UpdateInterfaceCg_C03371(self);
}
GA2_END_DISC_NS
