// orig zettai 0x24edc8, mugen-1 0x2689c8, mugen-2 0x250878, eigou-1 0x275740, eigou-2 0x269a38; cluster C05251
// SDK sceMpegGetPictureRAW8 (C05251), including its secondary stop-callback entry at +0x48.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

int32_t _getpic(gptr<void> mpeg);

// Main entry: commit the raw-picture request fields, then delegate to the real _getpic.
int32_t sceMpegGetPictureRAW8(gptr<void> mpeg, uint32_t pictureFlags, uint32_t pictureArg)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);

    const uint32_t decoder = load<uint32_t>(mpeg.addr + 0x40u);
    store<uint32_t>(decoder + 0xf8u, pictureArg);
    store<uint32_t>(decoder + 0xecu, (pictureFlags & 0x0fffffffu) | 0x20000000u);
    store<uint32_t>(decoder + 0xf0u, 0u);
    store<uint32_t>(decoder + 0xc4u, 0u);
    store<uint32_t>(decoder + 0xf4u, 0u); // delay slot of jal _getpic
    return _getpic(mpeg);
}

// The listing contains a second callable entry at C05251+0x48. It is the decoder-stop
// callback: set decoder+0x878 and return one. Kept separate so callers can test its
// independent guest entry without altering the main SDK wrapper's ABI.
int32_t C05251StopCallback(gptr<void> mpeg)
{
    const uint32_t decoder = load<uint32_t>(mpeg.addr + 0x40u);
    store<uint32_t>(decoder + 0x878u, 1u);
    return 1;
}

GA2_END_DISC_NS
