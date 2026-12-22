// t205: libmpeg's slice decoder (_slice0) and picture header reader.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx205m(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x00254b28, mugen-1 0x0026e728, mugen-2 0x002565d8, eigou-1 0x0027b4a8, eigou-2 0x0026f798; cluster C05296
// SDK symbol _slice0. Reads the slice header, then decodes macroblocks while the address is below `limit`: waits for
// the IPU (and feeds it) after each, records the bit position, reads the next address increment and decodes or skips
// the macroblock, runs motion compensation and swaps the two macroblock buffers. Returns 0 when the limit is reached
// or the slice reader's / error values: 1 skipped-mode end, 2 errors, 3 end of slice, 4 when the callback word +0x878
// stopped the wait (2 after an IPU error). Frame 0xE0: cleared +0, fieldSelect +0x20, dmvector +0x30, address +0x40,
// increment +0x44, mbType +0x48, motionType +0x4C, dctType +0x50, s0..s6 +0x60..+0xC0, ra +0xD0.
int32_t _slice0(gptr<void> dec, int32_t limit)
{
    ::ga2::GuestFrame frame(0xe0u);
    w114::save(frame, 0xc0u, 22u);
    w114::save(frame, 0x60u, w114::kS0);
    const uint32_t sp = frame.addr(), d = dec.addr;
    store<uint32_t>(sp + 0x40u, 0u);
    store<uint32_t>(sp + 0x44u, 0u);
    w114::save(frame, 0xd0u, w114::kRa);
    w114::save(frame, 0xb0u, w114::kS5);
    w114::save(frame, 0xa0u, w114::kS4);
    w114::save(frame, 0x90u, w114::kS3);
    w114::save(frame, 0x80u, w114::kS2);
    w114::save(frame, 0x70u, w114::kS1);
    const int32_t header = _sceMpegSliceA0(dec, static_cast<uint64_t>(static_cast<int64_t>(limit)),
                                           gptr<int32_t>(sp + 0x40u), gptr<int32_t>(sp + 0x44u), gptr<int32_t>(sp));
    if (header != 0)
        return header;
    field<uint32_t>(dec, 0x12cu) = 0u;
    for (;;)
    {
        if (!(static_cast<int32_t>(load<uint32_t>(sp + 0x40u)) < limit))
            return 0;
        const uint32_t slot = load<uint32_t>(d + 0x820u) * 0x140u;
        store<uint32_t>(slot + d + 0x6dcu, 0u);
        (void)Sce_WaitIpuIdle_C05306(dec);
        uint32_t proceed = 1u; // s5
        bool stopped = false;
        if (load<uint32_t>(0x1000b020u) != 0u && (load<uint32_t>(0x10002010u) & 0x4000u) == 0u)
        {
            for (;;)
            {
                if (load<uint32_t>(0x1000b420u) == 0u && (load<uint32_t>(0x1000b400u) & 0x100u) == 0u)
                    (void)_sceMpegDispatchMpegCbNodata(gptr<void>(load<uint32_t>(d + 0x868u)));
                if (load<uint32_t>(d + 0x878u) != 0u)
                {
                    stopped = true;
                    break;
                }
                if (load<uint32_t>(0x1000b020u) == 0u || (load<uint32_t>(0x10002010u) & 0x4000u) != 0u)
                    break;
                ::ga2::abi::spin();
            }
        }
        if (stopped)
        {
            (void)_sceMpegStopIpuDma();
            proceed = 0u;
        }
        else
        {
            const uint32_t position = load<uint32_t>(0x10002020u);
            const uint64_t top = load<uint64_t>(0x10002030u);
            store<uint32_t>(d + 0x848u, static_cast<uint32_t>(top));
            uint32_t remaining = 0x20u;
            if (static_cast<int64_t>(top) < 0)
            {
                const uint32_t used = position & 0x1fu;
                remaining = used != 0u ? 0x20u - used : 0u;
            }
            store<uint32_t>(d + 0x84cu, remaining);
            if ((load<uint32_t>(0x10002010u) & 0x4000u) != 0u)
            {
                proceed = 0u;
                _sceMpegErrorBdec(sx205m(d), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
            }
        }
        if (proceed == 0u)
            return load<uint32_t>(d + 0x878u) != 0u ? 4 : 2;
        if (load<uint32_t>(sp + 0x44u) == 0u)
        {
            if (_sceMpegPeepBit_C05304(dec, 0x17) == 0u)
            {
                store<uint32_t>(d + 0x12cu, 0u);
                return 3;
            }
            if (load<uint32_t>(d + 0x12cu) != 0u)
            {
                store<uint32_t>(d + 0x12cu, 0u);
                return 3;
            }
            const int32_t step = _sceMpegMbAddressIncrement(dec);
            const uint32_t failed = load<uint32_t>(d + 0x12cu);
            store<uint32_t>(sp + 0x44u, static_cast<uint32_t>(step));
            if (failed != 0u)
            {
                store<uint32_t>(d + 0x12cu, 0u);
                return 1;
            }
        }
        const bool inside = static_cast<int32_t>(load<uint32_t>(sp + 0x40u)) < limit;
        const uint32_t increment = load<uint32_t>(sp + 0x44u);
        if (!inside)
        {
            (void)_sceMpegError(sx205m(d), sx205m(kData_Str_MpegSliceError_t205), 0u, 0u, 0u, 0u, 0u, 0u);
            return 2;
        }
        if (increment == 1u)
        {
            if (_decMB0(dec, gptr<int32_t>(sp + 0x48u), gptr<int32_t>(sp + 0x4cu), gptr<int32_t>(sp + 0x50u),
                        gptr<int32_t>(sp), gptr<int32_t>(sp + 0x20u), gptr<int32_t>(sp + 0x30u)) == 0)
            {
                store<uint32_t>(d + 0x12cu, 0u);
                return 1;
            }
        }
        else if (_skipMB0(sx205m(d), gptr<uint32_t>(sp), sx205m(sp + 0x4cu), sx205m(sp + 0x20u),
                          gptr<uint32_t>(sp + 0x48u), 0u, 0u, 0u) == 0)
        {
            store<uint32_t>(d + 0x12cu, 0u);
            return 2;
        }
        if (_motionComp0(sx205m(d), static_cast<int32_t>(load<uint32_t>(sp + 0x40u)),
                         static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(sp + 0x44u))),
                         sx205m(load<uint32_t>(sp + 0x48u)),
                         static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(sp + 0x4cu))), sx205m(sp),
                         sx205m(sp + 0x20u), sx205m(sp + 0x30u)) == 0)
        {
            store<uint32_t>(d + 0x12cu, 0u);
            return 2;
        }
        if (load<uint32_t>(sp + 0x40u) != 0u)
            Sce_FinishMpegBuffer_C05294(sx205m(d), static_cast<int32_t>(load<uint32_t>(d + 0x820u) ^ 1u));
        const uint32_t address = load<uint32_t>(sp + 0x40u);
        const uint32_t buffer = load<uint32_t>(d + 0x820u);
        const uint32_t left = load<uint32_t>(sp + 0x44u);
        store<uint32_t>(sp + 0x40u, address + 1u);
        store<uint32_t>(d + 0x820u, buffer ^ 1u);
        store<uint32_t>(sp + 0x44u, left - 1u);
    }
}

