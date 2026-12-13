// Small Axl leaf operations from the supplied Wave 5 instruction dossiers.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t lowReg(const R5900Context *ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg]));
    }

    void setReg(R5900Context *ctx, unsigned reg, uint64_t value)
    {
        const __m128i old = ctx->r[reg];
        ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)),
                                     static_cast<int64_t>(value));
    }

    uint64_t signWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void setMulHiLo(R5900Context *ctx, int32_t lhs, int32_t rhs)
    {
        const int64_t product = static_cast<int64_t>(lhs) * static_cast<int64_t>(rhs);
        const uint64_t bits = static_cast<uint64_t>(product);
        ctx->lo = signWord(static_cast<uint32_t>(bits));
        ctx->hi = signWord(static_cast<uint32_t>(bits >> 32));
    }

    void returnAt(uint32_t entry, uint32_t jrOffset)
    {
        R5900Context *const ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc == entry)
        {
            ctx->branch_pc = entry + jrOffset;
            ctx->pc = static_cast<uint32_t>(lowReg(ctx, 31u));
            ctx->in_delay_slot = false;
        }
    }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kC04724Base = 0x00800000u;
    constexpr uint32_t kC04724Store = 0x007fb7ccu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kC04724Base = 0x00520000u;
    constexpr uint32_t kC04724Store = 0x0051930cu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kC04724Base = 0x00800000u;
    constexpr uint32_t kC04724Store = 0x007fd44cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kC04724Base = 0x00520000u;
    constexpr uint32_t kC04724Store = 0x00527b8cu;
#else
    constexpr uint32_t kC04724Base = 0x00520000u;
    constexpr uint32_t kC04724Store = 0x0051a78cu;
#endif

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kC04767Base = 0x00527eb0u;
#endif
} // namespace

// orig zettai 0x0022e908, mugen-1 0x00248360, mugen-2 0x002303b8, eigou-1 0x00255060, eigou-2 0x002493d0; cluster C04701
// Computes the low-word product of the two ceil-to-128 counts; the first argument is unused.
int32_t C04701(uint64_t unusedA0, int32_t width, int32_t height)
{
    (void)unusedA0;
    const uint32_t w = (static_cast<uint32_t>(width) + 0x7fu) >> 7;
    const uint32_t h = (static_cast<uint32_t>(height) + 0x7fu) >> 7;
    const uint32_t product = w * h;
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_C04701)
    {
        setReg(ctx, 3u, signWord(w));
        setReg(ctx, 2u, signWord(product));
        setMulHiLo(ctx, static_cast<int32_t>(w), static_cast<int32_t>(h));
    }
    returnAt(kAddr_C04701, 0x10u);
    return static_cast<int32_t>(product);
}

// orig zettai 0x0022e970, mugen-1 0x002483c8, mugen-2 0x00230420, eigou-1 0x002550c8; cluster C04704
// Returns the sign-extended low word of (a1 * a2) shifted left once; a0 is unused.
#if !GA2_DISC_IS(EIGOU_2)
int32_t C04704(uint64_t unusedA0, int32_t a1, int32_t a2)
{
    (void)unusedA0;
    const uint32_t result = (static_cast<uint32_t>(a1) * static_cast<uint32_t>(a2)) << 1;
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_C04704)
    {
        setReg(ctx, 2u, signWord(result));
        setMulHiLo(ctx, a1, a2);
    }
    returnAt(kAddr_C04704, 4u);
    return static_cast<int32_t>(result);
}
#endif

