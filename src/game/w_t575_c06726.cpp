// orig zettai 0x13c750, mugen-1 0x13d960, mugen-2 0x13d300, eigou-2 0x13e790; cluster C06726
// Reset the scene object's mode fields, open its Cg resource, show it, and start the default blend.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kModeOffset575=0x68u, kClearOffset575=0x4cu, kPathOffset575=0x9cu, kOpenResult575=0x19cu, kBlendSlot575=0x002b68f4u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kModeOffset575=0x68u, kClearOffset575=0x50u, kPathOffset575=0x9cu, kOpenResult575=0x19cu, kBlendSlot575=0x002b83f4u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kModeOffset575=0xa0u, kClearOffset575=0x88u, kPathOffset575=0xd8u, kOpenResult575=0x1d8u, kBlendSlot575=0x002d2df4u;
#else
constexpr uint32_t kModeOffset575=0xa0u, kClearOffset575=0x88u, kPathOffset575=0xd8u, kOpenResult575=0x1d8u, kBlendSlot575=0x002d3e74u;
#endif
constexpr uint32_t kOpenManagerSlot575[5] = {0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
}

void C06726(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
#if GA2_DISC_IS(MUGEN_2)
    store<uint32_t>(self.addr + kModeOffset575, 3u);
#else
    store<uint32_t>(self.addr + kModeOffset575, 2u);
#endif
    store<uint32_t>(self.addr + kClearOffset575, 0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    store<uint32_t>(self.addr + 0x6cu, 0u);
#else
    store<uint32_t>(self.addr + 0xa4u, 0u);
#endif
    const uint32_t manager = load<uint32_t>(self.addr + 0x0cu);
    const uint32_t item = C00546(gptr<void>(manager), gptr<const char>(self.addr + kPathOffset575), 0u, 0x3e8u).addr;
    store<uint32_t>(self.addr + kOpenResult575, item);
    (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr + 0x0cu)), gptr<void>(item), 1);
    Common_SetBlendDefault(gptr<void>(load<uint32_t>(kBlendSlot575)), 1, 1u);
}
GA2_END_DISC_NS
#endif
