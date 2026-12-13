#include "ga2gen.h"
#include "ga2/leaf_branch.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x247df0, mugen-1 0x2619f0, mugen-2 0x2498a0, eigou-1 0x26e768, eigou-2 0x262a60; cluster C05120
// The address formed by the disc's LUI and signed ADDIU immediate.
gptr<void> Game_AddressConstant_C05120()
{
    recordLeafBranch(kAddr_Game_AddressConstant_C05120, 0x4u);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kAddress = (0x2Du << 16) + static_cast<uint32_t>(-0x3C0);
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kAddress = (0x2Fu << 16) + static_cast<uint32_t>(-0x3DC0);
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kAddress = (0x2Du << 16) + 0x1740u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kAddress = (0x30u << 16) + static_cast<uint32_t>(-0x5CC0);
#else
    constexpr uint32_t kAddress = (0x2Fu << 16) + static_cast<uint32_t>(-0x2D00);
#endif
    return gptr<void>(kAddress);
}

// orig zettai 0x219f00, mugen-1 0x233730, mugen-2 0x21b9b0, eigou-1 0x240430, eigou-2 0x2347a0; cluster C04432
// The five 32-bit word operations compute 184 * value modulo 2^32; the final result is sign-extended.
int32_t Game_Multiply184_C04432(int32_t value)
{
    recordLeafBranch(kAddr_Game_Multiply184_C04432, 0x10u);
    const uint32_t x = static_cast<uint32_t>(value);
    uint32_t result = x << 1;
    result += x;
    result <<= 3;
    result -= x;
    result <<= 3;
    return static_cast<int32_t>(result);
}

GA2_END_DISC_NS
