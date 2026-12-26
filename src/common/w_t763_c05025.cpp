#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t kMode[5] = {
    0x002cfa28u, 0x002ec028u, 0x002d1528u, 0x002fa128u, 0x002ed0e8u,
};
constexpr uint32_t kClear[5] = {
    0x002cfa1cu, 0x002ec01cu, 0x002d151cu, 0x002fa11cu, 0x002ed0dcu,
};
}

// orig zettai 0x2440b8, mugen-1 0x25dcb8, mugen-2 0x245b68, eigou-1 0x26a9c0, eigou-2 0x25ed28; cluster C05025
// Clear the per-disc request word and dispatch mode 1 or 2 to its native handler.
int32_t C05025()
{
    const int32_t mode = load<int32_t>(kMode[GA2_DISC]);
    ::ga2::GuestFrame frame(0x10u);
    store<uint32_t>(kClear[GA2_DISC], 0u);
    w114::save(frame, 0u, w114::kRa);

    if (mode == 1)
        return C05023();
    if (mode == 2)
        return C05024();
    return 0;
}
GA2_END_DISC_NS
