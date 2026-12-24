// Controller command setters: the table contains the open slot pointers.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::load;

namespace
{
    // The original indexes this word table with a word-sized shift of a0.
    constexpr uint32_t slotTables285[] = {0x2b68d0u, 0x2d2dd0u, 0x2b83d0u, 0x2e0e50u, 0x2d3e50u};
    constexpr uint32_t slots285 = slotTables285[GA2_DISC];
    uint32_t slot285(uint64_t port)
    {
        return load<uint32_t>(slots285 + (static_cast<uint32_t>(port) << 2));
    }
}

// orig zettai 0x123958, mugen-1 0x123bf0, mugen-2 0x1239d8, eigou-1 0x123bf0, eigou-2 0x123bf0; cluster C00634
// Send command byte 1, clamping the signed input to the byte range.
void C00634(uint64_t port, int64_t value)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
        if (slot285(port) == 0u)
            return;
    }
    const uint32_t byte = value < 0 ? 0u : value >= 0x100 ? 0xffu : static_cast<uint32_t>(value);
    (void)Axl_PadSetByte_C05004(port, 0u, 1u, byte);
}

// orig zettai 0x1239b8, mugen-1 0x123c50, mugen-2 0x123a38, eigou-1 0x123c50, eigou-2 0x123c50; cluster C00635
// Set command byte 0 when the entire second argument equals one.
void C00635(uint64_t port, uint64_t value)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
        if (slot285(port) == 0u)
            return;
    }
    (void)Axl_PadSetByte_C05004(port, 0u, 0u, value == 1u ? 1u : 0u);
}
GA2_END_DISC_NS
