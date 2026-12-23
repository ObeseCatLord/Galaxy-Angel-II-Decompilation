// t222: _pictureCodingExtension of the MPEG library.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x00257d40, mugen-1 0x00271940, mugen-2 0x002597f0, eigou-1 0x0027e6c0, eigou-2 0x002729b0; cluster C05325
// _pictureCodingExtension (SDK symbol database match): the fields at +0x174..+0x198 of the decoder, the three coding flags
// of IPU_CTRL (bits 16..17 precision, then 22, 21 and 20), and the composite display fields when present (read and dropped).
// +0xe8 takes the picture structure the first time. Returns the last word peeked. Frame 0x20. The two tail calls after the
// return are separate entry points.
int32_t _pictureCodingExtension(gptr<void> dec)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t self = dec.addr;
    const auto next = [&](uint64_t count) { return static_cast<uint32_t>(_sceMpegNextBit(dec, count)); };
    const auto control = [](uint32_t mask, uint32_t bits) {
        store<uint32_t>(0x10002010u, (load<uint32_t>(0x10002010u) & mask) | bits);
    };
    store<uint32_t>(self + 0x174u, next(4u));
    store<uint32_t>(self + 0x178u, next(4u));
    store<uint32_t>(self + 0x17cu, next(4u));
    store<uint32_t>(self + 0x180u, next(4u));
    control(0xfffcffffu, next(2u) << 16);
    const uint32_t structure = next(2u);
    const uint32_t previous = load<uint32_t>(self + 0xe8u);
    store<uint32_t>(self + 0x184u, structure);
    if (previous == 0u)
        store<uint32_t>(self + 0xe8u, structure);
    store<uint32_t>(self + 0x188u, next(1u));
    store<uint32_t>(self + 0x18cu, next(1u));
    store<uint32_t>(self + 0x190u, next(1u));
    control(0xffbfffffu, next(1u) << 22);
    control(0xffdfffffu, next(1u) << 21);
    control(0xffefffffu, next(1u) << 20);
    store<uint32_t>(self + 0x194u, next(1u));
    (void)next(1u);
    store<uint32_t>(self + 0x198u, next(1u));
    uint32_t last = next(1u);
    if (last != 0u)
    {
        (void)next(1u);
        (void)next(3u);
        (void)next(1u);
        (void)next(7u);
        last = next(8u);
    }
    return static_cast<int32_t>(last);
}
GA2_END_DISC_NS
