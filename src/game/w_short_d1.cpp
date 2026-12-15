// Literal leaf translations assigned to milestone-d1.
#include "ga2gen.h"
#include "ga2/abi.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ps2_runtime_macros.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    R5900Context *d1Entry(uint32_t entry)
    {
        auto *ctx = ::ga2::g_env.ctx;
        return ctx && ctx->pc == entry ? ctx : nullptr;
    }

    void d1SetWord(R5900Context *ctx, unsigned reg, uint32_t value)
    {
        ::ga2::abi::setScalarReg(ctx->r[reg], static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void d1Return(R5900Context *ctx, uint32_t branchPc)
    {
        if (ctx)
        {
            ctx->branch_pc = branchPc;
            ctx->in_delay_slot = false;
        }
    }

    uint64_t d1Reg(const R5900Context *ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg]));
    }

    void d1SetU32(R5900Context *ctx, unsigned reg, uint32_t value)
    {
        ::ga2::abi::setScalarReg(ctx->r[reg], static_cast<uint64_t>(value));
    }

    uint32_t d1Sra(uint32_t value, unsigned shift)
    {
        return static_cast<uint32_t>(static_cast<int32_t>(value) >> shift);
    }

    float d1FloatFromBits(uint32_t bits)
    {
        float value;
        std::memcpy(&value, &bits, sizeof(value));
        return value;
    }

    uint32_t d1FloatBits(float value)
    {
        uint32_t bits;
        std::memcpy(&bits, &value, sizeof(bits));
        return bits;
    }

    void d1SetFprWord(R5900Context *ctx, unsigned reg, uint32_t bits)
    {
        std::memcpy(&ctx->f[reg], &bits, sizeof(bits));
    }

    void d1ReturnToRa(R5900Context *ctx, uint32_t branchPc)
    {
        d1Return(ctx, branchPc);
        if (ctx)
            ctx->pc = static_cast<uint32_t>(d1Reg(ctx, 31u));
    }
}

// orig zettai 0x165e08, mugen-1 0x170408, mugen-2 0x1678a8, eigou-1 0x1740d8, eigou-2 0x170f28; cluster C01749
// Selects one of four mapping attributes; each selected return stores in its JR delay slot.
void Game_SetPostEffectMapAttribute_C01749(gptr<void> self, int32_t selector, int64_t value)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t off6 = 0x7b4u, off7 = 0x7b8u, off4 = 0x7bcu, off5 = 0x7c0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t off6 = 0xe58u, off7 = 0xe5cu, off4 = 0xe60u, off5 = 0xe64u;
#else
    constexpr uint32_t off6 = 0xc6cu, off7 = 0xc70u, off4 = 0xc74u, off5 = 0xc78u;
