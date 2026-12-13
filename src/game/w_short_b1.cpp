// Literal standalone leaves assigned to milestone-b1.
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    int64_t signedWord(uint32_t value)
    {
        return static_cast<int64_t>(static_cast<int32_t>(value));
    }

    uint64_t scalar(const R5900Context *ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg]));
    }

    void setReg(R5900Context *ctx, unsigned reg, int64_t value)
    {
        ::ga2::abi::setScalarReg(ctx->r[reg], value);
    }

    void setWord(R5900Context *ctx, unsigned reg, uint32_t value)
    {
        setReg(ctx, reg, signedWord(value));
    }

    R5900Context *entryContext(uint32_t entry)
    {
        auto *ctx = ::ga2::g_env.ctx;
        return ctx && ctx->pc == entry ? ctx : nullptr;
    }

    void returned(R5900Context *ctx, uint32_t branchPc)
    {
        if (ctx)
        {
            ctx->branch_pc = branchPc;
            ctx->in_delay_slot = false;
        }
    }

    void setFpuCondition(R5900Context *ctx, bool value)
    {
        constexpr uint32_t kCondition = 0x00800000u;
        ctx->fcr31 = (ctx->fcr31 & ~kCondition) | (value ? kCondition : 0u);
    }

    float loadFloat(uint32_t address)
    {
        const uint32_t bits = at<uint32_t>(address);
        float result;
        std::memcpy(&result, &bits, sizeof(result));
        return result;
    }

    void storeFloat(uint32_t address, float value)
    {
        uint32_t bits;
        std::memcpy(&bits, &value, sizeof(bits));
        at<uint32_t>(address) = bits;
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1601d0, eigou-1 0x162288, eigou-2 0x160c08; cluster C01567
// Writes the six byte constants in instruction order; the final store is the JR delay slot.
void Game_InitializeSceneBytes_C01567(gptr<void> self)
{
    field<uint8_t>(self, 7u) = 3u;
    field<uint8_t>(self, 3u) = 1u;
    field<uint8_t>(self, 2u) = 1u;
    field<uint8_t>(self, 4u) = 3u;
    field<uint8_t>(self, 5u) = 3u;
    field<uint8_t>(self, 6u) = 3u;
    if (auto *ctx = entryContext(kAddr_Game_InitializeSceneBytes_C01567))
    {
        setWord(ctx, 2u, 3u);
        setWord(ctx, 3u, 1u);
        returned(ctx, kAddr_Game_InitializeSceneBytes_C01567 + 0x1cu);
    }
}
#endif

// orig zettai 0x159c08, mugen-1 0x160400, mugen-2 0x15b6a8, eigou-1 0x1624f8, eigou-2 0x160e78; cluster C01572
// Tests the indexed bit, retaining the instruction-level intermediate register values.
uint32_t Game_TestIndexedBit_C01572(gptr<void> words, uint64_t bitIndex)
{
    const uint32_t index = static_cast<uint32_t>(bitIndex);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t limit = 0x100u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t limit = 0x3e8u;
#else
    constexpr uint32_t limit = 0x200u;
#endif
    const bool inRange = bitIndex < limit;
    uint32_t result = 0u;
    if (inRange)
    {
        const uint32_t wordIndex = index >> 5;
        const uint32_t mask = 1u << (index & 31u);
        result = (field<uint32_t>(words, 8u + wordIndex * 4u) & mask) != 0u ? 1u : 0u;
    }
    if (auto *ctx = entryContext(kAddr_Game_TestIndexedBit_C01572))
    {
        const uint32_t lowIndex = index;
        const uint32_t add31 = lowIndex + 0x1fu;
        const uint32_t selected = static_cast<int64_t>(bitIndex) < 0 ? add31 : lowIndex;
        const uint32_t shifted = static_cast<uint32_t>(static_cast<int32_t>(selected) >> 5);
        setReg(ctx, 6u, static_cast<int64_t>(bitIndex));
        setReg(ctx, 7u, scalar(ctx, 4u));
        setWord(ctx, 2u, result);
        setWord(ctx, 5u, inRange ? 1u : 0u);
        setWord(ctx, 3u, inRange ? words.addr + (shifted << 2) : shifted);
        if (inRange)
        {
            setWord(ctx, 4u, 1u << (index & 31u));
        }
        else
        {
            setWord(ctx, 4u, add31);
        }
        returned(ctx, kAddr_Game_TestIndexedBit_C01572 + 0x20u);
    }
    return result;
}

// orig zettai 0x16c008, mugen-1 0x1769d0, mugen-2 0x16daa8, eigou-1 0x17a690, eigou-2 0x1774f0; cluster C01863
// The assigned entry is a JR-only empty leaf. Its adjacent entrypoints are separate stock code.
void Game_Empty_C01863()
{
}

// orig zettai 0x1713d0, mugen-1 0x17bd28, mugen-2 0x172e70, eigou-1 0x17fb88, eigou-2 0x17c848; cluster C01934
// Links candidate to self when its two signed state words are nonzero and positive.
void Game_LinkPositiveResource_C01934(gptr<void> self, gptr<void> candidate)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t activeOff = 0x364u, countOff = 0x1d0u, targetOff = 0x2fcu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t activeOff = 0x3ecu, countOff = 0x208u, targetOff = 0x360u;
#else
    constexpr uint32_t activeOff = 0x3bcu, countOff = 0x204u, targetOff = 0x340u;
#endif
    auto *ctx = entryContext(kAddr_Game_LinkPositiveResource_C01934);
    if (candidate.addr == 0u)
    {
        return;
    }
    const int32_t active = field<int32_t>(candidate, activeOff);
    if (ctx)
        setWord(ctx, 2u, static_cast<uint32_t>(active));
    if (active == 0)
    {
        return;
    }
    const int32_t count = field<int32_t>(candidate, countOff);
    if (ctx)
        setWord(ctx, 2u, static_cast<uint32_t>(count));
    if (count > 0)
    {
        field<uint32_t>(self, targetOff) = candidate.addr;
        if (ctx)
            returned(ctx, kAddr_Game_LinkPositiveResource_C01934 + 0x18u);
    }
}

