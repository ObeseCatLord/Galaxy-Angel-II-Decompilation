#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
uint64_t q1word(uint32_t value)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}

uint64_t q1reg(unsigned index)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index]));
}

uint32_t q1lo(unsigned index)
{
    return static_cast<uint32_t>(q1reg(index));
}

void q1set(unsigned index, uint64_t value)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index], value);
}

void q1set32(unsigned index, int32_t value)
{
    q1set(index, static_cast<uint64_t>(static_cast<int64_t>(value)));
}

void q1setFloat(unsigned index, float value)
{
    ::ga2::g_env.ctx->f[index] = value;
}

int32_t q1signed(uint32_t value)
{
    return static_cast<int32_t>(value);
}

int32_t q1add32(int32_t left, int32_t right)
{
    return q1signed(static_cast<uint32_t>(left) + static_cast<uint32_t>(right));
}

int32_t q1sub32(int32_t left, int32_t right)
{
    return q1signed(static_cast<uint32_t>(left) - static_cast<uint32_t>(right));
}

void q1prepareTail(uint32_t entry, uint32_t jumpOffset, uint32_t firstLui, uint32_t loBits, int32_t m, uint32_t hiBits)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t sp = q1lo(29u) - 0x10u;
    const uint64_t ra = q1reg(31u);
    q1set32(29u, q1signed(sp));
    ::ga2::store<uint64_t>(sp, ra);
    q1set(1u, q1word(firstLui));
    q1setFloat(12u, ::ga2::floatFromBits(loBits));
    q1set32(5u, m);
    q1set(1u, q1word(hiBits));
    q1setFloat(13u, ::ga2::floatFromBits(hiBits));
    q1set32(6u, 16);
    q1set(31u, ::ga2::load<uint64_t>(sp));
    q1set32(29u, q1signed(sp + 0x10u));
    ctx->branch_pc = entry + jumpOffset;
    ctx->in_delay_slot = false;
}

// The fixed C00631 path is evaluated locally because its fastpath thunk cannot be
// called directly; preserve its generated arithmetic temporaries as well as F0.
void q1aroundEffects(uint32_t callee, uint32_t returnOffset, int32_t x, int32_t m, float lo, float hi, float result)
{
    auto *ctx = ::ga2::g_env.ctx;
    const int32_t spanNumerator = 0x7f - m;
    const int32_t span = spanNumerator / 16;
    const int32_t spanRemainder = spanNumerator % 16;
    const int32_t s = q1sub32(x, 0x80);
    const float slope = ::ga2::fdivS(hi - lo, static_cast<float>(span));
    uint64_t v1 = q1word(static_cast<uint32_t>(span));
    int32_t a3 = s;
    int32_t v0 = s < -m ? 1 : 0;
    int32_t a0 = m < s ? 1 : 0;

    q1set(3u, v1);
    q1set32(7u, a3);
    q1set(2u, static_cast<uint64_t>(v0));
    q1set(4u, static_cast<uint64_t>(a0));
    ctx->lo = q1word(static_cast<uint32_t>(span));
    ctx->hi = q1word(static_cast<uint32_t>(spanRemainder));
    q1set32(3u, span);
    q1setFloat(0u, static_cast<float>(span));
    q1setFloat(13u, slope);

    const bool lower = s < -m;
    if (lower)
    {
        a0 = -0x7f;
        v1 = q1word(static_cast<uint32_t>(s)) ^ q1word(static_cast<uint32_t>(-0x80));
        if (v1 == 0u)
            a3 = -0x7f;
        lo = -lo;
        v0 = q1add32(a3, m);
    }
    else
    {
        // The taken BEQZ delay slot sets V1; upper and center paths skip the
        // negative-side XOR, A0 replacement, and F12 negation block.
        v1 = q1word(static_cast<uint32_t>(-0x80));
        v0 = q1sub32(s, m); // BEQZ A0 delay slot.
        if (!(m < s))
        {
            q1set32(2u, v0);
            q1set(4u, 0u);
            q1set(3u, v1);
            q1setFloat(0u, 0.0f);
            ctx->branch_pc = callee + 0x68u;
            ctx->in_delay_slot = false;
            ctx->pc = q1lo(31u);
            return;
        }
    }

    const int32_t quotient = v0 / 16;
    const int32_t remainder = v0 % 16;
    ctx->lo = q1word(static_cast<uint32_t>(quotient));
    ctx->hi = q1word(static_cast<uint32_t>(remainder));
    q1set32(2u, quotient);
    q1set(3u, v1);
    q1set32(4u, lower ? a0 : 1);
    q1set32(7u, a3);
    if (lower)
        q1setFloat(12u, lo);
    q1setFloat(0u, result);
    ctx->branch_pc = callee + returnOffset;
    ctx->in_delay_slot = false;
    ctx->pc = q1lo(31u);
}

