// libgcc unsigned 64-bit quotient and remainder (N6, group F). Both routines preserve the compiler runtime's
// normalized halfword division steps and caller-visible guest state, including the divide trap path.
#include "ga2gen.h"

#include <bit>
#include <utility>

GA2_BEGIN_DISC_NS
namespace
{
    inline uint64_t signedWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    struct Digit
    {
        uint32_t quotient;
        uint32_t residual;
        uint32_t product;
    };

    // Divide one base-65536 digit with the normalized divisor's high half,
    // then correct the trial against the full divisor.
    inline Digit reduceDigit(R5900Context *ctx, uint32_t numerator, uint32_t half, uint32_t divisor)
    {
        const uint32_t highHalf = divisor >> 16u;
        uint32_t trial = numerator / highHalf;
        uint32_t span = ((numerator % highHalf) << 16u) | half;
        const uint64_t product = static_cast<uint64_t>(trial) * (divisor & 0xffffu);
        if (ctx)
        {
            ctx->hi = signedWord(static_cast<uint32_t>(product >> 32u));
            ctx->lo = signedWord(static_cast<uint32_t>(product));
        }
        const uint32_t partial = static_cast<uint32_t>(product);
        if (span < partial)
        {
            span += divisor;
            --trial;
            if (span >= divisor && span < partial)
            {
                span += divisor;
                --trial;
            }
        }
        return {trial, span - partial, partial};
    }
}

// orig zettai 0x27c748, mugen-1 0x298348, mugen-2 0x27e208, eigou-1 0x2a50c8, eigou-2 0x2993c8; cluster C06055
// Unsigned division with the compiler runtime's normalized halfword quotient steps.
uint64_t Libgcc_udivdi3(uint64_t n, uint64_t d)
{
    constexpr uint32_t tables[]{0x4e6018u, 0x503be8u, 0x4e7cb8u, 0x512458u, 0x505078u};
    constexpr uint32_t entry = kAddr_Libgcc_udivdi3;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u, t1 = 9u;
    constexpr unsigned t2 = 10u, t3 = 11u, t4 = 12u, t5 = 13u, t6 = 14u, ra = 31u;

    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc != entry)
        ctx = nullptr;
    if (!ctx && d != 0u)
        return n / d;

    const auto put = [&](unsigned reg, uint64_t value) {
        if (ctx)
            ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
    };
    const auto putWord = [&](unsigned reg, uint32_t value) { put(reg, signedWord(value)); };
    uint32_t nLow = static_cast<uint32_t>(n);
    uint32_t nHigh = static_cast<uint32_t>(n >> 32u);
    uint32_t dLow = static_cast<uint32_t>(d);
    uint32_t dHigh = static_cast<uint32_t>(d >> 32u);
    putWord(t0, dHigh);
    putWord(t1, dLow);
    putWord(t2, nHigh);
    putWord(t3, nLow);

    const auto normalize = [&](uint32_t divisor) {
        const unsigned byteShift = divisor >= 0x10000u ? (divisor >= 0x1000000u ? 24u : 16u) :
                                                         (divisor >= 0x100u ? 8u : 0u);
        const uint32_t index = divisor >> byteShift;
        const unsigned bits = ctx ? ::ga2::load<uint8_t>(tables[GA2_DISC] + index) : std::bit_width(index);
        put(a0, byteShift);
        put(a1, 32u);
        return 32u - byteShift - bits;
    };

    const auto divideWord = [&](uint32_t high, uint32_t low, uint32_t divisor) {
        const auto first = reduceDigit(ctx, high, low >> 16u, divisor);
        const auto last = reduceDigit(ctx, first.residual, low & 0xffffu, divisor);
        return std::pair{first.quotient, last};
    };

    uint32_t upper = 0u, lower = 0u;
    if (dHigh == 0u)
    {
        const bool twoWords = nHigh >= dLow;
        if (!dLow)
        {
            if (ctx)
            {
                put(v0, 1u);
                ctx->branch_pc = entry + 0x16cu;
                ctx->pc = entry + 0x170u;
                ctx->in_delay_slot = true;
                ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
                ctx->in_delay_slot = false;
                ctx->lo = UINT64_MAX;
                ctx->hi = 1u;
            }
            dLow = UINT32_MAX;
        }
        const unsigned shift = normalize(dLow);
        if (shift)
        {
            const uint32_t most = nHigh >> (32u - shift);
            nHigh = (nHigh << shift) | (nLow >> (32u - shift));
            nLow <<= shift;
            dLow <<= shift;
            if (twoWords)
            {
                const auto [first, last] = divideWord(most, nHigh, dLow);
                upper = (first << 16u) | last.quotient;
                nHigh = last.residual;
            }
        }
        else if (twoWords)
        {
            nHigh -= dLow;
            upper = 1u;
        }

        const auto [first, last] = divideWord(nHigh, nLow, dLow);
        lower = (first << 16u) | last.quotient;
        put(a0, nLow & 0xffffu);
        putWord(a1, last.product);
        putWord(a3, first);
        put(t0, dLow & 0xffffu);
        putWord(t1, dLow);
        putWord(t2, nHigh);
        putWord(t3, nLow);
        if (twoWords)
            put(t4, dLow & 0xffffu);
    }
    else if (nHigh >= dHigh)
    {
        const unsigned shift = normalize(dHigh);
        if (!shift)
        {
            put(a3, 32u);
            lower = nHigh != dHigh || nLow >= dLow;
        }
        else
        {
            const uint32_t most = nHigh >> (32u - shift);
            nHigh = (nHigh << shift) | (nLow >> (32u - shift));
            nLow <<= shift;
            dHigh = (dHigh << shift) | (dLow >> (32u - shift));
            dLow <<= shift;
            const auto [first, last] = divideWord(most, nHigh, dHigh);
            lower = (first << 16u) | last.quotient;
            const uint64_t product = static_cast<uint64_t>(lower) * dLow;
            if (ctx)
            {
                ctx->hi = signedWord(static_cast<uint32_t>(product >> 32u));
                ctx->lo = signedWord(static_cast<uint32_t>(product));
            }
            if (product > (static_cast<uint64_t>(last.residual) << 32u | nLow))
                --lower;
            putWord(a0, static_cast<uint32_t>(product));
            putWord(a1, last.quotient);
            putWord(a3, static_cast<uint32_t>(product >> 32u));
            putWord(t0, dHigh);
            putWord(t1, dLow);
            putWord(t2, nHigh);
            putWord(t3, nLow);
            put(t4, dHigh & 0xffffu);
        }
    }

    const uint64_t result = static_cast<uint64_t>(upper) << 32u | lower;
    put(v0, result);
    put(v1, UINT32_MAX);
    putWord(a2, lower);
    putWord(t5, upper);
    put(t6, lower);
    if (ctx)
    {
        ctx->branch_pc = entry + 0x574u;
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si32(ctx->r[ra]));
        ctx->in_delay_slot = false;
    }
    return result;
}

