#include "ga2gen.h"

#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
void Libc_BfreeGuestEffects();
void Libc_MemsetGuestEffects();
void Libc_Hi0bitsGuestEffects(uint32_t);
void Libc_Lo0bitsGuestEffects();

namespace
{
    using ::ga2::gptr;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u, t1 = 9u;
    constexpr unsigned t2 = 10u, t3 = 11u, t4 = 12u, t5 = 13u, t6 = 14u, t7 = 15u, t8 = 24u, t9 = 25u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u, s4 = 20u, s5 = 21u, s6 = 22u, sp = 29u, ra = 31u;

    uint64_t signedWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    uint64_t low(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    uint32_t word(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint32_t>(low(ctx, reg));
    }

    void put(R5900Context &ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], value);
    }

    void putWord(R5900Context &ctx, unsigned reg, uint32_t value)
    {
        put(ctx, reg, signedWord(value));
    }

    enum class MultiplyUnit { Primary, Secondary };

    template<MultiplyUnit unit = MultiplyUnit::Primary>
    void multiplyWords(R5900Context &ctx, unsigned dest, unsigned lhs, unsigned rhs)
    {
        const auto a = static_cast<int64_t>(static_cast<int32_t>(word(ctx, lhs)));
        const auto b = static_cast<int64_t>(static_cast<int32_t>(word(ctx, rhs)));
        const auto product = static_cast<uint64_t>(a * b);
        const auto lo = signedWord(static_cast<uint32_t>(product));
        const auto hi = signedWord(static_cast<uint32_t>(product >> 32u));
        if constexpr (unit == MultiplyUnit::Primary)
        {
            ctx.lo = lo;
            ctx.hi = hi;
        }
        else
        {
            ctx.lo1 = lo;
            ctx.hi1 = hi;
        }
        put(ctx, dest, lo);
    }

    R5900Context *checkpoint(R5900Context &ctx, uint32_t branch, uint32_t target)
    {
        ctx.pc = target;
        ctx.branch_pc = branch;
        ctx.in_delay_slot = false;
        ::ga2::abi::spin(32u);
        return ::ga2::g_env.ctx;
    }

    R5900Context *dispatch(R5900Context &ctx, uint32_t site, uint32_t target, bool hasDelayInstruction = true)
    {
        putWord(ctx, ra, site + 8u);
        ctx.pc = target;
        if (hasDelayInstruction)
            ctx.branch_pc = site;
        ctx.in_delay_slot = false;
        ::ga2::abi::spin(8u);
        return ::ga2::g_env.ctx;
    }

    void finish(R5900Context &ctx, uint32_t stack, uint32_t branch)
    {
        putWord(ctx, sp, stack);
        ctx.pc = word(ctx, ra);
        ctx.branch_pc = branch;
        ctx.in_delay_slot = false;
    }

    // Nested __mcmp calls also expose scratch registers and the taken checkpoint.
    R5900Context *compareBigintGuest(R5900Context *ctx)
    {
        constexpr uint32_t entry = kAddr_Libc_mcmp;
        putWord(*ctx, v0, ::ga2::load<uint32_t>(word(*ctx, a0) + 0x10u));
        putWord(*ctx, v1, ::ga2::load<uint32_t>(word(*ctx, a1) + 0x10u));
        putWord(*ctx, v0, word(*ctx, v0) - word(*ctx, v1));
        if (!word(*ctx, v0))
        {
            putWord(*ctx, v1, word(*ctx, v1) << 2u);
            putWord(*ctx, t2, word(*ctx, a0) + 0x14u);
            putWord(*ctx, v0, word(*ctx, a1) + 0x14u);
            putWord(*ctx, a3, word(*ctx, t2) + word(*ctx, v1) - 4u);
            putWord(*ctx, t1, word(*ctx, v0) + word(*ctx, v1));
            for (;;)
            {
                putWord(*ctx, t1, word(*ctx, t1) - 4u);
                putWord(*ctx, a1, ::ga2::load<uint32_t>(word(*ctx, a3)));
                putWord(*ctx, a2, 1u);
                putWord(*ctx, a0, ::ga2::load<uint32_t>(word(*ctx, t1)));
                putWord(*ctx, v0, UINT32_MAX);
                put(*ctx, t0, low(*ctx, t2) < low(*ctx, a3));
                put(*ctx, v1, low(*ctx, a1) < low(*ctx, a0));
                ctx->branch_pc = entry + 0x4cu;
                if (!word(*ctx, v1))
                    put(*ctx, v0, low(*ctx, a2));
                if (word(*ctx, a1) != word(*ctx, a0))
                    break;
                if (!word(*ctx, t0))
                {
                    put(*ctx, v0, 0u);
                    break;
                }
                putWord(*ctx, a3, word(*ctx, a3) - 4u);
                ctx = checkpoint(*ctx, entry + 0x54u, entry + 0x30u);
            }
        }
        ctx->pc = word(*ctx, ra);
        ctx->in_delay_slot = false;
        return ctx;
    }

    void zeroShortAllocation(R5900Context &ctx, uint32_t payload, uint32_t span)
    {
        uint32_t tail = payload;
        if (span >= 0x14u)
        {
            ::ga2::store<uint32_t>(payload, 0u);
            ::ga2::store<uint32_t>(payload + 4u, 0u);
            tail += 8u;
            if (span >= 0x1cu)
            {
                ::ga2::store<uint32_t>(tail, 0u);
                ::ga2::store<uint32_t>(payload + 0xcu, 0u);
                tail += 8u;
                if (span >= 0x24u)
                {
                    ::ga2::store<uint32_t>(tail, 0u);
                    ::ga2::store<uint32_t>(payload + 0x14u, 0u);
                    tail += 8u;
                }
            }
        }
        ::ga2::store<uint32_t>(tail, 0u);
        tail += 4u;
        ::ga2::store<uint32_t>(tail + 4u, 0u);
        ::ga2::store<uint32_t>(tail, 0u);
        putWord(ctx, v1, tail);
    }
}

void Libc_McmpGuestEffects()
{
    compareBigintGuest(::ga2::g_env.ctx);
}

// orig zettai 0x26f230, mugen-1 0x28ae38, mugen-2 0x270ce0, eigou-1 0x297bb8, eigou-2 0x28bea8; cluster C05728
// _calloc_r multiplies the request and clears the allocated chunk's usable bytes.
gptr<void> Libc_CallocReentrant_C05728(gptr<void>, uint32_t, uint32_t)
{
    constexpr uint32_t entry = kAddr_Libc_CallocReentrant_C05728;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x10u;
    putWord(*ctx, sp, frame);
    ::ga2::store<uint64_t>(frame, low(*ctx, s0));
    ::ga2::store<uint64_t>(frame + 8u, low(*ctx, ra));

    multiplyWords(*ctx, a1, a1, a2);
    ctx = dispatch(*ctx, entry + 0xcu, kAddr_Libc_MallocReentrant);
    Libc_MallocReentrant(gptr<void>(word(*ctx, a0)), word(*ctx, a1));
    ctx = ::ga2::g_env.ctx;
    put(*ctx, s0, low(*ctx, v0));
    putWord(*ctx, v1, 0xfffffffcu);

    const auto payload = word(*ctx, s0);
    if (low(*ctx, s0))
    {
        const auto span = (::ga2::load<uint32_t>(payload - 4u) & 0xfffffffcu) - 4u;
        putWord(*ctx, a3, span);
        put(*ctx, a1, 0u);
        put(*ctx, v0, low(*ctx, a3) < 0x25u);
        put(*ctx, a2, low(*ctx, a3));
        put(*ctx, a0, low(*ctx, s0));
        put(*ctx, t0, low(*ctx, a3) < 0x14u);
        if (low(*ctx, v0))
            zeroShortAllocation(*ctx, payload, span);
        else
        {
            // The memset JAL has a NOP in its delay slot.
            ctx->branch_pc = entry + 0x3cu;
            ctx = dispatch(*ctx, entry + 0x98u, kAddr_Libc_memset, false);
            Libc_MemsetGuestEffects();
            ctx = ::ga2::g_env.ctx;
        }
        put(*ctx, v0, low(*ctx, s0));
    }

    put(*ctx, s0, ::ga2::load<uint64_t>(frame));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 8u));
    finish(*ctx, frame + 0x10u, entry + 0xacu);
    return gptr<void>(word(*ctx, v0));
}

