#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
constexpr uint32_t kFrameworkSlots489[]{0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
constexpr uint32_t kGameSlots489[]{0x2cca6cu, 0x2e8fbcu, 0x2ce58cu, 0x2f7070u, 0x2ea06cu};
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
constexpr uint32_t kTextOwnerOffset489 = 0xce0u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kTextOwnerOffset489 = 0xeccu;
#else
constexpr uint32_t kTextOwnerOffset489 = 0x828u;
#endif

uint32_t framework489()
{
    uint32_t framework = load<uint32_t>(kFrameworkSlots489[GA2_DISC]);
    if (framework == 0u)
    {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(kFrameworkSlots489[GA2_DISC], framework);
    }
    return framework;
}
}

// orig zettai 0x1bc3c0, mugen-1 0x1be6c8, mugen-2 0x1bde60, eigou-1 0x1c41f0, eigou-2 0x1bf260; cluster C02796
// Dispatch the indexed child key, reset the current text entry when accepted, and clear the stream word.
uint32_t C02796(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);

    const gptr<void> children = Common_ElementAddr50(gptr<void>(framework489()), 0);
    if (children.addr == 0u)
        return 0u;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const int32_t byte = Common_GetIndexedByte2(self, 0u);
    const int32_t index = Game_GetIndexIfWord71C(gptr<void>(load<uint32_t>(kGameSlots489[GA2_DISC])), byte);
#else
#if GA2_DISC_IS(EIGOU_1)
    const int32_t index = Common_GetIndexedByte2B(self, 0u);
#else
    const int32_t index = Common_GetIndexedByte2(self, 0u);
#endif
#endif
    // A dispatch miss jumps straight to the stream clear. A hit first
    // checks the text owner and returns zero if the reset is blocked.
    if (Common_DispatchKeyToObjects_C00361(children, index) != 0)
    {
        uint32_t game = load<uint32_t>(kGameSlots489[GA2_DISC]);
        const uint32_t textOwner = load<uint32_t>(game + kTextOwnerOffset489);
        if (Game_C01895(gptr<void>(textOwner)) == 0u)
            return 0u;
        game = load<uint32_t>(kGameSlots489[GA2_DISC]);
        Game_ResetTextEntriesOfChild_C01896(gptr<void>(load<uint32_t>(game + kTextOwnerOffset489)));
    }
    Common_SetStreamWord10(gptr<uint32_t>(self.addr), 0u);
    return 1u;
}
#endif
GA2_END_DISC_NS
