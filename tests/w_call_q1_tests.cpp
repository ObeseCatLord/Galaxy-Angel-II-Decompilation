#include "ga2gen.h"
#include "test_support.h"

#include "ga2/abi.h"
#include "ga2/bits.h"

#include <array>
#include <bit>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
using namespace ::ga2test;

namespace
{
constexpr uint32_t kStack = 0x00100000u;
constexpr uint64_t kRa = 0x123456789abcde78ull;
using RampFn = float (*)(int32_t);

uint64_t low(__m128i value)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(value));
}

uint64_t high(__m128i value)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(value, 8)));
}

void resetContext(R5900Context &ctx)
{
    ctx = R5900Context{};
    ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
    ctx.vu0_q = 1.0f;
}

void set(R5900Context &ctx, unsigned reg, uint64_t value)
{
    ::ga2::abi::setScalarReg(ctx.r[reg], value);
}

float expectedAround(int32_t x, uint32_t loBits, uint32_t hiBits)
{
    const int32_t s = static_cast<int32_t>(static_cast<uint32_t>(x) - 0x80u);
    const float lo = ::ga2::floatFromBits(loBits);
    const float hi = ::ga2::floatFromBits(hiBits);
    const float slope = (hi - lo) / 5.0f;
    if (s < -0x28)
    {
        const int32_t adjusted = s == -0x80 ? -0x7f : s;
        return static_cast<float>((adjusted + 0x28) / 16) * slope - lo;
    }
    if (0x28 < s)
        return static_cast<float>((s - 0x28) / 16) * slope + lo;
    return 0.0f;
}

float expectedAbove(int32_t x, uint32_t loBits, uint32_t hiBits, uint32_t fallback)
{
    if (x >= 0xff)
        return ::ga2::floatFromBits(fallback);
    if (x <= 0)
        return 0.0f;
    const float lo = ::ga2::floatFromBits(loBits);
    const float hi = ::ga2::floatFromBits(hiBits);
    return static_cast<float>(x / 16) * ((hi - lo) / 15.0f) + lo;
}

void runAround(R5900Context &ctx, RampFn fn, uint32_t entry, uint32_t callee, uint32_t jumpOffset, uint32_t loBits,
               uint32_t hiBits, int32_t x)
{
    resetContext(ctx);
    for (unsigned r = 1; r < 32u; ++r)
        ctx.r[r] = _mm_set_epi64x(static_cast<int64_t>(0x8877665544330000ull + r),
                                  static_cast<int64_t>(0xabcdef0000000000ull + r));
    set(ctx, 29u, kStack);
    set(ctx, 31u, kRa);
    set(ctx, 4u, static_cast<uint64_t>(static_cast<int64_t>(x)));
    ctx.pc = entry;
    ctx.branch_pc = 0x76543210u;
    const uint64_t untouched16 = low(ctx.r[16]);
    const uint64_t untouched23 = low(ctx.r[23]);

    const float actual = fn(x);
    const float expected = expectedAround(x, loBits, hiBits);
    GA2T_CHECK(std::bit_cast<uint32_t>(actual) == std::bit_cast<uint32_t>(expected));
    GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kRa));
    const int32_t s = static_cast<int32_t>(static_cast<uint32_t>(x) - 0x80u);
    constexpr uint32_t returnOffset = 0xa4u;
    const bool lower = s < -0x28;
    const bool upper = 0x28 < s;
    const bool center = !lower && !upper;
    GA2T_CHECK(ctx.branch_pc == (center ? callee + 0x68u : callee + returnOffset));
    const int32_t adjustedS = lower && s == -0x80 ? -0x7f : s;
    const int32_t v = lower ? adjustedS + 0x28 : s - 0x28;
    const int32_t resultQuotient = center ? v : v / 16;
    const int32_t expectedA3 = adjustedS;
    const uint64_t expectedV1 =
        lower ? (static_cast<uint64_t>(static_cast<int64_t>(s)) ^ static_cast<uint64_t>(static_cast<int64_t>(-0x80)))
              : static_cast<uint64_t>(static_cast<int64_t>(-0x80));
    GA2T_CHECK(low(ctx.r[2]) == static_cast<uint64_t>(static_cast<int64_t>(resultQuotient)));
    GA2T_CHECK(low(ctx.r[3]) == expectedV1);
    GA2T_CHECK(low(ctx.r[4]) == (lower ? static_cast<uint64_t>(static_cast<int64_t>(-0x7f)) : (upper ? 1u : 0u)));
    GA2T_CHECK(low(ctx.r[1]) == hiBits);
    GA2T_CHECK(low(ctx.r[5]) == 0x28u && low(ctx.r[6]) == 16u);
    GA2T_CHECK(low(ctx.r[7]) == static_cast<uint64_t>(static_cast<int64_t>(expectedA3)));
    for (unsigned reg : {1u, 2u, 3u, 4u, 5u, 6u, 7u, 29u, 31u})
        GA2T_CHECK(high(ctx.r[reg]) == 0x8877665544330000ull + reg);
    GA2T_CHECK(static_cast<int64_t>(ctx.lo) == (center ? 5 : resultQuotient));
    GA2T_CHECK(static_cast<int64_t>(ctx.hi) == (center ? 7 : v % 16));
    GA2T_CHECK(!ctx.in_delay_slot);
    const __m128i expectedRa = _mm_set_epi64x(0x887766554433001full, static_cast<int64_t>(kRa));
    const __m128i expectedSp = _mm_set_epi64x(0x887766554433001dull, kStack);
    GA2T_CHECK(low(ctx.r[29]) == kStack && std::memcmp(&ctx.r[29], &expectedSp, sizeof(expectedSp)) == 0);
    GA2T_CHECK(std::memcmp(&ctx.r[31], &expectedRa, sizeof(expectedRa)) == 0);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kRa);
    GA2T_CHECK(low(ctx.r[16]) == untouched16 && low(ctx.r[23]) == untouched23);
    const float expectedLo = lower ? -::ga2::floatFromBits(loBits) : ::ga2::floatFromBits(loBits);
    GA2T_CHECK(std::bit_cast<uint32_t>(ctx.f[12]) == std::bit_cast<uint32_t>(expectedLo));
    GA2T_CHECK(std::bit_cast<uint32_t>(ctx.f[13]) ==
               std::bit_cast<uint32_t>((::ga2::floatFromBits(hiBits) - ::ga2::floatFromBits(loBits)) / 5.0f));
    GA2T_CHECK(std::bit_cast<uint32_t>(ctx.f[0]) == std::bit_cast<uint32_t>(actual));
}

