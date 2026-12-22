// libmpeg's bit reader (t185). Name from the SDK symbol database.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x255dd8, mugen-1 0x26f9d8, mugen-2 0x257888, eigou-1 0x27c758, eigou-2 0x270a48; cluster C05303
// _sceMpegNextBit(dec, count): the next `count` bits of the stream without consuming them. +0x848 is the IPU's peeked
// word, +0x84c the number of bits still valid in it, +0x828 set when it has to be refilled, +0x82c the DMA mode word of
// the wait. count is compared and combined as a whole register. Frame 0x30: s0 +0, s1 +0x10, ra +0x20.
int32_t _sceMpegNextBit(gptr<void> dec, uint64_t count)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS1);
    w114::save(frame, 0x20, w114::kRa);
    (void)Sce_WaitIpuIdle_C05306(dec);

    const auto refill = [&] {
        field<uint32_t>(dec, 0x848) = static_cast<uint32_t>(_sceMpegWaitIpuIdle64(dec));
    };
    if (field<uint32_t>(dec, 0x828) != 0u ||
        static_cast<int64_t>(field<int32_t>(dec, 0x84c)) < static_cast<int64_t>(count))
    {
        ::ga2::store<uint32_t>(0x10002000u, 0x40000000u);
        field<uint32_t>(dec, 0x828) = 0u;
        field<uint32_t>(dec, 0x82c) = 0x40000000u;
        refill();
    }

    const uint64_t command = count | 0x40000000u;
    field<uint32_t>(dec, 0x84c) = 32u;
    const uint32_t peeked = field<uint32_t>(dec, 0x848);
    const uint64_t mode = command & 0xfffffffff0000000ull;
    ::ga2::store<uint32_t>(0x10002000u, static_cast<uint32_t>(command));
    const uint32_t shift = 0x20u - static_cast<uint32_t>(count);
    field<uint32_t>(dec, 0x82c) = static_cast<uint32_t>(mode);
    const uint32_t bits = peeked >> (shift & 31u);
    const bool dmaMode = mode == 0x20000000u || mode == 0x30000000u || mode == 0x40000000u;
    field<uint32_t>(dec, 0x828) = dmaMode ? 0u : 1u;
    refill();
    return static_cast<int32_t>(bits);
}
GA2_END_DISC_NS