#endif
    const uint32_t normalized = value != 0 ? 1u : 0u;
    uint32_t off = 0u;
    uint32_t branchPc = selector < 6 ? kAddr_Game_SetPostEffectMapAttribute_C01749 + 0x10u
                                        : kAddr_Game_SetPostEffectMapAttribute_C01749 + 0x30u;
    if (selector == 5)
    {
        off = off5;
        branchPc = kAddr_Game_SetPostEffectMapAttribute_C01749 + 0x60u;
    }
    else if (selector == 4)
    {
        off = off4;
        branchPc = kAddr_Game_SetPostEffectMapAttribute_C01749 + 0x58u;
    }
    else if (selector == 6)
    {
        off = off6;
        branchPc = kAddr_Game_SetPostEffectMapAttribute_C01749 + 0x48u;
    }
    else if (selector == 7)
    {
        off = off7;
        branchPc = kAddr_Game_SetPostEffectMapAttribute_C01749 + 0x50u;
    }
    if (off != 0u)
        field<uint32_t>(self, off) = normalized;
    if (auto *ctx = d1Entry(kAddr_Game_SetPostEffectMapAttribute_C01749))
    {
        d1SetWord(ctx, 6u, normalized);
        d1SetWord(ctx, 2u, selector == 5 ? 5u : selector < 6 ? 4u : 7u);
        d1Return(ctx, branchPc);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x17be50, eigou-1 0x17fcb0, eigou-2 0x17c970; cluster C01937
// Chooses the first or second cached resource according to the signed count and its rounded midpoint.
int32_t Game_GetModelResourceCache_C01937(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t countOff = 0x224u, limitOff = 0x228u, secondOff = 0x2ecu, firstOff = 0x2e8u;
#else
    constexpr uint32_t countOff = 0x218u, limitOff = 0x21cu, secondOff = 0x2d8u, firstOff = 0x2d4u;
#endif
    const int32_t count = field<int32_t>(self, countOff);
    const int32_t limit = field<int32_t>(self, limitOff);
    const int32_t roundedHalf = (count + (count >> 31)) >> 1;
    int32_t result = 0;
    if (limit >= count)
        result = field<int32_t>(self, secondOff);
    else if (limit >= roundedHalf)
        result = field<int32_t>(self, firstOff);
    if (auto *ctx = d1Entry(kAddr_Game_GetModelResourceCache_C01937))
    {
        d1SetWord(ctx, 3u, limit < count ? 1u : 0u);
        d1SetWord(ctx, 5u, static_cast<uint32_t>(limit));
        d1SetWord(ctx, 6u, static_cast<uint32_t>(result));
        d1SetWord(ctx, 2u, static_cast<uint32_t>(result));
        d1Return(ctx, kAddr_Game_GetModelResourceCache_C01937 + 0x34u);
    }
    return result;
}
#endif

// orig zettai 0x28f738, mugen-1 0x2abc68, mugen-2 0x291248, eigou-1 0x2b9cb0, eigou-2 0x2acce8; cluster C06481
// Returns the unit model's embedded offset plus 0xf4; the ADDIU is the JR delay instruction.
int32_t CEnemyUnitModel_vfn_19_C06481(gptr<void> self)
{
    const uint32_t nested = field<uint32_t>(self, 0x14u);
    const uint32_t value = field<uint32_t>(gptr<void>(nested), 8u);
    const uint32_t result = value + 0xf4u;
    if (auto *ctx = d1Entry(kAddr_CEnemyUnitModel_vfn_19_C06481))
    {
        d1SetWord(ctx, 3u, nested);
        d1SetWord(ctx, 2u, result);
        d1Return(ctx, kAddr_CEnemyUnitModel_vfn_19_C06481 + 8u);
    }
    return static_cast<int32_t>(result);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x159990, mugen-2 0x15b430; cluster C06786
// Initializes eight scene bytes in listing order; the final byte store is the JR delay instruction.
void Game_InitializeSceneSaveBytes_C06786(gptr<void> data)
{
    field<uint8_t>(data, 7u) = 3u;
    field<uint8_t>(data, 3u) = 1u;
    field<uint8_t>(data, 5u) = 4u;
    field<uint8_t>(data, 0u) = 0u;
    field<uint8_t>(data, 1u) = 1u;
    field<uint8_t>(data, 2u) = 1u;
    field<uint8_t>(data, 4u) = 3u;
    field<uint8_t>(data, 6u) = 3u;
    if (auto *ctx = d1Entry(kAddr_Game_InitializeSceneSaveBytes_C06786))
    {
        d1SetWord(ctx, 2u, 1u);
        d1SetWord(ctx, 3u, 3u);
        d1SetWord(ctx, 5u, 4u);
        d1Return(ctx, kAddr_Game_InitializeSceneSaveBytes_C06786 + 0x28u);
    }
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x159b78, mugen-2 0x15b618; cluster C06788
// Sets or clears one bit in the 256-bit scene flag array.
void Game_SetSceneSaveFlag_C06788(gptr<void> flags, uint32_t index, int64_t enabled)
{
    auto *ctx = d1Entry(kAddr_Game_SetSceneSaveFlag_C06788);
    if (ctx)
    {
        ::ga2::abi::setScalarReg(ctx->r[7], static_cast<uint64_t>(index));
        d1SetWord(ctx, 2u, index < 0x100u ? 1u : 0u);
    }
    if (index >= 0x100u)
        return;
    const uint32_t wordOffset = 8u + ((index >> 5u) << 2u);
    const uint32_t mask = 1u << (index & 31u);
    uint32_t word = field<uint32_t>(flags, wordOffset);
    word = enabled != 0 ? (word | mask) : (word & ~mask);
    field<uint32_t>(flags, wordOffset) = word;
    if (ctx)
    {
        ::ga2::abi::setScalarReg(ctx->r[7], static_cast<uint64_t>(index));
        d1SetWord(ctx, 6u, index + 0x1fu);
        d1SetWord(ctx, 3u, (index >> 5u) << 2u);
        d1SetWord(ctx, 2u, word);
        d1SetWord(ctx, 5u, flags.addr + wordOffset);
        const uint64_t signMask = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(mask)));
        ::ga2::abi::setScalarReg(ctx->r[4], enabled != 0 ? signMask : ~signMask);
        d1Return(ctx, enabled != 0 ? kAddr_Game_SetSceneSaveFlag_C06788 + 0x44u
                                  : kAddr_Game_SetSceneSaveFlag_C06788 + 0x10u);
    }
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1a2d98, eigou-1 0x1a82f0, eigou-2 0x1a3920; cluster C02389
// Loads one of four resource-cache words through the disc's singleton pointer chain.
int32_t Game_GetModelResourceVariant_C02389(int32_t selector)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t global = 0x002e8fbcu, rootField = 0x664u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t global = 0x002f7070u, rootField = 0x728u;
#else
    constexpr uint32_t global = 0x002ea06cu, rootField = 0x664u;
#endif
    const int32_t selected = d1Entry(kAddr_Game_GetModelResourceVariant_C02389)
        ? static_cast<int32_t>(static_cast<uint32_t>(d1Reg(::ga2::g_env.ctx, 4u)))
        : selector;
    const uint32_t valueOffset = selected == 1 ? 0x17cu : selected == 2 ? 0x18cu
                                  : selected == 3 ? 0x194u : 0x184u;
    const uint32_t root = ::ga2::at<uint32_t>(global);
    const uint32_t object = ::ga2::at<uint32_t>(root + rootField);
    const int32_t result = ::ga2::at<int32_t>(object + valueOffset);
    if (auto *ctx = d1Entry(kAddr_Game_GetModelResourceVariant_C02389))
    {
        d1SetWord(ctx, 3u, root);
        d1SetWord(ctx, 4u, object);
        d1SetWord(ctx, 2u, static_cast<uint32_t>(result));
        const uint32_t retOffset = selected == 1 ? 0x4cu : selected == 2 ? 0x60u
                                  : selected == 3 ? 0x70u : 0x34u;
        d1ReturnToRa(ctx, kAddr_Game_GetModelResourceVariant_C02389 + retOffset);
    }
    return result;
}
#endif

// orig zettai 0x167350, mugen-1 0x171ce8, mugen-2 0x168df0, eigou-1 0x1759b8, eigou-2 0x172808; cluster C01773
// Converts grid-space coordinates, checks the cell bounds, then indexes the selected column and row.
int32_t Game_GetSpatialCellValue_C01773(gptr<void> self, float x, float y)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t tableOffset = 0x24u;
#else
    constexpr uint32_t tableOffset = 0x2cu;
#endif
    auto *ctx = d1Entry(kAddr_Game_GetSpatialCellValue_C01773);
    const uint32_t base = ctx ? static_cast<uint32_t>(d1Reg(ctx, 4u)) : self.addr;
    const float fx = ctx ? ctx->f[12] : x;
    const float fy = ctx ? ctx->f[13] : y;
    const float scale = d1FloatFromBits(0x3a83126eu);
    if (ctx)
    {
        d1SetWord(ctx, 1u, 0x3a830000u);
        ::ga2::abi::setScalarReg(ctx->r[1], d1Reg(ctx, 1u) | 0x126eu);
        d1SetFprWord(ctx, 0u, 0x3a83126eu);
        ::ga2::abi::setScalarReg(ctx->r[10], d1Reg(ctx, 4u) + d1Reg(ctx, 0u));
    }
    const int32_t width = field<int32_t>(gptr<void>(base), 4u);
    const int32_t height = field<int32_t>(gptr<void>(base), 8u);
    if (ctx)
    {
        d1SetWord(ctx, 8u, static_cast<uint32_t>(width));
        d1SetWord(ctx, 9u, static_cast<uint32_t>(height));
    }
    const float scaledX = FPU_MUL_S(fx, scale);
    if (ctx)
        ctx->f[12] = scaledX;
    const float scaledY = FPU_MUL_S(fy, scale);
    if (ctx)
        ctx->f[13] = scaledY;
    const uint32_t widthBits = static_cast<uint32_t>(width);
    const uint32_t heightBits = static_cast<uint32_t>(height);
    const uint32_t halfXBits = d1Sra(widthBits + (widthBits >> 31u), 1u);
    const uint32_t halfYBits = d1Sra(heightBits + (heightBits >> 31u), 1u);
    if (ctx)
    {
        d1SetWord(ctx, 5u, widthBits >> 31u);
        d1SetWord(ctx, 5u, widthBits + (widthBits >> 31u));
        d1SetWord(ctx, 5u, halfXBits);
        d1SetWord(ctx, 4u, heightBits >> 31u);
        d1SetWord(ctx, 4u, heightBits + (heightBits >> 31u));
        d1SetWord(ctx, 4u, halfYBits);
    }
    const int32_t cvtX = FPU_CVT_W_S(scaledX);
    if (ctx)
    {
        d1SetFprWord(ctx, 0u, static_cast<uint32_t>(cvtX));
        d1SetU32(ctx, 3u, static_cast<uint32_t>(cvtX));
    }
    const int32_t halfY = static_cast<int32_t>(halfYBits);
    const int32_t halfX = static_cast<int32_t>(halfXBits);
    if (ctx)
        d1SetWord(ctx, 4u, d1Sra(heightBits + (heightBits >> 31u), 1u));
    const int32_t cvtY = FPU_CVT_W_S(scaledY);
    if (ctx)
    {
        d1SetFprWord(ctx, 0u, static_cast<uint32_t>(cvtY));
        d1SetU32(ctx, 2u, static_cast<uint32_t>(cvtY));
    }
    const uint32_t xSum = static_cast<uint32_t>(cvtX) + static_cast<uint32_t>(halfX);
    const uint32_t ySum = static_cast<uint32_t>(cvtY) + static_cast<uint32_t>(halfY);
    if (ctx)
    {
        d1SetWord(ctx, 3u, xSum);
        d1SetWord(ctx, 2u, ySum);
    }
    const bool xNegative = static_cast<int32_t>(xSum) < 0;
    const bool yNegative = static_cast<int32_t>(ySum) < 0;
    const uint32_t xRounded = xNegative ? xSum + 7u : xSum;
    const uint32_t yRounded = yNegative ? ySum + 7u : ySum;
    if (ctx)
    {
        d1SetWord(ctx, 6u, xSum + 7u);
        d1SetWord(ctx, 5u, xNegative ? 1u : 0u);
        d1SetWord(ctx, 7u, ySum + 7u);
        if (xNegative)
            d1SetWord(ctx, 3u, xRounded);
        d1SetWord(ctx, 4u, yNegative ? 1u : 0u);
        if (yNegative)
            d1SetWord(ctx, 2u, yRounded);
    }
    const int32_t cellX = static_cast<int32_t>(d1Sra(xRounded, 3u));
    const int32_t cellY = static_cast<int32_t>(d1Sra(yRounded, 3u));
    if (ctx)
    {
        d1SetWord(ctx, 6u, static_cast<uint32_t>(cellX));
        d1SetWord(ctx, 7u, static_cast<uint32_t>(cellY));
    }
    auto earlyReturn = [&]() -> int32_t
    {
        if (ctx)
        {
            d1SetWord(ctx, 2u, 0u);
            d1ReturnToRa(ctx, kAddr_Game_GetSpatialCellValue_C01773 + 0xacu);
        }
        return 0;
    };
    if (cellX < 0)
        return earlyReturn();
    if (cellY < 0)
    {
        if (ctx)
            d1SetWord(ctx, 4u, widthBits + 7u); // second BLTZ delay instruction
        return earlyReturn();
    }
    const uint32_t widthAdjusted = static_cast<int32_t>(width) < 0 ? widthBits + 7u : widthBits;
    const int32_t widthCells = static_cast<int32_t>(d1Sra(widthAdjusted, 3u));
    if (ctx)
    {
        d1SetWord(ctx, 4u, widthBits + 7u);
        d1SetWord(ctx, 3u, static_cast<int32_t>(width) < 0 ? 1u : 0u);
        if (static_cast<int32_t>(width) < 0)
            d1SetWord(ctx, 8u, widthBits + 7u);
        d1SetWord(ctx, 2u, static_cast<int32_t>(cellX < widthCells));
        d1SetWord(ctx, 4u, heightBits + 7u); // BEQZ delay instruction
    }
    if (!(cellX < widthCells))
        return earlyReturn();
    const uint32_t heightAdjusted = static_cast<int32_t>(height) < 0 ? heightBits + 7u : heightBits;
    const int32_t heightCells = static_cast<int32_t>(d1Sra(heightAdjusted, 3u));
    if (ctx)
    {
        d1SetWord(ctx, 3u, static_cast<int32_t>(height) < 0 ? 1u : 0u);
        if (static_cast<int32_t>(height) < 0)
            d1SetWord(ctx, 9u, heightBits + 7u);
        d1SetWord(ctx, 2u, static_cast<int32_t>(cellY < heightCells));
    }
    if (!(cellY < heightCells))
        return earlyReturn();
    const uint32_t table = field<uint32_t>(gptr<void>(base), tableOffset);
    if (ctx)
        d1SetWord(ctx, 5u, table);
    const uint32_t column = ::ga2::at<uint32_t>(table + static_cast<uint32_t>(cellX) * 4u);
    const uint32_t cellAddr = column + static_cast<uint32_t>(cellY) * 4u;
    const int32_t result = ::ga2::at<int32_t>(cellAddr);
    if (ctx)
    {
        d1SetWord(ctx, 2u, static_cast<uint32_t>(cellX) << 2u);
        d1SetWord(ctx, 3u, static_cast<uint32_t>(cellY) << 2u);
        d1SetWord(ctx, 2u, static_cast<uint32_t>(d1Reg(ctx, 2u)) + table);
        d1SetWord(ctx, 4u, column);
        d1SetWord(ctx, 3u, static_cast<uint32_t>(d1Reg(ctx, 3u)) + column);
        d1SetWord(ctx, 2u, static_cast<uint32_t>(result));
        d1ReturnToRa(ctx, kAddr_Game_GetSpatialCellValue_C01773 + 0xccu);
    }
    return result;
}

GA2_END_DISC_NS
