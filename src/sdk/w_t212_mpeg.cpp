// t212, sdk: libmpeg's sequence extension and sequence display extension readers (C05322, C05332; SDK symbol database
// matches _sequenceExtension and _sequenceDisplayExtension).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t212.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t sxm212m(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    uint32_t nextBits212(gptr<void> dec, uint64_t count) { return static_cast<uint32_t>(_sceMpegNextBit(dec, count)); }

    // The message has no conversions, so the registers the original leaves in a2..t3 are never read.
    void error212(gptr<void> dec, uint32_t message)
    {
        (void)_sceMpegError(sxm212m(dec.addr), sxm212m(message), 0u, 0u, 0u, 0u, 0u, 0u);
    }
}

// orig zettai 0x00257af8, mugen-1 0x002716f8, mugen-2 0x002595a8, eigou-1 0x0027e478, eigou-2 0x00272768; cluster C05322
// _sequenceExtension: marks the stream MPEG-2 (+0x858), clears bit 23 of IPU_CTRL and reads the extension: chroma format
// (+0x150, must be 1), progressive flag (+0x14c), the size extensions added above bit 12 of +0x134 and +0x138, the bit
// rate (+0x144) and buffer size (+0x148) extensions; reports a profile/level other than 0x48, 0x58, 0x44. The returned
// word is v0 at the end (the new +0x148). Frame 0x70.
int32_t _sequenceExtension(gptr<void> dec)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x50u, w114::kS5);
    w114::save(frame, 0x40u, w114::kS4);
    w114::save(frame, 0x30u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x60u, w114::kRa);
    field<uint32_t>(dec, 0x858) = 1u;
    const uint32_t control = ::ga2::load<uint32_t>(0x10002010u);
    ::ga2::store<uint32_t>(0x10002010u, control & 0xff7fffffu);

    const uint32_t head = nextBits212(dec, 0x1cu);
    const uint32_t vertical = (head >> 13) & 3u;
    const uint32_t chroma = (head >> 17) & 3u;
    const uint32_t rate = (head >> 1) & 0xfffu;
    const uint32_t horizontal = (head >> 15) & 3u;
    field<uint32_t>(dec, 0x150) = chroma;
    if (chroma != 1u)
        error212(dec, kData_Str_ChromaFormat_t212);

    field<uint32_t>(dec, 0x14c) = (head >> 19) & 1u;
    const uint32_t profile = head >> 20;
    const uint32_t buffer = nextBits212(dec, 0x10u) >> 8;
    if (profile != 0x48u && profile != 0x58u && profile != 0x44u)
        error212(dec, kData_Str_ProfileLevel_t212);

    const uint32_t width = field<uint32_t>(dec, 0x134);
    const uint32_t height = field<uint32_t>(dec, 0x138);
    const uint32_t bitRate = field<uint32_t>(dec, 0x144) + (rate << 18);
    const uint32_t bufferSize = field<uint32_t>(dec, 0x148) + (buffer << 10);
    field<uint32_t>(dec, 0x148) = bufferSize;
    field<uint32_t>(dec, 0x134) = (horizontal << 12) | (width & 0xfffu);
    field<uint32_t>(dec, 0x138) = (vertical << 12) | (height & 0xfffu);
    field<uint32_t>(dec, 0x144) = bitRate;
    return static_cast<int32_t>(bufferSize);
}

// orig zettai 0x00258308, mugen-1 0x00271f08, mugen-2 0x00259db8, eigou-1 0x0027ec88, eigou-2 0x00272f78; cluster C05332
// _sequenceDisplayExtension: skips the video format, with the colour description flag skips the primaries and transfer
// bytes and keeps the matrix coefficients (+0x154), then keeps the display width (+0x158) and height (+0x15c) around the
// marker bit. v0 is the last read. Frame 0x20.
int32_t _sequenceDisplayExtension(gptr<void> dec)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    (void)nextBits212(dec, 3u);
    if (nextBits212(dec, 1u) != 0u)
    {
        (void)nextBits212(dec, 8u);
        (void)nextBits212(dec, 8u);
        const uint32_t coefficients = nextBits212(dec, 8u);
        field<uint32_t>(dec, 0x154) = coefficients;
    }
    const uint32_t width = nextBits212(dec, 0xeu);
    field<uint32_t>(dec, 0x158) = width;
    (void)nextBits212(dec, 1u);
    const uint32_t height = nextBits212(dec, 0xeu);
    field<uint32_t>(dec, 0x15c) = height;
    return static_cast<int32_t>(height);
}
GA2_END_DISC_NS
