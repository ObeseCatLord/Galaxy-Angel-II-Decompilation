// Small independent game leaves from milestone slice 3. The source keeps each
// instruction's 32-bit arithmetic and the few observable guest-register effects.
#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <bit>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    R5900Context *entryContext(uint32_t entry)
    {
        R5900Context *const ctx = ::ga2::g_env.ctx;
        return ctx && ctx->pc == entry ? ctx : nullptr;
    }

    uint64_t signWord(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }

    void setWord(R5900Context &ctx, unsigned reg, uint32_t word)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], signWord(word));
    }

    void guestReturnWithDelay(R5900Context &ctx, uint32_t branchPc)
    {
        ctx.branch_pc = branchPc;
        ctx.pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[31]));
        ctx.in_delay_slot = false;
    }

    void guestReturnNoDelay(R5900Context &ctx)
    {
        // A plain JR, or a branch with no architectural delay-slot bookkeeping,
        // changes the return PC but leaves branch_pc untouched.
        ctx.pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[31]));
    }

    void guestReturnAt(uint32_t entry, uint32_t branchPc)
    {
        if (auto *ctx = entryContext(entry))
            guestReturnWithDelay(*ctx, branchPc);
    }
}

// orig zettai 0x001be9b8, mugen-1 0x001c24f0, mugen-2 0x001c0458, eigou-1 0x001c9af0, eigou-2 0x001c3088; cluster C02944
// Stores the integer and three single-precision arguments at the listed object offsets.
void Game_StoreFiveFields_C02944(gptr<void> self, uint32_t word, float x170, float x174, float x178)
{
    field<uint32_t>(self, 0x178) = std::bit_cast<uint32_t>(x178);
    field<uint32_t>(self, 0x160) = word;
    field<uint32_t>(self, 0x170) = std::bit_cast<uint32_t>(x170);
    field<uint32_t>(self, 0x174) = std::bit_cast<uint32_t>(x174);
    guestReturnAt(kAddr_Game_StoreFiveFields_C02944, kAddr_Game_StoreFiveFields_C02944 + 0x0cu);
}

// orig zettai 0x001da448, mugen-1 0x001f2ae8, mugen-2 0x001dbef0, eigou-1 0x001fce20, eigou-2 0x001f36c8; cluster C03508
// Returns one when either of the low two bits in the pointed-to word is set.
uint32_t AdvMode_CMatEffect_vfn_5(gptr<void> self)
{
    const uint32_t ptr = field<uint32_t>(self, 0x1c);
    const uint32_t bits = ::ga2::load<uint32_t>(ptr);
    const uint32_t result = (bits & 3u) != 0u ? 1u : 0u;
    if (auto *ctx = entryContext(kAddr_AdvMode_CMatEffect_vfn_5))
    {
        setWord(*ctx, 3, ptr);
        setWord(*ctx, 2, result);
        guestReturnWithDelay(*ctx, kAddr_AdvMode_CMatEffect_vfn_5 + 0x0cu);
    }
    return result;
}

// orig zettai 0x001e14d0, mugen-1 0x001f9ab0, mugen-2 0x001e2f78, eigou-1 0x00204240, eigou-2 0x001fa690; cluster C03625
// Returns self + 65 * index + the disc's trailing field offset, using 32-bit guest address arithmetic.
gptr<void> Game_Addr65Stride_C03625(gptr<void> self, int32_t index)
{
    const uint32_t scaled = (static_cast<uint32_t>(index) << 6) + static_cast<uint32_t>(index);
    const uint32_t address = self.addr + scaled;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTail = 0x500u;
#else
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kTail = 0x4d8u;
#else
    constexpr uint32_t kTail = 0x4d4u;
#endif
#endif
    const uint32_t result = address + kTail;
    if (auto *ctx = entryContext(kAddr_Game_Addr65Stride_C03625))
    {
        setWord(*ctx, 3, scaled);
        setWord(*ctx, 2, result);
        guestReturnWithDelay(*ctx, kAddr_Game_Addr65Stride_C03625 + 0x0cu);
    }
    return gptr<void>(result);
}

