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
        constexpr uint32_t kFrame = 0x01fefe00u, kStack = kFrame + 0x20u, kReturn = 0x00100100u;
        constexpr uint32_t kStatus = 0xa0000001u, kEie = 0x10000u;
        constexpr uint32_t kIncomingBranch = 0x00100080u;
        constexpr uint64_t kCounter = 0x01001234u;
        constexpr uint64_t kHigh = 0x5170123400000000ull, kLow = 0x2450111100000000ull;

        struct Checkpoint
        {
            uint32_t target, branch, status;
            uint64_t ra, sp, v0, s0;
        };
        std::array<Checkpoint, 2> g_points{};
        unsigned g_visits{};

        uint64_t reg(const R5900Context &ctx, unsigned number)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[number]));
        }

        bool observeWrapperCall(PS2Runtime &, R5900Context *ctx)
        {
            if (g_visits < g_points.size())
                g_points[g_visits] = {ctx->pc, ctx->branch_pc, ctx->cop0_status,
                                     reg(*ctx, 31), reg(*ctx, 29), reg(*ctx, 2), reg(*ctx, 16)};
            ++g_visits;
            return true;
        }
    }

    int runGetTimerSystemTime()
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

        constexpr std::array<unsigned, 4> shifts{0, 4, 8, 16};
        for (bool enabled : {false, true})
        {
            for (uint32_t mode = 0; mode < shifts.size(); ++mode)
            {
                const uint32_t initialStatus = kStatus | (enabled ? kEie : 0u);
                R5900Context initial{};
                for (unsigned i = 1; i < 32; ++i)
                    initial.r[i] = _mm_set_epi64x(static_cast<int64_t>(kHigh + i), static_cast<int64_t>(kLow + i));
                ::ga2::abi::setScalarReg(initial.r[29], kStack);
                ::ga2::abi::setScalarReg(initial.r[31], kReturn);
                initial.pc = kAddr_GetTimerSystemTime;
                initial.branch_pc = kIncomingBranch;
                initial.cop0_status = initialStatus;
                runtime.eeScheduler().reset(ram, initial);
                // A level 3 reset installs the runtime fiber service.
                ::ga2::abi::g_checkpointService = &observeWrapperCall;
                runtime.eeScheduler().bindMainContextForSyscall(initial, ram);
                R5900Context *const active = runtime.eeScheduler().currentContext();
                GA2T_CHECK(active != nullptr);
                if (!active)
                    break;

                ::ga2::store<uint64_t>(kData_Data_D01288_t27, kCounter);
                GA2T_CHECK(runtime.memory().writeIORegister(0x10001010u, mode | 0xc00u));
                GA2T_CHECK(runtime.memory().writeIORegister(0x10001000u, 0x1234u));
                GA2T_CHECK(runtime.memory().readIORegister(0x10001010u) == mode);
                const uint64_t cycleStart = runtime.eeScheduler().eeCycleCount();
                runtime.eeScheduler().requestStop();
                g_visits = 0;
                g_points = {};
                ::ga2::abi::callin<&GetTimerSystemTime, 0u>(ram, active, &runtime);

                const uint64_t expected = ((kCounter << 16) | 0x1234u) << shifts[mode];
                GA2T_CHECK(g_visits == (enabled ? 2u : 1u));
                GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycleStart == (enabled ? 16u : 8u));
                const auto &disable = g_points[0];
                GA2T_CHECK(disable.target == kAddr_DIntr && disable.branch == kIncomingBranch);
                GA2T_CHECK(disable.status == initialStatus && disable.ra == kAddr_GetTimerSystemTime + 0x14u);
                GA2T_CHECK(disable.sp == kFrame && disable.v0 == kLow + 2u && disable.s0 == kLow + 16u);
                if (enabled)
                {
                    const auto &restore = g_points[1];
                    GA2T_CHECK(restore.target == kAddr_EIntr && restore.branch == kAddr_GetTimerSystemTime + 0x58u);
                    GA2T_CHECK(restore.status == kStatus && restore.ra == kAddr_GetTimerSystemTime + 0x68u);
                    GA2T_CHECK(restore.sp == kFrame && restore.v0 == expected && restore.s0 == expected);
                }
                GA2T_CHECK(reg(*active, 2) == expected && active->cop0_status == initialStatus);
                GA2T_CHECK(reg(*active, 3) == (enabled ? kEie : 0x10001000u));
                GA2T_CHECK(reg(*active, 8) == mode && reg(*active, 9) == shifts[mode] && reg(*active, 10) == (kCounter << 16));
                GA2T_CHECK(reg(*active, 16) == kLow + 16u && reg(*active, 29) == kStack && reg(*active, 31) == kReturn);
                GA2T_CHECK(active->pc == kReturn && active->branch_pc == kAddr_GetTimerSystemTime + 0x74u && !active->in_delay_slot);
                GA2T_CHECK(::ga2::load<uint64_t>(kFrame) == kLow + 16u && ::ga2::load<uint64_t>(kFrame + 0x10u) == kReturn);
                for (unsigned i = 1; i < 32; ++i)
                    GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(active->r[i], 8))) == kHigh + i);
            }
        }

        ::ga2::abi::g_checkpointService = oldService;
        ::ga2::g_arena = oldArena;
        return counters().failures - before;
    }
    GA2T_REGISTER(runGetTimerSystemTime);
}
GA2_END_DISC_NS