// orig zettai 0x1713f8, mugen-1 0x17bd50, mugen-2 0x172e98, eigou-1 0x17fbb0, eigou-2 0x17c870; cluster C01935
// Same predicate as C01934, storing at the adjacent pointer slot.
void Game_LinkPositiveResourceNext_C01935(gptr<void> self, gptr<void> candidate)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t activeOff = 0x364u, countOff = 0x1d0u, targetOff = 0x300u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t activeOff = 0x3ecu, countOff = 0x208u, targetOff = 0x364u;
#else
    constexpr uint32_t activeOff = 0x3bcu, countOff = 0x204u, targetOff = 0x344u;
#endif
    auto *ctx = entryContext(kAddr_Game_LinkPositiveResourceNext_C01935);
    if (candidate.addr == 0u)
    {
        return;
    }
    const int32_t active = field<int32_t>(candidate, activeOff);
    if (ctx)
        setWord(ctx, 2u, static_cast<uint32_t>(active));
    if (active == 0)
    {
        return;
    }
    const int32_t count = field<int32_t>(candidate, countOff);
    if (ctx)
        setWord(ctx, 2u, static_cast<uint32_t>(count));
    if (count > 0)
    {
        field<uint32_t>(self, targetOff) = candidate.addr;
        if (ctx)
            returned(ctx, kAddr_Game_LinkPositiveResourceNext_C01935 + 0x18u);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x192850, eigou-1 0x197ed8, eigou-2 0x1933b0; cluster C02219
// Copies the two selected floats only when the mode equals the disc-specific selector.
void Game_CopySelectedFloatPair_C02219(gptr<void> self, gptr<void> out0, gptr<void> out1)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t selector = 0xau, tableOff = 0x6b0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t selector = 0x14u, tableOff = 0x790u;
#else
    constexpr uint32_t selector = 0xau, tableOff = 0x6b0u;
#endif
    const uint32_t mode = field<uint32_t>(self, 0x16cu);
    const uint32_t delta = mode ^ selector;
    const uint32_t record = self.addr + tableOff;
    auto *ctx = entryContext(kAddr_Game_CopySelectedFloatPair_C02219);
    if (ctx)
    {
        setWord(ctx, 2u, delta);
        setWord(ctx, 3u, record);
        returned(ctx, kAddr_Game_CopySelectedFloatPair_C02219 + 8u);
    }
    if (delta != 0u)
        return;
    const float first = loadFloat(record + 0x50u);
    const float second = loadFloat(record + 0x54u);
    storeFloat(out0.addr, first);
    storeFloat(out1.addr, second);
    if (ctx)
    {
        ctx->f[0] = first;
        ctx->f[1] = second;
    }
}
#endif

