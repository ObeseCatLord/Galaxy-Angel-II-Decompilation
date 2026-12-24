// t230: a list of colour points drawn from two buffers in turn. Name is descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x001210c8, mugen-1 0x001212e0, mugen-2 0x00121148, eigou-1 0x001212e0, eigou-2 0x001212e0; cluster C00572
// Descriptive name. When the word self+8 is 2, the data block self+0x28: the signed byte +0x19 plus one, low bit, is
// stored at +0x18 and picks one of the two pointers at +0x10 for C00523 (kind +4, points +0x1c, count +8). Returns that
// call's result, else 0. Frame 0x10: ra +0.
// The words after the return (0x121120 on zettai) are a second routine inside this function's range that nothing in this
// function reaches.
int32_t Common_DrawBufferedColorPoints_C00572(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    if (at<uint32_t>(self.addr + 8u) != 2u)
        return 0;
    const uint32_t data = at<uint32_t>(self.addr + 0x28u);
    const int32_t previous = at<int8_t>(data + 0x19u);
    const int32_t count = at<int32_t>(data + 8u);
    const uint32_t which = static_cast<uint32_t>(previous + 1) & 1u;
    const uint32_t kind = at<uint32_t>(data + 4u);
    at<uint8_t>(data + 0x18u) = static_cast<uint8_t>(which);
    return Common_DrawColorPoints_C00523(gptr<void>(at<uint32_t>(data + 0x10u + (which << 2))), static_cast<int32_t>(kind),
                                         gptr<void>(data + 0x1cu), static_cast<int64_t>(count));
}
GA2_END_DISC_NS
