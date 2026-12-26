#include "ga2gen.h"

#include "ga2/ee.h"
#include "common/w_t114_frame.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kTable = 0x2e5f88u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kTable = 0x303718u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kTable = 0x2e7c28u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kTable = 0x311f58u;
#else
constexpr uint32_t kTable = 0x304b98u;
#endif

// orig zettai 0x1fc9f0, mugen-1 0x215fa0, mugen-2 0x1fe498, eigou-1 0x222918, eigou-2 0x216d00; cluster C04037
// Select an aligned resource size, append its ring node, and initialize the node payload from the selected record.
void C04037(gptr<void> self, uint32_t selector)
{
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x60u, w114::kS0);
    w114::save(frame, 0x68u, w114::kS1);
    w114::save(frame, 0x70u, w114::kS2);
    w114::save(frame, 0x78u, w114::kRa);

    // The aligned per-disc table copy is 0x58 bytes; scan its eleven (key, size-selector) pairs.
    for (uint32_t off = 0u; off < 0x58u; off += 8u)
        store<uint64_t>(frame.addr() + off, load<uint64_t>(kTable + off));
    uint32_t sizeSelector = 14u;
    for (uint32_t i = 0u; i < 11u; ++i)
    {
        const uint32_t entry = frame.addr() + i * 8u;
        if (load<uint32_t>(entry) == selector)
        {
            sizeSelector = load<uint32_t>(entry + 4u);
            break;
        }
    }

    const uint32_t aligned = Game_AlignedResourceSize_C03983(sizeSelector);
    if (aligned == 0u)
        return;
    const uint32_t ring = load<uint32_t>(self.addr + 4u);
    const gptr<void> node = Axl_AddRingNode_C04524(gptr<void>(ring), selector, aligned + 0x10u);
    C03981(sizeSelector, gptr<void>(node.addr + 0x10u));
}
GA2_END_DISC_NS
#endif