void q1aboveEffects(uint32_t callee, int32_t x, float lo, float hi, float result)
{
    auto *ctx = ::ga2::g_env.ctx;
    constexpr int32_t span = 0xff / 16;
    constexpr int32_t spanRemainder = 0xff % 16;
    const int32_t quotient = x / 16;
    const int32_t remainder = x % 16;
    const bool aboveZero = 0 < x;
    const float slope = ::ga2::fdivS(hi - lo, static_cast<float>(span));

    q1set32(2u, 0xff);
    q1set32(3u, x);
    ctx->lo = q1word(span);
    ctx->hi = q1word(spanRemainder);
    q1set(5u, aboveZero ? 1u : 0u);
    q1set32(2u, span);
    q1setFloat(0u, static_cast<float>(span));
    q1setFloat(13u, slope);
    if (!aboveZero)
    {
        q1setFloat(0u, 0.0f);
        ctx->pc = q1lo(31u);
        return;
    }

    ctx->lo = q1word(static_cast<uint32_t>(quotient));
    ctx->hi = q1word(static_cast<uint32_t>(remainder));
    q1set32(4u, quotient);
    q1setFloat(0u, result);
    ctx->branch_pc = callee + 0x74u;
    ctx->in_delay_slot = false;
    ctx->pc = q1lo(31u);
}

float q1aroundValue(int32_t x, int32_t m, float lo, float hi)
{
    const int32_t span = (0x7f - m) / 16;
    const float slope = ::ga2::fdivS(hi - lo, static_cast<float>(span));
    const int32_t s = q1sub32(x, 0x80);
    if (s < -m)
    {
        const int32_t adjusted = s == -0x80 ? -0x7f : s;
        return static_cast<float>(q1add32(adjusted, m) / 16) * slope - lo;
    }
    if (m < s)
        return static_cast<float>(q1sub32(s, m) / 16) * slope + lo;
    return 0.0f;
}

float q1around(uint32_t entry, uint32_t callee, uint32_t jumpOffset, int32_t x, uint32_t loBits, uint32_t hiBits)
{
    const float lo = ::ga2::floatFromBits(loBits);
    const float hi = ::ga2::floatFromBits(hiBits);
    const float result = q1aroundValue(x, 0x28, lo, hi);
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == entry)
    {
        constexpr uint32_t returnOffset = 0xa4u;
        q1prepareTail(entry, jumpOffset, loBits, loBits, 0x28, hiBits);
        q1aroundEffects(callee, returnOffset, x, 0x28, lo, hi, result);
    }
    return result;
}