// orig zettai 0x26e130, mugen-1 0x289d38, mugen-2 0x26fbe0, eigou-1 0x296ab8, eigou-2 0x28ada8; cluster C05707
// _Balloc pops the requested class head or allocates a new Bigint.
gptr<void> Libc_Balloc_C05707(gptr<void>, int32_t)
{
    constexpr uint32_t entry = kAddr_Libc_Balloc_C05707;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x20u;
    putWord(*ctx, sp, frame);
    ::ga2::store<uint64_t>(frame, low(*ctx, s0));
    put(*ctx, s0, low(*ctx, a0));
    ::ga2::store<uint64_t>(frame + 8u, low(*ctx, s1));
    put(*ctx, s1, low(*ctx, a1));
    ::ga2::store<uint64_t>(frame + 0x10u, low(*ctx, ra));

    putWord(*ctx, v1, ::ga2::load<uint32_t>(word(*ctx, s0) + 0x4cu));
    putWord(*ctx, a1, 4u);
    if (!low(*ctx, v1))
    {
        putWord(*ctx, a2, 16u);
        ctx = dispatch(*ctx, entry + 0x24u, kAddr_Libc_CallocReentrant_C05728);
        Libc_CallocReentrant_C05728(gptr<void>(word(*ctx, a0)), word(*ctx, a1), word(*ctx, a2));
        ctx = ::ga2::g_env.ctx;
        put(*ctx, v1, low(*ctx, v0));
        ::ga2::store<uint32_t>(word(*ctx, s0) + 0x4cu, word(*ctx, v1));
    }

    if (low(*ctx, v1))
    {
        putWord(*ctx, v0, word(*ctx, s1) << 2u);
        putWord(*ctx, a0, word(*ctx, v0) + word(*ctx, v1));
        putWord(*ctx, v1, ::ga2::load<uint32_t>(word(*ctx, a0)));
        putWord(*ctx, v0, 1u);
        if (low(*ctx, v1))
        {
            putWord(*ctx, v0, ::ga2::load<uint32_t>(word(*ctx, v1)));
            ::ga2::store<uint32_t>(word(*ctx, a0), word(*ctx, v0));
        }
        else
        {
            put(*ctx, a0, low(*ctx, s0));
            putWord(*ctx, s0, 1u << (word(*ctx, s1) & 31u));
            putWord(*ctx, a1, 1u);
            putWord(*ctx, a2, (word(*ctx, s0) << 2u) + 0x14u);
            ctx = dispatch(*ctx, entry + 0x68u, kAddr_Libc_CallocReentrant_C05728);
            Libc_CallocReentrant_C05728(gptr<void>(word(*ctx, a0)), word(*ctx, a1), word(*ctx, a2));
            ctx = ::ga2::g_env.ctx;
            put(*ctx, v1, low(*ctx, v0));
            if (low(*ctx, v1))
            {
                ::ga2::store<uint32_t>(word(*ctx, v1) + 4u, word(*ctx, s1));
                ::ga2::store<uint32_t>(word(*ctx, v1) + 8u, word(*ctx, s0));
            }
        }
        if (low(*ctx, v1))
        {
            ::ga2::store<uint32_t>(word(*ctx, v1) + 0x10u, 0u);
            put(*ctx, v0, low(*ctx, v1));
            ::ga2::store<uint32_t>(word(*ctx, v1) + 0xcu, 0u);
        }
    }

    put(*ctx, s0, ::ga2::load<uint64_t>(frame));
    put(*ctx, s1, ::ga2::load<uint64_t>(frame + 8u));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x10u));
    finish(*ctx, frame + 0x20u, entry + 0x9cu);
    return gptr<void>(word(*ctx, v0));
}

// orig zettai 0x26e580, mugen-1 0x28a188, mugen-2 0x270030, eigou-1 0x296f08, eigou-2 0x28b1f8; cluster C05714
// _i2b constructs a one-limb Bigint from the supplied word.
gptr<void> Libc_I2b_C05714(gptr<void>, int32_t)
{
    constexpr uint32_t entry = kAddr_Libc_I2b_C05714;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x10u;
    putWord(*ctx, sp, frame);
    ::ga2::store<uint64_t>(frame, low(*ctx, s0));
    put(*ctx, s0, low(*ctx, a1));
    ::ga2::store<uint64_t>(frame + 8u, low(*ctx, ra));
    putWord(*ctx, a1, 1u);
    ctx = dispatch(*ctx, entry + 0x10u, kAddr_Libc_Balloc_C05707);
    Libc_Balloc_C05707(gptr<void>(word(*ctx, a0)), 1);
    ctx = ::ga2::g_env.ctx;

    putWord(*ctx, v1, 1u);
    put(*ctx, a0, low(*ctx, v0));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 8u));
    ::ga2::store<uint32_t>(word(*ctx, a0) + 0x14u, word(*ctx, s0));
    put(*ctx, s0, ::ga2::load<uint64_t>(frame));
    ::ga2::store<uint32_t>(word(*ctx, a0) + 0x10u, 1u);
    finish(*ctx, frame + 0x10u, entry + 0x30u);
    return gptr<void>(word(*ctx, v0));
}

// orig zettai 0x26e208, mugen-1 0x289e10, mugen-2 0x26fcb8, eigou-1 0x296b90, eigou-2 0x28ae80; cluster C05709
// _multadd multiplies a Bigint by one word, adds the carry and grows the node when necessary.
gptr<void> Libc_Multadd_C05709(gptr<void>, gptr<void>, int32_t, int32_t)
{
    constexpr uint32_t entry = kAddr_Libc_Multadd_C05709;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x30u;
    putWord(*ctx, sp, frame);
    put(*ctx, t0, low(*ctx, a2));
    ::ga2::store<uint64_t>(frame + 8u, low(*ctx, s1));
    put(*ctx, s1, low(*ctx, a1));
    ::ga2::store<uint64_t>(frame + 0x18u, low(*ctx, s3));
    put(*ctx, s3, low(*ctx, a3));
    ::ga2::store<uint64_t>(frame + 0x20u, low(*ctx, s4));
    put(*ctx, s4, low(*ctx, a0));
    ::ga2::store<uint64_t>(frame, low(*ctx, s0));
    putWord(*ctx, a3, word(*ctx, s1) + 0x14u);
    ::ga2::store<uint64_t>(frame + 0x10u, low(*ctx, s2));
    put(*ctx, t1, 0u);
    ::ga2::store<uint64_t>(frame + 0x28u, low(*ctx, ra));
    putWord(*ctx, s2, ::ga2::load<uint32_t>(word(*ctx, s1) + 0x10u));

    for (;;)
    {
        putWord(*ctx, v1, ::ga2::load<uint32_t>(word(*ctx, a3)));
        putWord(*ctx, t1, word(*ctx, t1) + 1u);
        put(*ctx, a2, static_cast<int64_t>(low(*ctx, t1)) < static_cast<int64_t>(low(*ctx, s2)));
        put(*ctx, a0, word(*ctx, v1) & 0xffffu);
        putWord(*ctx, v1, word(*ctx, v1) >> 16u);
        multiplyWords(*ctx, v0, a0, t0);
        multiplyWords(*ctx, v1, v1, t0);
        putWord(*ctx, a0, word(*ctx, v0) + word(*ctx, s3));
        putWord(*ctx, a1, word(*ctx, a0) >> 16u);
        put(*ctx, a0, word(*ctx, a0) & 0xffffu);
        putWord(*ctx, v1, word(*ctx, v1) + word(*ctx, a1));
        putWord(*ctx, v0, word(*ctx, v1) << 16u);
        putWord(*ctx, s3, word(*ctx, v1) >> 16u);
        putWord(*ctx, v0, word(*ctx, v0) + word(*ctx, a0));
        ::ga2::store<uint32_t>(word(*ctx, a3), word(*ctx, v0));
        putWord(*ctx, a3, word(*ctx, a3) + 4u);
        if (!low(*ctx, a2))
            break;

        ctx = checkpoint(*ctx, entry + 0x74u, entry + 0x38u);
    }

    if (low(*ctx, s3))
    {
        putWord(*ctx, v0, ::ga2::load<uint32_t>(word(*ctx, s1) + 8u));
        const bool hasSpace = static_cast<int64_t>(low(*ctx, s2)) < static_cast<int64_t>(low(*ctx, v0));
        putWord(*ctx, v0, word(*ctx, s2) << 2u);
        if (!hasSpace)
        {
            putWord(*ctx, a1, ::ga2::load<uint32_t>(word(*ctx, s1) + 4u) + 1u);
            put(*ctx, a0, low(*ctx, s4));
            ctx = dispatch(*ctx, entry + 0x9cu, kAddr_Libc_Balloc_C05707);
            Libc_Balloc_C05707(gptr<void>(word(*ctx, a0)), static_cast<int32_t>(word(*ctx, a1)));
            ctx = ::ga2::g_env.ctx;
            putWord(*ctx, a2, ::ga2::load<uint32_t>(word(*ctx, s1) + 0x10u));
            put(*ctx, s0, low(*ctx, v0));
            putWord(*ctx, a1, word(*ctx, s1) + 0xcu);
            putWord(*ctx, a0, word(*ctx, s0) + 0xcu);
            putWord(*ctx, a2, (word(*ctx, a2) << 2u) + 8u);
            ctx = dispatch(*ctx, entry + 0xb8u, kAddr_Libc_memcpy);
            Libc_memcpy(gptr<void>(word(*ctx, a0)), gptr<const void>(word(*ctx, a1)), word(*ctx, a2));
            ctx = ::ga2::g_env.ctx;
            put(*ctx, a0, low(*ctx, s4));
            put(*ctx, a1, low(*ctx, s1));
            put(*ctx, s1, low(*ctx, s0));
            ctx = dispatch(*ctx, entry + 0xc8u, kAddr_Libc_Bfree);
            Libc_BfreeGuestEffects();
            ctx = ::ga2::g_env.ctx;
            putWord(*ctx, v0, word(*ctx, s2) << 2u);
        }
        putWord(*ctx, s2, word(*ctx, s2) + 1u);
        putWord(*ctx, v0, word(*ctx, v0) + word(*ctx, s1));
        ::ga2::store<uint32_t>(word(*ctx, v0) + 0x14u, word(*ctx, s3));
        ::ga2::store<uint32_t>(word(*ctx, s1) + 0x10u, word(*ctx, s2));
    }

    put(*ctx, v0, low(*ctx, s1));
    for (unsigned reg = s0; reg <= s4; ++reg)
        put(*ctx, reg, ::ga2::load<uint64_t>(frame + (reg - s0) * 8u));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x28u));
    finish(*ctx, frame + 0x30u, entry + 0x100u);
    return gptr<void>(word(*ctx, v0));
}



