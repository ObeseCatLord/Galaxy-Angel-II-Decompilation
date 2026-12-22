// t200: libmpeg's walk over the extension and user data blocks in front of the next start code.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t200.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace
{
    // Skips whole bytes until the next three are a start code prefix, or the decoder's end flag (+0x878) is set.
    inline void seekStartCode200(gptr<void> decoder)
    {
        while (_sceMpegPeepBit_C05304(decoder, 0x18) != 1u && ::ga2::load<uint32_t>(decoder.addr + 0x878u) == 0u)
        {
            (void)Sce_MpegFlushBuffer_C05328(decoder, 8u);
            ::ga2::abi::spin(8u);
        }
    }
}

// orig zettai 0x257f48, mugen-1 0x271b48, mugen-2 0x2599f8, eigou-1 0x27e8c8, eigou-2 0x272bb8; cluster C05326
// _extensionAndUserData: while the next start code is extension_start_code (0x1B5), the handler of its 4-bit identifier
// is taken from the eleven-word table (identifiers above 10 use entry 0) and run; user_data_start_code (0x1B2) is
// skipped. Returns the start code that ends the walk (left unconsumed).
uint32_t _extensionAndUserData(gptr<void> decoder)
{
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x30, w114::kS0);
    w114::save(frame, 0x40, w114::kS1);
    w114::save(frame, 0x80, w114::kRa);
    w114::save(frame, 0x70, w114::kS4);
    w114::save(frame, 0x60, w114::kS3);
    w114::save(frame, 0x50, w114::kS2);
    const uint32_t table = kData_Tab_MpegExtension_t200;
    for (uint32_t offset = 0u; offset < 0x28u; offset += 8u)
        ::ga2::store<uint64_t>(frame.addr() + offset, ::ga2::load<uint64_t>(table + offset));
    ::ga2::store<uint32_t>(frame.addr() + 0x28u, ::ga2::load<uint32_t>(table + 0x28u));

    (void)flushByteBoundary(decoder);
    for (;;)
    {
        seekStartCode200(decoder);
        const uint32_t code = _sceMpegPeepBit_C05304(decoder, 0x20);
        if (code == 0x1b5u)
        {
            (void)Sce_MpegFlush32Bits_C05330(decoder);
            uint64_t identifier = static_cast<uint64_t>(static_cast<int64_t>(_sceMpegNextBit(decoder, 4u)));
            if (identifier > 10u)
                identifier = 0u;
            const uint32_t handler =
                ::ga2::load<uint32_t>(frame.addr() + static_cast<uint32_t>(identifier) * 4u);
            ::ga2::call<void(gptr<void>)>(handler, decoder);
            (void)flushByteBoundary(decoder);
        }
        else if (code == 0x1b2u)
        {
            (void)Sce_MpegFlush32Bits_C05330(decoder);
            (void)flushByteBoundary(decoder);
        }
        else
            return code;
    }
}

GA2_END_DISC_NS