// orig zettai 0x0022e988, mugen-1 0x002483e0, mugen-2 0x00230438, eigou-1 0x002550e0, eigou-2 0x00249450; cluster C04705
// Rounds a1 up by one, halves it, multiplies by a2, doubles the low word, then logically halves it.
uint32_t C04705(uint64_t unusedA0, int32_t a1, int32_t a2)
{
    (void)unusedA0;
    const uint32_t half = (static_cast<uint32_t>(a1) + 1u) >> 1;
    const uint32_t product = (half * static_cast<uint32_t>(a2)) << 1;
    const uint32_t result = product >> 1;
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_C04705)
    {
        setReg(ctx, 2u, result);
        setMulHiLo(ctx, static_cast<int32_t>(half), a2);
    }
    returnAt(kAddr_C04705, 0x10u);
    return result;
}

// orig zettai 0x0022e9a8, mugen-1 0x00248400, mugen-2 0x00230458, eigou-1 0x00255100, eigou-2 0x00249470; cluster C04706
// Returns the signed difference between the two signed bounds at block-table +0x2004 and +0x2008.
int32_t C04706()
{
    const int32_t lower = ::ga2::load<int16_t>(kData_BlockTable_7f96e8 + 0x2004u);
    const int32_t upper = ::ga2::load<int16_t>(kData_BlockTable_7f96e8 + 0x2008u);
    const uint32_t result = static_cast<uint32_t>(upper) - static_cast<uint32_t>(lower);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_C04706)
    {
        setReg(ctx, 3u, signWord(kData_BlockTable_7f96e8));
        setReg(ctx, 4u, signWord(static_cast<uint32_t>(lower)));
        setReg(ctx, 2u, signWord(result));
    }
    returnAt(kAddr_C04706, 0x10u);
    return static_cast<int32_t>(result);
}

// orig zettai 0x0022f7b8, mugen-1 0x00249210, mugen-2 0x00231268, eigou-1 0x00255f10, eigou-2 0x0024a280; cluster C04724
// Stores one to the per-disc global in the JR delay slot and returns one in v0.
uint32_t C04724()
{
    ::ga2::store<uint32_t>(kC04724Store, 1u);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_C04724)
    {
        setReg(ctx, 3u, signWord(kC04724Base));
        setReg(ctx, 2u, 1u);
    }
    returnAt(kAddr_C04724, 8u);
    return 1u;
}

// orig eigou-1 0x00257fa8; cluster C04767
// Stores f12-f14 to the listed global words and clears its fourth word in the JR delay slot.
#if GA2_DISC_IS(EIGOU_1)
void C04767(float x, float y, float z)
{
    ::ga2::store<float>(kC04767Base + 0x1d40u, x);
    ::ga2::store<float>(kC04767Base + 0x1d44u, y);
    ::ga2::store<float>(kC04767Base + 0x1d48u, z);
    ::ga2::store<uint32_t>(kC04767Base + 0x1d4cu, 0u);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_C04767)
        setReg(ctx, 2u, signWord(kC04767Base));
    returnAt(kAddr_C04767, 0x14u);
}
#endif

// orig zettai 0x0023c5e8, mugen-1 0x00256068, mugen-2 0x0023e098, eigou-1 0x00262d68, eigou-2 0x002570d8; cluster C04894
// Loads the float at self+4 in the JR delay slot.
float C04894(::ga2::gptr<void> self)
{
    const float result = ::ga2::load<float>(self.addr + 4u);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_C04894)
        ctx->f[0] = result;
    returnAt(kAddr_C04894, 0u);
    return result;
}

// orig eigou-2 0x00249438; cluster C07375
// Returns the sign-extended low-word product shifted left once in the JR delay slot.
#if GA2_DISC_IS(EIGOU_2)
int32_t C07375(uint64_t unusedA0, int32_t a1, int32_t a2)
{
    (void)unusedA0;
    const uint32_t result = (static_cast<uint32_t>(a1) * static_cast<uint32_t>(a2)) << 1;
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_C07375)
    {
        setReg(ctx, 2u, signWord(result));
        setMulHiLo(ctx, a1, a2);
    }
    returnAt(kAddr_C07375, 4u);
    return static_cast<int32_t>(result);
}
#endif

GA2_END_DISC_NS