// orig zettai 0x26e310, mugen-1 0x289f18, mugen-2 0x26fdc0, eigou-1 0x296c98, eigou-2 0x28af88; cluster C05710
// _s2b finishes a Bigint from the first nine digits and the remaining decimal text.
gptr<void> Libc_S2b_C05710(gptr<void>, gptr<const char>, int32_t, int32_t, uint32_t)
{
    constexpr uint32_t entry = kAddr_Libc_S2b_C05710;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x30u;
    putWord(*ctx, sp, frame);
    for (unsigned reg = s0; reg <= s4; ++reg)
        ::ga2::store<uint64_t>(frame + (reg - s0) * 8u, low(*ctx, reg));
    ::ga2::store<uint64_t>(frame + 0x28u, low(*ctx, ra));
    put(*ctx, s4, low(*ctx, a3));
    const auto grouped = static_cast<int32_t>(word(*ctx, s4) + 8u);
    ctx->lo = signedWord(static_cast<uint32_t>(grouped / 9));
    ctx->hi = signedWord(static_cast<uint32_t>(grouped % 9));
    putWord(*ctx, a3, 1u);
    put(*ctx, s1, low(*ctx, t0));
    put(*ctx, s2, low(*ctx, a2));
    put(*ctx, s3, low(*ctx, a0));
    put(*ctx, s0, low(*ctx, a1));
    put(*ctx, v1, ctx->lo);
    put(*ctx, v0, 1 < static_cast<int64_t>(low(*ctx, v1)));
    put(*ctx, a1, 0u);
    while (low(*ctx, v0))
    {
        putWord(*ctx, a3, word(*ctx, a3) << 1u);
        put(*ctx, v0, static_cast<int64_t>(low(*ctx, a3)) < static_cast<int64_t>(low(*ctx, v1)));
        putWord(*ctx, a1, word(*ctx, a1) + 1u);
        if (low(*ctx, v0))
            ctx = checkpoint(*ctx, entry + 0x6cu, entry + 0x58u);
    }
    put(*ctx, a0, low(*ctx, s3));
    ctx = dispatch(*ctx, entry + 0x74u, kAddr_Libc_Balloc_C05707);
    Libc_Balloc_C05707(gptr<void>(word(*ctx, a0)), static_cast<int32_t>(word(*ctx, a1)));
    ctx = ::ga2::g_env.ctx;

    put(*ctx, v1, static_cast<int64_t>(low(*ctx, s2)) < 10);
    put(*ctx, a1, low(*ctx, v0));
    putWord(*ctx, v0, 1u);
    ::ga2::store<uint32_t>(word(*ctx, a1) + 0x14u, word(*ctx, s1));
    putWord(*ctx, s1, 9u);
    ::ga2::store<uint32_t>(word(*ctx, a1) + 0x10u, 1u);
    putWord(*ctx, s0, word(*ctx, s0) + 9u);

    const auto readDigit = [&] {
        putWord(*ctx, a3, static_cast<uint32_t>(::ga2::load<int8_t>(word(*ctx, s0))));
    };
    const auto appendDigit = [&](uint32_t callSite, uint32_t countDelta) {
        putWord(*ctx, s0, word(*ctx, s0) + 1u);
        put(*ctx, a0, low(*ctx, s3));
        putWord(*ctx, a2, 10u);
        putWord(*ctx, a3, word(*ctx, a3) - 0x30u);
        putWord(*ctx, s1, word(*ctx, s1) + countDelta);
        ctx = dispatch(*ctx, entry + callSite, kAddr_Libc_Multadd_C05709);
        Libc_Multadd_C05709(gptr<void>(word(*ctx, a0)), gptr<void>(word(*ctx, a1)),
                           10, static_cast<int32_t>(word(*ctx, a3)));
        ctx = ::ga2::g_env.ctx;
        put(*ctx, a1, low(*ctx, v0));
    };
    if (!low(*ctx, v1))
    {
        readDigit();
        for (;;)
        {
            appendDigit(0xb0u, 1u);
            put(*ctx, v0, static_cast<int64_t>(low(*ctx, s1)) < static_cast<int64_t>(low(*ctx, s2)));
            if (!low(*ctx, v0))
                break;

            readDigit();
            ctx = checkpoint(*ctx, entry + 0xc0u, entry + 0xa0u);
        }
    }
    putWord(*ctx, s0, word(*ctx, s0) + 1u);
    put(*ctx, v0, static_cast<int64_t>(low(*ctx, s1)) < static_cast<int64_t>(low(*ctx, s4)));
    if (low(*ctx, v0))
    {
        putWord(*ctx, s1, word(*ctx, s4) - word(*ctx, s1));
        do
        {
            readDigit();
            appendDigit(0xfcu, UINT32_MAX);
            if (low(*ctx, s1))
                ctx = checkpoint(*ctx, entry + 0x104u, entry + 0xe8u);
        } while (low(*ctx, s1));
    }

    put(*ctx, v0, low(*ctx, a1));
    for (unsigned reg = s0; reg <= s4; ++reg)
        put(*ctx, reg, ::ga2::load<uint64_t>(frame + (reg - s0) * 8u));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x28u));
    finish(*ctx, frame + 0x30u, entry + 0x128u);
    return gptr<void>(word(*ctx, v0));
}