// orig zettai 0x194de8, mugen-1 0x1a2c98, mugen-2 0x196888, eigou-1 0x1a81f0, eigou-2 0x1a3820; cluster C02382
// Initializes the half-scale fields and enabled word; last float store is the JR delay slot.
void Game_InitializeHalfScale_C02382(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t f1 = 0xacu, enabled = 0xbcu, f0 = 0xa8u;
#else
    constexpr uint32_t f1 = 0xecu, enabled = 0xfcu, f0 = 0xe8u;
#endif
    constexpr uint32_t bits = 0x3f000000u;
    field<uint32_t>(self, f1) = bits;
    field<uint32_t>(self, enabled) = 1u;
    field<uint32_t>(self, f0) = bits;
    if (auto *ctx = entryContext(kAddr_Game_InitializeHalfScale_C02382))
    {
        setWord(ctx, 1u, bits);
        setWord(ctx, 4u, self.addr + 0x60u);
        setWord(ctx, 2u, 1u);
        ctx->f[0] = 0.5f;
        returned(ctx, kAddr_Game_InitializeHalfScale_C02382 + 0x18u);
    }
}

// orig zettai 0x194e30, mugen-1 0x1a2ce0, mugen-2 0x1968d0, eigou-1 0x1a8238, eigou-2 0x1a3868; cluster C02386
// Initializes the second half-scale record, as in C02382.
void Game_InitializeHalfScaleNext_C02386(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t f1 = 0xacu, enabled = 0xbcu, f0 = 0xa8u;
#else
    constexpr uint32_t f1 = 0xecu, enabled = 0xfcu, f0 = 0xe8u;
#endif
    constexpr uint32_t bits = 0x3f000000u;
    field<uint32_t>(self, f1) = bits;
    field<uint32_t>(self, enabled) = 1u;
    field<uint32_t>(self, f0) = bits;
    if (auto *ctx = entryContext(kAddr_Game_InitializeHalfScaleNext_C02386))
    {
        setWord(ctx, 1u, bits);
        setWord(ctx, 4u, self.addr + 0x60u);
        setWord(ctx, 2u, 1u);
        ctx->f[0] = 0.5f;
        returned(ctx, kAddr_Game_InitializeHalfScaleNext_C02386 + 0x18u);
    }
}

// orig zettai 0x1d5bb0, mugen-1 0x1eddf0, mugen-2 0x1d7658, eigou-1 0x1f7ea0, eigou-2 0x1ee9d0; cluster C03390
// Compares the two floats and returns the condition-code result.
uint32_t Game_IsSecondFloatLess_C03390(gptr<void> self)
{
    const float f1 = loadFloat(self.addr + 0x80u);
    const float f0 = loadFloat(self.addr + 0x84u);
    const bool less = f0 < f1;
    const uint32_t result = less ? 1u : 0u;
    if (auto *ctx = entryContext(kAddr_Game_IsSecondFloatLess_C03390))
    {
        ctx->f[1] = f1;
        ctx->f[0] = f0;
        setFpuCondition(ctx, less);
        setWord(ctx, 2u, result);
        returned(ctx, kAddr_Game_IsSecondFloatLess_C03390 + 0x0cu);
    }
    return result;
}

// orig zettai 0x1d82f0, mugen-1 0x1f0888, mugen-2 0x1d9d98, eigou-1 0x1faa80, eigou-2 0x1f1468; cluster C03455
// Writes -1 and zero to the selected eight-byte record.
void Game_ClearIndexedPair_C03455(gptr<void> self, int32_t index)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t baseOff = 0x80u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t baseOff = 0x90u;
#else
    constexpr uint32_t baseOff = 0xb0u;
