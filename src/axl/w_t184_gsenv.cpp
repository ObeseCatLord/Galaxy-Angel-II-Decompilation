#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_n6_f.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;

// orig zettai 0x2271c0, mugen-1 0x240c18, mugen-2 0x228c70, eigou-1 0x24d918, eigou-2 0x241c88; cluster C04643
// Builds the ten quadwords of the GS display set-up block (PMODE, SMODE2, DISPFB2, DISPLAY2, BGCOLOR, twice) from the
// settings that follow it (flags +0x50, buffer pointers and size +0x64..+0x74, screen offset +0x90/+0x94).
// The original loads the 0x10, 0x20 and 0x30 doublewords of its stack frame, and bytes 0x43..0x47, before it has written
// them, and keeps the bits no field replaces. The same frame is allocated and the same bytes are read, so those bits are
// whatever the stack holds there, as in the original.
void Axl_BuildGsEnvBlock_C04643()
{
    ::ga2::GuestFrame frame(0x50u);
    const uint32_t sp = frame.addr();
    const uint32_t env = kData_GsEnvBlock_7f9640;
    const uint32_t settings = env + 0x50u;

    const uint32_t flags = at<uint32_t>(settings);
    if ((flags & 2u) != 0u)
        at<uint64_t>(sp + 0x10u) = at<uint64_t>(sp + 0x10u) & ~uint64_t{1};
    else
        at<uint64_t>(sp + 0x10u) = at<uint64_t>(sp + 0x10u) | 1u;
    const uint32_t mode = at<uint32_t>(settings); // the listing loads the flags a second time
    {
        uint64_t word = at<uint64_t>(sp + 0x10u);
        if ((mode & 6u) == 4u)
            word &= ~uint64_t{2};
        else
            word |= 2u;
        at<uint64_t>(sp + 0x10u) = word;
    }
    {
        const uint64_t word = at<uint64_t>(sp + 0x10u) & ~uint64_t{0xc};
        at<uint64_t>(sp) = 0u;
        at<uint64_t>(sp + 0x10u) = word;
    }
    if ((mode & 0xeu) == 0xcu)
    {
        at<uint64_t>(sp) = 0x67u;
        at<uint8_t>(sp + 1u) = 0x7fu;
    }
    else
    {
        at<uint64_t>(sp) = 0x66u;
        at<uint8_t>(sp + 1u) = 0u;
    }

    const uint32_t width = at<uint32_t>(settings + 0x18u);
    if (width == 0u)
        trap::breakAt(kAddr_Axl_BuildGsEnvBlock_C04643 + 0xc8u, kAddr_Axl_BuildGsEnvBlock_C04643 + 0xc4u);
    const uint32_t rounded = width != 0u ? (width + 0x9ffu) / width : 0xffffffffu; // LO of divu
    {
        uint64_t frameReg = at<uint64_t>(sp + 0x20u) & 0xfffffffffffffe00ull;
        frameReg |= at<uint32_t>(settings + 0x20u) & 0x1ffu; // FBP
        const uint64_t fbw = ((width + 0x3fu) >> 6u) & 0x3fu;
        const uint64_t psm = at<uint32_t>(settings + 0x14u) & 0x1fu;
        frameReg &= 0xffffffffffff81ffull;
        frameReg |= fbw << 9u;
        frameReg &= 0xfffffffffff07fffull;
        frameReg |= psm << 15u;
        frameReg &= 0xfffff800ffffffffull; // DBX
        frameReg &= 0xffc007ffffffffffull; // DBY
        at<uint64_t>(sp + 0x20u) = frameReg;
    }
    const uint32_t lineBytes = rounded * width; // the width rounded up to a multiple of itself past 0x9ff
    const uint32_t magnify = width != 0u ? lineBytes / width : 0xffffffffu;
    const uint32_t spare = lineBytes - 0xa00u;
    const int32_t halfSpare = static_cast<int32_t>(spare + (spare >> 31u)) >> 1;

    const bool wide = (flags & 1u) != 0u;
    {
        const int32_t offsetX = at<int32_t>(env + 0x90u);
        int32_t x = static_cast<int32_t>(static_cast<uint32_t>(offsetX) * magnify - static_cast<uint32_t>(halfSpare) +
                                         (wide ? 0x290u : 0x27cu));
        const int32_t limit = wide ? 0x520 : 0x4f8;
        if (x < 0x218)
            x = 0x218;
        else if (x > limit)
            x = limit;
        const uint64_t word = at<uint64_t>(sp + 0x30u);
        at<uint64_t>(sp + 0x30u) = (word & 0xfffffffffffff000ull) | (static_cast<uint32_t>(x) & 0xfffu); // DX
    }
    {
        const bool tall = (flags & 2u) != 0u;
        const int32_t shift = wide ? (tall ? 0x24 : 0x48) : (tall ? 0x19 : 0x32);
        const int32_t limit = wide ? 0x90 : 0x64;
        int32_t y = at<int32_t>(env + 0x94u);
        if (y < -shift)
            y = 0;
        else
        {
            y = static_cast<int32_t>(static_cast<uint32_t>(y) + static_cast<uint32_t>(shift));
            if (y > limit)
                y = limit;
        }
        const uint64_t word = at<uint64_t>(sp + 0x30u);
        at<uint64_t>(sp + 0x30u) =
            (word & 0xffffffffff800fffull) | (static_cast<uint64_t>(static_cast<uint32_t>(y) & 0x7ffu) << 12u); // DY
    }
    {
        const uint32_t height = at<uint32_t>(settings + 0x1cu);
        const uint32_t lines = (mode & 6u) == 0u ? (height << 1u) - 1u : height - 1u;
        const uint64_t word = at<uint64_t>(sp + 0x30u);
        at<uint64_t>(sp + 0x30u) =
            (word & 0xff800fffffffffffull) | (static_cast<uint64_t>(lines & 0x7ffu) << 44u); // DH
    }
    {
        uint64_t word = at<uint64_t>(sp + 0x30u) & 0xfffffffff87fffffull;
        word |= static_cast<uint64_t>((magnify - 1u) & 0xfu) << 23u; // MAGH
        word &= 0xffffffffe7ffffffull;                               // MAGV
        word &= 0xfffff000ffffffffull;
        word |= static_cast<uint64_t>((lineBytes - 1u) & 0xfffu) << 32u; // DW
        at<uint8_t>(sp + 0x42u) = 0u;
        at<uint64_t>(sp + 0x30u) = word;
    }
    at<uint8_t>(sp + 0x41u) = 0u;
    at<uint8_t>(sp + 0x40u) = 0u;

    for (uint32_t i = 0u; i < 5u; ++i)
        at<uint64_t>(env + i * 8u) = at<uint64_t>(sp + i * 0x10u);
    {
        const uint64_t a = at<uint64_t>(env);
        const uint64_t b = at<uint64_t>(env + 8u);
        const uint64_t c = at<uint64_t>(env + 0x10u);
        const uint64_t d = at<uint64_t>(env + 0x18u);
        at<uint64_t>(env + 0x28u) = a;
        at<uint64_t>(env + 0x30u) = b;
        at<uint64_t>(env + 0x38u) = c;
        at<uint64_t>(env + 0x40u) = d;
    }
    at<uint64_t>(env + 0x48u) = at<uint64_t>(env + 0x20u);

    if ((flags & 0x10u) == 0u)
    {
        const uint32_t fbp = at<uint32_t>(settings + 0x24u) & 0x1ffu;
        const uint32_t word = at<uint32_t>(env + 0x38u);
        at<uint32_t>(env + 0x38u) = (word & 0xfffffe00u) | fbp;
    }
}

GA2_END_DISC_NS
