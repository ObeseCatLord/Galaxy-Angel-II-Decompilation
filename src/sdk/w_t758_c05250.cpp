// orig zettai 0x24ed80, mugen-1 0x268980, mugen-2 0x250830, eigou-1 0x2756f8, eigou-2 0x2699f0; cluster C05250
// Prepare the decoder's picture request fields, then delegate the MPEG picture operation.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// SDK helper _getpic (C05243) accepts only the MPEG context. Picture flags and
// pictureArg have already been committed to the decoder object above.
int32_t _getpic(gptr<void> mpeg);

int32_t sceMpegGetPicture(gptr<void> mpeg, uint32_t pictureFlags, uint32_t pictureArg)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);

    const uint32_t decoder = load<uint32_t>(mpeg.addr + 0x40u);
    const uint32_t encodedFlags = (pictureFlags & 0x0fffffffu) | 0x20000000u;
    store<uint32_t>(decoder + 0xc4u, 1u);
    store<uint32_t>(decoder + 0xecu, encodedFlags);
    store<uint32_t>(decoder + 0xf8u, pictureArg);
    store<uint32_t>(decoder + 0xf0u, 0u);
    store<uint32_t>(decoder + 0xf4u, 0u);

    return _getpic(mpeg);
}
GA2_END_DISC_NS
