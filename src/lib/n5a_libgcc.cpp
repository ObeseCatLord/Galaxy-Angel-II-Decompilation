// The 64-bit integer <-> double conversions of the compiler runtime (N5, group a), built on the soft double library of
// src/lib/softfloat.cpp: __floatdidf, __fixunsdfdi, __fixdfdi and the 32-bit helper dptoul they use. A double travels in
// one integer register (u64).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
void Libgcc_FloatsidfGuestEffects();
void Libgcc_Muldf3GuestEffects();
void Libgcc_Adddf3GuestEffects();
void Libgcc_Subdf3GuestEffects();
void Libgcc_Cmpdf2GuestEffects();

namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, sp = 29u, ra = 31u;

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
        put(ctx, reg, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    }

    R5900Context *callGuest(R5900Context &ctx, uint32_t site, uint32_t target,
                            void (*effects)(), bool hasDelayInstruction = false)
    {
        putWord(ctx, ra, site + 8u);
        ctx.pc = target;
        if (hasDelayInstruction)
            ctx.branch_pc = site;
        ctx.in_delay_slot = false;
        ::ga2::abi::spin(8u);
        effects();
        return ::ga2::g_env.ctx;
    }

    void finishGuest(R5900Context &ctx, uint32_t stack, uint32_t branch)
    {
        putWord(ctx, sp, stack);
        ctx.branch_pc = branch;
        ctx.pc = word(ctx, ra);
        ctx.in_delay_slot = false;
    }
}

// orig zettai 0x0027d230, mugen-1 0x00298e30, mugen-2 0x0027ecf0, eigou-1 0x002a5bb0, eigou-2 0x00299eb0; cluster 6057
// __floatdidf (SDK symbol database match): signed 64-bit integer to double: the signed high half times 2^32 (two
// multiplications by 2^16) plus the low half, which is corrected by 2^32 when its 32-bit value is negative.
uint64_t Libgcc_floatdidf(uint64_t x)
{
    const uint64_t k65536 = 0x40f0000000000000ull; // 2^16
    uint64_t hi = Libgcc_floatsidf(static_cast<uint64_t>(static_cast<int64_t>(x) >> 32));
    hi = Libgcc_muldf3(hi, k65536);
    hi = Libgcc_muldf3(hi, k65536);
    const int64_t lo32 = static_cast<int64_t>(static_cast<int32_t>(x & 0xffffffffull));
    uint64_t lo = Libgcc_floatsidf(static_cast<uint64_t>(lo32));
    if (lo32 < 0)
        lo = Libgcc_adddf3(lo, 0x41f0000000000000ull); // 2^32
    return Libgcc_adddf3(hi, lo);
}

// orig zettai 0x0027d630, mugen-1 0x00299190, mugen-2 0x0027f0f0, eigou-1 0x002a5f10, eigou-2 0x0029a210; cluster 6061
// dptoul (SDK symbol database match): double to unsigned 32-bit integer through the unpacked form (class at +0, sign at
// +4, exponent at +8, fraction at +0x10 of a 0x20 byte block on the stack): zero, NaN and negative numbers give 0, infinity
// and exponents of 32 and more give 0xffffffff, else the fraction shifted down (exponent 0..31 only; the original's
// left-shift branch for exponents above 60 cannot be reached).
uint32_t Libgcc_dptoul(uint64_t x)
{
    ::ga2::GuestFrame frame(0x40);
    const gptr<void> u = frame.ptr<void>(0);
    field<uint64_t>(u, 0x20) = x;
    Libgcc_unpack_d(frame.ptr<const uint64_t>(0x20), u);
    const uint32_t cls = field<uint32_t>(u, 0);
    if (cls == 2)
        return 0;
    if (cls < 2)
        return 0;
    if (field<uint32_t>(u, 4) != 0)
        return 0;
    if (cls == 4)
        return 0xffffffffu;
    const int32_t e = field<int32_t>(u, 8);
    if (e < 0)
        return 0;
    if (e >= 0x20)
        return 0xffffffffu;
    return static_cast<uint32_t>(field<uint64_t>(u, 0x10) >> (0x3c - e));
}

