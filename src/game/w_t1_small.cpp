// Small leaf functions of the game proper (wave t1): word accessors, field addresses, a state test, a bounded table read,
// empty functions and a float stepper. Offsets that differ between the discs (the object layout moved) are per-disc
// constants taken from the instruction listings; a function that does not exist on a disc keeps the zettai value there
// (never executed).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t1.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig zettai 0x001651c8, mugen-2 0x00166c68, eigou-1 0x00173110; cluster 1689
// Word idx of the table at +0x174 (+0x178 on eigou-1), index scaled by 4 in 32 bits.
uint32_t Game_GetTableWord174(gptr<void> self, int32_t idx)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0x178;
#else
    constexpr uint32_t kOff = 0x174;
#endif
    // sll/addu leave the indexed base in a1 for subsequent virtual calls.
    const uint32_t base = self.addr + static_cast<uint32_t>(idx) * 4u;
    if (auto *ctx = ::ga2::g_env.ctx)
        ::ga2::abi::setScalarReg(ctx->r[5], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(base))));
    return at<uint32_t>(base + kOff);
}

// orig mugen-1 0x0016f458, eigou-2 0x0016ff78; cluster 7294
// Word idx of the table at +0x178 (the same load as Game_GetTableWord174 on eigou-1).
uint32_t Game_GetTableWord178(gptr<void> self, int32_t idx)
{
    return field<uint32_t>(self, static_cast<uint32_t>(idx) * 4u + 0x178u);
}

// orig zettai 0x00171358, mugen-2 0x00172df8; cluster 6846
// Maps the word at +0x168 to the first value of its range: 0 -> 0, 1..5 -> 1, 10..49 -> 10, 50 -> 50, 51..56 -> 51,
// 60..69 -> 60, 70..79 -> 70, anything else -> -1.
int32_t Game_RangeBaseOfWord168(gptr<void> self)
{
    const uint32_t v = field<uint32_t>(self, 0x168);
    if (v == 0)
        return 0;
    if (v - 1u < 5u)
        return 1;
    if (v - 0xAu < 0x28u)
        return 0xA;
    if (v == 0x32u)
        return 0x32;
    if (v - 0x33u < 6u)
        return 0x33;
    if (v - 0x3Cu < 0xAu)
        return 0x3C;
    if (v - 0x46u < 0xAu)
        return 0x46;
    return -1;
}

// orig zettai 0x001655c0, mugen-2 0x00167060; cluster 6823
// The word at +0x458.
uint32_t Game_GetWord458(gptr<void> self)
{
    return field<uint32_t>(self, 0x458);
}

// orig zettai 0x001653e0, mugen-2 0x00166e80; cluster 6822
// The word at +0x448.
uint32_t Game_GetWord448(gptr<void> self)
{
    return field<uint32_t>(self, 0x448);
}

// orig zettai 0x00165b98, mugen-1 0x00170198, mugen-2 0x00167638, eigou-1 0x00173e68, eigou-2 0x00170cb8; cluster 1737
// The address self + 0x500 (0x510 on mugen-1 and eigou-2, 0x5b0 on eigou-1).
gptr<void> Game_FieldAddr500(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kOff = 0x510;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0x5B0;
#else
    constexpr uint32_t kOff = 0x500;
#endif
    return gptr<void>(self.addr + kOff);
}

// orig zettai 0x00165ba0, mugen-1 0x001701a0, mugen-2 0x00167640, eigou-1 0x00173e70, eigou-2 0x00170cc0; cluster 1738
// The address self + 0x4c0 (0x4d0 on mugen-1 and eigou-2, 0x570 on eigou-1).
gptr<void> Game_FieldAddr4C0(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kOff = 0x4D0;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0x570;
#else
    constexpr uint32_t kOff = 0x4C0;
#endif
    return gptr<void>(self.addr + kOff);
}

// orig zettai 0x00157898, mugen-1 0x0015d940, mugen-2 0x00159330, eigou-1 0x0015f9a0, eigou-2 0x0015e370; cluster 1488
// 1 when any of the low n bits of the flag word at +0xac (+0x19c on mugen-1, eigou-1 and eigou-2) is set, n being the word at
// +0x50 (taken modulo 32 as SLLV does).
uint32_t Game_AnyLowFlagBelowIndex(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOffFlags = 0xAC;
#else
    constexpr uint32_t kOffFlags = 0x19C;
#endif
    const uint32_t n = field<uint32_t>(self, 0x50);
    const uint32_t mask = (1u << (n & 31u)) - 1u;
    return (field<uint32_t>(self, kOffFlags) & mask) != 0 ? 1u : 0u;
}

// orig zettai 0x00159308, mugen-1 0x0015f718, mugen-2 0x0015ada0, eigou-1 0x00161798, eigou-2 0x00160148; cluster 1537
// Bit 0 of the word at +0x1e8 (+0x1ec on mugen-1 and eigou-2, +0x24c on eigou-1).
uint32_t Game_GetBit0OfWord1E8(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kOff = 0x1EC;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0x24C;
#else
    constexpr uint32_t kOff = 0x1E8;
#endif
    return field<uint32_t>(self, kOff) & 1u;
}

