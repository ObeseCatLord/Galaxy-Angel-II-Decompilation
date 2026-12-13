// Leaf game handlers for keyed state, small accessors, and argument-gated word updates.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t27.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI)
    constexpr int32_t kT27EventReturnBase = 0x007f0000;
    constexpr uint32_t kT27ObjectWordOffset = 0x6f8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr int32_t kT27EventReturnBase = 0x00510000;
    constexpr uint32_t kT27ObjectWordOffset = 0xb9cu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr int32_t kT27EventReturnBase = 0x007f0000;
    constexpr uint32_t kT27ObjectWordOffset = 0x6f8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kT27EventReturnBase = 0x00510000;
    constexpr uint32_t kT27ObjectWordOffset = 0xd88u;
#else // EIGOU_2
    constexpr int32_t kT27EventReturnBase = 0x00510000;
    constexpr uint32_t kT27ObjectWordOffset = 0xb9cu;
#endif

    void recordObjectWordReturn(uint32_t entry, uint32_t offset, uint32_t object, uint32_t a0)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc == entry)
        {
            const auto putWord = [&](unsigned reg, uint32_t value) {
                const __m128i old = ctx->r[reg];
                const int64_t low = static_cast<int32_t>(value);
                ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), low);
            };
            putWord(2u, 0u);
            putWord(3u, object);
            putWord(4u, a0);
            ctx->branch_pc = entry + offset;
        }
    }
}

// orig mugen-1 0x15b3d8, mugen-2 0x157c68, eigou-1 0x15d3d0, eigou-2 0x15be08; cluster C01450
// Applies the record’s marker and two key words using the exact branch-likely store order.
void Game_UpdateKeyedValues_C01450(gptr<void> self, int64_t keyA, int64_t keyB, uint32_t marker)
{
    const int32_t storedKeyA = field<int32_t>(self, 0x10);
    const bool currentKeyMatches = storedKeyA == keyA;
    [[maybe_unused]] uint32_t branchOffset = currentKeyMatches ? 0x10u : 0x04u;
    int32_t scratch = 4;
    const auto updateKey = [&] {
        field<uint32_t>(self, 0x10) = static_cast<uint32_t>(keyA);
        field<uint32_t>(self, 0x18) = static_cast<uint32_t>(keyB);
    };

    if (currentKeyMatches && field<int32_t>(self, 0x18) == keyB)
        field<uint32_t>(self, 0x18) = static_cast<uint32_t>(keyB);
    else if (storedKeyA != 4)
    {
        branchOffset = 0x18u;
        // The taken likely branch stores the marker and jumps directly to the key stores.
        field<uint32_t>(self, 0x1c) = marker;
        updateKey();
    }
    else
    {
        scratch = field<int32_t>(self, 0x0c);
        if (scratch != keyA)
        {
            branchOffset = 0x24u;
            field<uint32_t>(self, 0x1c) = marker;
            updateKey();
        }
        else
        {
            scratch = field<int32_t>(self, 0x14);
            // The matching fallback key skips the marker and both key stores.
            if (scratch != keyB)
            {
                field<uint32_t>(self, 0x1c) = marker;
                updateKey();
            }
        }
    }

#if !GA2_DISC_IS(ZETTAI)
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Game_UpdateKeyedValues_C01450)
    {
        const auto put = [&](unsigned reg, int32_t value) {
            const __m128i old = ctx->r[reg];
            ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
        };
        put(2u, scratch);
        put(3u, storedKeyA);
        ctx->branch_pc = kAddr_Game_UpdateKeyedValues_C01450 + branchOffset;
    }
#endif
}

// orig mugen-1 0x15e240, eigou-1 0x1602a0, eigou-2 0x15ec70; cluster C01503
// Stores a word at 0x3d0 plus the index shifted left by two in 32-bit arithmetic.
void Game_SetScaledWordAt3D0_C01503(gptr<void> self, int32_t idx, uint32_t value)
{
    const uint32_t address = self.addr + (static_cast<uint32_t>(idx) << 2) + 0x3d0u;
    at<uint32_t>(address) = value;
}

// orig zettai 0x15a6b0, mugen-1 0x161068, mugen-2 0x15c150, eigou-1 0x1630b0, eigou-2 0x161ae0; cluster C01605
// Returns the entire 64-bit input register (daddu v0, a0, zero).
uint64_t Game_ReturnArg0_C01605(uint64_t value)
{
    return value;
}