// orig zettai 0x26ee80, mugen-1 0x28aa88, mugen-2 0x270930, eigou-1 0x297808, eigou-2 0x28baf8; cluster C05722
// _d2b extracts an unsigned normalized significand and its binary scale and width.
gptr<void> Libc_D2b_C05722(gptr<void>, uint64_t, gptr<int32_t>, gptr<int32_t>)
{
    constexpr uint32_t entry = kAddr_Libc_D2b_C05722;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x50u;
    putWord(*ctx, sp, frame);
    for (unsigned reg = s0; reg <= s5; ++reg)
        ::ga2::store<uint64_t>(frame + 0x10u + (reg - s0) * 8u, low(*ctx, reg));
    ::ga2::store<uint64_t>(frame + 0x40u, low(*ctx, ra));
    put(*ctx, s0, low(*ctx, a1));
    putWord(*ctx, a1, 1u);
    put(*ctx, s4, low(*ctx, a2));
    put(*ctx, s5, low(*ctx, a3));
    ctx = dispatch(*ctx, entry + 0x2cu, kAddr_Libc_Balloc_C05707);
    Libc_Balloc_C05707(gptr<void>(word(*ctx, a0)), 1);
    ctx = ::ga2::g_env.ctx;

    put(*ctx, s3, low(*ctx, v0));
    const uint64_t magnitude = low(*ctx, s0) & 0x7fffffffffffffffull;
    put(*ctx, s0, magnitude);
    put(*ctx, v0, magnitude & 0x7fffffff00000000ull);
    put(*ctx, s2, magnitude >> 52u);
    put(*ctx, a0, (magnitude >> 32u) & 0xfffffu);
    put(*ctx, v1, 0xfffffu);
    ::ga2::store<uint32_t>(frame + 4u, word(*ctx, a0));
    putWord(*ctx, s1, word(*ctx, s3) + 0x14u);
    if (low(*ctx, s2))
    {
        put(*ctx, v0, word(*ctx, a0) | 0x100000u);
        ::ga2::store<uint32_t>(frame + 4u, word(*ctx, v0));
    }
    putWord(*ctx, a1, word(*ctx, s0));
    put(*ctx, a0, low(*ctx, sp));
    if (low(*ctx, a1))
    {
        ::ga2::store<uint32_t>(frame, word(*ctx, a1));
        ctx = dispatch(*ctx, entry + 0x94u, kAddr_Libc_lo0bits);
        Libc_Lo0bitsGuestEffects();
        ctx = ::ga2::g_env.ctx;

        put(*ctx, a1, low(*ctx, v0));
        putWord(*ctx, v0, ::ga2::load<uint32_t>(frame + 4u));
        if (low(*ctx, a1))
        {
            putWord(*ctx, a0, 0u - word(*ctx, a1));
            putWord(*ctx, v1, ::ga2::load<uint32_t>(frame));
            putWord(*ctx, v0, word(*ctx, v0) << (word(*ctx, a0) & 31u));
            put(*ctx, v1, low(*ctx, v1) | low(*ctx, v0));
            ::ga2::store<uint32_t>(word(*ctx, s1), word(*ctx, v1));
            putWord(*ctx, v0, ::ga2::load<uint32_t>(frame + 4u) >> (word(*ctx, a1) & 31u));
            ::ga2::store<uint32_t>(frame + 4u, word(*ctx, v0));
        }
        else
        {
            putWord(*ctx, v0, ::ga2::load<uint32_t>(frame));
            ::ga2::store<uint32_t>(word(*ctx, s1), word(*ctx, v0));
        }
        putWord(*ctx, a0, ::ga2::load<uint32_t>(frame + 4u));
        putWord(*ctx, v1, 1u);
        putWord(*ctx, v0, low(*ctx, a0) ? 2u : 1u);
        ::ga2::store<uint32_t>(word(*ctx, s1) + 4u, word(*ctx, a0));
        put(*ctx, s0, low(*ctx, v0));
        ::ga2::store<uint32_t>(word(*ctx, s3) + 0x10u, word(*ctx, v0));
    }
    else
    {
        putWord(*ctx, a0, frame + 4u);
        putWord(*ctx, s0, 1u);
        ctx = dispatch(*ctx, entry + 0xfcu, kAddr_Libc_lo0bits);
        Libc_Lo0bitsGuestEffects();
        ctx = ::ga2::g_env.ctx;
        putWord(*ctx, a0, 1u);
        putWord(*ctx, v1, ::ga2::load<uint32_t>(frame + 4u));
        putWord(*ctx, a1, word(*ctx, v0) + 0x20u);
        ::ga2::store<uint32_t>(word(*ctx, s1), word(*ctx, v1));
        ::ga2::store<uint32_t>(word(*ctx, s3) + 0x10u, 1u);
    }

    putWord(*ctx, v0, word(*ctx, s2) + word(*ctx, a1));
    if (low(*ctx, s2))
    {
        putWord(*ctx, v1, 53u - word(*ctx, a1));
        putWord(*ctx, v0, word(*ctx, v0) - 0x433u);
        ::ga2::store<uint32_t>(word(*ctx, s4), word(*ctx, v0));
    }
    else
    {
        putWord(*ctx, v1, word(*ctx, a1) - 0x432u);
        putWord(*ctx, v0, word(*ctx, s0) << 2u);
        ::ga2::store<uint32_t>(word(*ctx, s4), word(*ctx, v1));
        putWord(*ctx, v0, word(*ctx, s1) + word(*ctx, v0));
        putWord(*ctx, a0, ::ga2::load<uint32_t>(word(*ctx, v0) - 4u));
        ctx = dispatch(*ctx, entry + 0x148u, kAddr_Libc_hi0bits);
        Libc_Hi0bitsGuestEffects(word(*ctx, a0));
        ctx = ::ga2::g_env.ctx;
        putWord(*ctx, v1, (word(*ctx, s0) << 5u) - word(*ctx, v0));
    }
    ::ga2::store<uint32_t>(word(*ctx, s5), word(*ctx, v1));
    put(*ctx, v0, low(*ctx, s3));
    for (unsigned reg = s0; reg <= s5; ++reg)
        put(*ctx, reg, ::ga2::load<uint64_t>(frame + 0x10u + (reg - s0) * 8u));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x40u));
    finish(*ctx, frame + 0x50u, entry + 0x17cu);
    return gptr<void>(word(*ctx, v0));
}

