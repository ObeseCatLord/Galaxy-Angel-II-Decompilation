#include "ga2gen.h"

GA2_BEGIN_DISC_NS

namespace
{
    constexpr unsigned v0 = 2, v1 = 3, a0 = 4, a1 = 5, a2 = 6, a3 = 7;
    constexpr unsigned t0 = 8, t1 = 9, t2 = 10, t3 = 11, t4 = 12, t5 = 13;
    constexpr unsigned t6 = 14, t7 = 15, t8 = 24, t9 = 25, s0 = 16, sp = 29, ra = 31;

    struct DecimalDivision
    {
        R5900Context &ctx = *::ga2::g_env.ctx;
        uint64_t get(unsigned reg) const { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg])); }
        void set(unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx.r[reg], value); }
        void setWord(unsigned reg, uint32_t value) { set(reg, static_cast<int64_t>(static_cast<int32_t>(value))); }
        void finish(uint32_t branch)
        {
            ctx.pc = static_cast<uint32_t>(get(ra));
            ctx.branch_pc = branch;
            ctx.in_delay_slot = false;
            // The final trial-digit multiplication is by the low half of the normalized divisor.
            ctx.hi = ctx.lo = 0u;
        }
    };

    struct DecimalDigits
    {
        uint32_t quotient, firstDigit, firstResidual, residual;
    };

    // With a divisor of ten, normalization leaves a zero low half. Both trial
    // digit corrections compare with zero and retain the original digit.
    constexpr uint32_t divisor = 0xa0000000u;
    constexpr uint32_t halfDivisor = divisor >> 16u;
    constexpr unsigned shift = 28u;

    DecimalDigits divideDecimalWord(uint32_t upper, uint32_t lower)
    {
        const uint32_t highDigit = upper / halfDivisor;
        const uint32_t firstResidual = ((upper % halfDivisor) << 16u) | (lower >> 16u);
        const uint32_t lowDigit = firstResidual / halfDivisor;
        return {(highDigit << 16u) | lowDigit, highDigit, firstResidual,
                ((firstResidual % halfDivisor) << 16u) | (lower & 0xffffu)};
    }

    struct DecimalMagnitude
    {
        uint32_t upper, lower, highQuotient;
        bool negative, wide;
    };

    DecimalMagnitude normalizeDecimal(uint64_t input)
    {
        const bool negative = (input >> 63u) != 0u;
        const uint64_t magnitude = negative ? 0u - input : input;
        const uint32_t high = static_cast<uint32_t>(magnitude >> 32u);
        const uint32_t low = static_cast<uint32_t>(magnitude);
        uint32_t upper = (high << shift) | (low >> (32u - shift));
        const bool wide = high >= 10u;
        uint32_t highQuotient = 0u;
        if (wide)
        {
            const auto digits = divideDecimalWord(high >> (32u - shift), upper);
            highQuotient = digits.quotient;
            upper = digits.residual;
        }
        return {upper, low << shift, highQuotient, negative, wide};
    }
}

// C06053's divisor-ten path, used by signed diagnostic conversion.
void Libgcc_DiagnosticSignedQuotient10(uint32_t entry)
{
    DecimalDivision regs;
    const auto n = normalizeDecimal(regs.get(a0));
    const auto digits = divideDecimalWord(n.upper, n.lower);
    uint64_t quotient = (static_cast<uint64_t>(n.highQuotient) << 32u) | digits.quotient;
    regs.set(a0, 0xffffffff00000000ull);
    if (n.negative)
    {
        quotient = 0u - quotient;
        regs.set(a0, quotient & 0xffffffff00000000ull);
        regs.set(t6, static_cast<uint32_t>(quotient));
    }
    regs.set(v0, quotient);
    regs.set(v1, quotient);
    regs.set(a1, 0xffffffffu);
    regs.setWord(a2, digits.quotient);
    regs.setWord(a3, digits.firstDigit);
    regs.set(t0, 0u);
    regs.setWord(t1, divisor);
    regs.setWord(t2, n.upper);
    regs.setWord(t3, n.lower);
    if (n.wide)
        regs.set(t4, 0u);
    regs.setWord(t5, n.highQuotient);
    regs.set(t7, digits.quotient);
    regs.set(t8, n.negative ? UINT64_MAX : 0u);
    regs.finish(entry + 0x68cu);
}

// C06054's divisor-ten path, used by signed diagnostic conversion.
void Libgcc_DiagnosticSignedRemainder10(uint32_t entry)
{
    DecimalDivision regs;
    const auto n = normalizeDecimal(regs.get(a0));
    const auto digits = divideDecimalWord(n.upper, n.lower);
    const uint32_t frame = static_cast<uint32_t>(regs.get(sp)) - 0x20u;
    ::ga2::store<uint64_t>(frame + 0x10u, regs.get(s0));
    const uint32_t remainder = digits.residual >> shift;
    const uint64_t result = n.negative ? 0ull - remainder : remainder;
    ::ga2::store<uint64_t>(frame, result);
    regs.set(v0, result);
    regs.set(v1, n.negative ? result & 0xffffffff00000000ull : result);
    regs.setWord(a0, n.negative ? remainder != 0u : digits.residual);
    regs.setWord(a1, digits.firstResidual);
    regs.set(a2, halfDivisor);
    regs.setWord(a3, divisor);
    regs.set(t0, 0u);
    regs.set(t1, 0u);
    regs.setWord(t2, n.upper);
    regs.set(t3, remainder);
    regs.set(t4, shift);
    regs.setWord(t5, digits.residual);
    if (n.wide)
    {
        regs.set(t6, 0u);
        regs.set(t7, 0u);
    }
    if (n.negative)
        regs.set(t8, result);
    regs.setWord(t9, frame);
    regs.finish(entry + 0x688u);
}

GA2_END_DISC_NS
