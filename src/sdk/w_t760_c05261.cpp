#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x24f108, mugen-1 0x268d08, mugen-2 0x250bb8, eigou-1 0x275a80, eigou-2 0x269d78; cluster C05261
// SDK symbol sceMpegGetPictureRAW8xy; encode the rectangle into the decoder, then run _getpic.
int32_t sceMpegGetPictureRAW8xy(gptr<void> mpeg, uint32_t pictureFlags, int32_t width, int32_t height)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);

    const uint32_t decoder = load<uint32_t>(mpeg.addr + 0x40u);
    const uint32_t encodedFlags = (pictureFlags & 0x0fffffffu) | 0x20000000u;
    const uint32_t widthBits = static_cast<uint32_t>(width);
    const uint32_t heightBits = static_cast<uint32_t>(height);
    store<uint32_t>(decoder + 0xf4u, heightBits << 4u);
    store<uint32_t>(decoder + 0xecu, encodedFlags);
    store<uint32_t>(decoder + 0xf8u, widthBits * heightBits);
    store<uint32_t>(decoder + 0xf0u, widthBits << 4u);
    store<uint32_t>(decoder + 0xc4u, 0u);
    return _getpic(mpeg);
}
GA2_END_DISC_NS
