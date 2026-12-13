// Runtime-backed art-free checks for iGetTimerSystemTime's timer-2 reads and scalar register effects.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t27.h"
#include "ga2/ee.h"
#include "ps2_runtime.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <array>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kTimer2Count = 0x10001000u;
        constexpr uint32_t kTimer2Mode = 0x10001010u;
        constexpr uint32_t kTimer2StartCount = 0x1234u;
        constexpr uint64_t kReturnPc = 0x00123450u;
        constexpr uint64_t kRegLow = 0x1111222233330000ull;
        constexpr uint64_t kRegHigh = 0xaaaabbbbcccc0000ull;

        uint64_t regLow(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }

        uint64_t sign32(uint32_t value)
        {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        }

        void setLow(R5900Context &ctx, unsigned reg, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[reg], value);
        }

        uint64_t highLane(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[reg], 8)));
        }

        uint32_t highCounterLui()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            return 0x2du;
#elif GA2_DISC_IS(EIGOU_1)
            return 0x30u;
#else
            return 0x2fu;
#endif
        }

        void seedContext(R5900Context &ctx)
        {
            for (unsigned i = 1; i < 32; ++i)
                ctx.r[i] = _mm_set_epi64x(static_cast<int64_t>(kRegHigh | i), static_cast<int64_t>(kRegLow | i));
            setLow(ctx, 31, kReturnPc);
            ctx.pc = kAddr_iGetTimerSystemTime;
            ctx.branch_pc = 0x00111110u;
        }

        int checkMode(PS2Runtime &runtime, uint8_t *ram, uint32_t clockMode, uint32_t overflow)
        {
            const int failuresBefore = counters().failures;
            const uint64_t counter = overflow != 0u ? 0x00000000ffffffffull : 0xfedcba9876543210ull;
            std::memcpy(ram + kData_Data_D01288_t27, &counter, sizeof(counter));

            R5900Context ctx{};
            seedContext(ctx);
            runtime.eeScheduler().reset(ram, ctx);
            runtime.eeScheduler().bindMainContextForSyscall(ctx, ram);
            R5900Context *const active = runtime.eeScheduler().currentContext();
            GA2T_CHECK(active != nullptr);
            if (active == nullptr)
                return counters().failures - failuresBefore;

            const uint32_t modeConfig = clockMode | (overflow != 0u ? 0x280u : 0u);
            GA2T_CHECK(runtime.memory().writeIORegister(kTimer2Mode, modeConfig | 0xc00u)); // clear both sticky status flags
            GA2T_CHECK(runtime.memory().writeIORegister(kTimer2Count, overflow != 0u ? 0xffffu : kTimer2StartCount));
            if (overflow != 0u)
                runtime.eeScheduler().accountCycles(20000u); // at least one tick, including clock selector 3

            const uint32_t mode = runtime.memory().readIORegister(kTimer2Mode);
            const uint32_t count = runtime.memory().readIORegister(kTimer2Count);
            const uint32_t expectedOverflow = (mode & 0x800u) != 0u ? 1u : 0u;
            GA2T_CHECK(expectedOverflow == overflow);
            const uint64_t expectedCounter = counter + expectedOverflow;
            const uint32_t shift = clockMode == 0u ? 0u : (2u << clockMode);
            const uint64_t expected = (static_cast<uint64_t>(count) | (expectedCounter << 16)) << shift;

            ::ga2::abi::callin<&iGetTimerSystemTime, 0u>(ram, active, &runtime);

            GA2T_CHECK(regLow(*active, 2) == expected);
            GA2T_CHECK(regLow(*active, 3) == sign32(0x10001000u));
            GA2T_CHECK(regLow(*active, 4) == sign32(highCounterLui() << 16));
            GA2T_CHECK(regLow(*active, 8) == clockMode);
            GA2T_CHECK(regLow(*active, 9) == shift);
            GA2T_CHECK(regLow(*active, 10) == (expectedCounter << 16));
            GA2T_CHECK(active->pc == kReturnPc);
            GA2T_CHECK(active->branch_pc == kAddr_iGetTimerSystemTime + 0x1cu);
            GA2T_CHECK(!active->in_delay_slot);
            for (unsigned i = 1; i < 32; ++i)
            {
                GA2T_CHECK(highLane(*active, i) == (kRegHigh | i));
                if (i != 2u && i != 3u && i != 4u && i != 8u && i != 9u && i != 10u)
                    GA2T_CHECK(regLow(*active, i) == (i == 31u ? kReturnPc : (kRegLow | i)));
            }
            return counters().failures - failuresBefore;
        }
    }

    int runWT27TimerSystemTime()
    {
        const int failuresBefore = counters().failures;
        PS2Runtime runtime;
        const bool initialized = runtime.memory().initialize();
        GA2T_CHECK(initialized);
        if (!initialized)
            return counters().failures - failuresBefore;
        uint8_t *const ram = runtime.memory().getRDRAM();
        for (uint32_t mode = 0; mode != 4u; ++mode)
        {
            checkMode(runtime, ram, mode, 0u);
            checkMode(runtime, ram, mode, 1u);
        }
        return counters().failures - failuresBefore;
    }
    GA2T_REGISTER(runWT27TimerSystemTime);
}
GA2_END_DISC_NS