// orig zettai 0x0027d2d8, mugen-1 0x00298ed8, mugen-2 0x0027ed98, eigou-1 0x002a5c58, eigou-2 0x00299f58; cluster 6058
// __fixunsdfdi (SDK symbol database match): double to unsigned 64-bit integer: negative gives 0; the high word is
// dptoul(x * 2^-32) (shifted up), converted back to double (an unsigned value with the top bit set is halved with the lowest
// bit kept and the double doubled), and the low word is dptoul of the remainder (subtracted when the remainder is negative).
uint64_t Libgcc_fixunsdfdi(uint64_t x)
{
    if (Libgcc_cmpdf2(x, 0) < 0)
        return 0;
    const uint64_t scaled = Libgcc_muldf3(x, 0x3df0000000000000ull); // 2^-32
    uint64_t result = static_cast<uint64_t>(Libgcc_dptoul(scaled)) << 32;
    uint64_t hiDouble;
    if (static_cast<int64_t>(result) < 0)
    {
        const uint64_t h = Libgcc_floatdidf((result & 1u) | (result >> 1));
        hiDouble = Libgcc_adddf3(h, h);
    }
    else
        hiDouble = Libgcc_floatdidf(result);
    const uint64_t rem = Libgcc_subdf3(x, hiDouble);
    if (Libgcc_cmpdf2(rem, 0) < 0)
    {
        const uint64_t neg = Libgcc_subdf3(0, rem);
        result = result - static_cast<uint64_t>(Libgcc_dptoul(neg));
    }
    else
        result = result + static_cast<uint64_t>(Libgcc_dptoul(rem));
    return result;
}

// orig zettai 0x0027d3f0, mugen-1 0x00298ff0, mugen-2 0x0027eeb0, eigou-1 0x002a5d70, eigou-2 0x0029a070; cluster 6059
// __fixdfdi (SDK symbol database match): double to signed 64-bit integer: __fixunsdfdi of x, or minus __fixunsdfdi of 0 - x
// for a negative x.
int64_t Libgcc_fixdfdi(uint64_t x)
{
    if (Libgcc_cmpdf2(x, 0) >= 0)
        return static_cast<int64_t>(Libgcc_fixunsdfdi(x));
    const uint64_t neg = Libgcc_subdf3(0, x);
    return -static_cast<int64_t>(Libgcc_fixunsdfdi(neg));
}
// Nested decimal conversions need the binary64 helper frames as well as the result.
void Libgcc_FloatdidfGuestEffects()
{
    constexpr uint32_t entry = kAddr_Libgcc_floatdidf;
    constexpr uint64_t k65536 = 0x40f0000000000000ull, kTwoTo32 = 0x41f0000000000000ull;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x20u;
    putWord(*ctx, sp, frame);
    ::ga2::store<uint64_t>(frame, low(*ctx, s0));
    put(*ctx, s0, low(*ctx, a0));
    ::ga2::store<uint64_t>(frame + 8u, low(*ctx, s1));
    put(*ctx, a0, static_cast<uint64_t>(static_cast<int64_t>(low(*ctx, s0)) >> 32u));
    put(*ctx, s1, k65536);
    ::ga2::store<uint64_t>(frame + 0x10u, low(*ctx, ra));
    ctx = callGuest(*ctx, entry + 0x20u, kAddr_Libgcc_floatsidf, Libgcc_FloatsidfGuestEffects);

    put(*ctx, a0, low(*ctx, v0));
    put(*ctx, a1, low(*ctx, s1));
    ctx = callGuest(*ctx, entry + 0x30u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
    put(*ctx, a1, low(*ctx, s1));
    put(*ctx, a0, low(*ctx, v0));
    ctx = callGuest(*ctx, entry + 0x40u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);

    put(*ctx, s1, low(*ctx, v0));
    put(*ctx, v0, 0xffffffffull);
    putWord(*ctx, s0, word(*ctx, s0));
    put(*ctx, a0, low(*ctx, s0));
    ctx = callGuest(*ctx, entry + 0x60u, kAddr_Libgcc_floatsidf, Libgcc_FloatsidfGuestEffects, true);
    put(*ctx, a1, kTwoTo32);
    if (static_cast<int64_t>(low(*ctx, s0)) < 0)
    {
        put(*ctx, a0, low(*ctx, v0));
        ctx = callGuest(*ctx, entry + 0x7cu, kAddr_Libgcc_adddf3, Libgcc_Adddf3GuestEffects);
    }
    put(*ctx, a0, low(*ctx, s1));
    put(*ctx, a1, low(*ctx, v0));
    ctx = callGuest(*ctx, entry + 0x8cu, kAddr_Libgcc_adddf3, Libgcc_Adddf3GuestEffects);

    put(*ctx, s0, ::ga2::load<uint64_t>(frame));
    put(*ctx, s1, ::ga2::load<uint64_t>(frame + 8u));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x10u));
    finishGuest(*ctx, frame + 0x20u, entry + 0xa0u);
}

