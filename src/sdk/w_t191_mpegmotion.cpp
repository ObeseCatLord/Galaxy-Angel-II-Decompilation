// Wave t191, libmpeg motion vector decoding through the IPU's VDEC command.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    constexpr uint32_t kIpuCmd191 = 0x10002000u, kIpuBp191 = 0x10002020u, kIpuTop191 = 0x10002030u;
    constexpr uint32_t kMotionCode191 = 0x38000000u, kDmVector191 = 0x3c000000u;

    // One VDEC: issues `command`, keeps the stream word (+0x848), the bits left (+0x84c) and "no code" (+0x12c); returns
    // the decoded value, the low half of the result as a signed number.
    int32_t decode191(uint32_t dec, uint32_t command)
    {
        (void)Sce_WaitIpuIdle_C05306(gptr<void>(dec));
        store<uint32_t>(kIpuCmd191, command);
        store<uint32_t>(dec + 0x828u, 0u);
        store<uint32_t>(dec + 0x82cu, 0x30000000u);
        const uint64_t result = _sceMpegWaitIpuIdle64(gptr<void>(dec));
        const uint32_t position = load<uint32_t>(kIpuBp191);
        const uint64_t top = load<uint64_t>(kIpuTop191);
        store<uint32_t>(dec + 0x848u, static_cast<uint32_t>(top));
        const uint32_t left = static_cast<int64_t>(top) >= 0 ? 0x20u : ((0u - (position & 0x1fu)) & 0x1fu);
        store<uint32_t>(dec + 0x84cu, left);
        store<uint32_t>(dec + 0x12cu, static_cast<uint32_t>(result) == 0u ? 1u : 0u);
        return static_cast<int16_t>(static_cast<uint16_t>(result));
    }
    // the prediction `value` (already halved for full-pel vectors) plus the decoded difference, wrapped to the range
    // +-16 << rSize
    int32_t wrap191(int32_t value, int32_t code, int32_t residual, uint64_t rSize)
    {
        const uint32_t shift = static_cast<uint32_t>(rSize) & 0x1fu;
        const int32_t limit = static_cast<int32_t>(0x10u << shift);
        const int32_t range = static_cast<int32_t>(static_cast<uint32_t>(limit) << 1u);
        if (code > 0)
        {
            const uint32_t delta = (static_cast<uint32_t>(code - 1) << shift) + static_cast<uint32_t>(residual);
            value = static_cast<int32_t>(static_cast<uint32_t>(value) + 1u + delta);
            if (!(value < limit))
                value = static_cast<int32_t>(static_cast<uint32_t>(value) - static_cast<uint32_t>(range));
        }
        else if (code < 0)
        {
            const uint32_t delta = (static_cast<uint32_t>(~code) << shift) + static_cast<uint32_t>(residual);
            value = static_cast<int32_t>(static_cast<uint32_t>(value) - 1u - delta);
            if (value < static_cast<int32_t>(0u - static_cast<uint32_t>(limit)))
                value = static_cast<int32_t>(static_cast<uint32_t>(value) + static_cast<uint32_t>(range));
        }
        return value;
    }
    uint32_t scaled191(int32_t value, uint64_t fullPel)
    {
        return fullPel != 0u ? static_cast<uint32_t>(value) << 1u : static_cast<uint32_t>(value);
    }
}

// orig zettai 0x00254e58, mugen-1 0x0026ea58, mugen-2 0x00256908, eigou-1 0x0027b7d0, eigou-2 0x0026fac8; cluster C05297
// Decodes a motion vector into `vector` (two words) with the differentials for dual prime into `dmvector`: per component
// the motion code (VDEC), its residual of rSize bits, the sum wrapped to the range; `dmv` also reads the differential,
// `mvscale` halves the vertical prediction before and doubles it after, `fullPel` halves before and doubles after.
// Frame 0xa0: s0 +0, s1 +0x10 ... s7 +0x70, fp +0x80, ra +0x90.
void Sce_MpegMotionVector_C05297(gptr<void> dec, gptr<int32_t> vector, gptr<int32_t> dmvector, uint64_t hRSize,
                                 uint64_t vRSize, uint64_t dmv, uint64_t mvscale, uint64_t fullPel)
{
    ::ga2::GuestFrame frame(0xa0u);
    w114::save(frame, 0x10, w114::kS1);
    w114::save(frame, 0x80, 30u);
    w114::save(frame, 0x70, 23u);
    w114::save(frame, 0x60, 22u);
    w114::save(frame, 0x50, w114::kS5);
    w114::save(frame, 0x40, w114::kS4);
    w114::save(frame, 0x30, w114::kS3);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x90, w114::kRa);
    w114::save(frame, 0x00, w114::kS0);
    const uint32_t d = dec.addr;
    const uint32_t x = vector.addr;
    const uint32_t y = vector.addr + 4u;

    int32_t code = decode191(d, kMotionCode191);
    int32_t residual = 0;
    if (hRSize != 0u && code != 0)
        residual = _sceMpegNextBit(dec, hRSize);
    int32_t value = load<int32_t>(x);
    if (fullPel != 0u)
        value >>= 1;
    value = wrap191(value, code, residual, hRSize);
    store<uint32_t>(x, scaled191(value, fullPel));
    if (dmv != 0u)
        store<int32_t>(dmvector.addr, decode191(d, kDmVector191));

    code = decode191(d, kMotionCode191);
    residual = 0;
    if (vRSize != 0u && code != 0)
        residual = _sceMpegNextBit(dec, vRSize);
    if (mvscale != 0u)
        store<int32_t>(y, load<int32_t>(y) >> 1);
    value = load<int32_t>(y);
    if (fullPel != 0u)
        value >>= 1;
    value = wrap191(value, code, residual, vRSize);
    store<uint32_t>(y, scaled191(value, fullPel));
    if (mvscale != 0u)
        store<uint32_t>(y, load<uint32_t>(y) << 1u);
    if (dmv != 0u)
        store<int32_t>(dmvector.addr + 4u, decode191(d, kDmVector191));
}
GA2_END_DISC_NS
