// t202: libmpeg: _sceMpegFlush (the pictures still held are put out) and _sceMpegSliceA0 (the header of a slice up to
// its first macroblock address). Names from the SDK symbol database.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::store;

namespace
{
    uint64_t sxMpeg202(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x0024fd50, mugen-1 0x00269950, mugen-2 0x00251800, eigou-1 0x002766c8, eigou-2 0x0026a9c0; cluster C05272
// _sceMpegFlush: when the decoder (the word at +0x40) holds a picture, puts it out (frame or field pair; an error when the
// second field is missing) and notes the picture number. Returns 1 when it did, else 0. Frame 0x30.
int32_t _sceMpegFlush(gptr<void> mpeg)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x20u, w114::kRa);
    w114::save(frame, 0u, w114::kS0);
    const uint32_t address = field<uint32_t>(mpeg, 0x40);
    const gptr<void> dec(address);
    if (field<uint32_t>(dec, 4) == 0u || field<uint32_t>(dec, 8) == 0u)
        return 0;
    const uint32_t number = field<uint32_t>(dec, 0x128);
    if (field<uint32_t>(dec, 0x130) != 0u)
        (void)_sceMpegError(sxMpeg202(address), sxMpeg202(kData_StrMpegSecondField_t202), sxMpeg202(number), 0u, 0u, 0u, 0u, 0u);
    else if (field<uint32_t>(dec, 0x184) == 3u)
        (void)_dispRefImage(sxMpeg202(address), gptr<void>(field<uint32_t>(dec, 0x1cc)));
    else
        (void)_dispRefImageField(sxMpeg202(address), gptr<void>(field<uint32_t>(dec, 0x1dc)),
                                 gptr<void>(field<uint32_t>(dec, 0x1ec)));
    const uint32_t now = field<uint32_t>(dec, 0x128);
    const uint32_t first = field<uint32_t>(dec, 0xc0);
    field<uint32_t>(dec, 0x130) = 0u;
    field<uint32_t>(mpeg, 8) = now - first;
    field<uint32_t>(dec, 4) = 0u;
    return 1;
}

// orig zettai 0x002571a8, mugen-1 0x00270da8, mugen-2 0x00258c58, eigou-1 0x0027db28, eigou-2 0x00271e18; cluster C05317
// _sceMpegSliceA0: finds the next start code (or stops on the flag +0x878), reads the slice header and the first address
// increment. 0: *address is the macroblock before the first one, *increment is 1 and the eight words at `cleared` are 0.
// 1: the increment could not be decoded. 2: the start code is not a slice. a1 is not read. Frame 0x60.
int32_t _sceMpegSliceA0(gptr<void> dec, uint64_t unused, gptr<int32_t> address, gptr<int32_t> increment, gptr<int32_t> cleared)
{
    (void)unused;
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 0x40u, w114::kS4);
    w114::save(frame, 0x30u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x50u, w114::kRa);
    field<uint32_t>(dec, 0x12c) = 0u;
    (void)flushByteBoundary(dec);
    for (;;)
    {
        if (_sceMpegPeepBit_C05304(dec, 0x18) == 1u || field<uint32_t>(dec, 0x878) != 0u)
            break;
        (void)Sce_MpegFlushBuffer_C05328(dec, 8u);
        ::ga2::abi::spin();
    }
    const uint32_t code = _sceMpegPeepBit_C05304(dec, 0x20);
    if (!(code - 0x101u < 0xafu))
    {
        (void)_sceMpegError1(sxMpeg202(dec.addr), sxMpeg202(kData_StrSliceRange_t202), sxMpeg202(code), 0u, 0u, 0u, 0u, 0u);
        return 2;
    }
    (void)Sce_MpegFlush32Bits_C05330(dec);
    field<uint32_t>(dec, 0x1c4) = static_cast<uint32_t>(_sceMpegNextBit(dec, 5u));
    if (_sceMpegNextBit(dec, 1u) != 0)
    {
        (void)_sceMpegNextBit(dec, 1u);
        (void)Sce_MpegFlushBuffer_C05328(dec, 7u);
        while (_sceMpegNextBit(dec, 1u) != 0)
        {
            ::ga2::abi::spin();
            (void)Sce_MpegFlushBuffer_C05328(dec, 8u);
        }
    }
    const uint32_t step = static_cast<uint32_t>(_sceMpegMbAddressIncrement(dec));
    store<uint32_t>(increment.addr, step);
    if (field<uint32_t>(dec, 0x12c) != 0u)
    {
        (void)_sceMpegError(sxMpeg202(dec.addr), sxMpeg202(kData_StrSliceError_t202), sxMpeg202(step), 0u, 0u, 0u, 0u, 0u);
        return 1;
    }
    const uint32_t row = (code & 0xffu) - 1u;
    store<uint32_t>(address.addr, row * field<uint32_t>(dec, 0x13c) + step - 1u);
    store<uint32_t>(increment.addr, 1u);
    field<uint32_t>(dec, 0x1c0) = 1u;
    for (const uint32_t offset : {8u, 0x14u, 0x10u, 4u, 0u, 0x1cu, 0x18u, 0xcu})
        store<uint32_t>(cleared.addr + offset, 0u);
    return 0;
}
GA2_END_DISC_NS
