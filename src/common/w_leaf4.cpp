// Wave leaf 4: short common-library leaves established by the supplied per-disc instruction listings.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ps2_runtime_macros.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t scalar(const R5900Context *ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg]));
    }

    void setScalar(R5900Context *ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx->r[reg], value);
    }

    uint32_t low32(uint64_t value) { return static_cast<uint32_t>(value); }

    uint64_t sign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void returnToRa(R5900Context *ctx, uint32_t branchPc, bool delaySlot)
    {
        // The generated JR path records a branch only when its delay instruction
        // executes as part of the translated leaf; an empty slot leaves this field
        // untouched, as does the stock dispatcher.
        if (delaySlot)
            ctx->branch_pc = branchPc;
        ctx->in_delay_slot = false;
        ctx->pc = low32(scalar(ctx, 31));
    }
}

// orig zettai 0x00102fe0, mugen-1 0x00103040, mugen-2 0x00103068, eigou-1 0x00103040, eigou-2 0x00103040; cluster C00044
// The loaded pointer is checked before the likely equality test, so the BREAK in its delay slot is unreachable.
void Common_C00044(uint64_t self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Common_C00044)
    {
        // BEQZ tests the full input register; LW then replaces a0 with a sign-extended word.
        if (scalar(ctx, 4) != 0u)
            setScalar(ctx, 4, sign32(at<uint32_t>(low32(scalar(ctx, 4)) + 0x50u)));
        returnToRa(ctx, kAddr_Common_C00044 + 0x1cu, false);
        return;
    }
    (void)self;
}

// orig zettai 0x00103870, mugen-1 0x001038d0, mugen-2 0x001038f8, eigou-1 0x001038d0, eigou-2 0x001038d0; cluster C00057
// Returns whether the two words at object offsets 0x18 and 0x1c are equal.
uint32_t CSceneControl_vfn_11(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_CSceneControl_vfn_11)
    {
        const uint32_t a0 = low32(scalar(ctx, 4));
        const uint32_t base = a0 + 0x14u;
        setScalar(ctx, 4, sign32(base));
        const uint32_t v1 = at<uint32_t>(base + 8u);
        const uint32_t v0 = at<uint32_t>(base + 4u);
        setScalar(ctx, 3, sign32(v1));
        setScalar(ctx, 2, sign32(v0));
        const uint64_t different = scalar(ctx, 2) ^ scalar(ctx, 3);
        setScalar(ctx, 2, different < 1u ? 1u : 0u);
        returnToRa(ctx, kAddr_CSceneControl_vfn_11 + 0x10u, true);
        return static_cast<uint32_t>(scalar(ctx, 2));
    }
    const uint32_t base = self.addr + 0x14u;
    return at<uint32_t>(base + 4u) == at<uint32_t>(base + 8u) ? 1u : 0u;
}

// orig zettai 0x001044c8, mugen-1 0x00104528, mugen-2 0x00104550, eigou-1 0x00104528, eigou-2 0x00104528; cluster C00069
// Preserves the listing's multiply, subtract, multiply, add order.
float Common_C00069(float a, float b, float t)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Common_C00069)
    {
        setScalar(ctx, 1, sign32(0x3f800000u));
        ctx->f[1] = ::ga2::floatFromBits(low32(scalar(ctx, 1)));
        ctx->f[13] = FPU_MUL_S(ctx->f[13], ctx->f[14]);
        ctx->f[1] = FPU_SUB_S(ctx->f[1], ctx->f[14]);
        ctx->f[0] = FPU_MUL_S(ctx->f[12], ctx->f[1]);
        ctx->in_delay_slot = true;
        ctx->branch_pc = kAddr_Common_C00069 + 0x14u;
        ctx->f[0] = FPU_ADD_S(ctx->f[0], ctx->f[13]);
        ctx->in_delay_slot = false;
        ctx->pc = low32(scalar(ctx, 31));
        return ctx->f[0];
    }
    const float bTimesT = FPU_MUL_S(b, t);
    const float oneMinusT = FPU_SUB_S(1.0f, t);
    const float aTimesOneMinusT = FPU_MUL_S(a, oneMinusT);
    return FPU_ADD_S(aTimesOneMinusT, bTimesT);
}

