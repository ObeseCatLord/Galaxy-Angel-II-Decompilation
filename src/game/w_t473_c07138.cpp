// Wave t473: stream seek and indexed-child dispatch for C07138.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t frameworkSlot473 = 0x002d3be4u;
constexpr uint32_t gameSlot473 = 0x002cca6cu;
#else
constexpr uint32_t frameworkSlot473 = 0x002d56e4u;
constexpr uint32_t gameSlot473 = 0x002ce58cu;
#endif

uint32_t ensureFramework473()
{
    uint32_t framework = load<uint32_t>(frameworkSlot473);
    if (framework == 0u) {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(frameworkSlot473, framework);
    }
    return framework;
}
}

// orig zettai 0x1bbe20, mugen-2 0x1bd8c0; cluster C07138
// Seek the stream when a child accepts the fixed mask; otherwise dispatch its indexed byte and reset on a miss.
uint32_t Game_SeekStreamOrDispatchChild_C07138(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);

    const gptr<void> first = Common_ElementAddr50(gptr<void>(ensureFramework473()), 0);
    if (first.addr != 0u && Common_AnyChildVfn10_C00347(first, 0x800u) != 0) {
        const uint32_t offset = Common_GetTableWord(gptr<uint32_t>(self.addr), 0);
        Common_SeekStream(gptr<uint32_t>(self.addr), static_cast<int32_t>(offset));
        return 0u;
    }

    // C00347 can mutate the global singleton; the original reloads it before its second lookup.
    const gptr<void> second = Common_ElementAddr50(gptr<void>(ensureFramework473()), 0);
    if (second.addr == 0u)
        return 0u;

    const int32_t byteIndex = Common_GetIndexedByte2(self, 0u);
    const uint32_t game = load<uint32_t>(gameSlot473);
    const int32_t index = Game_GetIndexIfWord71C(gptr<void>(game), byteIndex);
    if (Common_DispatchKeyToObjects_C00361(second, index) != 0)
        return 0u;

    Common_SetStreamWord10(gptr<uint32_t>(self.addr), 0u);
    return 1u;
}
#endif
GA2_END_DISC_NS