#endif
    const uint32_t scaled = static_cast<uint32_t>(index) << 3;
    const uint32_t offset = scaled + baseOff;
    const uint32_t address = self.addr + offset;
    at<uint32_t>(address) = 0xffffffffu;
    at<uint32_t>(address + 4u) = 0u;
    if (auto *ctx = entryContext(kAddr_Game_ClearIndexedPair_C03455))
    {
        setWord(ctx, 5u, offset);
        setWord(ctx, 3u, address);
        setReg(ctx, 4u, signedWord(address));
        setWord(ctx, 2u, 0xffffffffu);
        returned(ctx, kAddr_Game_ClearIndexedPair_C03455 + 0x18u);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1f63f8, eigou-1 0x200848, eigou-2 0x1f6fd8; cluster C03583
// Stores the argument through the disc-specific LUI base and signed immediate.
void Game_StoreGlobalArgument_C03583(uint32_t value)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t base = 0x00300000u, offset = 0x7ea8u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t base = 0x002f0000u, offset = 0x4ef8u;
#else
    constexpr uint32_t base = 0x002f0000u, offset = 0x5fa8u;
#endif
    at<uint32_t>(base - offset) = value;
    if (auto *ctx = entryContext(kAddr_Game_StoreGlobalArgument_C03583))
    {
        setWord(ctx, 2u, base);
        returned(ctx, kAddr_Game_StoreGlobalArgument_C03583 + 4u);
    }
}
#endif

// orig zettai 0x1f0848, mugen-1 0x209c70, mugen-2 0x1f2300, eigou-1 0x216298, eigou-2 0x20a9d0; cluster C03873
// Initializes four words, including the 1.0f float in the JR delay slot.
void Game_InitializeFloatQuad_C03873(gptr<void> self)
{
    field<uint32_t>(self, 0x110u) = 0u;
    field<uint32_t>(self, 0x11cu) = 0x3f800000u;
    field<uint32_t>(self, 0x114u) = 0u;
    field<uint32_t>(self, 0x118u) = 0u;
    if (auto *ctx = entryContext(kAddr_Game_InitializeFloatQuad_C03873))
    {
        setWord(ctx, 1u, 0x3f800000u);
        ctx->f[0] = 1.0f;
        returned(ctx, kAddr_Game_InitializeFloatQuad_C03873 + 0x14u);
    }
}

// orig zettai 0x1fc1e8, mugen-1 0x215798, mugen-2 0x1fdc90, eigou-1 0x222110, eigou-2 0x2164f8; cluster C04012
// Returns self+0x20 only when the unsigned halfword at +0x0a equals one.
int32_t Game_GetAddressWhenHalfwordOne_C04012(gptr<void> self)
{
    const uint32_t address = self.addr + 0x20u;
    const uint32_t half = field<uint16_t>(self, 0x0au);
    const uint32_t result = half == 1u ? address : 0u;
    if (auto *ctx = entryContext(kAddr_Game_GetAddressWhenHalfwordOne_C04012))
    {
        setReg(ctx, 2u, signedWord(result));
        setWord(ctx, 4u, 1u);
        setWord(ctx, 3u, half ^ 1u);
        returned(ctx, kAddr_Game_GetAddressWhenHalfwordOne_C04012 + 0x14u);
    }
    return static_cast<int32_t>(result);
}

// orig zettai 0x201bd0, mugen-1 0x21b2c0, mugen-2 0x203678, eigou-1 0x227f78, eigou-2 0x21c330; cluster C04121
// Returns the low bit of the signed word at +0x70.
uint32_t Game_GetBitZeroAt70_C04121(gptr<void> self)
{
    const uint32_t result = field<uint32_t>(self, 0x70u) & 1u;
    if (auto *ctx = entryContext(kAddr_Game_GetBitZeroAt70_C04121))
    {
        setWord(ctx, 2u, result);
        returned(ctx, kAddr_Game_GetBitZeroAt70_C04121 + 4u);
    }
    return result;
}

// orig zettai 0x201c00, mugen-1 0x21b2f0, mugen-2 0x2036a8, eigou-1 0x227fa8, eigou-2 0x21c360; cluster C04124
// Stores value at +0x80 and an in-range index, or zero, at +0x7c.
void Game_StoreModeAndIndex_C04124(gptr<void> self, uint64_t index, uint32_t value)
{
    const bool inRange = index < 6u;
    field<uint32_t>(self, 0x80u) = value;
    const uint32_t storedIndex = inRange ? static_cast<uint32_t>(index) : 0u;
    field<uint32_t>(self, 0x7cu) = storedIndex;
    if (auto *ctx = entryContext(kAddr_Game_StoreModeAndIndex_C04124))
    {
        setWord(ctx, 2u, inRange ? 1u : 0u);
        if (!inRange)
            setReg(ctx, 5u, 0);
        returned(ctx, kAddr_Game_StoreModeAndIndex_C04124 + 0x0cu);
    }
}

