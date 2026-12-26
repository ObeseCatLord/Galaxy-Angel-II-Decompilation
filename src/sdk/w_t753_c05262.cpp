// Wave t753, SDK symbol _decPicture (C05262).
#include "ga2gen.h"
#include "ga2/field.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

namespace
{
    constexpr uint32_t kFirstError[5] = {0x002ee5b8u, 0x0030bd58u, 0x002f0258u, 0x0031a5c8u, 0x0030d1e8u};
    constexpr uint32_t kPictureError[5] = {0x002ee5d8u, 0x0030bd78u, 0x002f0278u, 0x0031a5e8u, 0x0030d208u};

    uint64_t signExtendGuestPointer753(uint32_t address)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(address)));
    }
}

// EE frame is 0x30 bytes: s0 at +0, s1 at +0x10, ra at +0x20.
// C05288 is called on the state-3 pending-error path and on states other than 1, 2, or 3.
int32_t _decPicture(::ga2::gptr<void> dec)
{
    using ::ga2::field;
    using ::ga2::gptr;

    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x20u, w114::kRa);

    const uint32_t d = dec.addr;
    int32_t state = field<int32_t>(dec, 0x184u);
    if (state == 3u && field<uint32_t>(dec, 0x130u) != 0u)
    {
        (void)_sceMpegError(signExtendGuestPointer753(d), kFirstError[GA2_DISC], w114::reg(6u), w114::reg(7u),
                            w114::reg(8u), w114::reg(9u), w114::reg(10u), w114::reg(11u));
        field<uint32_t>(dec, 0x130u) = 0u;
        // The listing reloads +0x184 after C05288; preserve any callback side effect.
        state = field<int32_t>(dec, 0x184u);
    }

    uint32_t resultRecord;
    if (state == 2u)
        resultRecord = field<uint32_t>(dec, 0x1f0u);
    else if (state == 1u)
        resultRecord = field<uint32_t>(dec, 0x1e0u);
    else
        resultRecord = field<uint32_t>(dec, 0x1d0u);

    // Branches for state 1, 2, and 3 jump over this call. State 0 and states >=4 call it.
    if (state != 1 && state != 2 && state != 3)
        (void)_sceMpegError(signExtendGuestPointer753(d), kPictureError[GA2_DISC], w114::reg(6u), w114::reg(7u),
                            w114::reg(8u), w114::reg(9u), w114::reg(10u), w114::reg(11u));

    const int32_t result = _sceMpegPictureData0(gptr<void>(d));
    if (result != 0)
        field<uint32_t>(gptr<void>(resultRecord), 0x28u) = 1u;
    return result;
}

GA2_END_DISC_NS
