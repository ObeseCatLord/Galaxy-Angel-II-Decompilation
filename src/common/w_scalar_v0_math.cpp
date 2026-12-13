#include "ga2gen.h"
#include "ga2/leaf_branch.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x1e1370, mugen-1 0x1f9950, mugen-2 0x1e2e18, eigou-1 0x2040e0, eigou-2 0x1fa530; cluster C03618
// Bit 7 of the unsigned byte at +0x48.
uint8_t Game_Bit7At48_C03618(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_Bit7At48_C03618, 0x4u);
    return static_cast<uint8_t>(field<uint8_t>(self, 0x48u) >> 7);
}

// orig zettai 0x1f84f8, mugen-1 0x211ab0, mugen-2 0x1f9fa0, eigou-1 0x21e148, eigou-2 0x212810; cluster C03958
// Bit 7 of the unsigned byte at +4.
uint8_t Game_Bit7At4_C03958(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_Bit7At4_C03958, 0x4u);
    return static_cast<uint8_t>(field<uint8_t>(self, 4u) >> 7);
}

// orig zettai 0x2218c0, mugen-1 0x23b318, mugen-2 0x223370, eigou-1 0x248018, eigou-2 0x23c388; cluster C04537
// Whether bit 1 is set in the halfword at +8.
uint32_t Game_HasFlag2At8_C04537(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_HasFlag2At8_C04537, 0x8u);
    const uint32_t value = field<uint16_t>(self, 8u) & 2u;
    return static_cast<uint32_t>(0u < value);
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

// orig zettai 0x26df60, mugen-1 0x289b68, mugen-2 0x26fa10, eigou-1 0x2968e8, eigou-2 0x28abd8; cluster C05701
// The address formed by the disc's LUI and ADDIU immediate.
gptr<void> Game_AddressConstant_C05701()
{
    recordLeafBranch(kAddr_Game_AddressConstant_C05701, 0x4u);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kAddress = (0x4Eu << 16) + 0x5638u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kAddress = (0x50u << 16) + 0x3208u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kAddress = (0x4Eu << 16) + 0x72D8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kAddress = (0x51u << 16) + 0x1A78u;
#else
    constexpr uint32_t kAddress = (0x50u << 16) + 0x4698u;
#endif
    return gptr<void>(kAddress);
}

// orig zettai 0x178e38, mugen-1 0x183bb8, mugen-2 0x17a8d8, eigou-1 0x187ad8, eigou-2 0x1846d8; cluster C02032
// The unsigned comparison follows lw's signed extension and addiu's modulo-32 result.
uint32_t Game_IsWord48InRange_C02032(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_IsWord48InRange_C02032, 0x8u);
    const int32_t loaded = field<int32_t>(self, 0x48u);
    const int32_t adjusted = static_cast<int32_t>(static_cast<uint32_t>(loaded) - 4u);
    return static_cast<uint32_t>(static_cast<uint64_t>(static_cast<int64_t>(adjusted)) < 3u);
}

// orig zettai 0x128718; cluster C06707
// One when bit 31 of the word at +0x7840 is clear.
uint32_t Common_GetNotSignBit7840_C06707(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    recordLeafBranch(kAddr_Common_GetNotSignBit7840_C06707, 0x8u);
#endif
    const uint32_t inverted = ~static_cast<uint32_t>(field<int32_t>(self, 0x7840u));
    return inverted >> 31;
}

// orig eigou-1 0x1f02d8; cluster C03279
// Whether the signed word at +0x1c0c is positive.
uint32_t Game_IsPositive1C0C_C03279(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    recordLeafBranch(kAddr_Game_IsPositive1C0C_C03279, 0x4u);
#endif
    return static_cast<uint32_t>(0 < field<int32_t>(self, 0x1C0Cu));
}

// orig zettai 0x1e5140, mugen-1 0x1fd820, mugen-2 0x1e6be8, eigou-1 0x208058, eigou-2 0x1fe400; cluster C03680
// Whether the sign-extended word at +0x5c is nonzero as an unsigned stock lane.
uint32_t Game_IsNonzero5C_C03680(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_IsNonzero5C_C03680, 0x4u);
    return static_cast<uint32_t>(0u < static_cast<uint64_t>(static_cast<int64_t>(field<int32_t>(self, 0x5Cu))));
}

// orig zettai 0x1173e8, mugen-1 0x1174c0, mugen-2 0x117468, eigou-1 0x1174c0, eigou-2 0x1174c0; cluster C00407
// True only when the word at +0x100 equals one (xori followed by sltiu).
uint32_t Common_IsWord100One_C00407(gptr<void> self)
{
    recordLeafBranch(kAddr_Common_IsWord100One_C00407, 0x8u);
    const uint64_t loaded = static_cast<uint64_t>(static_cast<int64_t>(field<int32_t>(self, 0x100u)));
    const uint64_t inverted = loaded ^ 1u;
    return static_cast<uint32_t>(inverted < 1u);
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