// orig zettai 0x2048a0, mugen-1 0x21dfd0, mugen-2 0x206348, eigou-1 0x22ac88, eigou-2 0x21f040; cluster C04181
// Advances the current float by delta, clamps at the upper bound, and sets the done bit on the completed path.
void Game_AdvanceBoundedFloat_C04181(gptr<void> self, float delta)
{
    const int32_t state = field<int32_t>(self, 4u);
    auto *ctx = entryContext(kAddr_Game_AdvanceBoundedFloat_C04181);
    if (ctx)
        setWord(ctx, 2u, static_cast<uint32_t>(state));

    if (state < 0)
    {
        return;
    }
    float current = loadFloat(self.addr + 8u);
    if (ctx)
        ctx->f[0] = current;
    const float upper = loadFloat(self.addr + 0xcu);
    if (ctx)
    {
        ctx->f[1] = upper;
        setFpuCondition(ctx, current < upper);
    }
    if (!(current < upper))
    {
        const uint32_t done = field<uint32_t>(self, 0u);
        if (ctx)
        {
            setWord(ctx, 2u, done | 1u);
            returned(ctx, kAddr_Game_AdvanceBoundedFloat_C04181 + 0x18u);
        }
        field<uint32_t>(self, 0u) = done | 1u;
        return;
    }
    current = current + delta;
    if (ctx)
    {
        ctx->f[0] = current;
        setFpuCondition(ctx, upper < current);
        returned(ctx, kAddr_Game_AdvanceBoundedFloat_C04181 + 0x28u);
    }
    if (upper < current)
    {
        storeFloat(self.addr + 8u, current);
        storeFloat(self.addr + 8u, upper);
        if (ctx)
        {
            ctx->f[0] = current;
            returned(ctx, kAddr_Game_AdvanceBoundedFloat_C04181 + 0x30u);
        }
        return;
    }
    storeFloat(self.addr + 8u, current);
    if (ctx)
        returned(ctx, kAddr_Game_AdvanceBoundedFloat_C04181 + 0x28u);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
// orig zettai 0x147d88, mugen-1 0x14ab30, mugen-2 0x1485f0, eigou-2 0x14b6b8; cluster C06759
// Returns the indexed word for a nonnegative signed index, else the disc-specific fallback.
int32_t Game_GetIndexedWordOrFallback_C06759(gptr<void> self)
{
    const int32_t index = field<int32_t>(self, 0x10u);
    int32_t result;
    uint32_t branchPc;
    if (index < 0)
    {
#if GA2_DISC_IS(EIGOU_2)
        result = 3;
#else
        result = 4;
#endif
        branchPc = kAddr_Game_GetIndexedWordOrFallback_C06759 + 0x18u;
    }
    else
    {
        const uint32_t scaled = static_cast<uint32_t>(index) << 2;
        result = static_cast<int32_t>(field<uint32_t>(self, 8u + scaled));
        branchPc = kAddr_Game_GetIndexedWordOrFallback_C06759 + 0x10u;
        if (auto *ctx = entryContext(kAddr_Game_GetIndexedWordOrFallback_C06759))
        {
            setWord(ctx, 3u, self.addr + scaled);
            setWord(ctx, 2u, static_cast<uint32_t>(result));
            returned(ctx, branchPc);
        }
    }
    if (index < 0)
    {
        if (auto *ctx = entryContext(kAddr_Game_GetIndexedWordOrFallback_C06759))
        {
            setWord(ctx, 2u, static_cast<uint32_t>(result));
            setWord(ctx, 3u, static_cast<uint32_t>(index) << 2);
            returned(ctx, branchPc);
        }
    }
    return result;
}
#endif

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x15a4d0, mugen-1 0x160e88, mugen-2 0x15bf70, eigou-2 0x161900; cluster C06801
// Resolves the byte selector range and sign-extends its LB result.
int32_t Game_GetSelectedByte_C06801(gptr<void> self, int32_t selector)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr int32_t low = 6, tableDelta = 0x761bu, selectorDelta = 0x2du;
#else
    constexpr int32_t low = 8, tableDelta = 0x7aabu, selectorDelta = 0x2bu;
#endif
    const uint32_t selectorBits = static_cast<uint32_t>(selector);
    const uint32_t remapTest = selectorBits - 0x33u;
    const bool lowSelector = selector < low;
    const bool remapped = !lowSelector && remapTest < 6u;
    const int32_t index = lowSelector ? selector : (remapped ? selector - selectorDelta : -1);
    const bool valid = index != -1;
    const uint32_t tableAddress = 0x10000u + self.addr + static_cast<uint32_t>(index) * 3u - tableDelta;
    const int32_t result = valid ? static_cast<int32_t>(field<int8_t>(gptr<void>(tableAddress), 0u)) : 0;
    if (auto *ctx = entryContext(kAddr_Game_GetSelectedByte_C06801))
    {
        setWord(ctx, 6u, selectorBits - static_cast<uint32_t>(selectorDelta));
        setWord(ctx, 5u, static_cast<uint32_t>(index));
        setWord(ctx, 3u, valid ? self.addr + static_cast<uint32_t>(index) * 3u : 0xffffffffu);
        setWord(ctx, 2u, static_cast<uint32_t>(result));
        returned(ctx, kAddr_Game_GetSelectedByte_C06801 + 0x20u);
    }
    return result;
}
#endif

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x15a518, mugen-1 0x160ed0, mugen-2 0x15bfb8, eigou-2 0x161948; cluster C06802
// Resolves the adjacent selector table and sign-extends its LB result.
int32_t Game_GetSelectedByteNext_C06802(gptr<void> self, int32_t selector)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr int32_t low = 6, tableDelta = 0x761au, selectorDelta = 0x2du;
#else
    constexpr int32_t low = 8, tableDelta = 0x7aaau, selectorDelta = 0x2bu;