void runAbove(R5900Context &ctx, RampFn fn, uint32_t entry, uint32_t callee, uint32_t jumpOffset, uint32_t returnOffset,
              uint32_t loBits, uint32_t hiBits, uint32_t fallbackBits, int32_t x)
{
    resetContext(ctx);
    for (unsigned r = 1; r < 32u; ++r)
        ctx.r[r] = _mm_set_epi64x(static_cast<int64_t>(0x8877665544330000ull + r),
                                  static_cast<int64_t>(0xabcdef0000000000ull + r));
    set(ctx, 29u, kStack);
    set(ctx, 31u, kRa);
    set(ctx, 4u, static_cast<uint64_t>(static_cast<int64_t>(x)));
    ctx.pc = entry;
    ctx.branch_pc = 0x76543210u;

    const float actual = fn(x);
    const float expected = expectedAbove(x, loBits, hiBits, fallbackBits);
    GA2T_CHECK(std::bit_cast<uint32_t>(actual) == std::bit_cast<uint32_t>(expected));
    GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kRa));
    GA2T_CHECK(!ctx.in_delay_slot);
    const __m128i expectedRa = _mm_set_epi64x(0x887766554433001full, static_cast<int64_t>(kRa));
    const __m128i expectedSp = _mm_set_epi64x(0x887766554433001dull, kStack);
    GA2T_CHECK(low(ctx.r[29]) == kStack && std::memcmp(&ctx.r[29], &expectedSp, sizeof(expectedSp)) == 0);
    GA2T_CHECK(std::memcmp(&ctx.r[31], &expectedRa, sizeof(expectedRa)) == 0);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kRa);
    if (x >= 0xff)
    {
        GA2T_CHECK(ctx.branch_pc == entry + returnOffset);
        GA2T_CHECK(low(ctx.r[1]) == fallbackBits);
        GA2T_CHECK(low(ctx.r[2]) == 0u);
        GA2T_CHECK(low(ctx.r[4]) == static_cast<uint64_t>(static_cast<int64_t>(x)));
        GA2T_CHECK(low(ctx.r[5]) == 0xabcdef0000000005ull);
        GA2T_CHECK(std::bit_cast<uint32_t>(ctx.f[12]) == 0u && std::bit_cast<uint32_t>(ctx.f[13]) == 0u);
        for (unsigned reg : {1u, 2u, 4u, 5u, 6u, 7u, 29u, 31u})
            GA2T_CHECK(high(ctx.r[reg]) == 0x8877665544330000ull + reg);
        GA2T_CHECK(std::bit_cast<uint32_t>(ctx.f[0]) == fallbackBits);
    }
    else
    {
        GA2T_CHECK(ctx.branch_pc == (x <= 0 ? entry + jumpOffset : callee + 0x74u));
        GA2T_CHECK(low(ctx.r[1]) == hiBits);
        GA2T_CHECK(low(ctx.r[2]) == 15u && low(ctx.r[3]) == static_cast<uint64_t>(static_cast<int64_t>(x)));
        GA2T_CHECK(low(ctx.r[4]) == static_cast<uint64_t>(static_cast<int64_t>(x <= 0 ? x : x / 16)));
        GA2T_CHECK(low(ctx.r[5]) == (x > 0 ? 1u : 0u) && low(ctx.r[6]) == 16u);
        for (unsigned reg : {1u, 2u, 3u, 4u, 5u, 6u, 7u, 29u, 31u})
            GA2T_CHECK(high(ctx.r[reg]) == 0x8877665544330000ull + reg);
        GA2T_CHECK(static_cast<int64_t>(ctx.lo) == (x > 0 ? x / 16 : 15));
        GA2T_CHECK(static_cast<int64_t>(ctx.hi) == (x > 0 ? x % 16 : 15));
        GA2T_CHECK(std::bit_cast<uint32_t>(ctx.f[12]) == loBits);
        GA2T_CHECK(std::bit_cast<uint32_t>(ctx.f[13]) ==
                   std::bit_cast<uint32_t>((::ga2::floatFromBits(hiBits) - ::ga2::floatFromBits(loBits)) / 15.0f));
        GA2T_CHECK(std::bit_cast<uint32_t>(ctx.f[0]) == std::bit_cast<uint32_t>(actual));
    }
}