// orig zettai 0x00107420, mugen-1 0x00107480, mugen-2 0x001074a8, eigou-1 0x00107480, eigou-2 0x00107480; cluster C00139
// Adds the signed word at +4 to the index scaled by 16, with the 32-bit wrap of ADDU.
int32_t Common_C00139(gptr<void> self, int32_t index)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Common_C00139)
    {
        const uint32_t a0 = low32(scalar(ctx, 4));
        setScalar(ctx, 2, sign32(at<uint32_t>(a0 + 4u)));
        const uint32_t scaled = low32(scalar(ctx, 5)) << 4;
        setScalar(ctx, 5, sign32(scaled));
        const uint32_t result = low32(scalar(ctx, 2)) + low32(scalar(ctx, 5));
        setScalar(ctx, 2, sign32(result));
        returnToRa(ctx, kAddr_Common_C00139 + 8u, true);
        return static_cast<int32_t>(result);
    }
    const uint32_t result = static_cast<uint32_t>(field<int32_t>(self, 4u)) +
                            (static_cast<uint32_t>(index) << 4);
    return static_cast<int32_t>(result);
}

// orig zettai 0x00113de8, mugen-1 0x00113eb0, mugen-2 0x00113e68, eigou-1 0x00113eb0, eigou-2 0x00113eb0; cluster C00343
// Clears the indexed global word. The table base differs by disc in the original LUI/ADDU/SW sequence.
void CDeviceController_vfn_11(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t tableLui = 0x002b0000u;
    constexpr uint32_t storeOffset = 0x6858u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t tableLui = 0x002d0000u;
    constexpr uint32_t storeOffset = 0x2d58u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t tableLui = 0x002c0000u;
    constexpr uint32_t storeOffset = 0xffff8358u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t tableLui = 0x002e0000u;
    constexpr uint32_t storeOffset = 0x0dd8u;
#else // EIGOU_2
    constexpr uint32_t tableLui = 0x002d0000u;
    constexpr uint32_t storeOffset = 0x3dd8u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_CDeviceController_vfn_11)
    {
        const uint32_t index = at<uint32_t>(low32(scalar(ctx, 4)) + 4u);
        const uint32_t scaled = index << 2;
        setScalar(ctx, 2, sign32(scaled));
        setScalar(ctx, 3, sign32(0xffffffffu));
        setScalar(ctx, 1, sign32(tableLui));
        setScalar(ctx, 1, sign32(low32(scalar(ctx, 1)) + scaled));
        at<uint32_t>(low32(scalar(ctx, 1)) + storeOffset) = low32(scalar(ctx, 3));
        returnToRa(ctx, kAddr_CDeviceController_vfn_11 + 0x18u, false);
        return;
    }
    const uint32_t index = field<uint32_t>(self, 4u);
    at<uint32_t>(tableLui + (index << 2) + storeOffset) = 0xffffffffu;
}

// orig zettai 0x001173c8, mugen-1 0x001174a0, mugen-2 0x00117448, eigou-1 0x001174a0, eigou-2 0x001174a0; cluster C00406
// Follows the current indexed pointer and returns its word at +8.
int32_t Common_C00406(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Common_C00406)
    {
        const uint32_t a0 = low32(scalar(ctx, 4));
        setScalar(ctx, 2, sign32(at<uint32_t>(a0 + 0x50u)));
        setScalar(ctx, 3, sign32(at<uint32_t>(a0 + 0x44u)));
        const uint32_t scaled = low32(scalar(ctx, 2)) << 2;
        setScalar(ctx, 2, sign32(scaled));
        setScalar(ctx, 3, sign32(low32(scalar(ctx, 3)) + scaled));
        setScalar(ctx, 4, sign32(at<uint32_t>(low32(scalar(ctx, 3)))));
        const uint32_t result = at<uint32_t>(low32(scalar(ctx, 4)) + 8u);
        setScalar(ctx, 2, sign32(result));
        returnToRa(ctx, kAddr_Common_C00406 + 0x14u, true);
        return static_cast<int32_t>(result);
    }
    const uint32_t index = field<uint32_t>(self, 0x50u);
    const uint32_t entries = field<uint32_t>(self, 0x44u);
    const uint32_t entry = at<uint32_t>(entries + (index << 2));
    return static_cast<int32_t>(at<uint32_t>(entry + 8u));
}

// orig zettai 0x0011a4c8, mugen-1 0x0011a620, mugen-2 0x0011a548, eigou-1 0x0011a620, eigou-2 0x0011a620; cluster C00480
// Writes the low word of the argument to the per-disc global shown in the stock LUI/ADDIU/SW sequence.
void Common_C00480(uint32_t value)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t base = 0x002b0000u;
    constexpr uint32_t displacement = 0x6674u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t base = 0x002d0000u;
    constexpr uint32_t displacement = 0x2b74u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t base = 0x002c0000u;
    constexpr uint32_t displacement = 0xffff8174u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t base = 0x002e0000u;
    constexpr uint32_t displacement = 0x0bf4u;
