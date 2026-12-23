// t216: _sceMpegNextHeader (SDK symbol database match).
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x00258158, mugen-1 0x00271d58, mugen-2 0x00259c08, eigou-1 0x0027ead8, eigou-2 0x00272dc8; cluster C05329
// Reads up to the next picture header: sequence (0x1b3) and group (0x1b8) headers on the way are read, everything else is
// skipped byte-wise to the next start code. Returns the word +0x160 at a picture header (0x100), after sending the time
// stamp request (callback type 5) and keeping its two answers at +0x840 / +0x838; 0 at the sequence end (0x1b7); -1 when
// the decoder is aborted (+0x878). Frame 0xb0: the request at +0 (type, then the two answers), s0..s7 +0x20..+0x90,
// ra +0xa0.
int32_t _sceMpegNextHeader(gptr<void> decoder)
{
    ::ga2::GuestFrame frame(0xb0u);
    const uint32_t sp = frame.addr();
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 0x20u + 0x10u * i, w114::kS0 + i);
    w114::save(frame, 0xa0u, w114::kRa);
    const uint32_t dec = decoder.addr;
    for (;;)
    {
        if (load<uint32_t>(dec + 0x878u) != 0u)
            return -1;
        (void)flushByteBoundary(decoder);
        while (_sceMpegPeepBit_C05304(decoder, 0x18) != 1u)
        {
            if (load<uint32_t>(dec + 0x878u) != 0u)
                break;
            (void)Sce_MpegFlushBuffer_C05328(decoder, 8u);
        }
        const uint32_t code = static_cast<uint32_t>(_sceMpegNextBit(decoder, 0x20u));
        if (code == 0x1b3u)
        {
            _sequenceHeader(decoder);
        }
        else if (code == 0x100u)
        {
            break;
        }
        else if (code == 0x1b7u)
        {
            return 0;
        }
        else if (code == 0x1b8u)
        {
            (void)Sce_MpegReadGroupHeader_C05320(decoder);
        }
    }
    (void)_pictureHeader(decoder);
    const uint64_t mpeg = static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(dec + 0x868u)));
    store<uint32_t>(sp, 5u);
    store<uint64_t>(sp + 0x10u, ~0ull);
    store<uint64_t>(sp + 8u, ~0ull);
    (void)_sceMpegDispatchMpegCallback(mpeg, gptr<int32_t>(sp));
    const uint64_t first = load<uint64_t>(sp + 0x10u);
    const uint64_t second = load<uint64_t>(sp + 8u);
    store<uint64_t>(dec + 0x840u, first);
    store<uint64_t>(dec + 0x838u, second);
    return load<int32_t>(dec + 0x160u);
}
GA2_END_DISC_NS
