#include "ga2gen.h"

#include <cassert>

GA2_BEGIN_DISC_NS

// Guest-register path for C06056 with a nonzero divisor. It preserves the
// stock quotient-digit corrections and their effects on GPRs, HI and LO.
void Libgcc_UmodGuestEffects_C06056()
{
    constexpr uint32_t entry = kAddr_Libgcc_umoddi3;
    constexpr uint32_t tables[]{0x4e6118u, 0x503ce8u, 0x4e7db8u, 0x512558u, 0x505178u};
    constexpr uint32_t table = tables[GA2_DISC];
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u;
    constexpr unsigned t0 = 8u, t1 = 9u, t2 = 10u, t3 = 11u, t4 = 12u, t5 = 13u, t6 = 14u, t7 = 15u;
    constexpr unsigned t8 = 24u, sp = 29u, ra = 31u;
    constexpr uint64_t lowWordMask = 0xffffffffu;
    auto &ctx = *::ga2::g_env.ctx;
    const auto signedWord = [](uint32_t value) {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    };
    const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg])); };
    const auto word = [&](unsigned reg) { return static_cast<uint32_t>(low(reg)); };
    const auto put = [&](unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx.r[reg], value); };
    const auto putWord = [&](unsigned reg, uint32_t value) { put(reg, signedWord(value)); };
    const auto sll = [&](unsigned src, unsigned shift) { return word(src) << (word(shift) & 31u); };
    const auto srl = [&](unsigned src, unsigned shift) { return word(src) >> (word(shift) & 31u); };
    const auto divu = [&](unsigned n, unsigned d) {
        const uint32_t divisor = word(d);
        assert(divisor != 0u);
        ctx.lo = signedWord(word(n) / divisor);
        ctx.hi = signedWord(word(n) % divisor);
    };
    const auto setProduct = [&](uint64_t product) {
        ctx.lo = signedWord(static_cast<uint32_t>(product));
        ctx.hi = signedWord(static_cast<uint32_t>(product >> 32));
    };
    const auto multiplyDigit = [&](unsigned quotient, unsigned digit) {
        const auto product = static_cast<int64_t>(static_cast<int32_t>(word(quotient))) *
                             static_cast<int64_t>(static_cast<int32_t>(word(digit)));
        setProduct(static_cast<uint64_t>(product));
        put(t0, ctx.lo);
    };
    const auto normalize = [&](unsigned divisorWord) {
        const uint32_t divisor = word(divisorWord);
        const uint32_t byteShift = divisor < 0x100u ? 0u : divisor < 0x10000u ? 8u : divisor < 0x1000000u ? 16u : 24u;
        put(a0, byteShift);
        put(v1, divisor >> byteShift);
        put(a1, 0x20u);
        put(v0, ::ga2::load<uint8_t>(table + word(v1)) + byteShift);
        putWord(t4, word(a1) - word(v0));
    };
    // Correct a trial remainder after the quotient digit multiplication.
    // The low-word paths leave the trial digit unused. The wide path
    // retains and corrects it for the final multiply by the divisor low word.
    const auto correct = [&](unsigned trial, unsigned normalizedDivisor, unsigned digit, bool compareOnWrap = false) {
        put(v0, low(trial) < low(t0));
        if (!low(v0))
            return;
        putWord(trial, word(trial) + word(normalizedDivisor));
        const bool wrapped = low(trial) < low(normalizedDivisor);
        put(v0, wrapped);
        if (digit != 0u)
            putWord(digit, word(digit) - 1u);
        if (wrapped)
        {
            if (compareOnWrap)
                put(v0, low(trial) < low(t0));
            return;
        }
        put(v0, low(trial) < low(t0));
        if (digit != 0u)
        {
            if (low(v0))
            {
                putWord(digit, word(digit) - 1u);
                putWord(trial, word(trial) + word(normalizedDivisor));
            }
        }
        else
        {
            putWord(v1, word(trial) + word(normalizedDivisor));
            if (low(v0))
                put(trial, low(v1));
        }
    };
    const auto packRemainder = [&] {
        put(v1, lowWordMask);
        put(v0, static_cast<uint64_t>(word(t2)) << 32);
        put(t3, low(v0) | word(t5));
    };

    assert(low(a1) != 0u);
    const uint32_t frame = word(sp) - 0x10u;
    putWord(sp, frame);
    putWord(t1, static_cast<uint32_t>(low(a1) >> 32));
    putWord(t2, static_cast<uint32_t>(low(a0) >> 32));
    putWord(a3, word(a1));
    putWord(t5, word(a0));
    put(t8, low(sp));

    if (!low(t1))
    {
        const bool highBelowDivisor = low(t2) < low(a3);
        normalize(a3);
        if (highBelowDivisor)
        {
            putWord(v0, word(a1) - word(t4));
            if (low(t4))
            {
                putWord(v1, sll(t2, t4));
                putWord(v0, srl(t5, v0));
                putWord(t5, sll(t5, t4));
                put(t2, low(v1) | low(v0));
                putWord(a3, sll(a3, t4));
            }
            putWord(a2, word(a3) >> 16);
            put(t1, word(a3) & 0xffffu);
        }
        else
        {
            putWord(t7, word(a1) - word(t4));
            if (!low(t4))
            {
                putWord(t2, word(t2) - word(a3));
                putWord(a1, word(a3) >> 16);
                put(t6, word(a3) & 0xffffu);
            }
            else
            {
                putWord(v1, sll(t2, t4));
                putWord(v0, srl(t5, t7));
                putWord(t5, sll(t5, t4));
                putWord(a0, srl(t2, t7));
                put(t2, low(v1) | low(v0));
                putWord(a3, sll(a3, t4));
                putWord(a1, word(a3) >> 16);

                divu(a0, a1);
                putWord(a0, word(t2) >> 16);
                put(t6, word(a3) & 0xffffu);
                put(t1, low(a1));
                put(v0, ctx.lo);
                put(v1, ctx.hi);
                multiplyDigit(v0, t6);
                putWord(v1, word(v1) << 16);
                put(a2, low(v1) | low(a0));
                put(t7, low(t6));
                correct(a2, a3, 0u);
                putWord(a2, word(a2) - word(t0));

                put(a0, word(t2) & 0xffffu);
                divu(a2, t1);
                put(v0, ctx.lo);
                put(v1, ctx.hi);
                multiplyDigit(v0, t7);
                putWord(v1, word(v1) << 16);
                put(a0, low(v1) | low(a0));
                correct(a0, a3, 0u);
                putWord(t2, word(a0) - word(t0));
            }
            put(a2, low(a1));
            put(t1, low(t6));
        }

        divu(t2, a2);
        putWord(a0, word(t5) >> 16);
        put(v0, ctx.lo);
        put(v1, ctx.hi);
        multiplyDigit(v0, t1);
        putWord(v1, word(v1) << 16);
        put(a1, low(v1) | low(a0));
        correct(a1, a3, 0u);
        putWord(a1, word(a1) - word(t0));

        put(a0, word(t5) & 0xffffu);
        divu(a1, a2);
        put(v0, ctx.lo);
        put(v1, ctx.hi);
        multiplyDigit(v0, t1);
        putWord(v1, word(v1) << 16);
        put(a0, low(v1) | low(a0));
        correct(a0, a3, 0u, true);
        putWord(t5, word(a0) - word(t0));
        put(v1, lowWordMask);
        put(t3, srl(t5, t4));
    }
    else if (low(t2) < low(t1))
        packRemainder();
    else
    {
        normalize(t1);
        putWord(t7, word(a1) - word(t4));
        if (!low(t4))
        {
            const bool subtract = low(t1) < low(t2) || low(a3) <= low(t5);
            putWord(v0, word(t5) - word(a3));
            if (subtract)
            {
                putWord(a0, word(t2) - word(t1));
                put(v1, low(t5) < low(v0));
                put(t5, low(v0));
                putWord(t2, word(a0) - word(v1));
            }
            packRemainder();
        }
        else
        {
            putWord(a1, sll(t2, t4));
            putWord(a0, sll(t1, t4));
            putWord(v0, srl(a3, t7));
            putWord(v1, srl(t5, t7));
            putWord(t5, sll(t5, t4));
            put(t1, low(a0) | low(v0));
            putWord(a0, srl(t2, t7));
            putWord(a3, sll(a3, t4));
            put(t2, low(a1) | low(v1));
            putWord(a2, word(t1) >> 16);

            divu(a0, a2);
            putWord(a0, word(t2) >> 16);
            put(a1, word(t1) & 0xffffu);
            put(v0, ctx.lo);
            put(v1, ctx.hi);
            put(t6, low(v0));
            putWord(v1, word(v1) << 16);
            multiplyDigit(t6, a1);
            put(v1, low(v1) | low(a0));
            correct(v1, t1, t6);
            putWord(v1, word(v1) - word(t0));

            divu(v1, a2);
            put(a0, word(t2) & 0xffffu);
            put(v0, ctx.lo);
            put(v1, ctx.hi);
            put(a2, low(v0));
            putWord(v1, word(v1) << 16);
            multiplyDigit(a2, a1);
            put(a1, low(v1) | low(a0));
            correct(a1, t1, a2);
            putWord(a1, word(a1) - word(t0));

            putWord(v0, word(t6) << 16);
            put(v0, low(v0) | low(a2));
            put(t2, low(a1));
            setProduct(static_cast<uint64_t>(word(v0)) * word(a3));
            put(a2, ctx.hi);
            put(t0, ctx.lo);
            put(v1, low(t2) < low(a2));
            const bool productTooLarge = low(v1) || (low(a2) == low(t2) && low(t5) < low(t0));
            if (productTooLarge)
            {
                putWord(v0, word(t0) - word(a3));
                putWord(a0, word(a2) - word(t1));
                put(v1, low(t0) < low(v0));
                put(t0, low(v0));
                putWord(a2, word(a0) - word(v1));
            }

            putWord(a0, word(t5) - word(t0));
            putWord(a1, word(a1) - word(a2));
            put(v1, low(t5) < low(a0));
            putWord(t2, word(a1) - word(v1));
            putWord(v0, sll(t2, t7));
            putWord(a0, srl(a0, t4));
            put(v0, low(v0) | low(a0));
            put(a0, lowWordMask);
            put(v1, static_cast<uint64_t>(srl(t2, t4)) << 32);
            put(t3, low(v1) | word(v0));
        }
    }

    ::ga2::store<uint64_t>(frame, low(t3));
    put(v0, ::ga2::load<uint64_t>(frame));
    putWord(sp, frame + 0x10u);
    ctx.pc = word(ra);
    ctx.branch_pc = entry + 0x560u;
    ctx.in_delay_slot = false;
}

