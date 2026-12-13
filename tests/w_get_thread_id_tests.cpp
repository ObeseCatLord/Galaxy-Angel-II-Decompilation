#include "ga2gen.h"

#include "test_support.h"

GA2_BEGIN_DISC_NS

namespace tests
{
    int runGetThreadId()
    {
        const int before = ::ga2test::counters().failures;
        PS2Runtime runtime;
        const bool initialized = runtime.memory().initialize();
        GA2T_CHECK(initialized);
        if (!initialized)
            return ::ga2test::counters().failures - before;

        uint8_t *const rdram = runtime.memory().getRDRAM();
        R5900Context ctx{};
        const uint32_t returnPc = 0x00108000u;
        constexpr int64_t highLane = 0x745236108193aabbll;
        runtime.eeScheduler().reset(rdram, ctx);
        runtime.eeScheduler().bindMainContextForSyscall(ctx, rdram);
        ctx.pc = kAddr_GetThreadId;
        ctx.r[2] = _mm_set_epi64x(highLane, -20);
        ctx.r[3] = _mm_set_epi64x(highLane, -30);
        ctx.r[4] = _mm_set_epi64x(highLane, 0x123456789abcdef0ll);
        ctx.r[5] = _mm_set_epi64x(highLane, 0x3210);
        ctx.r[29] = _mm_cvtsi64_si128(0x01ff0000);
        ctx.r[31] = _mm_cvtsi64_si128(returnPc);

        const uint64_t cycles = runtime.eeScheduler().eeCycleCount();
        const uint64_t epoch = runtime.eeScheduler().contextEpoch();
        const int id = runtime.eeScheduler().currentThreadId();
        GA2T_CHECK(id > 0);
        ::ga2::abi::callin<&GetThreadId, 0u>(rdram, &ctx, &runtime);
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2]) == id);
        GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[2], 8)) == 0);
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == 0x2f);
        GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[3], 8)) == highLane);
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[4]) == 0x123456789abcdef0ll);
        GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[4], 8)) == highLane);
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[5]) == 0x3210);
        GA2T_CHECK(ctx.pc == returnPc);
        GA2T_CHECK(runtime.eeScheduler().currentThreadId() == id);
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == cycles);
        GA2T_CHECK(runtime.eeScheduler().contextEpoch() == epoch);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runGetThreadId);
}

GA2_END_DISC_NS