// orig zettai 0x26e5b8, mugen-1 0x28a1c0, mugen-2 0x270068, eigou-1 0x296f40, eigou-2 0x28b230; cluster C05715
// _multiply accumulates the two halfwords of each limb into a new Bigint.
gptr<void> Libc_BigintMultiply_C05715(gptr<void>, gptr<const void>, gptr<const void>)
{
    constexpr uint32_t entry = kAddr_Libc_BigintMultiply_C05715;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x30u;
    putWord(*ctx, sp, frame);
    for (unsigned reg = s0; reg <= s4; ++reg)
        ::ga2::store<uint64_t>(frame + (reg - s0) * 8u, low(*ctx, reg));
    ::ga2::store<uint64_t>(frame + 0x28u, low(*ctx, ra));

    put(*ctx, s0, low(*ctx, a1));
    put(*ctx, s2, low(*ctx, a2));
    putWord(*ctx, s3, ::ga2::load<uint32_t>(word(*ctx, s0) + 0x10u));
    putWord(*ctx, s1, ::ga2::load<uint32_t>(word(*ctx, s2) + 0x10u));
    put(*ctx, v0, static_cast<int64_t>(low(*ctx, s3)) < static_cast<int64_t>(low(*ctx, s1)));
    if (low(*ctx, v0))
    {
        put(*ctx, t8, low(*ctx, s0));
        put(*ctx, s0, low(*ctx, s2));
        put(*ctx, s2, low(*ctx, t8));
        put(*ctx, s3, low(*ctx, s1));
        putWord(*ctx, s1, ::ga2::load<uint32_t>(word(*ctx, s2) + 0x10u));
    }
    putWord(*ctx, a1, ::ga2::load<uint32_t>(word(*ctx, s0) + 8u));
    putWord(*ctx, s4, word(*ctx, s3) + word(*ctx, s1));
    putWord(*ctx, v0, ::ga2::load<uint32_t>(word(*ctx, s0) + 4u));
    const bool grow = static_cast<int64_t>(low(*ctx, a1)) < static_cast<int64_t>(low(*ctx, s4));
    putWord(*ctx, a1, word(*ctx, v0) + static_cast<uint32_t>(grow));
    ctx = dispatch(*ctx, entry + 0x5cu, kAddr_Libc_Balloc_C05707);
    Libc_Balloc_C05707(gptr<void>(word(*ctx, a0)), static_cast<int32_t>(word(*ctx, a1)));
    ctx = ::ga2::g_env.ctx;

    putWord(*ctx, t9, word(*ctx, s4) << 2u);
    put(*ctx, t8, low(*ctx, v0));
    putWord(*ctx, t7, word(*ctx, t8) + 0x14u);
    putWord(*ctx, t5, word(*ctx, t7) + word(*ctx, t9));
    put(*ctx, v0, low(*ctx, t7) < low(*ctx, t5));
    put(*ctx, t0, low(*ctx, t7));
    if (low(*ctx, v0))
    {
        ::ga2::store<uint32_t>(word(*ctx, t0), 0u);
        for (;;)
        {
            putWord(*ctx, t0, word(*ctx, t0) + 4u);
            put(*ctx, v0, low(*ctx, t0) < low(*ctx, t5));
            if (!low(*ctx, v0))
                break;

            ::ga2::store<uint32_t>(word(*ctx, t0), 0u);
            ctx = checkpoint(*ctx, entry + 0x9cu, entry + 0x88u);
        }
    }

    putWord(*ctx, t3, word(*ctx, s2) + 0x14u);
    putWord(*ctx, v0, word(*ctx, s1) << 2u);
    putWord(*ctx, s1, word(*ctx, t3) + word(*ctx, v0));
    putWord(*ctx, v0, word(*ctx, s3) << 2u);
    putWord(*ctx, t5, word(*ctx, s0) + 0x14u);
    put(*ctx, v1, low(*ctx, t3) < low(*ctx, s1));
    putWord(*ctx, t6, word(*ctx, t5) + word(*ctx, v0));
    put(*ctx, t4, low(*ctx, t7));
    if (low(*ctx, v1))
    {
        for (;;)
        {
            putWord(*ctx, v0, ::ga2::load<uint32_t>(word(*ctx, t3)));
            put(*ctx, t1, word(*ctx, v0) & 0xffffu);
            put(*ctx, a3, low(*ctx, t4));
            if (low(*ctx, t1))
            {
                put(*ctx, t0, low(*ctx, t5));
                put(*ctx, t2, 0u);
                for (;;)
                {
                    putWord(*ctx, v1, ::ga2::load<uint32_t>(word(*ctx, t0)));
                    putWord(*ctx, t0, word(*ctx, t0) + 4u);
                    putWord(*ctx, a1, ::ga2::load<uint32_t>(word(*ctx, a3)));
                    put(*ctx, a2, low(*ctx, t0) < low(*ctx, t6));
                    put(*ctx, v0, word(*ctx, v1) & 0xffffu);
                    putWord(*ctx, v1, word(*ctx, v1) >> 16u);
                    multiplyWords(*ctx, v0, v0, t1);
                    multiplyWords<MultiplyUnit::Secondary>(*ctx, v1, v1, t1);
                    put(*ctx, a0, word(*ctx, a1) & 0xffffu);
                    putWord(*ctx, a1, word(*ctx, a1) >> 16u);
                    putWord(*ctx, v0, word(*ctx, v0) + word(*ctx, a0) + word(*ctx, t2));
                    putWord(*ctx, v1, word(*ctx, v1) + word(*ctx, a1));
                    putWord(*ctx, t2, word(*ctx, v0) >> 16u);
                    ::ga2::store<uint16_t>(word(*ctx, a3), static_cast<uint16_t>(word(*ctx, v0)));
                    putWord(*ctx, v0, word(*ctx, v1) + word(*ctx, t2));
                    ::ga2::store<uint16_t>(word(*ctx, a3) + 2u, static_cast<uint16_t>(word(*ctx, v0)));
                    putWord(*ctx, a3, word(*ctx, a3) + 4u);
                    putWord(*ctx, t2, word(*ctx, v0) >> 16u);
                    if (!low(*ctx, a2))
                        break;
                    ctx = checkpoint(*ctx, entry + 0x128u, entry + 0xe0u);
                }
                ::ga2::store<uint32_t>(word(*ctx, a3), word(*ctx, t2));
            }

            putWord(*ctx, v0, ::ga2::load<uint32_t>(word(*ctx, t3)));
            putWord(*ctx, t1, word(*ctx, v0) >> 16u);
            put(*ctx, a3, low(*ctx, t4));
            if (low(*ctx, t1))
            {
                put(*ctx, t0, low(*ctx, t5));
                putWord(*ctx, v0, ::ga2::load<uint32_t>(word(*ctx, a3)));
                put(*ctx, t2, 0u);
                put(*ctx, a0, low(*ctx, v0));
                for (;;)
                {
                    putWord(*ctx, v1, ::ga2::load<uint32_t>(word(*ctx, t0)));
                    putWord(*ctx, t0, word(*ctx, t0) + 4u);
                    ::ga2::store<uint16_t>(word(*ctx, a3), static_cast<uint16_t>(word(*ctx, v0)));
                    putWord(*ctx, a0, word(*ctx, a0) >> 16u);
                    put(*ctx, v0, word(*ctx, v1) & 0xffffu);
                    putWord(*ctx, v1, word(*ctx, v1) >> 16u);
                    multiplyWords(*ctx, v0, v0, t1);
                    multiplyWords<MultiplyUnit::Secondary>(*ctx, v1, v1, t1);
                    put(*ctx, a1, low(*ctx, t0) < low(*ctx, t6));
                    putWord(*ctx, v0, word(*ctx, v0) + word(*ctx, a0) + word(*ctx, t2));
                    ::ga2::store<uint16_t>(word(*ctx, a3) + 2u, static_cast<uint16_t>(word(*ctx, v0)));
                    putWord(*ctx, a3, word(*ctx, a3) + 4u);
                    putWord(*ctx, a0, ::ga2::load<uint32_t>(word(*ctx, a3)));
                    putWord(*ctx, t2, word(*ctx, v0) >> 16u);
                    putWord(*ctx, v1, word(*ctx, v1) + (word(*ctx, a0) & 0xffffu));
                    putWord(*ctx, v0, word(*ctx, v1) + word(*ctx, t2));
                    putWord(*ctx, t2, word(*ctx, v0) >> 16u);
                    if (!low(*ctx, a1))
                        break;
                    ctx = checkpoint(*ctx, entry + 0x1a0u, entry + 0x158u);
                }
                ::ga2::store<uint32_t>(word(*ctx, a3), word(*ctx, v0));
            }

            putWord(*ctx, t3, word(*ctx, t3) + 4u);
            put(*ctx, v0, low(*ctx, t3) < low(*ctx, s1));
            putWord(*ctx, t4, word(*ctx, t4) + 4u);
            if (!low(*ctx, v0))
                break;
            ctx = checkpoint(*ctx, entry + 0x1b4u, entry + 0xc8u);
        }
    }

    putWord(*ctx, a3, word(*ctx, t7) + word(*ctx, t9));
    while (static_cast<int64_t>(low(*ctx, s4)) > 0)
    {
        putWord(*ctx, a3, word(*ctx, a3) - 4u);
        putWord(*ctx, v0, ::ga2::load<uint32_t>(word(*ctx, a3)));
        if (low(*ctx, v0))
            break;

        putWord(*ctx, s4, word(*ctx, s4) - 1u);
        ctx = checkpoint(*ctx, entry + 0x1dcu, entry + 0x1c0u);
    }
    ::ga2::store<uint32_t>(word(*ctx, t8) + 0x10u, word(*ctx, s4));
    put(*ctx, v0, low(*ctx, t8));
    for (unsigned reg = s0; reg <= s4; ++reg)
        put(*ctx, reg, ::ga2::load<uint64_t>(frame + (reg - s0) * 8u));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x28u));
    finish(*ctx, frame + 0x30u, entry + 0x204u);
    return gptr<void>(word(*ctx, v0));
}