void Libgcc_DptoulGuestEffects()
{
    constexpr uint32_t entry = kAddr_Libgcc_dptoul;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x40u;
    putWord(*ctx, sp, frame);
    ::ga2::store<uint64_t>(frame + 0x20u, low(*ctx, a0));
    putWord(*ctx, a0, frame + 0x20u);
    ::ga2::store<uint64_t>(frame + 0x30u, low(*ctx, ra));
    put(*ctx, a1, low(*ctx, sp));
    putWord(*ctx, ra, entry + 0x18u);
    ctx->pc = kAddr_Libgcc_unpack_d;
    ctx->branch_pc = entry + 0x10u;
    ctx->in_delay_slot = false;
    ::ga2::abi::spin(8u);
    ctx = ::ga2::g_env.ctx;
    Libgcc_unpack_d(gptr<const uint64_t>(word(*ctx, a0)), gptr<void>(word(*ctx, a1)));

    ctx = ::ga2::g_env.ctx;
    const uint32_t kind = ::ga2::load<uint32_t>(frame);
    put(*ctx, v0, 0u);
    putWord(*ctx, a0, kind);
    putWord(*ctx, v1, kind ^ 2u);
    put(*ctx, a1, kind < 2u);
    if (kind > 2u)
    {
        putWord(*ctx, v1, kind ^ 4u);
        if (::ga2::load<uint32_t>(frame + 4u) == 0u)
        {
            if (kind == 4u)
                putWord(*ctx, v0, UINT32_MAX);
            else
            {
                const uint32_t exponent = ::ga2::load<uint32_t>(frame + 8u);
                const auto signedExponent = static_cast<int32_t>(exponent);
                putWord(*ctx, a0, exponent);
                put(*ctx, v1, signedExponent < 32);
                if (signedExponent >= 32)
                    putWord(*ctx, v0, UINT32_MAX);
                else if (signedExponent >= 0)
                {
                    const uint32_t shift = 60u - exponent;
                    putWord(*ctx, v1, shift);
                    putWord(*ctx, v0, static_cast<uint32_t>(::ga2::load<uint64_t>(frame + 0x10u) >> shift));
                }
            }
        }
    }
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x30u));
    finishGuest(*ctx, frame + 0x40u, entry + 0x98u);
}

