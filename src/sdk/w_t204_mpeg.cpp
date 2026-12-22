// t204: _decMB0 (C05299), the libmpeg macroblock header decoder (SDK symbol database match).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t204.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx204m(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    constexpr uint32_t kIpuCmd204 = 0x10002000u, kIpuCtrl204 = 0x10002010u, kIpuBp204 = 0x10002020u,
                       kIpuTop204 = 0x10002030u;
}

// orig zettai 0x00255420, mugen-1 0x0026f020, mugen-2 0x00256ed0, eigou-1 0x0027bda0, eigou-2 0x00270090; cluster C05299
// SDK symbol _decMB0. Decodes one macroblock header with the IPU: the type (*mbType), the motion type and DCT type, the
// quantiser scale code (+0x1C4), the motion vectors into `pmv` and, for a coded macroblock, starts the block decode
// into the current buffer. Returns 1, or 0 on a decode error. a0..t2 are the seven arguments; frame 0xD0.
int32_t _decMB0(gptr<void> dec, gptr<int32_t> mbType, gptr<int32_t> motionType, gptr<int32_t> dctType, gptr<int32_t> pmv,
                gptr<int32_t> fieldSelect, gptr<int32_t> dmvector)
{
    ::ga2::GuestFrame frame(0xd0u);
    w114::save(frame, 0x90u, 22u);
    w114::save(frame, 0x80u, w114::kS5);
    w114::save(frame, 0x60u, w114::kS3);
    w114::save(frame, 0x40u, w114::kS1);
    w114::save(frame, 0x30u, w114::kS0);
    w114::save(frame, 0xc0u, w114::kRa);
    w114::save(frame, 0xb0u, 30u);
    w114::save(frame, 0xa0u, 23u);
    w114::save(frame, 0x70u, w114::kS4);
    w114::save(frame, 0x50u, w114::kS2);

    const uint32_t picture = field<uint32_t>(dec, 0x160u);
    const uint32_t control = load<uint32_t>(kIpuCtrl204);
    store<uint32_t>(kIpuCtrl204, (control & 0xf8ffffffu) | (picture << 24u));
    store<uint32_t>(frame.addr() + 0x20u, dctType.addr);
    store<uint32_t>(frame.addr() + 0x24u, fieldSelect.addr);
    (void)Sce_WaitIpuIdle_C05306(dec);
    store<uint32_t>(kIpuCmd204, 0x34000000u);
    field<uint32_t>(dec, 0x828u) = 0u;
    field<uint32_t>(dec, 0x82cu) = 0x30000000u;
    const uint64_t decoded = _sceMpegWaitIpuIdle64(dec);
    const uint32_t pointer = load<uint32_t>(kIpuBp204);
    const uint64_t top = load<uint64_t>(kIpuTop204);
    field<uint32_t>(dec, 0x848u) = static_cast<uint32_t>(top);
    field<uint32_t>(dec, 0x84cu) =
        static_cast<int64_t>(top) >= 0 ? 0x20u : ((0u - (pointer & 0x1fu)) & 0x1fu);

    const int32_t type = static_cast<int32_t>(static_cast<int16_t>(decoded & 0xffffu));
    field<uint32_t>(dec, 0x12cu) = static_cast<uint32_t>(decoded) == 0u ? 1u : 0u;
    store<int32_t>(mbType.addr, type);
    if (type == 0)
    {
        (void)_sceMpegError(sx204m(dec.addr), sx204m(kData_Str_MpegBadMbType_t204), decoded, w114::reg(7u), w114::reg(8u),
                            w114::reg(9u), w114::reg(10u), w114::reg(11u));
        field<uint32_t>(dec, 0x12cu) = 1u;
        return 0;
    }

    if ((type & 0xc) != 0)
    {
        if (field<int32_t>(dec, 0x184u) == 3 && field<int32_t>(dec, 0x18cu) != 0)
            store<int32_t>(motionType.addr, 2);
        else
            store<int32_t>(motionType.addr, _sceMpegNextBit(dec, 2u));
    }
    else if ((type & 1) != 0 && field<int32_t>(dec, 0x190u) != 0)
        store<int32_t>(motionType.addr, field<int32_t>(dec, 0x184u) == 3 ? 2 : 1);

    const int32_t structure = field<int32_t>(dec, 0x184u);
    const int32_t motion = load<int32_t>(motionType.addr);
    uint32_t count, dualPrime;
    if (structure == 3)
    {
        count = motion == 1 ? 2u : 1u;
        dualPrime = motion == 2 ? 1u : 0u;
    }
    else
    {
        count = motion == 2 ? 2u : 1u;
        dualPrime = 0u;
    }
    const uint32_t dmv = motion == 3 ? 1u : 0u;
    const uint32_t mvScale = dualPrime == 0u && structure == 3 ? 1u : 0u;

    int32_t dct = 0;
    if (structure == 3 && field<int32_t>(dec, 0x18cu) == 0 && (load<int32_t>(mbType.addr) & 3) != 0)
        dct = _sceMpegNextBit(dec, 1u);
    store<int32_t>(load<uint32_t>(frame.addr() + 0x20u), dct);

    if ((load<uint32_t>(mbType.addr) & 0x10u) != 0u)
        field<int32_t>(dec, 0x1c4u) = _sceMpegNextBit(dec, 5u);

    // the first set of motion vectors: forward, or the concealment vectors of an intra macroblock
    const uint32_t flags = load<uint32_t>(mbType.addr);
    if ((flags & 8u) != 0u || ((flags & 1u) != 0u && field<int32_t>(dec, 0x190u) != 0))
    {
        if (field<uint32_t>(dec, 0x858u) != 0u)
        {
            const uint32_t vertical = field<uint32_t>(dec, 0x178u), horizontal = field<uint32_t>(dec, 0x174u);
            Sce_MpegMotionVectors_C05298(dec, pmv, dmvector, gptr<int32_t>(load<uint32_t>(frame.addr() + 0x24u)), 0u, count,
                                         dualPrime, sx204m(horizontal - 1u), vertical - 1u, dmv, mvScale);
        }
        else
        {
            const uint64_t range = sx204m(field<uint32_t>(dec, 0x168u) - 1u);
            Sce_MpegMotionVector_C05297(dec, pmv, dmvector, range, range, 0u, 0u, sx204m(field<uint32_t>(dec, 0x164u)));
        }
    }
    if (field<uint32_t>(dec, 0x12cu) != 0u)
        return 0;

    // the second set: backward
    if ((load<uint32_t>(mbType.addr) & 4u) != 0u)
    {
        if (field<uint32_t>(dec, 0x858u) != 0u)
        {
            const uint32_t vertical = field<uint32_t>(dec, 0x180u), horizontal = field<uint32_t>(dec, 0x17cu);
            Sce_MpegMotionVectors_C05298(dec, pmv, dmvector, gptr<int32_t>(load<uint32_t>(frame.addr() + 0x24u)), 1u, count,
                                         dualPrime, sx204m(horizontal - 1u), vertical - 1u, 0u, mvScale);
        }
        else
        {
            const uint64_t range = sx204m(field<uint32_t>(dec, 0x170u) - 1u);
            Sce_MpegMotionVector_C05297(dec, gptr<int32_t>(pmv.addr + 8u), dmvector, range, range, 0u, 0u,
                                        sx204m(field<uint32_t>(dec, 0x16cu)));
        }
    }
    if (field<uint32_t>(dec, 0x12cu) != 0u)
        return 0;

    uint32_t now = load<uint32_t>(mbType.addr);
    if ((now & 1u) != 0u && field<uint32_t>(dec, 0x190u) != 0u)
    {
        (void)Sce_MpegFlushBufThunk_C05307(dec, 1u);
        now = load<uint32_t>(mbType.addr);
    }
    if ((now & 3u) != 0u)
    {
        const uint32_t slot = field<uint32_t>(dec, 0x820u);
        (void)receiveDataFromIPU(load<uint32_t>(dec.addr + slot * 0x140u + 0x5a4u), 0x300);
        (void)Sce_WaitIpuIdle_C05306(dec);
        const uint32_t dctPointer = load<uint32_t>(frame.addr() + 0x20u);
        const uint32_t dcReset = field<uint32_t>(dec, 0x1c0u);
        const uint32_t dctBit = load<uint32_t>(dctPointer);
        const uint32_t intra = load<uint32_t>(mbType.addr) & 1u;
        const uint32_t scaleCode = field<uint32_t>(dec, 0x1c4u);
        const uint32_t command =
            (intra << 27u) | (dctBit << 25u) | (dcReset << 26u) | (scaleCode << 16u) | 0x20000000u;
        store<uint32_t>(kIpuCmd204, command);
        const uint32_t mode = command & 0xf0000000u;
        field<uint32_t>(dec, 0x82cu) = mode;
        field<uint32_t>(dec, 0x828u) =
            mode == 0x20000000u || mode == 0x30000000u || mode == 0x40000000u ? 0u : 1u;
    }
    else
        store<uint32_t>(dec.addr + field<uint32_t>(dec, 0x820u) * 0x140u + 0x6dcu, 1u);

    const uint32_t error = field<uint32_t>(dec, 0x12cu);
    field<uint32_t>(dec, 0x1c0u) = 0u;
    if (error != 0u)
        return 0;

    bool keep;
    if ((load<uint32_t>(mbType.addr) & 1u) == 0u)
    {
        field<uint32_t>(dec, 0x1c0u) = 1u;
        keep = (load<uint32_t>(mbType.addr) & 1u) == 0u || field<uint32_t>(dec, 0x190u) != 0u;
    }
    else
        keep = field<uint32_t>(dec, 0x190u) != 0u;
    if (!keep)
        for (const uint32_t offset : {0x14u, 0x10u, 0x4u, 0x0u, 0x1cu, 0x18u, 0xcu, 0x8u})
            store<uint32_t>(pmv.addr + offset, 0u);

    const uint32_t coding = field<uint32_t>(dec, 0x160u);
    if (coding == 2u && (load<uint32_t>(mbType.addr) & 9u) == 0u)
    {
        for (const uint32_t offset : {0x0u, 0x14u, 0x10u, 0x4u})
            store<uint32_t>(pmv.addr + offset, 0u);
        if (field<int32_t>(dec, 0x184u) == 3)
            store<uint32_t>(motionType.addr, coding);
        else
        {
            store<int32_t>(motionType.addr, 1);
            store<uint32_t>(load<uint32_t>(frame.addr() + 0x24u), field<uint32_t>(dec, 0x184u) == 2u ? 1u : 0u);
        }
    }
    return 1;
}
GA2_END_DISC_NS