// orig zettai 0x26e8c8, mugen-1 0x28a4d0, mugen-2 0x270378, eigou-1 0x297250, eigou-2 0x28b540; cluster C05717
// _lshift builds the shifted Bigint, then recycles the input node.
gptr<void> Libc_BigintLshift_C05717(gptr<void>, gptr<void>, int32_t)
{
    constexpr uint32_t entry = kAddr_Libc_BigintLshift_C05717;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x40u;
    putWord(*ctx, sp, frame);
    for (unsigned reg = s0; reg <= s5; ++reg)
        ::ga2::store<uint64_t>(frame + (reg - s0) * 8u, low(*ctx, reg));
    ::ga2::store<uint64_t>(frame + 0x30u, low(*ctx, ra));

    put(*ctx, s0, low(*ctx, a2));
    putWord(*ctx, s1, static_cast<uint32_t>(static_cast<int32_t>(word(*ctx, s0)) >> 5));
    put(*ctx, s3, low(*ctx, a1));
    put(*ctx, s5, low(*ctx, a0));
    putWord(*ctx, v1, ::ga2::load<uint32_t>(word(*ctx, s3) + 0x10u) + word(*ctx, s1));
    putWord(*ctx, a2, ::ga2::load<uint32_t>(word(*ctx, s3) + 8u));
    putWord(*ctx, s2, word(*ctx, v1) + 1u);
    put(*ctx, v0, static_cast<int64_t>(low(*ctx, a2)) < static_cast<int64_t>(low(*ctx, s2)));
    putWord(*ctx, a1, ::ga2::load<uint32_t>(word(*ctx, s3) + 4u));
    while (low(*ctx, v0))
    {
        putWord(*ctx, a2, word(*ctx, a2) << 1u);
        put(*ctx, v0, static_cast<int64_t>(low(*ctx, a2)) < static_cast<int64_t>(low(*ctx, s2)));
        putWord(*ctx, a1, word(*ctx, a1) + 1u);
        if (low(*ctx, v0))
            ctx = checkpoint(*ctx, entry + 0x64u, entry + 0x50u);
    }
    put(*ctx, a0, low(*ctx, s5));
    ctx = dispatch(*ctx, entry + 0x6cu, kAddr_Libc_Balloc_C05707);
    Libc_Balloc_C05707(gptr<void>(word(*ctx, a0)), static_cast<int32_t>(word(*ctx, a1)));
    ctx = ::ga2::g_env.ctx;
    put(*ctx, s4, low(*ctx, v0));

    putWord(*ctx, a3, word(*ctx, s4) + 0x14u);
    if (static_cast<int64_t>(low(*ctx, s1)) > 0)
    {
        put(*ctx, a2, low(*ctx, s1));
        do
        {
            putWord(*ctx, a2, word(*ctx, a2) - 1u);
            ::ga2::store<uint32_t>(word(*ctx, a3), 0u);
            putWord(*ctx, a3, word(*ctx, a3) + 4u);
            if (low(*ctx, a2))
                ctx = checkpoint(*ctx, entry + 0x9cu, entry + 0x88u);
        } while (low(*ctx, a2));
    }

    putWord(*ctx, v0, ::ga2::load<uint32_t>(word(*ctx, s3) + 0x10u));
    putWord(*ctx, a0, word(*ctx, s3) + 0x14u);
    put(*ctx, s0, word(*ctx, s0) & 31u);
    putWord(*ctx, v0, word(*ctx, v0) << 2u);
    putWord(*ctx, a2, word(*ctx, a0) + word(*ctx, v0));
    if (low(*ctx, s0))
    {
        putWord(*ctx, v0, 32u);
        put(*ctx, v1, 0u);
        putWord(*ctx, a1, 32u - word(*ctx, s0));
        for (;;)
        {
            putWord(*ctx, v0, ::ga2::load<uint32_t>(word(*ctx, a0)) << word(*ctx, s0));
            put(*ctx, v0, low(*ctx, v0) | low(*ctx, v1));
            ::ga2::store<uint32_t>(word(*ctx, a3), word(*ctx, v0));
            putWord(*ctx, a3, word(*ctx, a3) + 4u);
            putWord(*ctx, v1, ::ga2::load<uint32_t>(word(*ctx, a0)));
            putWord(*ctx, a0, word(*ctx, a0) + 4u);
            put(*ctx, v0, low(*ctx, a0) < low(*ctx, a2));
            putWord(*ctx, v1, word(*ctx, v1) >> (word(*ctx, a1) & 31u));
            if (!low(*ctx, v0))
                break;
            ctx = checkpoint(*ctx, entry + 0xe8u, entry + 0xc8u);
        }
        ::ga2::store<uint32_t>(word(*ctx, a3), word(*ctx, v1));
        if (low(*ctx, v1))
            putWord(*ctx, s2, word(*ctx, s2) + 1u);
    }
    else
    {
        for (;;)
        {
            putWord(*ctx, v0, ::ga2::load<uint32_t>(word(*ctx, a0)));
            putWord(*ctx, a0, word(*ctx, a0) + 4u);
            put(*ctx, v1, low(*ctx, a0) < low(*ctx, a2));
            ::ga2::store<uint32_t>(word(*ctx, a3), word(*ctx, v0));
            putWord(*ctx, a3, word(*ctx, a3) + 4u);
            if (!low(*ctx, v1))
                break;
            ctx = checkpoint(*ctx, entry + 0x114u, entry + 0x100u);
        }
    }

    putWord(*ctx, v0, word(*ctx, s2) - 1u);
    put(*ctx, a0, low(*ctx, s5));
    ::ga2::store<uint32_t>(word(*ctx, s4) + 0x10u, word(*ctx, v0));
    put(*ctx, a1, low(*ctx, s3));
    ctx = dispatch(*ctx, entry + 0x128u, kAddr_Libc_Bfree);
    Libc_BfreeGuestEffects();
    ctx = ::ga2::g_env.ctx;

    put(*ctx, v0, low(*ctx, s4));
    for (unsigned reg = s0; reg <= s5; ++reg)
        put(*ctx, reg, ::ga2::load<uint64_t>(frame + (reg - s0) * 8u));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x30u));
    finish(*ctx, frame + 0x40u, entry + 0x150u);
    return gptr<void>(word(*ctx, v0));
}

// orig zettai 0x26e7c8, mugen-1 0x28a3d0, mugen-2 0x270278,
//      eigou-1 0x297150, eigou-2 0x28b440; cluster C05716
// SDK _pow5mult scales a Bigint through a per-reent chain of squared powers of five.
gptr<void> Libc_BigintPow5Mult_C05716(gptr<void>, gptr<void>, int32_t)
{
    constexpr uint32_t entry = kAddr_Libc_BigintPow5Mult_C05716;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t factorTable = 0x004e567cu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t factorTable = 0x0050324cu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t factorTable = 0x004e731cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t factorTable = 0x00511abcu;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t factorTable = 0x005046dcu;
#endif

    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x30u;
    putWord(*ctx, sp, frame);
    for (unsigned reg = s0; reg <= s3; ++reg)
        ::ga2::store<uint64_t>(frame + (reg - s0) * 8u, low(*ctx, reg));
    ::ga2::store<uint64_t>(frame + 0x20u, low(*ctx, ra));

    put(*ctx, s1, low(*ctx, a2));
    put(*ctx, v0, word(*ctx, s1) & 3u);
    put(*ctx, s3, low(*ctx, a0));
    put(*ctx, s2, low(*ctx, a1));
    if (word(*ctx, v0))
    {
        putWord(*ctx, v0, word(*ctx, v0) << 2u);
        putWord(*ctx, a2, ::ga2::load<uint32_t>(factorTable + word(*ctx, v0)));
        put(*ctx, a3, 0u);
        ctx = dispatch(*ctx, entry + 0x3cu, kAddr_Libc_Multadd_C05709);
        Libc_Multadd_C05709(gptr<void>(word(*ctx, a0)), gptr<void>(word(*ctx, a1)),
                           static_cast<int32_t>(word(*ctx, a2)), 0);
        ctx = ::ga2::g_env.ctx;
        put(*ctx, s2, low(*ctx, v0));
    }

    putWord(*ctx, s1, static_cast<uint32_t>(static_cast<int32_t>(word(*ctx, s1)) >> 2));
    put(*ctx, v0, low(*ctx, s2));
    if (word(*ctx, s1))
    {
        putWord(*ctx, s0, ::ga2::load<uint32_t>(word(*ctx, s3) + 0x48u));
        put(*ctx, v0, word(*ctx, s1) & 1u);
        if (!word(*ctx, s0))
        {
            put(*ctx, a0, low(*ctx, s3));
            putWord(*ctx, a1, 625u);
            ctx = dispatch(*ctx, entry + 0x64u, kAddr_Libc_I2b_C05714);
            Libc_I2b_C05714(gptr<void>(word(*ctx, a0)), 625);
            ctx = ::ga2::g_env.ctx;
            put(*ctx, s0, low(*ctx, v0));
            ::ga2::store<uint32_t>(word(*ctx, s3) + 0x48u, word(*ctx, v0));
            ::ga2::store<uint32_t>(word(*ctx, s0), 0u);
        }

        for (;;)
        {
            put(*ctx, v0, word(*ctx, s1) & 1u);
            putWord(*ctx, s1, static_cast<uint32_t>(static_cast<int32_t>(word(*ctx, s1)) >> 1));
            if (word(*ctx, v0))
            {
                put(*ctx, a1, low(*ctx, s2));
                put(*ctx, a0, low(*ctx, s3));
                put(*ctx, a2, low(*ctx, s0));
                ctx = dispatch(*ctx, entry + 0xbcu, kAddr_Libc_BigintMultiply_C05715);
                Libc_BigintMultiply_C05715(gptr<void>(word(*ctx, a0)), gptr<const void>(word(*ctx, a1)),
                                           gptr<const void>(word(*ctx, a2)));
                ctx = ::ga2::g_env.ctx;
                put(*ctx, a0, low(*ctx, s3));
                put(*ctx, a1, low(*ctx, s2));
                put(*ctx, s2, low(*ctx, v0));
                ctx = dispatch(*ctx, entry + 0xccu, kAddr_Libc_Bfree);
                Libc_BfreeGuestEffects();
                ctx = ::ga2::g_env.ctx;
            }

            if (!word(*ctx, s1))
                break;
            putWord(*ctx, v1, ::ga2::load<uint32_t>(word(*ctx, s0)));
            ctx = checkpoint(*ctx, entry + 0xd4u, entry + 0x80u);
            if (!word(*ctx, v1))
            {
                put(*ctx, a1, low(*ctx, s0));
                put(*ctx, a2, low(*ctx, s0));
                put(*ctx, a0, low(*ctx, s3));
                ctx = dispatch(*ctx, entry + 0x90u, kAddr_Libc_BigintMultiply_C05715);
                Libc_BigintMultiply_C05715(gptr<void>(word(*ctx, a0)), gptr<const void>(word(*ctx, a1)),
                                           gptr<const void>(word(*ctx, a2)));
                ctx = ::ga2::g_env.ctx;
                put(*ctx, v1, low(*ctx, v0));
                ::ga2::store<uint32_t>(word(*ctx, s0), word(*ctx, v0));
                ::ga2::store<uint32_t>(word(*ctx, v1), 0u);
            }
            put(*ctx, s0, low(*ctx, v1));
        }
        put(*ctx, v0, low(*ctx, s2));
    }

    for (unsigned reg = s0; reg <= s3; ++reg)
        put(*ctx, reg, ::ga2::load<uint64_t>(frame + (reg - s0) * 8u));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x20u));
    finish(*ctx, frame + 0x30u, entry + 0xf4u);
    return gptr<void>(word(*ctx, v0));
}

