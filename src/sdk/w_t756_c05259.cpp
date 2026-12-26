#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;


// orig zettai 0x24f068, mugen-1 0x268c68, mugen-2 0x250b18,
// eigou-1 0x2759e0, eigou-2 0x269cd8; cluster C05259
// SDK _decodeOrSkip: select the frame decoder only when decoder+0x184 is 3.
int32_t _decodeOrSkip(gptr<void> mpeg, int32_t a, int32_t b)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t decoder = load<uint32_t>(mpeg.addr + 0x40u);
    if (load<int32_t>(decoder + 0x184u) == 3)
        return _decodeOrSkipFrame(mpeg, a, b);
    return _decodeOrSkipField(mpeg, a, b);
}

GA2_END_DISC_NS