void Libgcc_FixunsdfdiGuestEffects()
{
    constexpr uint32_t entry = kAddr_Libgcc_fixunsdfdi;
    constexpr uint64_t twoToMinus32 = 0x3df0000000000000ull;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x20u;
    putWord(*ctx, sp, frame);
    put(*ctx, a1, 0u);
    ::ga2::store<uint64_t>(frame + 8u, low(*ctx, s1));
    put(*ctx, s1, low(*ctx, a0));
    ::ga2::store<uint64_t>(frame, low(*ctx, s0));
    ::ga2::store<uint64_t>(frame + 0x10u, low(*ctx, s2));
    ::ga2::store<uint64_t>(frame + 0x18u, low(*ctx, ra));
    ctx = callGuest(*ctx, entry + 0x1cu, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);

    put(*ctx, a0, low(*ctx, s1));
    put(*ctx, a1, twoToMinus32);
    const bool negative = static_cast<int64_t>(low(*ctx, v0)) < 0;
    put(*ctx, v0, 0u);
    ctx->branch_pc = entry + 0x30u;
    if (!negative)
    {
        ctx = callGuest(*ctx, entry + 0x38u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
        put(*ctx, a0, low(*ctx, v0));
        ctx = callGuest(*ctx, entry + 0x44u, kAddr_Libgcc_dptoul, Libgcc_DptoulGuestEffects);
        put(*ctx, s0, low(*ctx, v0) << 32u);
        put(*ctx, v0, low(*ctx, s0) & 1u);
        put(*ctx, a0, (low(*ctx, s0) >> 1u) | low(*ctx, v0));
        ctx->branch_pc = entry + 0x58u;
        if (static_cast<int64_t>(low(*ctx, s0)) < 0)
        {
            ctx = callGuest(*ctx, entry + 0x70u, kAddr_Libgcc_floatdidf, Libgcc_FloatdidfGuestEffects);
            put(*ctx, a0, low(*ctx, v0));
            put(*ctx, a1, low(*ctx, a0));
            ctx = callGuest(*ctx, entry + 0x80u, kAddr_Libgcc_adddf3, Libgcc_Adddf3GuestEffects);
        }
        else
        {
            put(*ctx, a0, low(*ctx, s0));
            ctx = callGuest(*ctx, entry + 0x60u, kAddr_Libgcc_floatdidf, Libgcc_FloatdidfGuestEffects, true);
        }

        put(*ctx, a0, low(*ctx, s1));
        put(*ctx, a1, low(*ctx, v0));
        ctx = callGuest(*ctx, entry + 0x90u, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
        put(*ctx, s2, 0u);
        put(*ctx, s1, low(*ctx, v0));
        put(*ctx, a1, low(*ctx, s2));
        put(*ctx, a0, low(*ctx, s1));
        ctx = callGuest(*ctx, entry + 0xa8u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
        put(*ctx, a0, low(*ctx, s1));
        put(*ctx, a1, low(*ctx, s1));
        if (static_cast<int64_t>(low(*ctx, v0)) < 0)
        {
            put(*ctx, a0, low(*ctx, s2));
            ctx = callGuest(*ctx, entry + 0xc4u, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
            put(*ctx, a0, low(*ctx, v0));
            ctx = callGuest(*ctx, entry + 0xd0u, kAddr_Libgcc_dptoul, Libgcc_DptoulGuestEffects);
            put(*ctx, v0, word(*ctx, v0));
            put(*ctx, s0, low(*ctx, s0) - low(*ctx, v0));
        }
        else
        {
            ctx = callGuest(*ctx, entry + 0xe8u, kAddr_Libgcc_dptoul, Libgcc_DptoulGuestEffects);
            put(*ctx, v0, word(*ctx, v0));
            put(*ctx, s0, low(*ctx, s0) + low(*ctx, v0));
        }
        put(*ctx, v0, low(*ctx, s0));
    }
    put(*ctx, s0, ::ga2::load<uint64_t>(frame));
    put(*ctx, s1, ::ga2::load<uint64_t>(frame + 8u));
    put(*ctx, s2, ::ga2::load<uint64_t>(frame + 0x10u));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x18u));
    finishGuest(*ctx, frame + 0x20u, entry + 0x110u);
}

void Libgcc_FixdfdiGuestEffects()
{
    constexpr uint32_t entry = kAddr_Libgcc_fixdfdi;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x20u;
    putWord(*ctx, sp, frame);
    ::ga2::store<uint64_t>(frame + 8u, low(*ctx, s1));
    put(*ctx, s1, 0u);
    put(*ctx, a1, low(*ctx, s1));
    ::ga2::store<uint64_t>(frame, low(*ctx, s0));
    ::ga2::store<uint64_t>(frame + 0x10u, low(*ctx, ra));
    put(*ctx, s0, low(*ctx, a0));
    ctx = callGuest(*ctx, entry + 0x1cu, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);

    put(*ctx, a0, low(*ctx, s0));
    put(*ctx, a1, low(*ctx, s0));
    if (static_cast<int64_t>(low(*ctx, v0)) >= 0)
    {
        put(*ctx, s0, ::ga2::load<uint64_t>(frame));
        put(*ctx, s1, ::ga2::load<uint64_t>(frame + 8u));
        put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x10u));
        putWord(*ctx, sp, frame + 0x20u);
        ctx->branch_pc = entry + 0x70u;
        ctx->pc = kAddr_Libgcc_fixunsdfdi;
        ctx->in_delay_slot = false;
        Libgcc_FixunsdfdiGuestEffects();
        return;
    }

    put(*ctx, a0, low(*ctx, s1));
    ctx = callGuest(*ctx, entry + 0x38u, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
    put(*ctx, a0, low(*ctx, v0));
    ctx = callGuest(*ctx, entry + 0x44u, kAddr_Libgcc_fixunsdfdi, Libgcc_FixunsdfdiGuestEffects);

    put(*ctx, s0, ::ga2::load<uint64_t>(frame));
    put(*ctx, v0, 0u - low(*ctx, v0));
    put(*ctx, s1, ::ga2::load<uint64_t>(frame + 8u));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x10u));
    finishGuest(*ctx, frame + 0x20u, entry + 0x5cu);
}
GA2_END_DISC_NS
