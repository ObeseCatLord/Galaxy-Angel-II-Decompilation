// t230: one extension reader of the MPEG library (the name is an SDK symbol database match).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x00258430, mugen-1 0x00272030, mugen-2 0x00259ee0, eigou-1 0x0027edb0, eigou-2 0x002730a0; cluster C05334
// _pictureDisplayExtension. The number of frame centre offsets (1..3) from the decoder's progressive (+0x14c), repeat
// first field (+0x188), top field first (+0x194) and picture structure (+0x184) words; each pair of 16 bit values, each
// followed by a marker bit, goes to +0x19c and +0x1a8. Returns the last read. Frame 0x70: s0..s5 +0 in 0x10 steps, ra +0x60.
int32_t _pictureDisplayExtension(gptr<void> dec)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x60u, w114::kRa);
    w114::save(frame, 0x50u, w114::kS5);
    w114::save(frame, 0x40u, w114::kS4);
    w114::save(frame, 0x30u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0u, w114::kS0);
    const uint32_t d = dec.addr;
    uint32_t count;
    if (at<uint32_t>(d + 0x14cu) == 0u)
    {
        if (at<uint32_t>(d + 0x184u) == 3u)
            count = at<uint32_t>(d + 0x194u) != 0u ? 3u : 2u;
        else
            count = 1u;
    }
    else if (at<uint32_t>(d + 0x194u) == 0u)
        count = 1u;
    else
        count = at<uint32_t>(d + 0x188u) != 0u ? 3u : 2u;
    int32_t last = 0;
    for (uint32_t i = 0; i < count; ++i)
    {
        const int32_t horizontal = _sceMpegNextBit(dec, 0x10u);
        at<uint32_t>(d + 0x19cu + 4u * i) = static_cast<uint32_t>(horizontal);
        (void)_sceMpegNextBit(dec, 1u);
        const int32_t vertical = _sceMpegNextBit(dec, 0x10u);
        at<uint32_t>(d + 0x1a8u + 4u * i) = static_cast<uint32_t>(vertical);
        last = _sceMpegNextBit(dec, 1u);
    }
    return last;
}
GA2_END_DISC_NS