// orig zettai 0x26ea88, mugen-1 0x28a690, mugen-2 0x270538,
//      eigou-1 0x297410, eigou-2 0x28b700; cluster C05719
// SDK __mdiff returns the absolute difference and records the operand order as its sign.
gptr<void> Libc_BigintDifference_C05719(gptr<void>, gptr<const void>, gptr<const void>)
{
    constexpr uint32_t entry = kAddr_Libc_BigintDifference_C05719;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x30u;
    putWord(*ctx, sp, frame);
    for (unsigned reg = s0; reg <= s3; ++reg)
        ::ga2::store<uint64_t>(frame + (reg - s0) * 8u, low(*ctx, reg));
    ::ga2::store<uint64_t>(frame + 0x20u, low(*ctx, ra));

    put(*ctx, s1, low(*ctx, a1));
    put(*ctx, s2, low(*ctx, a2));
    put(*ctx, s3, low(*ctx, a0));
    put(*ctx, a1, low(*ctx, s2));
    put(*ctx, a0, low(*ctx, s1));
    ctx = dispatch(*ctx, entry + 0x28u, kAddr_Libc_mcmp);
    ctx = compareBigintGuest(ctx);
    put(*ctx, s0, low(*ctx, v0));
    put(*ctx, a0, low(*ctx, s3));
    if (!word(*ctx, s0))
    {
        put(*ctx, a1, 0u);
        ctx = dispatch(*ctx, entry + 0x3cu, kAddr_Libc_Balloc_C05707);
        Libc_Balloc_C05707(gptr<void>(word(*ctx, a0)), 0);
        ctx = ::ga2::g_env.ctx;
        putWord(*ctx, v1, 1u);
        put(*ctx, t3, low(*ctx, v0));
        ::ga2::store<uint32_t>(word(*ctx, t3) + 0x10u, word(*ctx, v1));
        ::ga2::store<uint32_t>(word(*ctx, t3) + 0x14u, 0u);
    }
    else
    {
        if (static_cast<int64_t>(low(*ctx, s0)) < 0)
        {
            put(*ctx, t3, low(*ctx, s1));
            put(*ctx, s1, low(*ctx, s2));
            putWord(*ctx, s0, 1u);
            put(*ctx, s2, low(*ctx, t3));
        }
        else
            put(*ctx, s0, 0u);
        putWord(*ctx, a1, ::ga2::load<uint32_t>(word(*ctx, s1) + 4u));
        put(*ctx, a0, low(*ctx, s3));
        ctx = dispatch(*ctx, entry + 0x74u, kAddr_Libc_Balloc_C05707);
        Libc_Balloc_C05707(gptr<void>(word(*ctx, a0)), static_cast<int32_t>(word(*ctx, a1)));
        ctx = ::ga2::g_env.ctx;

        putWord(*ctx, t0, word(*ctx, s1) + 0x14u);
        put(*ctx, t3, low(*ctx, v0));
        putWord(*ctx, t1, word(*ctx, s2) + 0x14u);
        ::ga2::store<uint32_t>(word(*ctx, t3) + 0xcu, word(*ctx, s0));
        putWord(*ctx, a3, word(*ctx, t3) + 0x14u);
        put(*ctx, t2, 0u);
        putWord(*ctx, t4, ::ga2::load<uint32_t>(word(*ctx, s1) + 0x10u));
        putWord(*ctx, v0, ::ga2::load<uint32_t>(word(*ctx, s2) + 0x10u) << 2u);
        putWord(*ctx, v1, word(*ctx, t4) << 2u);
        putWord(*ctx, t5, word(*ctx, t0) + word(*ctx, v1));
        putWord(*ctx, a2, word(*ctx, t1) + word(*ctx, v0));

        // The two halfword stores carry a signed borrow across each limb.
        for (;;)
        {
            putWord(*ctx, a1, ::ga2::load<uint32_t>(word(*ctx, t0)));
            putWord(*ctx, t0, word(*ctx, t0) + 4u);
            putWord(*ctx, v0, ::ga2::load<uint32_t>(word(*ctx, t1)));
            putWord(*ctx, t1, word(*ctx, t1) + 4u);
            put(*ctx, v1, word(*ctx, a1) & 0xffffu);
            putWord(*ctx, a1, word(*ctx, a1) >> 16u);
            put(*ctx, a0, word(*ctx, v0) & 0xffffu);
            putWord(*ctx, v0, word(*ctx, v0) >> 16u);
            putWord(*ctx, v1, word(*ctx, v1) - word(*ctx, a0) + word(*ctx, t2));
            putWord(*ctx, a1, word(*ctx, a1) - word(*ctx, v0));
            put(*ctx, v0, low(*ctx, t1) < low(*ctx, a2));
            putWord(*ctx, t2, static_cast<uint32_t>(static_cast<int32_t>(word(*ctx, v1)) >> 16));
            ::ga2::store<uint16_t>(word(*ctx, a3), static_cast<uint16_t>(word(*ctx, v1)));
            putWord(*ctx, a1, word(*ctx, a1) + word(*ctx, t2));
            ::ga2::store<uint16_t>(word(*ctx, a3) + 2u, static_cast<uint16_t>(word(*ctx, a1)));
            putWord(*ctx, a3, word(*ctx, a3) + 4u);
            putWord(*ctx, t2, static_cast<uint32_t>(static_cast<int32_t>(word(*ctx, a1)) >> 16));
            if (!word(*ctx, v0))
                break;
            ctx = checkpoint(*ctx, entry + 0xf4u, entry + 0xb0u);
        }

        put(*ctx, v0, low(*ctx, t0) < low(*ctx, t5));
        if (word(*ctx, v0))
        {
            for (;;)
            {
                putWord(*ctx, v0, ::ga2::load<uint32_t>(word(*ctx, t0)));
                putWord(*ctx, t0, word(*ctx, t0) + 4u);
                put(*ctx, a0, low(*ctx, t0) < low(*ctx, t5));
                putWord(*ctx, v1, (word(*ctx, v0) & 0xffffu) + word(*ctx, t2));
                putWord(*ctx, v0, word(*ctx, v0) >> 16u);
                putWord(*ctx, t2, static_cast<uint32_t>(static_cast<int32_t>(word(*ctx, v1)) >> 16));
                ::ga2::store<uint16_t>(word(*ctx, a3), static_cast<uint16_t>(word(*ctx, v1)));
                putWord(*ctx, a1, word(*ctx, v0) + word(*ctx, t2));
                ::ga2::store<uint16_t>(word(*ctx, a3) + 2u, static_cast<uint16_t>(word(*ctx, a1)));
                putWord(*ctx, a3, word(*ctx, a3) + 4u);
                putWord(*ctx, t2, static_cast<uint32_t>(static_cast<int32_t>(word(*ctx, a1)) >> 16));
                if (!word(*ctx, a0))
                    break;
                ctx = checkpoint(*ctx, entry + 0x134u, entry + 0x108u);
            }
        }

        putWord(*ctx, a3, word(*ctx, a3) - 4u);
        putWord(*ctx, v0, ::ga2::load<uint32_t>(word(*ctx, a3)));
        while (!word(*ctx, v0))
        {
            putWord(*ctx, a3, word(*ctx, a3) - 4u);
            putWord(*ctx, v0, ::ga2::load<uint32_t>(word(*ctx, a3)));
            putWord(*ctx, t4, word(*ctx, t4) - 1u);
            if (word(*ctx, v0))
                break;
            ctx = checkpoint(*ctx, entry + 0x164u, entry + 0x150u);
        }
        ::ga2::store<uint32_t>(word(*ctx, t3) + 0x10u, word(*ctx, t4));
    }

    put(*ctx, v0, low(*ctx, t3));
    for (unsigned reg = s0; reg <= s3; ++reg)
        put(*ctx, reg, ::ga2::load<uint64_t>(frame + (reg - s0) * 8u));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x20u));
    finish(*ctx, frame + 0x30u, entry + 0x188u);
    return gptr<void>(word(*ctx, v0));
}

