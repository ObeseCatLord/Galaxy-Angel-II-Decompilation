#include "ga2gen.h"

#include "ga2/data_addr_wave_t27.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <array>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kSlot = 0x00100000u;
        constexpr int64_t kHandle = (static_cast<int64_t>(kSlot) << 4) | 17;
        constexpr uint32_t kStack = 0x01fee000u;
        constexpr uint32_t kReturn = 0x00100500u;
        constexpr uint64_t kCount = 0xfedcba9876543210ull;
        constexpr uint64_t kStart = 0x0000010200034321ull;
        constexpr uint64_t kCounter = 0x1000200u;
        constexpr uint64_t kNow = (kCounter << 16) | 0x1234u;
        constexpr uint64_t kUpper = 0x7654321000001000ull;
        constexpr uint64_t kLow = 0x5432100000010000ull;

        struct Capture
        {
            uint32_t pc, branchPc, stack;
            uint64_t a0, s0, s1, ra, v0, v1, savedS0, savedS1, savedRa, cycles;
            bool inDelay;
        } g_timerCheckpoint{};

        uint64_t low(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }

        bool observeTimerCount(PS2Runtime &runtime, R5900Context *ctx)
        {
            const auto s = static_cast<uint32_t>(low(*ctx, 29));
            g_timerCheckpoint = {ctx->pc, ctx->branch_pc, s, low(*ctx, 4), low(*ctx, 16), low(*ctx, 17),
                                 low(*ctx, 31), low(*ctx, 2), low(*ctx, 3), ::ga2::load<uint64_t>(s),
                                 ::ga2::load<uint64_t>(s + 0x10u), ::ga2::load<uint64_t>(s + 0x20u),
                                 runtime.eeScheduler().eeCycleCount(), ctx->in_delay_slot};
            return true;
        }
    }

    int runWT27TimerCount()
    {
        const int before = counters().failures;
        PS2Runtime runtime;
        GA2T_CHECK(runtime.memory().initialize());
        uint8_t *const ram = runtime.memory().getRDRAM();
        if (!ram)
            return counters().failures - before;
        uint8_t *const previousArena = ::ga2::g_arena;
        ::ga2::g_arena = ram;
        const auto previousService = ::ga2::abi::g_checkpointService;

        constexpr std::array<int64_t, 4> handles{-1, kHandle + 1, kHandle, kHandle | 0x100000000ll};
        constexpr std::array<uint64_t, 4> expected{~uint64_t{0}, ~uint64_t{0}, kCount, kCount + kNow - kStart};
        for (unsigned i = 0; i < handles.size(); ++i)
        {
            R5900Context runCtx{};
            for (unsigned reg = 1; reg < 32; ++reg)
                runCtx.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kUpper + reg), static_cast<int64_t>(kLow + reg));
            ::ga2::abi::setScalarReg(runCtx.r[4], static_cast<uint64_t>(handles[i]));
            ::ga2::abi::setScalarReg(runCtx.r[29], kStack);
            ::ga2::abi::setScalarReg(runCtx.r[31], kReturn);
            runCtx.pc = kAddr_iGetTimerCount;
            runCtx.branch_pc = 0x001004f8u;
            runtime.eeScheduler().reset(ram, runCtx);
            runtime.eeScheduler().bindMainContextForSyscall(runCtx, ram);
            R5900Context *const active = runtime.eeScheduler().currentContext();
            GA2T_CHECK(active != nullptr);
            if (active == nullptr)
                continue;

            const bool running = i == 3u;
            ::ga2::store<uint32_t>(kSlot + 8u, 17u);
            ::ga2::store<uint32_t>(kSlot + 0xcu, running ? 1u : 0u);
            ::ga2::store<uint64_t>(kSlot + 0x10u, kStart);
            ::ga2::store<uint64_t>(kSlot + 0x18u, kCount);
            ::ga2::store<uint64_t>(kData_Data_D01288_t27, kCounter);
            GA2T_CHECK(runtime.memory().writeIORegister(0x10001010u, 0xc00u));
            GA2T_CHECK(runtime.memory().writeIORegister(0x10001000u, 0x1234u));
            const uint64_t cycleStart = runtime.eeScheduler().eeCycleCount();
            runtime.eeScheduler().requestStop();
            ::ga2::abi::g_checkpointService = &observeTimerCount;
            g_timerCheckpoint = {};
            ::ga2::abi::callin<&iGetTimerCount, 0u>(ram, active, &runtime);

            GA2T_CHECK(low(*active, 2) == expected[i]);
            GA2T_CHECK(low(*active, 16) == kLow + 16u && low(*active, 17) == kLow + 17u);
            GA2T_CHECK(low(*active, 29) == kStack && low(*active, 31) == kReturn);
            GA2T_CHECK(active->pc == kReturn && active->branch_pc == kAddr_iGetTimerCount + 0x64u && !active->in_delay_slot);
            for (unsigned reg = 1; reg < 32; ++reg)
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(active->r[reg], 8))) == kUpper + reg);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycleStart == (running ? 8u : 0u));
            if (running)
            {
                const auto &cp = g_timerCheckpoint;
                GA2T_CHECK(cp.pc == kAddr_iGetTimerSystemTime && cp.branchPc == kAddr_iGetTimerCount + 0x38u);
                GA2T_CHECK(cp.stack == kStack - 0x30u && cp.a0 == static_cast<uint64_t>(handles[i]));
                GA2T_CHECK(cp.s0 == kCount && cp.s1 == kSlot && cp.ra == kAddr_iGetTimerCount + 0x48u);
                GA2T_CHECK(cp.v0 == 1u && cp.v1 == 17u && cp.cycles == cycleStart + 8u && !cp.inDelay);
                GA2T_CHECK(cp.savedS0 == kLow + 16u && cp.savedS1 == kLow + 17u && cp.savedRa == kReturn);
                GA2T_CHECK(low(*active, 3) == kStart);
            }
            else
            {
                GA2T_CHECK(g_timerCheckpoint.pc == 0u);
            }
        }
        ::ga2::abi::g_checkpointService = previousService;
        ::ga2::g_arena = previousArena;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT27TimerCount);
}
GA2_END_DISC_NS
