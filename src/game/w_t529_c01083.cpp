#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t kTailObjectSlot[]{0x002b68f0u,0x002d2df0u,0x002b83f0u,0x002e0e70u,0x002d3e70u};
}

// orig mugen-1 0x140ff8, eigou-1 0x140c08, eigou-2 0x141e28; cluster C01083
// CConfigWin3::vfn_2 resets its state, applies the selected config state, copies the second scene settings block, and refreshes references.
void CConfigWin3_vfn_2(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame,0u,w114::kS0);
    w114::save(frame,8u,w114::kRa);
    const uint32_t p=self.addr;
    store<uint32_t>(p+8u,0u);
    store<uint32_t>(p+0xcu,0u);
    store<uint32_t>(p+0x14u,0u);
    store<uint32_t>(p+0x1cu,0u);
    const uint32_t result=Common_SelectTailWord(gptr<void>(load<uint32_t>(kTailObjectSlot[GA2_DISC])));
    store<uint32_t>(p+0xf4u,static_cast<int32_t>(result)<0 ? 1u : 0u);
    store<uint32_t>(p+0xd4u,0u);
    Game_CopyOmakeSceneSettings2_C01089(self);
    Game_UpdateGroupReferences5_C01042(self);
}
#endif
GA2_END_DISC_NS
