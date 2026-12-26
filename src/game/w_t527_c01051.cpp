#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t kTailObjectSlot[]{0x002b68f0u,0x002d2df0u,0x002b83f0u,0x002e0e70u,0x002d3e70u};
}

// orig zettai 0x13e650, mugen-1 0x140638, mugen-2 0x13f200, eigou-1 0x140248, eigou-2 0x141468; cluster C01051
// CConfigWin0::vfn_2 resets the status words, selects the disc's config state from its signed source word, copies scene settings,
// clears the trailing status word, and updates its group references.
void CConfigWin0_vfn_2(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame,0u,w114::kS0);
    w114::save(frame,8u,w114::kRa);
    const uint32_t p=self.addr;
    store<uint32_t>(p+8u,0u);
    store<uint32_t>(p+0xcu,0u);
    store<uint32_t>(p+0x14u,0u);
    store<uint32_t>(p+0x1cu,0u);
#if GA2_DISC_IS(ZETTAI)
    const uint32_t result=Common_GetWord7864Or7840(gptr<void>(load<uint32_t>(kTailObjectSlot[GA2_DISC])));
#else
    const uint32_t result=Common_SelectTailWord(gptr<void>(load<uint32_t>(kTailObjectSlot[GA2_DISC])));
#endif
#if GA2_FAMILY_IS(A)
    store<uint32_t>(p+0x158u,static_cast<int32_t>(result)<0 ? 1u : 0u);
#else
    store<uint32_t>(p+0xccu,static_cast<int32_t>(result)<0 ? 1u : 0u);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    store<uint32_t>(p+0x12cu,0u);
#else
    store<uint32_t>(p+0xacu,0u);
#endif
    Game_CopyOmakeSceneSettings_C01057(self);
    Game_UpdateGroupReferences_C01030(self);
}
#endif
GA2_END_DISC_NS