namespace
{
    // Both subtract loops use 16-bit stores and propagate the signed borrow.
    template <bool Scaled>
    R5900Context *subtractQuotientDigit(R5900Context *ctx)
    {
        constexpr uint32_t entry = kAddr_Libc_quorem;
        constexpr unsigned minuend = Scaled ? a2 : a1;
        constexpr unsigned productLow = Scaled ? a1 : a0;
        constexpr uint32_t loop = Scaled ? 0x90u : 0x158u;
        constexpr uint32_t branch = Scaled ? 0xf0u : 0x1b0u;
        for (;;)
        {
            putWord(*ctx, a0, ::ga2::load<uint32_t>(word(*ctx, t3)));
            putWord(*ctx, t3, word(*ctx, t3) + 4u);
            putWord(*ctx, minuend, ::ga2::load<uint32_t>(word(*ctx, t2)));
            put(*ctx, a3, low(*ctx, s3) < low(*ctx, t3));
            put(*ctx, v0, word(*ctx, a0) & 0xffffu);
            if constexpr (Scaled)
            {
                putWord(*ctx, a0, word(*ctx, a0) >> 16u);
                multiplyWords(*ctx, a1, v0, s2);
                multiplyWords(*ctx, a0, a0, s2);
                putWord(*ctx, v0, word(*ctx, a1) + word(*ctx, v1));
            }
            else
            {
                putWord(*ctx, a2, word(*ctx, a0) >> 16u);
                putWord(*ctx, v0, word(*ctx, v0) + word(*ctx, v1));
            }
            put(*ctx, v1, word(*ctx, minuend) & 0xffffu);
            put(*ctx, productLow, word(*ctx, v0) & 0xffffu);
            putWord(*ctx, v0, word(*ctx, v0) >> 16u);
            putWord(*ctx, t0, word(*ctx, Scaled ? a0 : a2) + word(*ctx, v0));
            putWord(*ctx, v1, word(*ctx, v1) - word(*ctx, productLow) + word(*ctx, t4));
            putWord(*ctx, minuend, word(*ctx, minuend) >> 16u);
            put(*ctx, v0, word(*ctx, t0) & 0xffffu);
            putWord(*ctx, t4, static_cast<uint32_t>(static_cast<int32_t>(word(*ctx, v1)) >> 16));
            putWord(*ctx, minuend, word(*ctx, minuend) - word(*ctx, v0));
            ::ga2::store<uint16_t>(word(*ctx, t2), static_cast<uint16_t>(word(*ctx, v1)));
            putWord(*ctx, a1, word(*ctx, minuend) + word(*ctx, t4));
            putWord(*ctx, v1, word(*ctx, t0) >> 16u);
            ::ga2::store<uint16_t>(word(*ctx, t2) + 2u, static_cast<uint16_t>(word(*ctx, a1)));
            putWord(*ctx, t2, word(*ctx, t2) + 4u);
            putWord(*ctx, t4, static_cast<uint32_t>(static_cast<int32_t>(word(*ctx, a1)) >> 16));
            ctx->branch_pc = entry + branch;
            if (word(*ctx, a3))
                return ctx;
            ctx = checkpoint(*ctx, entry + branch, entry + loop);
        }
    }

    R5900Context *trimQuotientRemainder(R5900Context *ctx, uint32_t branch)
    {
        constexpr uint32_t entry = kAddr_Libc_quorem;
        putWord(*ctx, t1, word(*ctx, t1) - 4u);
        for (;;)
        {
            put(*ctx, v0, low(*ctx, s1) < low(*ctx, t1));
            if (!word(*ctx, v0))
            {
                ctx->branch_pc = entry + branch - 0x14u;
                break;
            }
            putWord(*ctx, v0, ::ga2::load<uint32_t>(word(*ctx, t1)));
            if (word(*ctx, v0))
                break;
            putWord(*ctx, t1, word(*ctx, t1) - 4u);
            ctx = checkpoint(*ctx, entry + branch, entry + branch - 0x1cu);
            putWord(*ctx, s0, word(*ctx, s0) - 1u);
        }
        ::ga2::store<uint32_t>(word(*ctx, s4) + 0x10u, word(*ctx, s0));
        return ctx;
    }
}

// orig zettai 0x26c5a0, mugen-1 0x2881a8, mugen-2 0x26e050, eigou-1 0x294f28, eigou-2 0x289218; cluster C05696
// SDK quorem estimates one quotient digit and leaves the remainder in the numerator.
int32_t Libc_quorem(gptr<void>, gptr<const void>)
{
    constexpr uint32_t entry = kAddr_Libc_quorem;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x40u;
    putWord(*ctx, sp, frame);
    for (unsigned reg = s0; reg <= s6; ++reg)
        ::ga2::store<uint64_t>(frame + (reg - s0) * 8u, low(*ctx, reg));
    ::ga2::store<uint64_t>(frame + 0x38u, low(*ctx, ra));

    put(*ctx, t6, low(*ctx, a1));
    put(*ctx, s4, low(*ctx, a0));
    putWord(*ctx, s0, ::ga2::load<uint32_t>(word(*ctx, t6) + 0x10u));
    putWord(*ctx, v1, ::ga2::load<uint32_t>(word(*ctx, s4) + 0x10u));
    put(*ctx, v1, static_cast<int64_t>(low(*ctx, v1)) < static_cast<int64_t>(low(*ctx, s0)));
    put(*ctx, v0, 0u);
    if (!word(*ctx, v1))
    {
        putWord(*ctx, s0, word(*ctx, s0) - 1u);
        putWord(*ctx, t3, word(*ctx, t6) + 0x14u);
        putWord(*ctx, v0, word(*ctx, s0) << 2u);
        putWord(*ctx, s1, word(*ctx, s4) + 0x14u);
        putWord(*ctx, s3, word(*ctx, t3) + word(*ctx, v0));
        putWord(*ctx, t1, word(*ctx, s1) + word(*ctx, v0));
        putWord(*ctx, v1, ::ga2::load<uint32_t>(word(*ctx, s3)));
        put(*ctx, s6, low(*ctx, t3));
        putWord(*ctx, t5, ::ga2::load<uint32_t>(word(*ctx, t1)));
        put(*ctx, t2, low(*ctx, s1));
        putWord(*ctx, v1, word(*ctx, v1) + 1u);
        const uint32_t divisor = word(*ctx, v1);
        if (divisor)
        {
            ctx->lo = signedWord(word(*ctx, t5) / divisor);
            ctx->hi = signedWord(word(*ctx, t5) % divisor);
        }
        else
        {
            ctx->lo = UINT64_MAX;
            ctx->hi = low(*ctx, t5);
            ctx->pc = entry + 0x74u;
            ctx->branch_pc = entry + 0x70u;
            ctx->in_delay_slot = true;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_arena, ctx);
            ctx->in_delay_slot = false;
        }
        put(*ctx, s5, ctx->lo);
        put(*ctx, s2, low(*ctx, s5));
        put(*ctx, t4, 0u);
        ctx->branch_pc = entry + 0x80u;
        if (word(*ctx, s2))
        {
            put(*ctx, v1, 0u);
            ctx = subtractQuotientDigit<true>(ctx);
            if (word(*ctx, t5))
                ctx->branch_pc = entry + 0xf8u;
            else
            {
                ctx->branch_pc = entry + 0x100u;
                ctx = trimQuotientRemainder(ctx, 0x124u);
            }
        }
        put(*ctx, a1, low(*ctx, t6));
        put(*ctx, a0, low(*ctx, s4));
        ctx = dispatch(*ctx, entry + 0x134u, kAddr_Libc_mcmp);
        ctx = compareBigintGuest(ctx);
        const bool needsCorrection = static_cast<int64_t>(low(*ctx, v0)) >= 0;
        put(*ctx, t3, low(*ctx, s6));
        ctx->branch_pc = entry + 0x13cu;
        if (needsCorrection)
        {
            putWord(*ctx, s2, word(*ctx, s5) + 1u);
            put(*ctx, t4, 0u);
            put(*ctx, v1, 0u);
            put(*ctx, t2, low(*ctx, s1));
            ctx = subtractQuotientDigit<false>(ctx);
            putWord(*ctx, v0, word(*ctx, s0) << 2u);
            putWord(*ctx, t1, word(*ctx, s1) + word(*ctx, v0));
            putWord(*ctx, v1, ::ga2::load<uint32_t>(word(*ctx, t1)));
            ctx->branch_pc = entry + 0x1c4u;
            if (!word(*ctx, v1))
            {
                ctx->branch_pc = entry + 0x1ccu;
                ctx = trimQuotientRemainder(ctx, 0x1f4u);
            }
        }
        put(*ctx, v0, low(*ctx, s2));
    }

    for (unsigned reg = s0; reg <= s6; ++reg)
        put(*ctx, reg, ::ga2::load<uint64_t>(frame + (reg - s0) * 8u));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x38u));
    finish(*ctx, frame + 0x40u, entry + 0x224u);
    return static_cast<int32_t>(word(*ctx, v0));
}

GA2_END_DISC_NS