void testAll(R5900Context &ctx)
{
    constexpr uint32_t aroundCallee[]{0x00123810u, 0x00123aa8u, 0x00123890u, 0x00123aa8u, 0x00123aa8u};
    constexpr uint32_t aboveCallee[]{0x001238c0u, 0x00123b58u, 0x00123940u, 0x00123b58u, 0x00123b58u};
    constexpr int32_t aroundValues[]{-1, 0, 87, 88, 128, 168, 169, INT32_MIN};
    constexpr int32_t aboveValues[]{INT32_MIN, -1, 0, 1, 16, 254, 255, 256};
    constexpr uint32_t aroundEntries[5][4]{{0x001f02a8u, 0x001aa518u, 0x0016b440u, 0x001a5128u},
                                           {0x002096d0u, 0x001b8550u, 0x00175e60u, 0x001b2b00u},
                                           {0x001f1d60u, 0x001abfb8u, 0x0016cee0u, 0x001a6bc8u},
                                           {0x00215cf8u, 0x001bdfb8u, 0x00179b20u, 0x001b85b8u},
                                           {0x0020a430u, 0x001b90e8u, 0x00176980u, 0x001b3698u}};
    constexpr uint32_t aboveEntries[5][3]{{0x0016b4a8u, 0x001a5190u, 0x001a7140u},
                                          {0x00175ec8u, 0x001b2b68u, 0x001b4a78u},
                                          {0x0016cf48u, 0x001a6c30u, 0x001a8be0u},
                                          {0x00179b88u, 0x001b8620u, 0x001ba530u},
                                          {0x001769e8u, 0x001b3700u, 0x001b5610u}};
    constexpr uint32_t aroundLo[]{0x41000000u, 0x3f800000u, 0x3b03126eu, 0x3b03126eu};
    constexpr uint32_t aroundHi[]{0x42200000u, 0x41800000u, 0x3d54fdf3u, 0x3d54fdf3u};
    constexpr RampFn aroundFns[]{C03861, C02688, C01842, C02635};
    constexpr RampFn aboveFns[]{C01843, C02636, C02658};
    constexpr uint32_t aboveLo[]{0x3e000000u, 0x3e000000u, 0x3cccccccu};
    constexpr uint32_t aboveHi[]{0x3f800000u, 0x3f800000u, 0x3e000000u};
    constexpr uint32_t fallback[]{0x40000000u, 0x40000000u, 0x3e800000u};
    constexpr uint32_t jumpOffset[]{0x2cu, 0x2cu, 0x30u};

    constexpr unsigned disc = GA2_DISC;
    {
        for (unsigned fn = 0; fn < 4u; ++fn)
        {
            for (int32_t x : aroundValues)
            {
                const uint32_t lo = aroundLo[fn];
                const uint32_t hi = aroundHi[fn];
                const uint32_t offset = fn < 2u ? 0x24u : 0x2cu;
                runAround(ctx, aroundFns[fn], aroundEntries[disc][fn], aroundCallee[disc], offset, lo, hi, x);
            }
        }
        for (unsigned fn = 0; fn < 3u; ++fn)
        {
            for (int32_t x : aboveValues)
                runAbove(ctx, aboveFns[fn], aboveEntries[disc][fn], aboveCallee[disc], jumpOffset[fn], 0x44u,
                         aboveLo[fn], aboveHi[fn], fallback[fn], x);
        }
    }
}
} // namespace

int runWCallQ1()
{
    const int before = counters().failures;
    struct EnvRestore
    {
        uint8_t *arena = ::ga2::g_arena;
        ::ga2::Env env = ::ga2::g_env;
        ~EnvRestore()
        {
            ::ga2::g_env = env;
            ::ga2::g_arena = arena;
        }
    } restore;
    installArena();
    auto &ctx = installContext();
    testAll(ctx);
    return counters().failures - before;
}
GA2T_REGISTER(runWCallQ1);
} // namespace tests
GA2_END_DISC_NS
