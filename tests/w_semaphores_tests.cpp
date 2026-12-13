#include "ga2gen.h"

#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS

namespace tests
{
    namespace
    {
        template<auto Function>
        int32_t callSemaphore(uint8_t *rdram, R5900Context &ctx, PS2Runtime &runtime)
        {
            ::ga2::abi::callin<Function, 0u>(rdram, &ctx, &runtime);
            return _mm_cvtsi128_si32(ctx.r[2]);
        }
    }

    int runSignalWaitSema()
    {
        using ::ga2test::counters;
        const int before = counters().failures;
        PS2Runtime runtime;
        const bool initialized = runtime.memory().initialize();
        GA2T_CHECK(initialized);
        if (!initialized)
            return counters().failures - before;

        uint8_t *const rdram = runtime.memory().getRDRAM();
        auto &scheduler = runtime.eeScheduler();
        R5900Context initial{};
        scheduler.reset(rdram, initial);
        scheduler.bindMainContextForSyscall(initial, rdram);
        R5900Context *const active = scheduler.currentContext();
        GA2T_CHECK(active != nullptr);
        if (!active)
            return counters().failures - before;
        R5900Context &ctx = *active;
        ctx.r[29] = _mm_cvtsi64_si128(0x01ff0000);
        constexpr int64_t upper = 0x14567890abcdef01ll;
        constexpr uint32_t returnPc = 0x00108000u;
        const int id = scheduler.createSemaphore(0, 1, 0u, 0u);
        const uint64_t input = 0x1234567800000000ull | static_cast<uint32_t>(id);
        GA2T_CHECK(id > 0);
        if (id <= 0)
            return counters().failures - before;

        ctx.pc = kAddr_SignalSema;
        ctx.r[2] = _mm_set_epi64x(upper, -1);
        ctx.r[3] = _mm_set_epi64x(upper, -2);
        ctx.r[4] = _mm_set_epi64x(upper, static_cast<int64_t>(input));
        ctx.r[31] = _mm_set_epi64x(upper, returnPc);
        ::ga2::abi::callin<&SignalSema, 0u>(rdram, &ctx, &runtime);
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2]) == id);
        GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[2], 8)) == 0);
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == 0x42);
        GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[3], 8)) == upper);
        GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[4])) == input);
        GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[4], 8)) == upper);
        GA2T_CHECK(ctx.pc == returnPc);
        GA2T_CHECK(scheduler.semaphore(id)->count == 1);

        ctx.pc = kAddr_WaitSema;
        ctx.r[2] = _mm_set_epi64x(upper, -1);
        ctx.r[3] = _mm_set_epi64x(upper, -2);
        ctx.r[4] = _mm_set_epi64x(upper, static_cast<int64_t>(input));
        ctx.r[31] = _mm_set_epi64x(upper, returnPc);
        ::ga2::abi::callin<&WaitSema, 0u>(rdram, &ctx, &runtime);
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2]) == id);
        GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[2], 8)) == 0);
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == 0x44);
        GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[3], 8)) == upper);
        GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[4])) == input);
        GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[4], 8)) == upper);
        GA2T_CHECK(ctx.pc == returnPc);
        GA2T_CHECK(scheduler.semaphore(id)->count == 0);

        // CreateSema consumes the SDK EE descriptor from a0, returns its id in v0, and leaves
        // the other argument registers (including their vector high lanes) untouched.
        constexpr uint32_t param = 0x00180000u;
        const uint32_t descriptor[6] = {0x11111111u, 2u, 1u, 0x22222222u, 0x55667788u, 0x99aabbccu};
        std::memcpy(rdram + param, descriptor, sizeof(descriptor));
        ctx.pc = kAddr_CreateSema;
        ctx.r[2] = _mm_set_epi64x(upper, -1);
        ctx.r[3] = _mm_set_epi64x(upper, -2);
        ctx.r[4] = _mm_set_epi64x(upper, 0x1234567800180000ll);
        ctx.r[5] = _mm_set_epi64x(upper + 1, 0x51515151);
        ctx.r[6] = _mm_set_epi64x(upper + 2, 0x62626262);
        ctx.r[7] = _mm_set_epi64x(upper + 3, 0x73737373);
        ctx.r[31] = _mm_set_epi64x(upper, returnPc);
        const int created = callSemaphore<&CreateSema>(rdram, ctx, runtime);
        const auto *createdSema = scheduler.semaphore(created);
        GA2T_CHECK(created > 0);
        GA2T_CHECK(createdSema != nullptr);
        if (createdSema)
        {
            GA2T_CHECK(createdSema->count == 1);
            GA2T_CHECK(createdSema->maxCount == 2);
            GA2T_CHECK(createdSema->attr == 0x55667788u);
            GA2T_CHECK(createdSema->option == 0x99aabbccu);
        }
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2]) == created);
        GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[2], 8)) == 0);
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == 0x40);
        GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[3], 8)) == upper);
        for (unsigned reg = 4; reg <= 7; ++reg)
        {
            GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[reg], 8)) == upper + static_cast<int64_t>(reg - 4u));
            if (reg != 4)
                GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[reg]) == 0x51515151 + (reg - 5u) * 0x11111111u);
        }
        GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[4])) == param);
        GA2T_CHECK(ctx.pc == returnPc);

        ctx.pc = kAddr_CreateSema;
        ctx.r[4] = _mm_set_epi64x(upper, 0);
        ctx.r[31] = _mm_set_epi64x(upper, returnPc);
        GA2T_CHECK(callSemaphore<&CreateSema>(rdram, ctx, runtime) == -1);
        GA2T_CHECK(scheduler.semaphore(created + 1) == nullptr);
        const uint32_t maxAndInitialCount[2] = {2u, 1u};
        std::memcpy(rdram + param + 0x04u, maxAndInitialCount, sizeof(maxAndInitialCount));
        ctx.pc = kAddr_CreateSema;
        ctx.r[4] = _mm_set_epi64x(upper, param);
        ctx.r[31] = _mm_set_epi64x(upper, returnPc);
        const int createdAfterInvalid = callSemaphore<&CreateSema>(rdram, ctx, runtime);
        GA2T_CHECK(createdAfterInvalid == created + 1);

        // DeleteSema removes its object exactly once; deleting an absent ID returns KE_UNKNOWN_SEMID.
        ctx.pc = kAddr_DeleteSema;
        ctx.r[2] = _mm_set_epi64x(upper, -1);
        ctx.r[3] = _mm_set_epi64x(upper, -2);
        ctx.r[4] = _mm_set_epi64x(upper, created);
        ctx.r[31] = _mm_set_epi64x(upper, returnPc);
        const int deleted = callSemaphore<&DeleteSema>(rdram, ctx, runtime);
        GA2T_CHECK(deleted == created);
        GA2T_CHECK(scheduler.semaphore(created) == nullptr);
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == 0x41);
        GA2T_CHECK(ctx.pc == returnPc);
        ctx.pc = kAddr_DeleteSema;
        ctx.r[4] = _mm_set_epi64x(upper, created);
        ctx.r[31] = _mm_set_epi64x(upper, returnPc);
        GA2T_CHECK(callSemaphore<&DeleteSema>(rdram, ctx, runtime) == -408);
        GA2T_CHECK(scheduler.semaphore(created) == nullptr);
        ctx.pc = kAddr_DeleteSema;
        ctx.r[4] = _mm_set_epi64x(upper, createdAfterInvalid);
        ctx.r[31] = _mm_set_epi64x(upper, returnPc);
        GA2T_CHECK(callSemaphore<&DeleteSema>(rdram, ctx, runtime) == createdAfterInvalid);
        GA2T_CHECK(scheduler.semaphore(createdAfterInvalid) == nullptr);

        // iSignalSema uses the signed ADDIU value -0x43 in v1, and a second signal at max
        // returns KE_SEMA_OVF without changing the semaphore count again.
        const int interruptId = scheduler.createSemaphore(0, 1, 0u, 0u);
        ctx.pc = kAddr_iSignalSema;
        ctx.r[4] = _mm_set_epi64x(upper, createdAfterInvalid);
        ctx.r[31] = _mm_set_epi64x(upper, returnPc);
        GA2T_CHECK(callSemaphore<&iSignalSema>(rdram, ctx, runtime) == -408);
        GA2T_CHECK(scheduler.semaphore(interruptId)->count == 0);
        for (int attempt = 0; attempt != 2; ++attempt)
        {
            ctx.pc = kAddr_iSignalSema;
            ctx.r[2] = _mm_set_epi64x(upper, -1);
            ctx.r[3] = _mm_set_epi64x(upper, -2);
            ctx.r[4] = _mm_set_epi64x(upper, interruptId);
            ctx.r[5] = _mm_set_epi64x(upper + 1, 0x51515151);
            ctx.r[6] = _mm_set_epi64x(upper + 2, 0x62626262);
            ctx.r[7] = _mm_set_epi64x(upper + 3, 0x73737373);
            ctx.r[31] = _mm_set_epi64x(upper, returnPc);
            const int signalResult = callSemaphore<&iSignalSema>(rdram, ctx, runtime);
            GA2T_CHECK(signalResult == (attempt == 0 ? interruptId : -420));
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == -0x43);
            GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[3], 8)) == upper);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[5]) == 0x51515151);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[6]) == 0x62626262);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[7]) == 0x73737373);
            GA2T_CHECK(ctx.pc == returnPc);
            const auto *interruptSema = scheduler.semaphore(interruptId);
            GA2T_CHECK(interruptSema != nullptr);
            if (interruptSema)
                GA2T_CHECK(interruptSema->count == 1);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runSignalWaitSema);
}

GA2_END_DISC_NS
