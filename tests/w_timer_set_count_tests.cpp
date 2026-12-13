#include "ga2gen.h"

#include "ga2/data_addr_wave_t27.h"
#include "runtime/ee_scheduler.h"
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
        constexpr uint32_t kSlot = 0x00100000u, kStack = 0x01fe0000u, kFrame = kStack - 0x50u;
        constexpr uint64_t kReturn = 0x4123000000100500ull;
        constexpr int64_t kHandle = (static_cast<int64_t>(kSlot) << 4) | 17;
        constexpr uint64_t kCount = 0x1100123456789abcull;
        constexpr uint64_t kReplacement = 0xfedcba9876543210ull;
        constexpr uint64_t kStart = 0x0000012200034321ull;
        constexpr uint64_t kCounter = 0x1234500u, kNow = (kCounter << 16) | 0x1234u;
        constexpr uint32_t kEie = 0x10000u, kStatus = 0xa0000001u;
        constexpr uint64_t kLow = 0x1234000000000000ull, kHigh = 0xfe12000000000000ull;

        struct Case
        {
            int64_t handle;
            int32_t generation, activeHandle;
            bool enabled, running, valid;
        };
        constexpr Case kCases[]{
            {kHandle - 0x100000000ll, 17, 0, true, false, false},
            {kHandle, -1, 0, false, false, false},
            {kHandle, 17, static_cast<int32_t>(kHandle), true, true, false},
            {kHandle, 17, 0, false, false, true},
            {kHandle, 17, 0, false, true, true},
            {kHandle, 17, 0, true, true, true},
            {kHandle + 0x100000000ll, 17, static_cast<int32_t>(kHandle), true, false, true},
        };

        struct Dispatch
        {
            uint32_t pc, from, status;
            uint64_t sp, ra, s0, s1, s2, s3, v0, v1;
            bool delay;
        };
        std::array<Dispatch, 3> g_dispatches{};
        unsigned g_visits{};

        uint64_t low(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }

        bool observeDispatch(PS2Runtime &, R5900Context *ctx)
        {
            if (g_visits < g_dispatches.size())
                g_dispatches[g_visits] = {ctx->pc, ctx->branch_pc, ctx->cop0_status, low(*ctx, 29), low(*ctx, 31),
                                         low(*ctx, 16), low(*ctx, 17), low(*ctx, 18), low(*ctx, 19),
                                         low(*ctx, 2), low(*ctx, 3), ctx->in_delay_slot};
            ++g_visits;
            return true;
        }
    }

    int runTimerSetCount()
    {
        const int before = counters().failures;
        PS2Runtime runtime;
        GA2T_CHECK(runtime.memory().initialize());
        uint8_t *const ram = runtime.memory().getRDRAM();
        if (!ram)
            return counters().failures - before;
        uint8_t *const oldArena = ::ga2::g_arena;
        const auto oldService = ::ga2::abi::g_checkpointService;
        ::ga2::g_arena = ram;

        for (const Case &test : kCases)
        {
            std::memset(ram + kFrame, 0xc7, 0x50);
            const uint32_t status = kStatus | (test.enabled ? kEie : 0u);
            R5900Context initial{};
            for (unsigned reg = 1; reg < 32; ++reg)
                initial.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kHigh + reg), static_cast<int64_t>(kLow + reg));
            ::ga2::abi::setScalarReg(initial.r[4], static_cast<uint64_t>(test.handle));
            ::ga2::abi::setScalarReg(initial.r[5], kReplacement);
            ::ga2::abi::setScalarReg(initial.r[29], kStack);
            ::ga2::abi::setScalarReg(initial.r[31], kReturn);
            initial.pc = kAddr_SetTimerCount;
            initial.cop0_status = status;
            runtime.eeScheduler().reset(ram, initial);
            // A level 3 reset installs the runtime fiber service.
            ::ga2::abi::g_checkpointService = &observeDispatch;
            runtime.eeScheduler().bindMainContextForSyscall(initial, ram);
            R5900Context *const active = runtime.eeScheduler().currentContext();
            GA2T_CHECK(active != nullptr);
            if (!active)
                break;

            ::ga2::store<int32_t>(kSlot + 8u, test.generation);
            ::ga2::store<uint32_t>(kSlot + 0xcu, test.running ? 1u : 0u);
            ::ga2::store<uint64_t>(kSlot + 0x10u, kStart);
            ::ga2::store<uint64_t>(kSlot + 0x18u, kCount);
            ::ga2::store<uint64_t>(kData_Data_D01288_t27, kCounter);
            ::ga2::store<int32_t>(kData_Data_D01288_t27 + 0x1cu, test.activeHandle);
            GA2T_CHECK(runtime.memory().writeIORegister(0x10001010u, 0xc00u));
            GA2T_CHECK(runtime.memory().writeIORegister(0x10001000u, 0x1234u));

            const bool takesTimer = test.valid && test.running;
            const unsigned expectedVisits = 1u + takesTimer + test.enabled;
            const uint64_t expected = !test.valid ? ~uint64_t{0} : kCount + (takesTimer ? kNow - kStart : 0u);
            g_dispatches = {};
            g_visits = 0;
            runtime.eeScheduler().requestStop();
            const uint64_t startCycles = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<&SetTimerCount, 0u>(ram, active, &runtime);

            GA2T_CHECK(g_visits == expectedVisits);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - startCycles == 8u * expectedVisits);
            const auto &off = g_dispatches[0];
            GA2T_CHECK(off.pc == kAddr_DIntr && off.from == kAddr_SetTimerCount + 0x24u && !off.delay);
            GA2T_CHECK(off.status == status && off.sp == kFrame && off.ra == kAddr_SetTimerCount + 0x2cu);
            GA2T_CHECK(off.s0 == kSlot && off.s1 == static_cast<uint64_t>(test.handle) && off.s2 == kReplacement);
            GA2T_CHECK(off.s3 == kLow + 19u && off.v0 == (kSlot >> 6) && off.v1 == kLow + 3u);
            if (takesTimer)
            {
                const auto &timer = g_dispatches[1];
                GA2T_CHECK(timer.pc == kAddr_iGetTimerSystemTime && timer.from == kAddr_SetTimerCount + 0x70u && !timer.delay);
                GA2T_CHECK(timer.status == kStatus && timer.ra == kAddr_SetTimerCount + 0x80u && timer.sp == kFrame);
                GA2T_CHECK(timer.s0 == kSlot && timer.s1 == kCount && timer.s2 == kReplacement &&
                           timer.s3 == test.enabled && timer.v0 == 1u && timer.v1 == 0u);
            }
            if (test.enabled)
            {
                const auto &on = g_dispatches[expectedVisits - 1];
                GA2T_CHECK(on.pc == kAddr_EIntr && on.sp == kFrame && on.status == kStatus && !on.delay);
                GA2T_CHECK(on.from == kAddr_SetTimerCount + (test.valid ? 0x9cu : 0x54u));
                GA2T_CHECK(on.ra == kAddr_SetTimerCount + (test.valid ? 0xacu : 0x64u));
                GA2T_CHECK(on.v0 == expected && on.s3 == 1u);
            }

            GA2T_CHECK(low(*active, 2) == expected && active->cop0_status == status);
            GA2T_CHECK(active->pc == static_cast<uint32_t>(kReturn) && active->branch_pc == kAddr_SetTimerCount + 0xc4u);
            GA2T_CHECK(low(*active, 29) == kStack && low(*active, 31) == kReturn && !active->in_delay_slot);
            for (unsigned reg = 16; reg <= 19; ++reg)
            {
                GA2T_CHECK(low(*active, reg) == kLow + reg);
                GA2T_CHECK(::ga2::load<uint64_t>(kFrame + (reg - 16u) * 0x10u) == kLow + reg);
            }
            for (unsigned reg = 1; reg < 32; ++reg)
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(active->r[reg], 8))) == kHigh + reg);
            GA2T_CHECK(::ga2::load<uint64_t>(kFrame + 0x40u) == kReturn);
            GA2T_CHECK(::ga2::load<uint64_t>(kSlot + 0x18u) == (test.valid ? kReplacement : kCount));
            GA2T_CHECK(::ga2::load<uint64_t>(kSlot + 0x10u) == (takesTimer ? kNow : kStart));
            GA2T_CHECK(::ga2::load<int32_t>(kSlot + 8u) == test.generation);
        }

        ::ga2::abi::g_checkpointService = oldService;
        ::ga2::g_arena = oldArena;
        return counters().failures - before;
    }
    GA2T_REGISTER(runTimerSetCount);
}
GA2_END_DISC_NS
