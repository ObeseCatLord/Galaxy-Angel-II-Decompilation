#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t179.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <limits>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    constexpr uint32_t kD9Chcr = 0x1000d400u; // toSPR channel control; bit 8 = STR
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    void waitToSpr()
    {
        while (((::ga2::load<uint32_t>(kD9Chcr) >> 8u) & 1u) != 0u)
            ::ga2::abi::spin();
    }
    // the word at `offset` of the current row (+0x820) of the decoder context; rows are 0x140 apart
    uint32_t rowWord(uint32_t context, uint32_t offset) { return context + at<uint32_t>(context + 0x820u) * 0x140u + offset; }
}

// orig zettai 0x253ff0, mugen-1 0x26dbf0, mugen-2 0x255aa0, eigou-1 0x27a970, eigou-2 0x26ec60; cluster C05292
// libmpeg _motionComp0 (SDK symbol database): sets up the motion compensation of macroblock `address` (column = the
// remainder, row = the quotient by the picture width in macroblocks at +0x13c). Bit 0 of `flags` = nothing to predict;
// otherwise _getAllRefs builds the prediction descriptors and dmaRefImage starts their transfer once the toSPR channel is
// idle. The current row records that (+0x6d8), whether the block is skipped (+0x6d4: `skip` 1 and flag bit 1), the flag
// bit (+0x6d0) and the destination of the macroblock in the picture of the current structure (+0x6c8). A mode outside
// 1..3 reports an error, sets +0x12c and returns 0; otherwise 1. t1..t3 are handed on to the callees untouched.
int32_t _motionComp0(uint64_t mpeg, int32_t address, int64_t skip, uint64_t flags, int64_t mode, uint64_t t1, uint64_t t2,
                     uint64_t t3)
{
    ::ga2::GuestFrame frame(0xB0u);
    const uint32_t c = static_cast<uint32_t>(mpeg);
    const int32_t width = at<int32_t>(c + 0x13Cu);
    ::ga2::store<uint32_t>(frame.addr(), static_cast<uint32_t>(flags & 1u));
    const int32_t quotient = trap::divLo(address, width);
    const int32_t remainder = width == 0 ? address
        : width == -1                    ? 0
                                         : address % width;
    if (width == 0)
        trap::breakAt(kAddr__motionComp0 + 0x4Cu, kAddr__motionComp0 + 0x48u);
    const uint64_t column = widen(static_cast<uint32_t>(remainder) << 4u);
    const uint64_t line = widen(static_cast<uint32_t>(quotient) << 4u);

    if (::ga2::load<uint32_t>(frame.addr()) == 0u)
    {
        if (!(static_cast<uint32_t>(static_cast<uint32_t>(mode) - 1u) < 3u))
        {
            (void)_sceMpegError1(mpeg, widen(kData_Str_MotionCompMode_t179), static_cast<uint64_t>(mode), flags,
                                 static_cast<uint64_t>(mode), t1, t2, t3);
            at<uint32_t>(c + 0x12Cu) = 1u;
            return 0;
        }
        Mpeg_getAllRefs_C05291(mpeg, column, line, flags, mode, t1, t2, t3);
        waitToSpr();
        (void)dmaRefImage(gptr<void>(c));
        at<uint32_t>(rowWord(c, 0x6D8u)) = 1u;
    }
    else
    {
        const uint32_t record = rowWord(c, 0x6D8u); // the row is read before the wait
        waitToSpr();
        at<uint32_t>(record) = 0u;
    }

    if (skip == 1 && (flags & 2u) != 0u)
        at<uint32_t>(rowWord(c, 0x6D4u)) = static_cast<uint32_t>(skip);
    else
        at<uint32_t>(rowWord(c, 0x6D4u)) = 0u;

    {
        const uint32_t record = rowWord(c, 0x6D0u);
        at<uint32_t>(record) = ::ga2::load<uint32_t>(frame.addr());
    }

    const uint32_t structure = at<uint32_t>(c + 0x184u);
    const uint32_t x = static_cast<uint32_t>(remainder), y = static_cast<uint32_t>(quotient);
    if (structure == 3u)
    {
        const uint32_t record = rowWord(c, 0x6C8u);
        const uint32_t picture = at<uint32_t>(c + 0x1D0u);
        const uint32_t stride = at<uint32_t>(picture + 0x10u);
        const uint32_t base = at<uint32_t>(picture);
        at<uint32_t>(record) = base + (x * stride + y) * 0x180u;
    }
    else
    {
        const uint32_t picture = structure == 2u ? at<uint32_t>(c + 0x1F0u) : at<uint32_t>(c + 0x1E0u);
        const uint32_t stride = at<uint32_t>(picture + 0x10u);
        const uint32_t record = rowWord(c, 0x6C8u);
        const uint32_t base = at<uint32_t>(picture);
        at<uint32_t>(record) = base + (x * stride + y) * 0x180u;
    }
    return 1;
}

GA2_END_DISC_NS