#else // EIGOU_2
    constexpr uint32_t base = 0x002d0000u;
    constexpr uint32_t displacement = 0x3bf4u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Common_C00480)
    {
        setScalar(ctx, 2, sign32(base));
        setScalar(ctx, 2, sign32(low32(scalar(ctx, 2)) + displacement));
        at<uint32_t>(low32(scalar(ctx, 2))) = low32(scalar(ctx, 4));
        returnToRa(ctx, kAddr_Common_C00480 + 0x0cu, false);
        return;
    }
    at<uint32_t>(base + displacement) = value;
}

// orig zettai 0x00122ab8, mugen-1 0x00122cd0, mugen-2 0x00122b38, eigou-1 0x00122cd0, eigou-2 0x00122cd0; cluster C00623
// The entry's first instruction returns directly and has no guest-visible body effect.
void Common_C00623()
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Common_C00623)
        returnToRa(ctx, kAddr_Common_C00623, false);
}

// orig zettai 0x00122cc0, mugen-1 0x00122ed8, mugen-2 0x00122d40, eigou-1 0x00122ed8, eigou-2 0x00122ed8; cluster C00626
// The JR delay slot writes a full-width zero result.
uint64_t Common_C00626()
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Common_C00626)
    {
        setScalar(ctx, 2, 0u);
        returnToRa(ctx, kAddr_Common_C00626, true);
    }
    return 0;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
    uint32_t arithmeticShiftRight(uint32_t value, unsigned amount)
    {
        const uint32_t shifted = value >> amount;
        return (value & 0x80000000u) ? shifted | (~uint32_t{0} << (32u - amount)) : shifted;
    }

    constexpr uint32_t kFlagWordOffset =
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        0xabb8u;
#elif GA2_DISC_IS(MUGEN_2)
        0x83b8u;
#else // EIGOU_1
        0xd8b8u;
#endif
}

// orig mugen-1 0x00128c58, mugen-2 0x00128ae8, eigou-1 0x00128db8, eigou-2 0x00128c58; cluster C00698
// Returns bit 3 of the sign-extended word at self + the per-disc displacement.
uint32_t Common_C00698(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Common_C00698)
    {
        const uint32_t value = at<uint32_t>(low32(scalar(ctx, 4)) + kFlagWordOffset);
        const uint32_t result = arithmeticShiftRight(value, 3u) & 1u;
        setScalar(ctx, 2, result);
        returnToRa(ctx, kAddr_Common_C00698 + 0x10u, true);
        return result;
    }
    const uint32_t value = at<uint32_t>(self.addr + kFlagWordOffset);
    return arithmeticShiftRight(value, 3u) & 1u;
}

// orig mugen-1 0x00128c70, mugen-2 0x00128b00, eigou-1 0x00128dd0, eigou-2 0x00128c70; cluster C00699
// Returns bit 2 of the same per-disc word used by C00698.
uint32_t Common_C00699(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Common_C00699)
    {
        const uint32_t value = at<uint32_t>(low32(scalar(ctx, 4)) + kFlagWordOffset);
        const uint32_t result = arithmeticShiftRight(value, 2u) & 1u;
        setScalar(ctx, 2, result);
        returnToRa(ctx, kAddr_Common_C00699 + 0x10u, true);
        return result;
    }
    const uint32_t value = at<uint32_t>(self.addr + kFlagWordOffset);
    return arithmeticShiftRight(value, 2u) & 1u;
}
#endif

// orig zettai 0x001318f0, mugen-1 0x00132270, mugen-2 0x00131fb0, eigou-1 0x001323d0, eigou-2 0x00132270; cluster C00870
// Address-of the member selected by the stock delay-slot ADDIU.
int32_t CSpaceSoundSourceControlKeep1_vfn_2(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_CSpaceSoundSourceControlKeep1_vfn_2)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t result = low32(scalar(ctx, 4)) + 0x80u;
#else
        const uint32_t result = low32(scalar(ctx, 4)) + 0x90u;
#endif
        setScalar(ctx, 2, sign32(result));
        returnToRa(ctx, kAddr_CSpaceSoundSourceControlKeep1_vfn_2, true);
        return static_cast<int32_t>(result);
    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    return static_cast<int32_t>(self.addr + 0x80u);
#else
    return static_cast<int32_t>(self.addr + 0x90u);
#endif
}

// orig zettai 0x00131bb0, mugen-1 0x00132530, mugen-2 0x00132270, eigou-1 0x00132690, eigou-2 0x00132530; cluster C00882
// Address-of the member selected by the stock delay-slot ADDIU.
int32_t CSpaceSoundSourceControlShot1_vfn_2(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_CSpaceSoundSourceControlShot1_vfn_2)
    {
        const uint32_t result = low32(scalar(ctx, 4)) + 0x24u;
        setScalar(ctx, 2, sign32(result));
        returnToRa(ctx, kAddr_CSpaceSoundSourceControlShot1_vfn_2, true);
        return static_cast<int32_t>(result);
    }
    return static_cast<int32_t>(self.addr + 0x24u);
}