// orig zettai 0x15a6d8, mugen-1 0x161090, mugen-2 0x15c178, eigou-1 0x1630d8, eigou-2 0x161b08; cluster C01608
// Returns the sign-extended 32-bit addiu result from the jr delay slot.
int32_t Game_Add100_C01608(int32_t value)
{
    return static_cast<int32_t>(static_cast<uint32_t>(value) + 0x100u);
}

// orig zettai 0x1be4a0, mugen-1 0x1c1670, mugen-2 0x1bff40, eigou-1 0x1c88e8, eigou-2 0x1c2208; cluster C02905
// Sets the per-disc object word selected by the original global pointer.
void Game_SetObjectWord_C02905()
{
    const uint32_t object = field<uint32_t>(gptr<void>(kData_GamePtr_2cca6c_t27), 0);
    field<uint32_t>(gptr<void>(object), kT27ObjectWordOffset) = 1u;
    recordObjectWordReturn(kAddr_Game_SetObjectWord_C02905, 0x10u, object, 1u);
}

// orig zettai 0x1be4b8, mugen-1 0x1c1688, mugen-2 0x1bff58, eigou-1 0x1c8900, eigou-2 0x1c2220; cluster C02906
// Clears the per-disc object word selected by the original global pointer.
void Game_ClearObjectWord_C02906()
{
    const uint32_t object = field<uint32_t>(gptr<void>(kData_GamePtr_2cca6c_t27), 0);
    field<uint32_t>(gptr<void>(object), kT27ObjectWordOffset) = 0u;
    // The original LUI base compensates for the sign-extended LW displacement.
    constexpr uint32_t pointerBase = (kData_GamePtr_2cca6c_t27 + 0x8000u) & 0xffff0000u;
    recordObjectWordReturn(kAddr_Game_ClearObjectWord_C02906, 0x0cu, object, pointerBase);
}

// orig zettai 0x1cdfd0, mugen-1 0x1e5ad8, mugen-2 0x1cfa70, eigou-1 0x1efa18, eigou-2 0x1e66b8; cluster C03262
// Clears the three words written by the function before its stack-restore delay slot.
void Game_ClearThreeWords_C03262(gptr<void> self)
{
    field<uint32_t>(self, 0x0c) = 0u;
    field<uint32_t>(self, 0x04) = 0u;
    field<uint32_t>(self, 0x08) = 0u;
}

// orig zettai 0x1d5f30, mugen-1 0x1ee170, mugen-2 0x1d79d8, eigou-1 0x1f8220, eigou-2 0x1eed50; cluster C03402
// Returns the literal immediate from the jr delay slot.
int32_t Game_Return32_C03402() { return 0x20; }

// orig zettai 0x1d9d10, mugen-1 0x1f23b0, mugen-2 0x1db7b8, eigou-1 0x1fc6e8, eigou-2 0x1f2f90; cluster C03494
// Returns the literal immediate from the jr delay slot.
int32_t Game_Return32_C03494() { return 0x110; }

// orig zettai 0x1dcdf8, mugen-1 0x1f5498, mugen-2 0x1de8a0, eigou-1 0x1ff810, eigou-2 0x1f6078; cluster C03554
// Returns the literal immediate from the jr delay slot.
int32_t Game_Return32_C03554() { return 0xc4; }

// orig zettai 0x1dd7b0, mugen-1 0x1f5e38, mugen-2 0x1df258, eigou-1 0x200288, eigou-2 0x1f6a18; cluster C03570
// Returns the literal immediate from the jr delay slot.
int32_t Game_Return32_C03570() { return 0x244; }

// orig zettai 0x1ecf40, mugen-1 0x206100, mugen-2 0x1ee9f8, eigou-1 0x2122f0, eigou-2 0x206d68; cluster C03782
// Stores the low 32 bits of the argument as an unsigned 64-bit value.
void Game_StoreLowWord64_C03782(gptr<void> dest, uint64_t value)
{
    field<uint64_t>(dest, 0) = static_cast<uint32_t>(value);
}

// orig zettai 0x1f0868, mugen-1 0x209c90, mugen-2 0x1f2320, eigou-1 0x2162b8, eigou-2 0x20a9f0; cluster C03874
// Stores the input word at +0x120.
void Game_StoreWord120_C03874(gptr<void> dest, uint32_t value)
{
    field<uint32_t>(dest, 0x120) = value;
}

// orig zettai 0x1fc058, mugen-1 0x215608, mugen-2 0x1fdb00, eigou-1 0x221f80, eigou-2 0x216368; cluster C04009
// Clears the word when both full-width register comparisons match.
int32_t Game_ClearWordByArgs_C04009(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff) return 1;
    if (a0 == 1) field<uint32_t>(gptr<void>(kData_Word_C04009_t27), 0) = 0u;
    return kT27EventReturnBase;
}