namespace
{
    constexpr unsigned v0 = 2, v1 = 3, a0 = 4, a1 = 5, a2 = 6, a3 = 7;
    constexpr unsigned t0 = 8, t1 = 9, t2 = 10, t3 = 11, t4 = 12, t5 = 13, t6 = 14, ra = 31;

    struct WordDivision
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        uint64_t get(unsigned reg) const { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); }
        uint32_t word(unsigned reg) const { return static_cast<uint32_t>(get(reg)); }
        void set(unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); }
        void setWord(unsigned reg, uint32_t value) { set(reg, static_cast<int64_t>(static_cast<int32_t>(value))); }
    };

    struct PrintfQuotientDigit
    {
        uint32_t digit, remainder;
    };

    PrintfQuotientDigit dividePrintfHalf(WordDivision &regs, uint32_t dividend, uint32_t nextHalf, uint32_t divisor)
    {
        const uint32_t high = divisor >> 16u, low = divisor & 0xffffu;
        uint32_t digit = dividend / high;
        uint32_t remainder = (dividend % high << 16u) | nextHalf;
        const uint64_t product = static_cast<uint64_t>(digit) * low;
        regs.setWord(a1, product);
        regs.ctx->lo = regs.get(a1);
        regs.setWord(v0, product >> 32u);
        regs.ctx->hi = regs.get(v0);
        if (remainder < static_cast<uint32_t>(product))
        {
            remainder += divisor;
            --digit;
            if (remainder >= divisor && remainder < static_cast<uint32_t>(product))
            {
                remainder += divisor;
                --digit;
            }
        }
        return {digit, remainder - static_cast<uint32_t>(product)};
    }

    // C06055's 64-by-32 path for the formatter's nonzero word divisor.
    // The quotient-digit multiplies supply the original live HI and LO.
    void dividePrintfWord()
    {
        WordDivision regs;
        const uint32_t divisor = regs.word(a1);
        const uint32_t top = regs.get(a0) >> 32u, bottom = regs.word(a0);
        constexpr uint32_t tables[]{0x4e6018u, 0x503be8u, 0x4e7cb8u, 0x512458u, 0x505078u};
        constexpr uint32_t normalizationTable = tables[GA2_DISC];
        const uint32_t byteShift = divisor < 0x100u ? 0u : divisor < 0x10000u ? 8u : divisor < 0x1000000u ? 16u : 24u;
        const uint32_t shift = 32u - byteShift - ::ga2::load<uint8_t>(normalizationTable + (divisor >> byteShift));
        const uint32_t normalized = divisor << shift;
        uint32_t upper = shift ? (top << shift) | (bottom >> (32u - shift)) : top;
        const uint32_t lower = bottom << shift;

        uint32_t upperQuotient = 0u;
        if (top >= divisor)
        {
            if (shift)
            {
                const auto first = dividePrintfHalf(regs, top >> (32u - shift), upper >> 16u, normalized);
                const auto second = dividePrintfHalf(regs, first.remainder, upper & 0xffffu, normalized);
                upperQuotient = (first.digit << 16u) | second.digit;
                upper = second.remainder;
            }
            else
            {
                upperQuotient = 1u;
                upper -= divisor;
            }
            regs.set(t4, normalized & 0xffffu);
        }

        const auto first = dividePrintfHalf(regs, upper, lower >> 16u, normalized);
        const auto second = dividePrintfHalf(regs, first.remainder, lower & 0xffffu, normalized);
        const uint32_t lowerQuotient = (first.digit << 16u) | second.digit;
        regs.setWord(a2, lowerQuotient);
        regs.setWord(a3, first.digit);
        regs.set(a0, lower & 0xffffu);
        regs.set(t0, normalized & 0xffffu);
        regs.setWord(t1, normalized);
        regs.setWord(t2, upper);
        regs.setWord(t3, lower);
        regs.setWord(t5, upperQuotient);
        regs.set(t6, lowerQuotient);
        regs.set(v1, 0xffffffffu);
        regs.set(v0, (static_cast<uint64_t>(upperQuotient) << 32u) | lowerQuotient);
        regs.ctx->branch_pc = kAddr_Libgcc_udivdi3 + 0x574u;
        regs.ctx->pc = regs.word(ra);
        regs.ctx->in_delay_slot = false;
    }
}

void Libgcc_UdivWordGuestEffects_C06055()
{
    dividePrintfWord();
}

GA2_END_DISC_NS