// orig zettai 0x002579b0, mugen-1 0x002715b0, mugen-2 0x00259460, eigou-1 0x0027e330, eigou-2 0x00272620; cluster C05321
// SDK symbol _pictureHeader. Reads the temporal reference, picture type and delay, the motion vector codes of P and B
// pictures and the extra information bytes, then extension and user data; then updates the picture order words
// (+0x1bc, +0x860, +0x864). Returns the value left in +0x860. Frame 0x30: s0 +0, s1 +0x10, ra +0x20.
int32_t _pictureHeader(gptr<void> dec)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t d = dec.addr;
    const int32_t reference = _sceMpegNextBit(dec, 0xau);
    store<uint32_t>(d + 0x160u, static_cast<uint32_t>(_sceMpegNextBit(dec, 3u)));
    (void)_sceMpegNextBit(dec, 0x10u);
    if (load<uint32_t>(d + 0x160u) - 2u < 2u)
    {
        store<uint32_t>(d + 0x164u, static_cast<uint32_t>(_sceMpegNextBit(dec, 1u)));
        store<uint32_t>(d + 0x168u, static_cast<uint32_t>(_sceMpegNextBit(dec, 3u)));
        if (load<uint32_t>(d + 0x160u) == 3u)
        {
            store<uint32_t>(d + 0x16cu, static_cast<uint32_t>(_sceMpegNextBit(dec, 1u)));
            store<uint32_t>(d + 0x170u, static_cast<uint32_t>(_sceMpegNextBit(dec, 3u)));
        }
    }
    while (_sceMpegNextBit(dec, 1u) != 0)
        (void)Sce_MpegFlushBuffer_C05328(dec, 8u);
    (void)_extensionAndUserData(dec);
    uint32_t wrapped = 0u; // a1
    int32_t carried = 0;   // a0
    if (load<uint32_t>(d + 0x160u) != 3u && reference != 0)
    {
        if (reference >= 0)
            store<uint32_t>(d + 0x864u, 0u);
        else
        {
            wrapped = load<uint32_t>(d + 0x864u) < 1u ? 1u : 0u;
            store<uint32_t>(d + 0x864u, 0u);
        }
        carried = reference;
    }
    const uint32_t order = load<uint32_t>(d + 0x85cu) + static_cast<uint32_t>(reference);
    store<uint32_t>(d + 0x1bcu, order);
    // (a wrapped negative reference adds 0x400; the original's skip of that add needs reference < reference)
    if (wrapped != 0u && !(carried < reference))
        store<uint32_t>(d + 0x1bcu, order + 0x400u);
    uint32_t highest = load<uint32_t>(d + 0x860u);
    const int32_t current = static_cast<int32_t>(load<uint32_t>(d + 0x1bcu));
    if (static_cast<int32_t>(highest) < current)
        highest = static_cast<uint32_t>(current);
    store<uint32_t>(d + 0x860u, highest);
    return static_cast<int32_t>(highest);
}
GA2_END_DISC_NS