float q1above(uint32_t entry, uint32_t callee, uint32_t jumpOffset, uint32_t returnOffset, int32_t x, uint32_t loBits,
              uint32_t hiBits, uint32_t fallbackBits)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!(ctx && ctx->pc == entry))
    {
        if (x >= 0xff)
            return ::ga2::floatFromBits(fallbackBits);
        const float lo = ::ga2::floatFromBits(loBits);
        const float hi = ::ga2::floatFromBits(hiBits);
        const float slope = ::ga2::fdivS(hi - lo, 15.0f);
        return x <= 0 ? 0.0f : static_cast<float>(x / 16) * slope + lo;
    }

    const uint32_t sp = q1lo(29u) - 0x10u;
    const uint64_t ra = q1reg(31u);
    q1set32(29u, q1signed(sp));
    q1set(2u, x < 0xff ? 1u : 0u);
    ::ga2::store<uint64_t>(sp, ra); // The BEQZ delay instruction executes on both paths.
    if (x >= 0xff)
    {
        q1set(1u, q1word(fallbackBits));
        q1setFloat(0u, ::ga2::floatFromBits(fallbackBits));
        q1set(31u, ::ga2::load<uint64_t>(sp));
        q1set32(29u, q1signed(sp + 0x10u));
        ctx->branch_pc = entry + returnOffset;
        ctx->in_delay_slot = false;
        ctx->pc = q1lo(31u);
        return ::ga2::floatFromBits(fallbackBits);
    }

    q1setFloat(12u, ::ga2::floatFromBits(loBits));
    q1set32(5u, 0);
    q1set(1u, q1word(hiBits));
    q1setFloat(13u, ::ga2::floatFromBits(hiBits));
    q1set32(6u, 16);
    q1set(31u, ::ga2::load<uint64_t>(sp));
    q1set32(29u, q1signed(sp + 0x10u));
    ctx->branch_pc = entry + jumpOffset;
    ctx->in_delay_slot = false;
    const float lo = ::ga2::floatFromBits(loBits);
    const float hi = ::ga2::floatFromBits(hiBits);
    const float slope = ::ga2::fdivS(hi - lo, 15.0f);
    const float result = x <= 0 ? 0.0f : static_cast<float>(x / 16) * slope + lo;
    q1aboveEffects(callee, x, ::ga2::floatFromBits(loBits), ::ga2::floatFromBits(hiBits), result);
    return result;
}
} // namespace

// orig zettai 0x1f02a8, mugen-1 0x2096d0, mugen-2 0x1f1d60, eigou-1 0x215cf8, eigou-2 0x20a430; cluster C03861
// Literal tail wrapper for Common_RampAroundCentre with the stock 8.0/40.0 endpoints.
float C03861(int32_t x)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t entry = 0x001f02a8u, callee = 0x00123810u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t entry = 0x002096d0u, callee = 0x00123aa8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t entry = 0x001f1d60u, callee = 0x00123890u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t entry = 0x00215cf8u, callee = 0x00123aa8u;
#else
    constexpr uint32_t entry = 0x0020a430u, callee = 0x00123aa8u;
#endif
    return q1around(entry, callee, 0x24u, x, 0x41000000u, 0x42200000u);
}

// orig zettai 0x1aa518, mugen-1 0x1b8550, mugen-2 0x1abfb8, eigou-1 0x1bdfb8, eigou-2 0x1b90e8; cluster C02688
// Literal tail wrapper for Common_RampAroundCentre with the stock 1.0/16.0 endpoints.
float C02688(int32_t x)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t entry = 0x001aa518u, callee = 0x00123810u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t entry = 0x001b8550u, callee = 0x00123aa8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t entry = 0x001abfb8u, callee = 0x00123890u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t entry = 0x001bdfb8u, callee = 0x00123aa8u;
#else
    constexpr uint32_t entry = 0x001b90e8u, callee = 0x00123aa8u;
#endif
    return q1around(entry, callee, 0x24u, x, 0x3f800000u, 0x41800000u);
}

