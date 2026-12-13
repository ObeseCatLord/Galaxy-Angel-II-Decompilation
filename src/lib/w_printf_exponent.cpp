#include "ga2gen.h"

#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u;
    constexpr unsigned t0 = 8u, t1 = 9u, sp = 29u, ra = 31u;

    uint64_t getReg(R5900Context *ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg]));
    }

    void setReg(R5900Context *ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx->r[reg], value);
    }

    uint32_t regWord(R5900Context *ctx, unsigned reg)
    {
        return static_cast<uint32_t>(getReg(ctx, reg));
    }

    void setWord(R5900Context *ctx, unsigned reg, uint32_t value)
    {
        setReg(ctx, reg, static_cast<int64_t>(static_cast<int32_t>(value)));
    }
}

// orig zettai 0x26c170, mugen-1 0x287d78, mugen-2 0x26dc20, eigou-1 0x294af8, eigou-2 0x288de8; cluster C05688
// Writes the exponent marker, sign, and at least two decimal digits. The two
// divide/copy loops yield at the stock backward branch checkpoints.
int32_t Libc_PrintfExponent_C05688(gptr<char> destination, int32_t exponent, int32_t marker)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx)
    {
        const uint32_t out = destination.addr;
        ::ga2::store<uint8_t>(out, static_cast<uint8_t>(marker));
        ::ga2::store<uint8_t>(out + 1u, exponent < 0 ? '-' : '+');
        const uint32_t magnitude = exponent < 0 ? 0u - static_cast<uint32_t>(exponent) : static_cast<uint32_t>(exponent);
        char digits[16]{};
        unsigned count = 0;
        uint32_t value = magnitude;
        do { digits[count++] = static_cast<char>('0' + value % 10u); value /= 10u; } while (value);
        if (count == 1u) digits[count++] = '0';
        for (unsigned i = 0; i < count; ++i)
            ::ga2::store<uint8_t>(out + 2u + i, static_cast<uint8_t>(digits[count - i - 1u]));
        return static_cast<int32_t>(2u + count);
    }

    const uint32_t entry = kAddr_Libc_PrintfExponent_C05688;
    const uint32_t stack = regWord(ctx, sp);
    const auto delay = [&](uint32_t offset) { ctx->branch_pc = entry + offset; };
    const auto checkpoint = [&](uint32_t branch, uint32_t target) {
        delay(branch);
        ctx->pc = entry + target;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(32u);
        ctx = ::ga2::g_env.ctx;
    };

    ::ga2::store<uint8_t>(regWord(ctx, a0), static_cast<uint8_t>(regWord(ctx, a2)));
    setWord(ctx, a2, regWord(ctx, a0) + 1u);
    setWord(ctx, sp, stack - 0x140u); // BGEZ delay slot
    delay(0x08u);
    if (static_cast<int64_t>(getReg(ctx, a1)) < 0)
    {
        setReg(ctx, v0, '-');
        setWord(ctx, a1, 0u - regWord(ctx, a1));
        delay(0x14u);
    }
    else
        setReg(ctx, v0, '+');
    ::ga2::store<uint8_t>(regWord(ctx, a2), static_cast<uint8_t>(regWord(ctx, v0)));
    setWord(ctx, a2, regWord(ctx, a0) + 2u);
    setWord(ctx, a3, regWord(ctx, sp) + 0x134u);
    setReg(ctx, v0, static_cast<int64_t>(regWord(ctx, a1)) < 10);
    setReg(ctx, t1, getReg(ctx, a3)); // branch delay slot
    delay(0x34u);
    if (regWord(ctx, v0))
    {
        setReg(ctx, v0, '0');
        setWord(ctx, v1, regWord(ctx, a1) + '0');
        ::ga2::store<uint8_t>(regWord(ctx, a2), '0');
        setWord(ctx, a2, regWord(ctx, a2) + 1u);
        ::ga2::store<uint8_t>(regWord(ctx, a2), static_cast<uint8_t>(regWord(ctx, v1)));
        setWord(ctx, a2, regWord(ctx, a2) + 1u);
    }
    else
    {
        setReg(ctx, t0, 10u);
        const auto divideByTen = [&] {
            const auto magnitude = static_cast<int32_t>(regWord(ctx, a1));
            ctx->hi = static_cast<int64_t>(magnitude % 10);
            ctx->lo = static_cast<int64_t>(magnitude / 10);
        };
        divideByTen();
        for (;;)
        {
            setWord(ctx, a3, regWord(ctx, a3) - 1u);
            setReg(ctx, v1, ctx->lo);
            setReg(ctx, v0, ctx->hi);
            setReg(ctx, a1, getReg(ctx, v1));
            setWord(ctx, v0, regWord(ctx, v0) + '0');
            setReg(ctx, v1, static_cast<int64_t>(getReg(ctx, a1)) < 10);
            ::ga2::store<uint8_t>(regWord(ctx, a3), static_cast<uint8_t>(regWord(ctx, v0)));
            if (regWord(ctx, v1))
                break;
            divideByTen();
            checkpoint(0x6cu, 0x48u);
        }
        setWord(ctx, a3, regWord(ctx, a3) - 1u);
        setWord(ctx, v0, regWord(ctx, a1) + '0');
        setReg(ctx, v1, getReg(ctx, a3) < getReg(ctx, t1));
        ::ga2::store<uint8_t>(regWord(ctx, a3), static_cast<uint8_t>(regWord(ctx, v0)));
        delay(0x80u);
        if (regWord(ctx, v1))
        {
            setReg(ctx, a1, getReg(ctx, t1));
            for (;;)
            {
                setReg(ctx, v0, ::ga2::load<uint8_t>(regWord(ctx, a3)));
                setWord(ctx, a3, regWord(ctx, a3) + 1u);
                setReg(ctx, v1, getReg(ctx, a3) < getReg(ctx, a1));
                ::ga2::store<uint8_t>(regWord(ctx, a2), static_cast<uint8_t>(regWord(ctx, v0)));
                setWord(ctx, a2, regWord(ctx, a2) + 1u);
                delay(0xa4u);
                if (!regWord(ctx, v1))
                    break;
                checkpoint(0xa4u, 0x90u);
            }
        }
    }

    setWord(ctx, v0, regWord(ctx, a2) - regWord(ctx, a0));
    setWord(ctx, sp, stack);
    delay(0xd4u);
    ctx->pc = regWord(ctx, ra);
    ctx->in_delay_slot = false;
    return static_cast<int32_t>(regWord(ctx, v0));
}

GA2_END_DISC_NS
