// _sceMpegPictureData0 (N5). The IPU and DMA polls below remain guest-visible
// hardware reads; spin() provides an EE scheduler checkpoint on each wait turn.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    constexpr uint32_t kD3Chcr = 0x1000b000u;
    constexpr uint32_t kD3Qwc = 0x1000b020u;
    constexpr uint32_t kD4Chcr = 0x1000b400u;
    constexpr uint32_t kD4Qwc = 0x1000b420u;
    constexpr uint32_t kD9Chcr = 0x1000d400u;
    constexpr uint32_t kIpuCtrl = 0x10002010u;
    constexpr uint32_t kIpuBp = 0x10002020u;
    constexpr uint32_t kIpuTop = 0x10002030u;
    constexpr uint32_t kIpuError = 0x4000u;
    constexpr uint32_t kDmaStart = 0x100u;
    constexpr uint32_t kErrorMessage[5] = {
        0x002ee790u, 0x0030bf30u, 0x002f0430u, 0x0031a7a0u, 0x0030d3c0u
    };

    uint64_t sx752(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    int32_t arithmeticShiftRightOne752(int32_t value)
    {
        const uint32_t bits = static_cast<uint32_t>(value);
        return static_cast<int32_t>((bits >> 1u) | (bits & 0x80000000u));
    }
}

// orig zettai 0x002548e8, mugen-1 0x0026e4e8, mugen-2 0x00256398,
// eigou-1 0x0027b268, eigou-2 0x0026f558; cluster C05295.
int32_t _sceMpegPictureData0(gptr<void> dec)
{
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x30u, w114::kS3);
    w114::save(frame, 0x40u, w114::kS4);
    w114::save(frame, 0x50u, w114::kS5);
    w114::save(frame, 0x60u, 22u);
    w114::save(frame, 0x70u, w114::kRa);

    const uint32_t d = dec.addr;
    field<uint32_t>(dec, 0x820u) = 0u;
    field<uint32_t>(dec, 0x824u) = 0u;

    // MIPS MUL keeps the low word; then the original uses a signed arithmetic shift.
    const uint32_t product = load<uint32_t>(d + 0x13cu) * load<uint32_t>(d + 0x140u);
    int32_t limit = static_cast<int32_t>(product);
    if (load<uint32_t>(d + 0x184u) != 3u)
        limit = arithmeticShiftRightOne752(limit);

    int32_t sliceResult;
    do
    {
        sliceResult = _slice0(dec, limit);
        if (sliceResult == 1 || sliceResult == 3) ::ga2::abi::spin();
    } while (sliceResult == 1 || sliceResult == 3);

    // The SDK performs both idle waits before consulting the transfer registers.
    (void)Sce_WaitIpuIdle_C05306(dec);
    (void)Sce_WaitIpuIdle_C05306(dec);

    bool stoppedByCallback = false;
    if (load<uint32_t>(kD3Qwc) != 0u && (load<uint32_t>(kIpuCtrl) & kIpuError) == 0u)
    {
        for (;;)
        {
            if (load<uint32_t>(kD4Qwc) == 0u && (load<uint32_t>(kD4Chcr) & kDmaStart) == 0u)
                (void)_sceMpegDispatchMpegCbNodata(gptr<void>(load<uint32_t>(d + 0x868u)));

            if (load<uint32_t>(d + 0x878u) != 0u)
            {
                (void)_sceMpegStopIpuDma();
                stoppedByCallback = true;
                break;
            }

            if (load<uint32_t>(kD3Qwc) == 0u || (load<uint32_t>(kIpuCtrl) & kIpuError) != 0u)
                break;

            ::ga2::abi::spin();
        }
    }

    // s6 starts at one on this path. Stop and BDEC-error paths set it to zero;
    // the latter additionally calls the named BDEC error handler.
    uint32_t continueFlag = stoppedByCallback ? 0u : 1u;
    if (!stoppedByCallback)
    {
        const uint32_t bp = load<uint32_t>(kIpuBp);
        const uint64_t top = load<uint64_t>(kIpuTop);
        field<int32_t>(dec, 0x848u) = static_cast<int32_t>(static_cast<uint32_t>(top));

        uint32_t remaining = 0x20u;
        if (static_cast<int64_t>(top) < 0)
        {
            const uint32_t used = bp & 0x1fu;
            remaining = used == 0u ? 0u : 0x20u - used;
        }
        field<uint32_t>(dec, 0x84cu) = remaining;

        if ((load<uint32_t>(kIpuCtrl) & kIpuError) != 0u)
        {
            continueFlag = 0u;
            _sceMpegErrorBdec(sx752(d), bp, w114::reg(6u), w114::reg(7u), w114::reg(8u), w114::reg(9u), w114::reg(10u), w114::reg(11u));
        }
    }

    if (continueFlag == 0u && load<uint32_t>(d + 0x878u) != 0u)
        return 4;

    // D9 transfers must finish before the decoder reports/returns. Keep the
    // hardware poll and yield to the EE scheduler on every busy turn.
    const uint32_t finalState = continueFlag ? static_cast<uint32_t>(sliceResult) : 2u;
    const uint32_t finalResult = finalState < 1u ? 1u : 0u;
    while ((load<uint32_t>(kD9Chcr) & kDmaStart) != 0u)
        ::ga2::abi::spin();

    if (finalState == 0u)
        Sce_FinishMpegBuffer_C05294(sx752(d), load<uint32_t>(d + 0x820u) < 1u ? 1 : 0);

    if (finalState - 1u < 2u)
        (void)_sceMpegError(sx752(d), kErrorMessage[GA2_DISC], w114::reg(6u), w114::reg(7u), w114::reg(8u), w114::reg(9u), w114::reg(10u), w114::reg(11u));

    return static_cast<int32_t>(finalResult);
}

GA2_END_DISC_NS