// orig zettai 0x27ccc8, mugen-1 0x2988c8, mugen-2 0x27e788, eigou-1 0x2a5648, eigou-2 0x299948; cluster C06056
// Unsigned remainder with the compiler runtime's normalized division and guest result slot.
uint64_t Libgcc_umoddi3(uint64_t n, uint64_t d)
{
    constexpr uint32_t entry = kAddr_Libgcc_umoddi3;
    constexpr uint32_t tables[]{0x4e6118u, 0x503ce8u, 0x4e7db8u, 0x512558u, 0x505178u};
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u;
    constexpr unsigned t0 = 8u, t1 = 9u, t2 = 10u, t3 = 11u, t4 = 12u, t5 = 13u, t6 = 14u, t7 = 15u;
    constexpr unsigned t8 = 24u, sp = 29u, ra = 31u;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc != entry)
        ctx = nullptr;
    if (!ctx && d)
        return n % d;

    const auto put = [&](unsigned reg, uint64_t value) {
        if (ctx)
            ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
    };
    const auto putWord = [&](unsigned reg, uint32_t value) { put(reg, signedWord(value)); };
    const uint32_t frame = ctx ? static_cast<uint32_t>(_mm_cvtsi128_si32(ctx->r[sp])) - 16u : 16u;
    uint32_t nLow = static_cast<uint32_t>(n);
    uint32_t nHigh = static_cast<uint32_t>(n >> 32u);
    uint32_t dLow = static_cast<uint32_t>(d);
    uint32_t dHigh = static_cast<uint32_t>(d >> 32u);
    putWord(sp, frame);
    putWord(t8, frame);
    putWord(t1, dHigh);
    putWord(t2, nHigh);
    putWord(a3, dLow);
    putWord(t5, nLow);

    const auto normalize = [&](uint32_t divisor) {
        const unsigned byteShift = divisor >= 0x10000u ? (divisor >= 0x1000000u ? 24u : 16u) :
                                                         (divisor >= 0x100u ? 8u : 0u);
        const uint32_t index = divisor >> byteShift;
        const unsigned bits = ctx ? ::ga2::load<uint8_t>(tables[GA2_DISC] + index) : std::bit_width(index);
        const unsigned shift = 32u - byteShift - bits;
        put(a0, byteShift);
        put(a1, 32u);
        put(v1, index);
        put(t4, shift);
        return shift;
    };

    uint64_t remainder{};
    bool writeResult = true;
    if (!dHigh)
    {
        const bool twoWords = nHigh >= dLow;
        if (!dLow)
        {
            if (ctx)
            {
                put(v0, 1u);
                ctx->branch_pc = entry + 0xb4u;
                ctx->pc = entry + 0xb8u;
                ctx->in_delay_slot = true;
                ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
                ctx->in_delay_slot = false;
                ctx->lo = UINT64_MAX;
                ctx->hi = 1u;
            }
            dLow = UINT32_MAX;
        }
        const unsigned shift = normalize(dLow);
        if (twoWords)
            put(t7, 32u - shift);
        if (shift)
        {
            const uint32_t top = nHigh >> (32u - shift);
            nHigh = (nHigh << shift) | (nLow >> (32u - shift));
            nLow <<= shift;
            dLow <<= shift;
            if (twoWords)
            {
                const auto first = reduceDigit(ctx, top, nHigh >> 16u, dLow);
                nHigh = reduceDigit(ctx, first.residual, nHigh & 0xffffu, dLow).residual;
                put(t7, dLow & 0xffffu);
            }
        }
        else if (twoWords)
            nHigh -= dLow;
        if (twoWords)
            put(t6, dLow & 0xffffu);

        const auto first = reduceDigit(ctx, nHigh, nLow >> 16u, dLow);
        const auto last = reduceDigit(ctx, first.residual, nLow & 0xffffu, dLow);
        const uint32_t finalSpan = last.residual + last.product;
        putWord(a0, finalSpan);
        putWord(a1, first.residual);
        put(a2, dLow >> 16u);
        putWord(a3, dLow);
        putWord(t0, last.product);
        put(t1, dLow & 0xffffu);
        putWord(t2, nHigh);
        putWord(t5, last.residual);
        remainder = last.residual >> shift;
        if (frame)
            put(v1, UINT32_MAX);
        else
        {
            const uint32_t shifted = (first.residual % (dLow >> 16u)) << 16u;
            const uint32_t joined = shifted | (nLow & 0xffffu);
            const uint32_t corrected = joined + dLow;
            putWord(v1, joined < last.product && corrected >= dLow ? corrected + dLow : shifted);
            writeResult = false;
        }
    }
    else if (nHigh < dHigh)
    {
        remainder = n;
        put(v1, UINT32_MAX);
    }
    else
    {
        const unsigned shift = normalize(dHigh);
        put(t7, 32u - shift);
        if (!shift)
        {
            if (nHigh != dHigh || nLow >= dLow)
            {
                const uint32_t updated = nLow - dLow;
                const uint32_t borrow = nLow < updated;
                putWord(a0, nHigh - dHigh);
                put(v1, borrow);
                nHigh -= dHigh + borrow;
                nLow = updated;
                putWord(t2, nHigh);
                putWord(t5, nLow);
            }
            remainder = static_cast<uint64_t>(nHigh) << 32u | nLow;
            if (frame)
                put(v1, UINT32_MAX);
            else
                writeResult = false;
        }
        else
        {
            const uint32_t top = nHigh >> (32u - shift);
            nHigh = (nHigh << shift) | (nLow >> (32u - shift));
            nLow <<= shift;
            dHigh = (dHigh << shift) | (dLow >> (32u - shift));
            dLow <<= shift;
            const auto first = reduceDigit(ctx, top, nHigh >> 16u, dHigh);
            const auto last = reduceDigit(ctx, first.residual, nHigh & 0xffffu, dHigh);
            const uint32_t trial = (first.quotient << 16u) | last.quotient;
            const uint64_t product = static_cast<uint64_t>(trial) * dLow;
            if (ctx)
            {
                ctx->hi = signedWord(static_cast<uint32_t>(product >> 32u));
                ctx->lo = signedWord(static_cast<uint32_t>(product));
            }

            const uint64_t residual = static_cast<uint64_t>(last.residual) << 32u | nLow;
            const bool correction = product > residual;
            const uint32_t productLo = static_cast<uint32_t>(product);
            const uint64_t corrected = correction ? product - (static_cast<uint64_t>(dHigh) << 32u | dLow) : product;
            const uint32_t correctedLo = static_cast<uint32_t>(corrected);
            const uint32_t correctedHi = static_cast<uint32_t>(corrected >> 32u);
            const uint32_t residualLo = nLow - correctedLo;
            putWord(a2, correctedHi);
            putWord(a3, dLow);
            putWord(t0, correctedLo);
            putWord(t1, dHigh);
            putWord(t5, nLow);
            putWord(t6, first.quotient);
            if (frame)
            {
                const uint32_t difference = last.residual - correctedHi;
                putWord(a1, difference);
                putWord(t2, difference - (nLow < residualLo));
                remainder = (residual - corrected) >> shift;
                put(a0, UINT32_MAX);
                put(v1, remainder & 0xffffffff00000000ull);
            }
            else
            {
                putWord(a0, residualLo);
                putWord(a1, last.residual);
                putWord(t2, last.residual);
                put(v1, correction ? productLo < correctedLo : last.residual < (product >> 32u));
                writeResult = false;
            }
        }
    }

    if (ctx)
    {
        if (writeResult)
        {
            put(t3, remainder);
            ::ga2::store<uint64_t>(frame, remainder);
        }
        remainder = ::ga2::load<uint64_t>(frame);
        put(v0, remainder);
        putWord(sp, frame + 16u);
        ctx->branch_pc = entry + 0x560u;
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si32(ctx->r[ra]));
        ctx->in_delay_slot = false;
    }
    return remainder;
}

GA2_END_DISC_NS