// orig zettai 0x002048e8, mugen-1 0x0021e018, mugen-2 0x00206390, eigou-1 0x0022acd0, eigou-2 0x0021f088; cluster C04182
// Initializes four words, including a copied integer and the single-precision input's raw word.
void Game_InitFourWordFloatRecord_C04182(gptr<void> self, uint32_t word, float value)
{
    field<uint32_t>(self, 0x0c) = std::bit_cast<uint32_t>(value);
    field<uint32_t>(self, 0x04) = word;
    field<uint32_t>(self, 0x00) = 0;
    field<uint32_t>(self, 0x08) = 0;
    guestReturnAt(kAddr_Game_InitFourWordFloatRecord_C04182, kAddr_Game_InitFourWordFloatRecord_C04182 + 0x0cu);
}

// orig zettai 0x0013ebd8, mugen-1 0x00140b10, mugen-2 0x0013f788, eigou-1 0x00140720, eigou-2 0x00141940; cluster C01067
// CConfigWin1 vtable slot 3: when the word differs, replace it and clear the adjacent state word.
void CConfigWin1_vfn_3(gptr<void> self, int32_t value)
{
    // This stock BEQ has no executed delay slot. At a direct native entry the
    // live a1 register, including its upper 32 bits, is the branch operand.
    R5900Context *const ctx = entryContext(kAddr_CConfigWin1_vfn_3);
    const uint64_t compareValue = ctx
        ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[5]))
        : signWord(static_cast<uint32_t>(value));
    const uint32_t storedValue = ctx
        ? static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[5]))
        : static_cast<uint32_t>(value);
    const uint32_t old = field<uint32_t>(self, 0x1c);
    const bool same = signWord(old) == compareValue;
    if (!same)
    {
        field<uint32_t>(self, 0x1c) = storedValue;
        field<uint32_t>(self, 0x14) = 0;
    }
    if (ctx)
    {
        setWord(*ctx, 2, old);
        guestReturnNoDelay(*ctx);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0015f880, eigou-1 0x00161900, eigou-2 0x001602b8; cluster C01547
// Returns the signed word at the disc-specific base-relative address, or -1 when that word is zero.
int32_t Game_GetWordAtOffsetOrMinusOne_C01547(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kOffset = 0x6258u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffset = 0x5144u;
#else
    constexpr uint32_t kOffset = 0x6254u;
#endif
    const uint32_t intermediate = 0x10000u + self.addr;
    const int32_t word = ::ga2::load<int32_t>(intermediate - kOffset);
    const int32_t result = word != 0 ? word : -1;
    if (auto *ctx = entryContext(kAddr_Game_GetWordAtOffsetOrMinusOne_C01547))
    {
        setWord(*ctx, 3, static_cast<uint32_t>(word));
        setWord(*ctx, 2, static_cast<uint32_t>(result));
        guestReturnWithDelay(*ctx, kAddr_Game_GetWordAtOffsetOrMinusOne_C01547 + 0x10u);
    }
    return result;
}
#endif

// orig zettai 0x001905c0, mugen-1 0x0019dc88, mugen-2 0x00192060, eigou-1 0x001a3128, eigou-2 0x0019e810; cluster C02351
// Returns the signed word distance from self+8 to self+12, divided arithmetically by four.
int32_t Game_CountWordsBetweenOffsets_C02351(gptr<void> self)
{
    const uint32_t adjusted = self.addr + 4u;
    const uint32_t first = ::ga2::load<uint32_t>(adjusted + 4u);
    const uint32_t last = ::ga2::load<uint32_t>(adjusted + 8u);
    const int32_t result = static_cast<int32_t>(last - first) >> 2;
    if (auto *ctx = entryContext(kAddr_Game_CountWordsBetweenOffsets_C02351))
    {
        setWord(*ctx, 4, adjusted);
        setWord(*ctx, 3, first);
        setWord(*ctx, 2, static_cast<uint32_t>(result));
        guestReturnWithDelay(*ctx, kAddr_Game_CountWordsBetweenOffsets_C02351 + 0x10u);
    }
    return result;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0019dd18, eigou-1 0x001a31b8, eigou-2 0x0019e8a0; cluster C02354
// Loads the indexed entry pointer from self+8 and returns its word at +0xa8.
int32_t Game_GetIndexedWordA8_C02354(gptr<void> self, int32_t index)
{
    const uint32_t shifted = static_cast<uint32_t>(index) << 2;
    const uint32_t table = field<uint32_t>(self, 8);
    const uint32_t slot = table + shifted;
    const uint32_t object = ::ga2::load<uint32_t>(slot);
    const int32_t result = ::ga2::load<int32_t>(object + 0xa8u);
    if (auto *ctx = entryContext(kAddr_Game_GetIndexedWordA8_C02354))
    {
        setWord(*ctx, 5, shifted);
        setWord(*ctx, 2, static_cast<uint32_t>(result));
        setWord(*ctx, 3, object);
        guestReturnWithDelay(*ctx, kAddr_Game_GetIndexedWordA8_C02354 + 0x10u);
    }
    return result;
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001c8620; cluster C02892
// Stores one through the pointer at 0x002f7070 plus 0xd84, then returns the 64-bit zero formed by DADDU.
uint64_t Game_SetGlobalWordD84_C02892()
{
    constexpr uint32_t kGlobal = 0x002f7070u;
    const uint32_t object = ::ga2::load<uint32_t>(kGlobal);
    ::ga2::store<uint32_t>(object + 0xd84u, 1u);
    if (auto *ctx = entryContext(kAddr_Game_SetGlobalWordD84_C02892))
    {
        setWord(*ctx, 4, 1u);
        setWord(*ctx, 3, object);
        ::ga2::abi::setScalarReg(ctx->r[2], 0u);
        guestReturnWithDelay(*ctx, kAddr_Game_SetGlobalWordD84_C02892 + 0x10u);
    }
    return 0;
}
#endif

// orig zettai 0x001be488, mugen-1 0x001c1658, mugen-2 0x001bff28, eigou-1 0x001c88d0, eigou-2 0x001c21f0; cluster C02904
// Stores two through the disc's global object's mode word; the JR delay slot performs the store.
uint64_t Game_SetGlobalModeWord_C02904()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kGlobal = 0x002cca6cu, kOffset = 0x160u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kGlobal = 0x002e8fbcu, kOffset = 0x164u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kGlobal = 0x002ce58cu, kOffset = 0x160u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kGlobal = 0x002f7070u, kOffset = 0x164u;
#else
    constexpr uint32_t kGlobal = 0x002ea06cu, kOffset = 0x164u;
#endif
    const uint32_t object = ::ga2::load<uint32_t>(kGlobal);
    ::ga2::store<uint32_t>(object + kOffset, 2u);
    if (auto *ctx = entryContext(kAddr_Game_SetGlobalModeWord_C02904))
    {
        setWord(*ctx, 4, 2u);
        setWord(*ctx, 3, object);
        ::ga2::abi::setScalarReg(ctx->r[2], 0u);
        guestReturnWithDelay(*ctx, kAddr_Game_SetGlobalModeWord_C02904 + 0x10u);
    }
    return 0;
}

// orig zettai 0x001ef448, mugen-1 0x00208518, mugen-2 0x001f0f00, eigou-1 0x00214ab0, eigou-2 0x00209278; cluster C03836
// When a3 is zero, copies the disc-specific word to t1 and returns zero; otherwise returns four without the store.
uint32_t Game_CopyWordIfFlagClear_C03836(gptr<void> self, uint64_t unusedA1, uint64_t unusedA2,
                                          uint64_t flag, uint64_t unusedT0, gptr<void> output)
{
    (void)unusedA1;
    (void)unusedA2;
    (void)unusedT0;
    if (flag != 0u)
    {
        if (auto *ctx = entryContext(kAddr_Game_CopyWordIfFlagClear_C03836))
        {
            setWord(*ctx, 2, 4u);
            guestReturnWithDelay(*ctx, kAddr_Game_CopyWordIfFlagClear_C03836);
        }
        return 4u;
    }
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffset = 0x118u;
#else
    constexpr uint32_t kOffset = 0xf4u;
#endif
    const uint32_t word = field<uint32_t>(self, kOffset);
    ::ga2::store<uint32_t>(output.addr, word);
    if (auto *ctx = entryContext(kAddr_Game_CopyWordIfFlagClear_C03836))
    {
        setWord(*ctx, 2, 0u);
        guestReturnWithDelay(*ctx, kAddr_Game_CopyWordIfFlagClear_C03836);
    }
    return 0u;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001c17c8, eigou-2 0x001c2360; cluster C07312
// Stores one at the word 0xa8c from the disc's global object and returns the DADDU-produced 64-bit zero.
uint64_t Game_SetGlobalWordA8C_C07312()
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kGlobal = 0x002e8fbcu;
#else
    constexpr uint32_t kGlobal = 0x002ea06cu;
#endif
    const uint32_t object = ::ga2::load<uint32_t>(kGlobal);
    ::ga2::store<uint32_t>(object + 0xa8cu, 1u);
    if (auto *ctx = entryContext(kAddr_Game_SetGlobalWordA8C_C07312))
    {
        setWord(*ctx, 4, 1u);
        setWord(*ctx, 3, object);
        ::ga2::abi::setScalarReg(ctx->r[2], 0u);
        guestReturnWithDelay(*ctx, kAddr_Game_SetGlobalWordA8C_C07312 + 0x10u);
    }
    return 0;
}
#endif

// orig zettai 0x0018bfc8, mugen-1 0x00199520, mugen-2 0x0018da68, eigou-1 0x0019ec80, eigou-2 0x0019a0a8; cluster C02324
// Sets self+0x94 only when it was zero; returns one for the store and zero when the old word is nonzero.
uint32_t Game_SetWord94IfZero_C02324(gptr<void> self, uint32_t value)
{
    const uint32_t old = field<uint32_t>(self, 0x94);
    const bool occupied = old != 0u;
    if (!occupied)
        field<uint32_t>(self, 0x94) = value;
    if (auto *ctx = entryContext(kAddr_Game_SetWord94IfZero_C02324))
    {
        setWord(*ctx, 3, old);
        setWord(*ctx, 4, self.addr + 0x60u);
        setWord(*ctx, 2, occupied ? 0u : 1u);
        guestReturnWithDelay(*ctx, kAddr_Game_SetWord94IfZero_C02324 + 8u);
    }
    return occupied ? 0u : 1u;
}

// orig zettai 0x00204910, mugen-1 0x0021e040, mugen-2 0x002063b8, eigou-1 0x0022acf8, eigou-2 0x0021f0b0; cluster C04184
// Returns one for a negative signed word at +4; otherwise returns bit zero of the word at +0.
uint32_t Game_GetFlagBit0UnlessWordNegative_C04184(gptr<void> self)
{
    const int32_t condition = field<int32_t>(self, 4);
    const uint32_t result = condition < 0 ? 1u : field<uint32_t>(self, 0) & 1u;
    if (auto *ctx = entryContext(kAddr_Game_GetFlagBit0UnlessWordNegative_C04184))
    {
        setWord(*ctx, 3, static_cast<uint32_t>(condition));
        setWord(*ctx, 2, result);
        guestReturnWithDelay(*ctx, kAddr_Game_GetFlagBit0UnlessWordNegative_C04184 + 4u);
    }
    return result;
}

// orig zettai 0x001abf00, mugen-1 0x001ba1d8, mugen-2 0x001ad9a0, eigou-1 0x001bfc40, eigou-2 0x001bad70; cluster C02716
// Copies three raw single-precision register words, preserving every payload bit.
void Game_CopyFloatWords_C02716(gptr<void> self)
{
    const uint32_t f1 = field<uint32_t>(self, 0x160);
    const uint32_t f2 = field<uint32_t>(self, 0x164);
    const uint32_t f0 = field<uint32_t>(self, 0x170);
    field<uint32_t>(self, 0x178) = f1;
    field<uint32_t>(self, 0x180) = f0;
    field<uint32_t>(self, 0x17c) = f2;
    if (auto *ctx = entryContext(kAddr_Game_CopyFloatWords_C02716))
    {
        std::memcpy(&ctx->f[1], &f1, sizeof(f1));
        std::memcpy(&ctx->f[2], &f2, sizeof(f2));
        std::memcpy(&ctx->f[0], &f0, sizeof(f0));
        guestReturnWithDelay(*ctx, kAddr_Game_CopyFloatWords_C02716 + 0x14u);
    }
}

GA2_END_DISC_NS
