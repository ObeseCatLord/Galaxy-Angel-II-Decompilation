// SDK _decodeOrSkipFrame (C05245), all five EE discs.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;


namespace
{
    uint64_t sx754(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }
}

// The original saves s0-s3 and ra in a 0x70-byte EE frame. The callback, when installed,
// receives this frame address and the word stored at callback-table entry 1, +0x1c.
int32_t _decodeOrSkipFrame(gptr<void> mpeg, int32_t a, int32_t b)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x30u, w114::kS1);
    w114::save(frame, 0x40u, w114::kS2);
    w114::save(frame, 0x50u, w114::kS3);
    w114::save(frame, 0x60u, w114::kRa);

    const uint32_t m = mpeg.addr;
    const uint32_t dec = load<uint32_t>(m + 0x40u); // delay slot of the a2 == -1 branch
    int32_t result = 0; // s3
    bool advanced = false; // s0

    // beq a2,-1 bypasses the signed comparison; otherwise slt a1,a2 selects the same setup path.
    if (b != -1 && a >= b)
    {
        result = Mpeg_updateRefImage(gptr<void>(dec), 0);
        store<uint32_t>(frame.addr(), 1u);
        if (m != 0u)
        {
            const uint32_t table = load<uint32_t>(m + 0x40u);
            // The branch delay sets s0 before the callback slot is inspected.
            // Even a null callback skips the field toggle below.
            advanced = true;
            if (table != 0u)
            {
                const uint32_t function = load<uint32_t>(table + 0x18u);
                if (function != 0u)
                {
                    const uint32_t callbackGp = load<uint32_t>(table + 0x20u);
                    const uint32_t callbackArg = load<uint32_t>(table + 0x1cu);
                    ::ga2::GpScope gp(callbackGp);
                    ::ga2::call<void(gptr<void>, gptr<void>, uint32_t)>(function, mpeg, frame.ptr<void>(), callbackArg);
                }
            }
        }
    }
    else
    {
        if (load<uint32_t>(dec + 8u) == 0u)
        {
            store<uint32_t>(m + 8u, 0u);
            store<uint32_t>(dec + 8u, 1u);
        }
        const int32_t updated = Mpeg_updateRefImage(gptr<void>(dec), 0);
        result = updated == 0 ? 0 : (_decPicture(gptr<void>(dec)) != 0 ? 1 : 0);
    }

    if (load<uint32_t>(dec + 0x878u) != 0u)
        return 0;

    (void)Sce_MpegOutputFrame_C05273(gptr<void>(dec),
                                     static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(dec + 0x128u))),
                                     static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(dec + 4u)))));

    const uint32_t status = load<uint32_t>(dec + 0x184u);
    uint32_t consumed;
    if (status == 3u || advanced)
        consumed = load<uint32_t>(dec + 0xc0u);
    else
    {
        const uint32_t old = load<uint32_t>(dec + 0x130u);
        store<uint32_t>(dec + 0x130u, old == 0u ? 1u : 0u);
        consumed = load<uint32_t>(dec + 0xc0u);
    }
    store<uint32_t>(m + 8u, load<uint32_t>(dec + 0x128u) - consumed);

    if (load<uint32_t>(dec + 0x130u) == 0u)
    {
        store<uint32_t>(dec + 0x128u, load<uint32_t>(dec + 0x128u) + 1u);
        store<uint32_t>(dec + 4u, load<uint32_t>(dec + 4u) + 1u);
    }
    return result;
}

GA2_END_DISC_NS