// orig zettai 0x16b4a8, mugen-1 0x175ec8, mugen-2 0x16cf48, eigou-1 0x179b88, eigou-2 0x1769e8; cluster C01843
// Literal guarded wrapper; x >= 255 returns the constant 2.0f without entering Common_RampAboveByte.
float C01843(int32_t x)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t entry = 0x0016b4a8u, callee = 0x001238c0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t entry = 0x00175ec8u, callee = 0x00123b58u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t entry = 0x0016cf48u, callee = 0x00123940u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t entry = 0x00179b88u, callee = 0x00123b58u;
#else
    constexpr uint32_t entry = 0x001769e8u, callee = 0x00123b58u;
#endif
    return q1above(entry, callee, 0x2cu, 0x44u, x, 0x3e000000u, 0x3f800000u, 0x40000000u);
}

// orig zettai 0x1a5190, mugen-1 0x1b2b68, mugen-2 0x1a6c30, eigou-1 0x1b8620, eigou-2 0x1b3700; cluster C02636
// Literal guarded wrapper; x >= 255 returns the constant 2.0f without entering Common_RampAboveByte.
float C02636(int32_t x)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t entry = 0x001a5190u, callee = 0x001238c0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t entry = 0x001b2b68u, callee = 0x00123b58u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t entry = 0x001a6c30u, callee = 0x00123940u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t entry = 0x001b8620u, callee = 0x00123b58u;
#else
    constexpr uint32_t entry = 0x001b3700u, callee = 0x00123b58u;
#endif
    return q1above(entry, callee, 0x2cu, 0x44u, x, 0x3e000000u, 0x3f800000u, 0x40000000u);
}

// orig zettai 0x1a7140, mugen-1 0x1b4a78, mugen-2 0x1a8be0, eigou-1 0x1ba530, eigou-2 0x1b5610; cluster C02658
// Literal guarded wrapper; x >= 255 returns the constant 0.25f without entering Common_RampAboveByte.
float C02658(int32_t x)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t entry = 0x001a7140u, callee = 0x001238c0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t entry = 0x001b4a78u, callee = 0x00123b58u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t entry = 0x001a8be0u, callee = 0x00123940u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t entry = 0x001ba530u, callee = 0x00123b58u;
#else
    constexpr uint32_t entry = 0x001b5610u, callee = 0x00123b58u;
#endif
    return q1above(entry, callee, 0x30u, 0x44u, x, 0x3cccccccu, 0x3e000000u, 0x3e800000u);
}

// orig zettai 0x16b440, mugen-1 0x175e60, mugen-2 0x16cee0, eigou-1 0x179b20, eigou-2 0x176980; cluster C01842
// Literal tail wrapper for Common_RampAroundCentre with the stock 0.002f/0.052f endpoints.
float C01842(int32_t x)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t entry = 0x0016b440u, callee = 0x00123810u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t entry = 0x00175e60u, callee = 0x00123aa8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t entry = 0x0016cee0u, callee = 0x00123890u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t entry = 0x00179b20u, callee = 0x00123aa8u;
#else
    constexpr uint32_t entry = 0x00176980u, callee = 0x00123aa8u;
#endif
    return q1around(entry, callee, 0x2cu, x, 0x3b03126eu, 0x3d54fdf3u);
}

// orig zettai 0x1a5128, mugen-1 0x1b2b00, mugen-2 0x1a6bc8, eigou-1 0x1b85b8, eigou-2 0x1b3698; cluster C02635
// Literal tail wrapper for Common_RampAroundCentre with the stock 0.002f/0.052f endpoints.
float C02635(int32_t x)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t entry = 0x001a5128u, callee = 0x00123810u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t entry = 0x001b2b00u, callee = 0x00123aa8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t entry = 0x001a6bc8u, callee = 0x00123890u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t entry = 0x001b85b8u, callee = 0x00123aa8u;
#else
    constexpr uint32_t entry = 0x001b3698u, callee = 0x00123aa8u;
#endif
    return q1around(entry, callee, 0x2cu, x, 0x3b03126eu, 0x3d54fdf3u);
}

GA2_END_DISC_NS
