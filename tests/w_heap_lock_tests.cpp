#include "ga2gen.h"

#include "ga2/data_addr_heap_lock.h"
#include "runtime/ee_scheduler.h"
#include "test_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t kStack = 0x01fe0000u;
        constexpr uint32_t kReturn = 0x00101000u;
        constexpr uint32_t kReent = 0x007a0000u;
        constexpr uint64_t kSeed = 0x4545000000000000ull;

        uint64_t low(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }

        void seedCall(R5900Context &ctx, uint32_t entry)
        {
            for (unsigned reg = 1; reg < 32; ++reg)
                ctx.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kSeed + reg), reg);
            ::ga2::abi::setScalarReg(ctx.r[4], kReent);
            ::ga2::abi::setScalarReg(ctx.r[29], kStack);
            ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
            ctx.pc = entry;
            ctx.branch_pc = 0x00100990u;
        }

        void checkReturn(R5900Context &ctx, uint32_t lastBranch, bool hasSyscall)
        {
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == lastBranch && !ctx.in_delay_slot);
            GA2T_CHECK(low(ctx, 16) == 16u && low(ctx, 17) == 17u);
            GA2T_CHECK(low(ctx, 29) == kStack && low(ctx, 31) == kReturn);
            for (unsigned reg = 1; reg < 32; ++reg)
            {
                const uint64_t expectedHigh = hasSyscall && reg == 2u ? 0u : kSeed + reg;
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[reg], 8))) == expectedHigh);
            }
        }
    }

    int runHeapLock()
    {
        const int before = counters().failures;
        PS2Runtime runtime;
        const bool initialized = runtime.memory().initialize();
        GA2T_CHECK(initialized);
        if (!initialized)
            return counters().failures - before;
        uint8_t *const ram = runtime.memory().getRDRAM();
        auto &scheduler = runtime.eeScheduler();
        R5900Context initial{};
        scheduler.reset(ram, initial);
        scheduler.bindMainContextForSyscall(initial, ram);
        R5900Context *const active = scheduler.currentContext();
        GA2T_CHECK(active != nullptr);
        if (!active)
            return counters().failures - before;
        const uint32_t owner = static_cast<uint32_t>(scheduler.currentThreadId());
        const int semaId = scheduler.createSemaphore(1, 1, 0u, 0u);
        GA2T_CHECK(owner > 0u && semaId > 0);
        if (semaId <= 0)
            return counters().failures - before;

        uint8_t *const oldArena = ::ga2::g_arena;
        ::ga2::g_arena = ram;
        ::ga2::store<uint32_t>(kData_HeapLockOwner, 0xffffffffu);
        ::ga2::store<uint32_t>(kData_HeapLockDepth, 0u);
        ::ga2::store<uint32_t>(kData_HeapLockSema, static_cast<uint32_t>(semaId));

        for (unsigned attempt = 0; attempt < 2u; ++attempt)
        {
            seedCall(*active, kAddr_Libc_MallocLock);
            const uint64_t start = scheduler.eeCycleCount();
            ::ga2::abi::callin<&Libc_MallocLock, 0u>(ram, active, &runtime);
            checkReturn(*active, kAddr_Libc_MallocLock + 0x74u, true);
            GA2T_CHECK(scheduler.eeCycleCount() - start == (attempt == 0u ? 16u : 8u));
            GA2T_CHECK(scheduler.semaphore(semaId)->count == 0);
            GA2T_CHECK(::ga2::load<uint32_t>(kData_HeapLockOwner) == owner);
            GA2T_CHECK(::ga2::load<uint32_t>(kData_HeapLockDepth) == attempt + 1u);
            GA2T_CHECK(low(*active, 2) == attempt + 1u);
            GA2T_CHECK(low(*active, 4) == (attempt == 0u ? static_cast<uint32_t>(semaId) : kData_HeapLockDepth));
            GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x20u) == 16u);
            GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x18u) == 17u);
            GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kReturn);
        }

        for (unsigned attempt = 0; attempt < 2u; ++attempt)
        {
            const bool signals = attempt == 1u;
            seedCall(*active, kAddr_Libc_MallocUnlock);
            const uint64_t start = scheduler.eeCycleCount();
            ::ga2::abi::callin<&Libc_MallocUnlock, 0u>(ram, active, &runtime);
            checkReturn(*active, kAddr_Libc_MallocUnlock + (signals ? 0x38u : 0x44u), signals);
            GA2T_CHECK(scheduler.eeCycleCount() == start);
            GA2T_CHECK(scheduler.semaphore(semaId)->count == (signals ? 1 : 0));
            GA2T_CHECK(::ga2::load<uint32_t>(kData_HeapLockOwner) == (signals ? 0xffffffffu : owner));
            GA2T_CHECK(::ga2::load<uint32_t>(kData_HeapLockDepth) == (signals ? 0u : 1u));
            GA2T_CHECK(low(*active, 2) == (signals ? static_cast<uint32_t>(semaId) : 1u));
            GA2T_CHECK(low(*active, 3) == (signals ? ~uint64_t{0} : kData_HeapLockDepth));
            GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kReturn);
        }

        // The stock decrement also accepts an already-zero counter and skips the signal.
        seedCall(*active, kAddr_Libc_MallocUnlock);
        const uint64_t start = scheduler.eeCycleCount();
        ::ga2::abi::callin<&Libc_MallocUnlock, 0u>(ram, active, &runtime);
        checkReturn(*active, kAddr_Libc_MallocUnlock + 0x44u, false);
        GA2T_CHECK(scheduler.eeCycleCount() == start);
        GA2T_CHECK(scheduler.semaphore(semaId)->count == 1);
        GA2T_CHECK(::ga2::load<uint32_t>(kData_HeapLockDepth) == 0xffffffffu);
        GA2T_CHECK(low(*active, 2) == ~uint64_t{0});

        ::ga2::g_arena = oldArena;
        return counters().failures - before;
    }
    GA2T_REGISTER(runHeapLock);
}
GA2_END_DISC_NS
