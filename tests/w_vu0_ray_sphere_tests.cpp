#include "ga2gen.h"

#include "ga2/vu0.h"
#include "runtime/ee_scheduler.h"
#include "test_support.h"

#include <array>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        using Vector = std::array<float, 4>;
        constexpr uint32_t kOutput = 0x00711000u, kCenter = 0x00712000u;
        constexpr uint32_t kOrigin = 0x00713000u, kDirection = 0x00714000u;
        constexpr uint32_t kSp = 0x01fe0000u, kReturn = 0x00100200u;
        constexpr uint64_t kUpper = 0x3322000000000000ull;
        constexpr Vector kCanary{91.f, 92.f, 93.f, 94.f};
        constexpr Vector kOriginPoint{0.f, 0.f, 0.f, 5.f};
        constexpr Vector kUnitDirection{1.f, 0.f, 0.f, 0.f};

        struct TestCase
        {
            float centerX, centerY, outwardX, discriminantOrDistance, sqrtOrSquaredOffset;
            bool hit, outputAliasesOrigin;
        };

        constexpr TestCase kCases[]{
            {5.f, 0.f, 3.f, 3.f, 2.f, true, false},
            {5.f, 0.f, 6.f, 3.f, 2.f, true, true},
            {5.f, 2.f, 5.f, 5.f, 0.f, true, false},
            {5.f, 3.f, 0.f, -5.f, 34.f, false, false},
            {-5.f, 0.f, 0.f, -7.f, 2.f, false, false},
        };

        __m128 lanes(const Vector &values) { return _mm_loadu_ps(values.data()); }

        bool same(__m128 value, const Vector &expected)
        {
            const __m128i equal = _mm_cmpeq_epi32(_mm_castps_si128(value), _mm_castps_si128(lanes(expected)));
            return _mm_movemask_epi8(equal) == 0xffff;
        }

        uint64_t low(const R5900Context &ctx, unsigned r)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[r]));
        }
    }

    int runVu0RaySphere()
    {
        const int before = counters().failures;
        installArena();
        PS2Runtime runtime;
        for (const TestCase &test : kCases)
        {
            ::ga2::vu0::sqc2(kOrigin, lanes(kOriginPoint));
            ::ga2::vu0::sqc2(kCenter, lanes({test.centerX, test.centerY, 0.f, 9.f}));
            ::ga2::vu0::sqc2(kDirection, lanes({2.f, 0.f, 0.f, 17.f}));
            ::ga2::vu0::sqc2(kOutput, lanes(kCanary));
            ::ga2::vu0::sqc2(kOutput + 0x10u, lanes(kCanary));
            const uint32_t output = test.outputAliasesOrigin ? kOrigin : kOutput;

            R5900Context ctx{};
            for (unsigned reg = 1; reg < 32; ++reg)
                ctx.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kUpper + reg), 0x23500000u + reg);
            // All four VU accesses align their 128-bit addresses down as the generated operations do.
            ::ga2::abi::setScalarReg(ctx.r[4], output + 3u);
            ::ga2::abi::setScalarReg(ctx.r[5], kCenter + 5u);
            ::ga2::abi::setScalarReg(ctx.r[6], kOrigin + 7u);
            ::ga2::abi::setScalarReg(ctx.r[7], kDirection + 9u);
            ::ga2::abi::setScalarReg(ctx.r[29], kSp);
            ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
            ctx.f[12] = 2.f;
            ctx.fcr31 = 0x01800021u;
            ctx.vu0_vf[0] = lanes({0.f, 0.f, 0.f, 1.f});
            ctx.vu0_acc = lanes(kCanary);
            ctx.pc = kAddr_Common_RaySphereNearIntersection_C00070;
            const uint64_t cycleStart = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<&Common_RaySphereNearIntersection_C00070, 0u>(::ga2::g_arena, &ctx, &runtime);

            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == cycleStart);
            GA2T_CHECK(low(ctx, 2) == (test.hit ? 1u : 0u) && low(ctx, 29) == kSp);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Common_RaySphereNearIntersection_C00070 + 0xe4u &&
                       !ctx.in_delay_slot);
            GA2T_CHECK(ctx.f[0] == test.discriminantOrDistance && ctx.f[1] == test.sqrtOrSquaredOffset);
            GA2T_CHECK(ctx.f[2] == -test.centerX && ctx.f[3] == 0.f && ctx.f[12] == 4.f);
            GA2T_CHECK(ctx.fcr31 == (test.hit ? 0x01000021u : 0x01800021u));
            GA2T_CHECK(same(ctx.vu0_acc, kCanary) && same(ctx.vu0_vf[6], kUnitDirection) && ctx.vu0_q == 0.5f);
            GA2T_CHECK(same(::ga2::vu0::lqc2(kDirection), kUnitDirection));
            const Vector diff{-test.centerX, test.centerY != 0.f ? -test.centerY : 0.f, 0.f, 5.f};
            GA2T_CHECK(same(::ga2::vu0::lqc2(kSp - 0x10u), diff));
            if (test.hit)
            {
                const Vector intersection{test.outwardX, 0.f, 0.f, 0.f};
                GA2T_CHECK(same(::ga2::vu0::lqc2(output), intersection) && same(ctx.vu0_vf[4], intersection));
                const Vector lateOrigin = test.outputAliasesOrigin ? Vector{test.discriminantOrDistance, 0.f, 0.f, 0.f} : kOriginPoint;
                GA2T_CHECK(same(ctx.vu0_vf[5], lateOrigin));
                GA2T_CHECK(low(ctx, 25) == ::ga2::vu0::bits(test.discriminantOrDistance));
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[25], 8))) ==
                           (static_cast<uint64_t>(::ga2::vu0::bits(5.f)) << 32));
            }
            else
            {
                GA2T_CHECK(same(::ga2::vu0::lqc2(output), kCanary) && same(ctx.vu0_vf[5], diff));
                const Vector dot{test.centerX * test.centerX + test.centerY * test.centerY,
                                 test.centerY * test.centerY, 0.f, 5.f};
                GA2T_CHECK(same(ctx.vu0_vf[4], dot) && same(_mm_castsi128_ps(ctx.r[25]), dot));
            }
            GA2T_CHECK(same(::ga2::vu0::lqc2(kOutput + 0x10u), kCanary));
            for (unsigned reg = 1; reg < 32; ++reg)
                if (reg != 25u)
                    GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[reg], 8))) == kUpper + reg);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runVu0RaySphere);
}
GA2_END_DISC_NS