// orig zettai 0x1feab8, mugen-1 0x218100, mugen-2 0x200560, eigou-1 0x224de0, eigou-2 0x2190d8; cluster C04054
// Clears the word when both full-width register comparisons match.
int32_t Game_ClearWordByArgs_C04054(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff) return 1;
    if (a0 == 1) field<uint32_t>(gptr<void>(kData_Word_C04054_t27), 0) = 0u;
    return kT27EventReturnBase;
}

// orig zettai 0x1ff038, mugen-1 0x2186d8, mugen-2 0x200ae0, eigou-1 0x2252d8, eigou-2 0x219748; cluster C04070
// Clears the word when both full-width register comparisons match.
int32_t Game_ClearWordByArgs_C04070(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff) return 1;
    if (a0 == 1) field<uint32_t>(gptr<void>(kData_Word_C04070_t27), 0) = 0u;
    return kT27EventReturnBase;
}

// orig zettai 0x1ff280, mugen-1 0x218920, mugen-2 0x200d28, eigou-1 0x225520, eigou-2 0x219990; cluster C04078
// Clears the word when both full-width register comparisons match.
int32_t Game_ClearWordByArgs_C04078(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff) return 1;
    if (a0 == 1) field<uint32_t>(gptr<void>(kData_Word_C04078_t27), 0) = 0u;
    return kT27EventReturnBase;
}

// orig zettai 0x1ff2c0, mugen-1 0x218960, mugen-2 0x200d68, eigou-1 0x225560, eigou-2 0x2199d0; cluster C04080
// Clears the word when both full-width register comparisons match.
int32_t Game_ClearWordByArgs_C04080(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff) return 1;
    if (a0 == 1) field<uint32_t>(gptr<void>(kData_Word_C04080_t27), 0) = 0u;
    return kT27EventReturnBase;
}

// orig zettai 0x200498, mugen-1 0x219b38, mugen-2 0x201f40, eigou-1 0x226738, eigou-2 0x21aba8; cluster C04094
// Clears the word when both full-width register comparisons match.
int32_t Game_ClearWordByArgs_C04094(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff) return 1;
    if (a0 == 1) field<uint32_t>(gptr<void>(kData_Word_C04094_t27), 0) = 0u;
    return kT27EventReturnBase;
}

// orig zettai 0x201b10, mugen-1 0x21b1f8, mugen-2 0x2035b8, eigou-1 0x227eb0, eigou-2 0x21c268; cluster C04117
// Clears the word when both full-width register comparisons match.
int32_t Game_ClearWordByArgs_C04117(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff) return 1;
    if (a0 == 1) field<uint32_t>(gptr<void>(kData_Word_C04117_t27), 0) = 0u;
    return kT27EventReturnBase;
}

// orig zettai 0x202918, mugen-1 0x21c008, mugen-2 0x2043c0, eigou-1 0x228cc0, eigou-2 0x21d078; cluster C04132
// Clears the word when both full-width register comparisons match.
int32_t Game_ClearWordByArgs_C04132(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff) return 1;
    if (a0 == 1) field<uint32_t>(gptr<void>(kData_Word_C04132_t27), 0) = 0u;
    return kT27EventReturnBase;
}

// orig zettai 0x203610, mugen-1 0x21cd40, mugen-2 0x2050b8, eigou-1 0x2299f8, eigou-2 0x21ddb0; cluster C04154
// Clears the word when both full-width register comparisons match.
int32_t Game_ClearWordByArgs_C04154(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff) return 1;
    if (a0 == 1) field<uint32_t>(gptr<void>(kData_Word_C04154_t27), 0) = 0u;
    return kT27EventReturnBase;
}

// orig zettai 0x203e90, mugen-1 0x21d5c0, mugen-2 0x205938, eigou-1 0x22a278, eigou-2 0x21e630; cluster C04167
// Clears the word when both full-width register comparisons match.
int32_t Game_ClearWordByArgs_C04167(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff) return 1;
    if (a0 == 1) field<uint32_t>(gptr<void>(kData_Word_C04167_t27), 0) = 0u;
    return kT27EventReturnBase;
}

// orig zettai 0x2030c8, mugen-1 0x21c7f8, mugen-2 0x204b70, eigou-1 0x2294b0, eigou-2 0x21d868; cluster C04148
// Returns the literal immediate from the jr delay slot.
int32_t Game_Return32_C04148() { return 0x50; }

GA2_END_DISC_NS
