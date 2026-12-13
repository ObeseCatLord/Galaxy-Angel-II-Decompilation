#include "ga2gen.h"

#include "test_support.h"

GA2_BEGIN_DISC_NS

namespace tests
{
    int runWakeupThread()
    {
        using ::ga2test::counters;
        const int before = counters().failures;
        PS2Runtime runtime;
        const bool initialized = runtime.memory().initialize();
        GA2T_CHECK(initialized);
        if (!initialized)
            return counters().failures - before;

        uint8_t *const rdram = runtime.memory().getRDRAM();
        R5900Context ctx{};
        runtime.eeScheduler().reset(rdram, ctx);
        ctx.r[29] = _mm_cvtsi64_si128(0x01ff0000);
        EeThreadCreateParams params{};
        params.entry = 0x00102000u;
        params.stack = 0x01f00000u;
        params.stackSize = 0x4000u;
        params.priority = 127;
        const int target = runtime.eeScheduler().createThread(params);
        GA2T_CHECK(target > 0);
        if (target <= 0)
            return counters().failures - before;

        constexpr int64_t upper = 0x14567890abcdef01ll;
        constexpr uint32_t returnPc = 0x00108000u;
        const auto check = [&](int id, int expect) {
            const int64_t input = 0x1234567800000000ll | static_cast<uint32_t>(id);
            ctx.pc = kAddr_WakeupThread;
            ctx.r[2] = _mm_set_epi64x(upper, -1);
            ctx.r[3] = _mm_set_epi64x(upper, -2);
            ctx.r[4] = _mm_set_epi64x(upper, input);
            ctx.r[31] = _mm_set_epi64x(upper, returnPc);
            const uint64_t cycles = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<&WakeupThread, 0u>(rdram, &ctx, &runtime);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2]) == expect);
            GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[2], 8)) == 0);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == 0x33);
            GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[3], 8)) == upper);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[4]) == input);
            GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[4], 8)) == upper);
            GA2T_CHECK(ctx.pc == returnPc);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == cycles);
        };

        check(0, -406); // illegal thread ID
        check(0x7fffffff, -407); // unknown thread
        check(target, -413); // dormant thread
        GA2T_CHECK(runtime.eeScheduler().startThread(target, 0u, ctx, false) == 0);
        check(target, 0);
        GA2T_CHECK(runtime.eeScheduler().thread(target)->wakeupCount == 1u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWakeupThread);
}

GA2_END_DISC_NS
