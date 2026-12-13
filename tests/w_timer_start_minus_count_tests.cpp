#include "ga2gen.h"
#include "runtime/ee_scheduler.h"

#include "test_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t kSlot = 0x00100000u, kReturn = 0x00100100u;
        constexpr int64_t kHandle = (static_cast<int64_t>(kSlot) << 4) | 17;
        constexpr uint64_t kUpper = 0x1234000000000000ull, kSeed = 0xfedc000000000000ull;
        constexpr uint64_t kCount = 0x9000000000000008ull, kStart = 0x1000000000000002ull;

        struct TestCase
        {
            int64_t handle;
            int32_t generation;
            uint32_t flags;
            uint64_t result, v1;
            uint32_t jr;
        };

        constexpr TestCase kCases[]{
            {kHandle - 0x100000000ll, 17, 1, ~uint64_t{0}, kSeed + 3u, 0x1cu},
            {kHandle, -1, 1, ~uint64_t{0}, ~uint64_t{0}, 0x1cu},
            {kHandle, 17, 4, 0, 17, 0x40u},
            {kHandle + 0x100000000ll, 17, 5, 0x7ffffffffffffffaull, kCount, 0x38u},
        };

        uint64_t low(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }
    }

    int runTimerStartMinusCount()
    {
        const int before = counters().failures;
        installArena();
        PS2Runtime runtime;
        for (const TestCase &test : kCases)
        {
            ::ga2::store<int32_t>(kSlot + 8u, test.generation);
            ::ga2::store<uint32_t>(kSlot + 0xcu, test.flags);
            ::ga2::store<uint64_t>(kSlot + 0x10u, kStart);
            ::ga2::store<uint64_t>(kSlot + 0x18u, kCount);
            R5900Context ctx{};
            for (unsigned reg = 1; reg < 32; ++reg)
                ctx.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kUpper + reg), static_cast<int64_t>(kSeed + reg));
            ::ga2::abi::setScalarReg(ctx.r[4], static_cast<uint64_t>(test.handle));
            ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
            ctx.pc = kAddr_Timer_GetStartMinusCount_C06014;
            ctx.branch_pc = 0xdead0u;
            ctx.in_delay_slot = true;
            const uint64_t cycles = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<&Timer_GetStartMinusCount_C06014, 0u>(::ga2::g_arena, &ctx, &runtime);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == cycles);
            GA2T_CHECK(low(ctx, 2) == test.result && low(ctx, 3) == test.v1 && low(ctx, 5) == kSlot);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Timer_GetStartMinusCount_C06014 + test.jr &&
                       !ctx.in_delay_slot);
            for (unsigned reg = 1; reg < 32; ++reg)
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[reg], 8))) == kUpper + reg);
            GA2T_CHECK(low(ctx, 4) == static_cast<uint64_t>(test.handle));
            GA2T_CHECK(::ga2::load<uint64_t>(kSlot + 0x10u) == kStart &&
                       ::ga2::load<uint64_t>(kSlot + 0x18u) == kCount);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runTimerStartMinusCount);
}
GA2_END_DISC_NS