// orig zettai 0x00131d00, mugen-1 0x00132680, mugen-2 0x001323c0, eigou-1 0x001327e0, eigou-2 0x00132680; cluster C00887
// MOVN observes the whole second argument register; the result follows its low-word ADDIU arithmetic.
int32_t CSpaceSoundSourceControlShot2_vfn_2(gptr<void> self, uint64_t selector)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_CSpaceSoundSourceControlShot2_vfn_2)
    {
        const uint32_t a0 = low32(scalar(ctx, 4));
        setScalar(ctx, 2, sign32(a0 + 0x24u));
        setScalar(ctx, 4, sign32(a0 + 0x28u));
        if (scalar(ctx, 5) != 0u)
            setScalar(ctx, 2, scalar(ctx, 4));
        returnToRa(ctx, kAddr_CSpaceSoundSourceControlShot2_vfn_2 + 8u, true);
        return static_cast<int32_t>(low32(scalar(ctx, 2)));
    }
    const uint32_t base = self.addr + 0x24u;
    return static_cast<int32_t>(base + (selector != 0 ? 4u : 0u));
}

// orig zettai 0x00132880, mugen-1 0x00133218, mugen-2 0x00132f40, eigou-1 0x00133378, eigou-2 0x00133218; cluster C00916
// Returns the word at +0x24, or self + 0x10 if that word is zero.
int32_t Common_C00916(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Common_C00916)
    {
        const uint32_t a0 = low32(scalar(ctx, 4));
        setScalar(ctx, 2, sign32(at<uint32_t>(a0 + 0x24u)));
        setScalar(ctx, 4, sign32(a0 + 0x10u));
        if (scalar(ctx, 2) == 0u)
            setScalar(ctx, 2, scalar(ctx, 4));
        returnToRa(ctx, kAddr_Common_C00916 + 8u, true);
        return static_cast<int32_t>(low32(scalar(ctx, 2)));
    }
    const uint32_t value = field<uint32_t>(self, 0x24u);
    return static_cast<int32_t>(value == 0u ? self.addr + 0x10u : value);
}

// orig zettai 0x001381c8, mugen-1 0x00138d40, mugen-2 0x001389f0, eigou-1 0x00138ea0, eigou-2 0x00139a40; cluster C00964
// Sets the shared per-disc state word to 10 and returns the delay-slot value 1.
uint32_t Common_C00964()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t base = 0x002c0000u;
    constexpr uint32_t displacement = 0xffffcac0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t base = 0x002e0000u;
    constexpr uint32_t displacement = 0xffff8fc0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t base = 0x002c0000u;
    constexpr uint32_t displacement = 0xffffe5c0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t base = 0x002e0000u;
    constexpr uint32_t displacement = 0x7040u;
#else // EIGOU_2
    constexpr uint32_t base = 0x002e0000u;
    constexpr uint32_t displacement = 0xffffa040u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Common_C00964)
    {
        setScalar(ctx, 2, sign32(10u));
        setScalar(ctx, 3, sign32(base));
        at<uint32_t>(low32(scalar(ctx, 3)) + displacement) = low32(scalar(ctx, 2));
        setScalar(ctx, 2, sign32(1u));
        returnToRa(ctx, kAddr_Common_C00964 + 0x0cu, true);
        return 1u;
    }
    at<uint32_t>(base + displacement) = 10u;
    return 1u;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1)
// orig zettai 0x00133518, mugen-2 0x00133bd8, eigou-1 0x0013d5c8; cluster C01023
// This entry immediately returns without changing guest state.
void Common_C01023()
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Common_C01023)
        returnToRa(ctx, kAddr_Common_C01023, false);
}
#endif

#if GA2_DISC_IS(EIGOU_2)
// orig eigou-2 0x00139a58; cluster C07365
// Sets the eigou-2 state word to 11 and returns the delay-slot value 1.
uint32_t Common_C07365()
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Common_C07365)
    {
        setScalar(ctx, 2, sign32(11u));
        setScalar(ctx, 3, sign32(0x002e0000u));
        at<uint32_t>(low32(scalar(ctx, 3)) + 0xffffa040u) = low32(scalar(ctx, 2));
        setScalar(ctx, 2, sign32(1u));
        returnToRa(ctx, kAddr_Common_C07365 + 0x0cu, true);
        return 1u;
    }
    at<uint32_t>(0x002e0000u - 0x5fc0u) = 11u;
    return 1u;
}
#endif

GA2_END_DISC_NS