#endif
    const uint32_t selectorBits = static_cast<uint32_t>(selector);
    const uint32_t remapTest = selectorBits - 0x33u;
    const bool lowSelector = selector < low;
    const bool remapped = !lowSelector && remapTest < 6u;
    const int32_t index = lowSelector ? selector : (remapped ? selector - selectorDelta : -1);
    const bool valid = index != -1;
    const uint32_t tableAddress = 0x10000u + self.addr + static_cast<uint32_t>(index) * 3u - tableDelta;
    const int32_t result = valid ? static_cast<int32_t>(field<int8_t>(gptr<void>(tableAddress), 0u)) : 0;
    if (auto *ctx = entryContext(kAddr_Game_GetSelectedByteNext_C06802))
    {
        setWord(ctx, 6u, selectorBits - static_cast<uint32_t>(selectorDelta));
        setWord(ctx, 5u, static_cast<uint32_t>(index));
        setWord(ctx, 3u, valid ? self.addr + static_cast<uint32_t>(index) * 3u : 0xffffffffu);
        setWord(ctx, 2u, static_cast<uint32_t>(result));
        returned(ctx, kAddr_Game_GetSelectedByteNext_C06802 + 0x20u);
    }
    return result;
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x176858, mugen-2 0x1782f8; cluster C06869
// Increments the counter unless it is already five, preserving the listing's temporary registers.
void Game_IncrementCounterUnlessFive_C06869(gptr<void> self)
{
    const uint32_t oldValue = field<uint32_t>(self, 0xab4u);
    const uint32_t incremented = oldValue + 1u;
    const uint32_t xorFive = oldValue ^ 5u;
    const uint32_t result = xorFive != 0u ? incremented : 5u;
    field<uint32_t>(self, 0xab4u) = result;
    if (auto *ctx = entryContext(kAddr_Game_IncrementCounterUnlessFive_C06869))
    {
        setWord(ctx, 2u, incremented);
        setWord(ctx, 3u, xorFive);
        setWord(ctx, 5u, result);
        returned(ctx, kAddr_Game_IncrementCounterUnlessFive_C06869 + 0x18u);
    }
}
#endif

GA2_END_DISC_NS