// orig zettai 0x001e1510, mugen-1 0x001f9af0, mugen-2 0x001e2fb8, eigou-1 0x00204280, eigou-2 0x001fa6d0; cluster 3627
// Bit 0 of the word at +0x48 (the same body as Game_GetBit0OfWord48, cluster 3480; a separate cluster).
uint32_t Game_GetBit0OfWord48B(gptr<void> self)
{
    return field<uint32_t>(self, 0x48) & 1u;
}

// orig mugen-1 0x0017bcb0, eigou-1 0x0017fb10, eigou-2 0x0017c7d0; cluster 1931
// 1 when the word at +0x16c is 1 or 0x33 (0x3d on eigou-1), else 0.
uint32_t Game_IsWord16COneOrConst(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOther = 0x3D;
#else
    constexpr uint32_t kOther = 0x33;
#endif
    const int32_t loaded = field<int32_t>(self, 0x16C); // lw sign-extends into a0.
    const uint32_t result = loaded == 1 || static_cast<uint32_t>(loaded) == kOther ? 1u : 0u;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    R5900Context *const ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Game_IsWord16COneOrConst)
    {
        ::ga2::abi::setScalarReg(ctx->r[4], static_cast<uint64_t>(static_cast<int64_t>(loaded)));
        ::ga2::abi::setScalarReg(ctx->r[3], kOther);
        ::ga2::abi::setScalarReg(ctx->r[2], result);
        // The function ends at JR, whose delay slot is outside the generated body. Preserve the last conditional
        // branch PC: BEQ for the value 1 path, BNE for the other value and mismatch paths.
        ctx->branch_pc = kAddr_Game_IsWord16COneOrConst + (loaded == 1 ? 0x08u : 0x10u);
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
    }
#endif
    return result;
}

// orig zettai 0x001e6788, mugen-1 0x001fee68, mugen-2 0x001e8230, eigou-1 0x00209730, eigou-2 0x001ffa68; cluster 3704
// Word idx + 1 of the array at self when idx < 0x10 (< 0x11 on eigou-1), else the shared default word.
uint32_t Game_GetTableWord4OrDefault(gptr<void> self, uint32_t idx)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLimit = 0x11;
#else
    constexpr uint32_t kLimit = 0x10;
#endif
    if (idx < kLimit)
        return field<uint32_t>(self, idx * 4u + 4u);
    return at<uint32_t>(kData_DefaultTableWord_7eb958);
}

// orig mugen-1 0x00179aa0, eigou-1 0x0017d768, eigou-2 0x0017a5c0; cluster 1912
// Stores 1 at +0x268 (returns 1: v0 is left holding the stored value).
uint32_t Game_SetWord268To1(gptr<void> self)
{
    field<uint32_t>(self, 0x268) = 1u;
    return 1u;
}

// orig zettai 0x001562a8, mugen-1 0x0015bf38, mugen-2 0x00157d40, eigou-1 0x0015dfa0, eigou-2 0x0015c968; cluster 1460
// Returns at once.
void Game_EmptyFn1460() {}

// orig zettai 0x00159398, mugen-1 0x0015f7a8, mugen-2 0x0015ae30, eigou-1 0x00161828, eigou-2 0x001601d8; cluster 1542
// Returns at once.
void Game_EmptyFn1542() {}

// orig zettai 0x0016c468, mugen-1 0x00176e60, mugen-2 0x0016df08, eigou-1 0x0017ab20, eigou-2 0x00177980; cluster 1876
// Returns at once.
void Game_EmptyFn1876() {}

// orig mugen-1 0x00179ab0, eigou-1 0x0017d778, eigou-2 0x0017a5d0; cluster 1913
// Steps the float at +0x228 by delta / 1.5: up (down == 0, clamped at 1.0, returns 1) or down (clamped at 0.0, returns 0 when the
// result is not above 0, else 1; a result that is 0 or below is stored as +0.0).
uint32_t Game_StepFloat228(float delta, gptr<void> self, int32_t down)
{
    const float f2 = field<float>(self, 0x228);
    const float step = ::ga2::fdivS(delta, ::ga2::floatFromBits(0x3fc00000u)); // 1.5
    if (down == 0)
    {
        float f0 = f2 + step;
        field<float>(self, 0x228) = f0;
        float f1 = ::ga2::floatFromBits(0x3f800000u); // 1.0
        if (!(f1 <= f0))
            f1 = f0;
        field<float>(self, 0x228) = f1;
        return 1u;
    }
    float f0 = f2 - step;
    field<float>(self, 0x228) = f0;
    float f1 = ::ga2::floatFromBits(0);
    if (!(f0 <= f1))
        f1 = f0;
    f0 = ::ga2::floatFromBits(0);
    uint32_t v0 = 0;
    if (!(f1 == f0))
        v0 = 1u;
    field<float>(self, 0x228) = f1;
    return v0;
}
GA2_END_DISC_NS
