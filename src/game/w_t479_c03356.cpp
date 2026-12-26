// Wave t479: indexed AXO clone construction.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t countSlot479 = 0x002cd9c4u;
constexpr uint32_t tableSlot479 = 0x002cd9c8u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t countSlot479 = 0x002e9ff4u;
constexpr uint32_t tableSlot479 = 0x002e9ff8u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t countSlot479 = 0x002cf4e4u;
constexpr uint32_t tableSlot479 = 0x002cf4e8u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t countSlot479 = 0x002f80e4u;
constexpr uint32_t tableSlot479 = 0x002f80e8u;
#else
constexpr uint32_t countSlot479 = 0x002eb0a4u;
constexpr uint32_t tableSlot479 = 0x002eb0a8u;
#endif
}

// orig zettai 0x1d3d80, mugen-1 0x1ebfb0, mugen-2 0x1d5820, eigou-1 0x1f5fa0, eigou-2 0x1ecb90; cluster C03356
// Allocate a CAxo for a valid table index and copy the indexed clump record into it.
gptr<void> C03356(int32_t index)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);

    if (index < 0 || static_cast<uint32_t>(index) >= load<uint32_t>(countSlot479))
        return gptr<void>(0u);

    const gptr<void> object = C00059(0x0cu);
    CAxo_CAxo(object);
    const uint32_t table = load<uint32_t>(tableSlot479);
    const uint32_t record = table + static_cast<uint32_t>(index) * 0xa0u + 0x90u;
    C00514(gptr<void>(load<uint32_t>(record)), object);
    return object;
}
GA2_END_DISC_NS
