// GetTimerBaseTime/GetTimerCount: interrupt-protected wrappers and nested timer-time dispatches.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t27.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <algorithm>
#include <array>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t kSlot = 0x00100000u;
        constexpr uint32_t kStack = 0x01fe0000u;
        constexpr uint32_t kFrame = kStack - 0x30u;
        constexpr uint32_t kReturn = 0x00100500u;
        constexpr int32_t kId = static_cast<int32_t>((kSlot << 4) | 17u);
        constexpr uint32_t kEie = 0x10000u;
        constexpr uint32_t kStatus = 0xa0000001u;
        constexpr uint64_t kCount = 0x9000000000000008ull;
        constexpr uint64_t kStart = 0x0000000000001000ull;
        constexpr uint64_t kCounter = 0x1234500ull;
        constexpr uint32_t kTimerCount = 0x1234u;
        constexpr uint64_t kNow = (kCounter << 16) | kTimerCount;
        constexpr uint64_t kHigh = 0xfedc000000000000ull;
        constexpr uint64_t kLow = 0x1234000000000000ull;

        struct Dispatch
        {
            uint32_t pc, from, status;
            uint64_t sp, ra, a0, s0, s1;
            bool delay;
        };
        std::array<Dispatch, 8> g_dispatch{};
        unsigned g_dispatchCount{};
        uint32_t g_mutationPc{};
        uint64_t g_mutatedA0{};
        bool g_mutationArmed{};
        bool g_mutationApplied{};

        uint64_t low(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }

        bool observeTimerDispatch(PS2Runtime &, R5900Context *ctx)
        {
            if (g_dispatchCount < g_dispatch.size())
            {
                g_dispatch[g_dispatchCount] = {ctx->pc, ctx->branch_pc, ctx->cop0_status, low(*ctx, 29), low(*ctx, 31),
                                              low(*ctx, 4), low(*ctx, 16), low(*ctx, 17), ctx->in_delay_slot};
            }
            if (g_mutationArmed && ctx->pc == g_mutationPc)
            {
                ::ga2::abi::setScalarReg(ctx->r[4], g_mutatedA0);
                g_mutationArmed = false;
                g_mutationApplied = true;
            }
            ++g_dispatchCount;
            return true;
        }

        enum class Wrapper
        {
            BaseTime,
            Count,
        };

        void setupTimer(PS2Runtime &runtime, int32_t generation, uint32_t flags)
        {
            ::ga2::store<int32_t>(kSlot + 8u, generation);
            ::ga2::store<uint32_t>(kSlot + 0xcu, flags);
            ::ga2::store<uint64_t>(kSlot + 0x10u, kStart);
            ::ga2::store<uint64_t>(kSlot + 0x18u, kCount);
            ::ga2::store<uint64_t>(kData_Data_D01288_t27, kCounter);
            GA2T_CHECK(runtime.memory().writeIORegister(0x10001010u, 0u));
            GA2T_CHECK(runtime.memory().writeIORegister(0x10001000u, kTimerCount));
        }

        uint64_t expectedValue(Wrapper wrapper, bool valid, bool running)
        {
            if (!valid)
                return ~uint64_t{0};
            if (wrapper == Wrapper::BaseTime)
                return running ? kStart - kCount : 0u;
            return running ? kCount + kNow - kStart : kCount;
        }

        int runCases(Wrapper wrapper)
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

            struct TestCase
            {
                int32_t id;
                uint64_t guestA0;
                int32_t generation;
                uint32_t flags;
                bool enabled;
                bool valid;
                bool running;
                bool mutateAtValueCall;
                uint64_t mutatedA0;
            };
            constexpr TestCase cases[]{
                {kId, static_cast<uint64_t>(static_cast<int64_t>(kId)), 17, 1u, true, true, true, false, 0u},
                {kId, 0x0000000101000011ull, 17, 0u, false, true, false, false, 0u},
                {-1, ~uint64_t{0}, 17, 1u, true, false, false, false, 0u},
                {kId, static_cast<uint64_t>(static_cast<int64_t>(kId)), 17, 1u, false, true, true, true,
                 static_cast<uint64_t>(static_cast<int64_t>(kId + 1))},
            };

            for (const TestCase &test : cases)
            {
                const uint32_t entry = wrapper == Wrapper::BaseTime ? kAddr_GetTimerBaseTime : kAddr_GetTimerCount;
                R5900Context initial{};
                for (unsigned reg = 1; reg < 32; ++reg)
                    initial.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kHigh + reg), static_cast<int64_t>(kLow + reg));
                ::ga2::abi::setScalarReg(initial.r[4], test.guestA0);
                ::ga2::abi::setScalarReg(initial.r[29], kStack);
                ::ga2::abi::setScalarReg(initial.r[31], kReturn);
                initial.pc = entry;
                initial.branch_pc = 0xdead400u;
                initial.cop0_status = kStatus | (test.enabled ? kEie : 0u);
                runtime.eeScheduler().reset(ram, initial);
                // A level 3 reset installs the runtime fiber service.
                ::ga2::abi::g_checkpointService = &observeTimerDispatch;
                runtime.eeScheduler().bindMainContextForSyscall(initial, ram);
                R5900Context *const active = runtime.eeScheduler().currentContext();
                GA2T_CHECK(active != nullptr);
                if (!active)
                    break;
                setupTimer(runtime, test.generation, test.flags);
                std::fill(ram + kFrame, ram + kStack, 0xc7u);
                g_dispatch = {};
                g_dispatchCount = 0;
                const uint32_t valueTarget = wrapper == Wrapper::BaseTime ? kAddr_Timer_GetStartMinusCount_C06014
                                                                          : kAddr_iGetTimerCount;
                g_mutationPc = valueTarget;
                g_mutatedA0 = test.mutatedA0;
                g_mutationArmed = test.mutateAtValueCall;
                g_mutationApplied = false;
                runtime.eeScheduler().requestStop();
                const uint64_t cyclesBefore = runtime.eeScheduler().eeCycleCount();
                const bool effectiveValid = test.valid && !test.mutateAtValueCall;
                const bool effectiveRunning = test.running && effectiveValid;
                const bool nestedTime = wrapper == Wrapper::Count && effectiveValid && effectiveRunning;
                const unsigned expectedDispatches = 2u + (test.enabled ? 1u : 0u) + (nestedTime ? 1u : 0u);
                if (wrapper == Wrapper::BaseTime)
                    ::ga2::abi::callin<&GetTimerBaseTime, 0u>(ram, active, &runtime);
                else
                    ::ga2::abi::callin<&GetTimerCount, 0u>(ram, active, &runtime);

                const uint64_t expected = expectedValue(wrapper, effectiveValid, effectiveRunning);
                GA2T_CHECK(g_dispatchCount == expectedDispatches);
                GA2T_CHECK(g_mutationApplied == test.mutateAtValueCall);
                GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cyclesBefore == 8u * expectedDispatches);
                GA2T_CHECK(g_dispatch[0].pc == kAddr_DIntr && g_dispatch[0].from == entry + 0x10u &&
                           g_dispatch[0].status == (kStatus | (test.enabled ? kEie : 0u)) &&
                           g_dispatch[0].sp == kFrame && g_dispatch[0].ra == entry + 0x18u && !g_dispatch[0].delay);
                GA2T_CHECK(g_dispatch[0].a0 == test.guestA0 && g_dispatch[0].s0 == test.guestA0);
                GA2T_CHECK(g_dispatch[1].pc == valueTarget && g_dispatch[1].from == entry + 0x1cu &&
                           g_dispatch[1].status == (kStatus & (test.enabled ? ~kEie : 0xffffffffu)) &&
                           g_dispatch[1].sp == kFrame && g_dispatch[1].ra == entry + 0x24u && !g_dispatch[1].delay);
                GA2T_CHECK(g_dispatch[1].a0 == test.guestA0 &&
                           g_dispatch[1].s1 == (test.enabled ? 1u : 0u));
                if (nestedTime)
                {
                    const unsigned nestedIndex = 2u;
                    GA2T_CHECK(g_dispatch[nestedIndex].pc == kAddr_iGetTimerSystemTime && !g_dispatch[nestedIndex].delay);
                    GA2T_CHECK(g_dispatch[nestedIndex].sp == kFrame - 0x30u &&
                               g_dispatch[nestedIndex].ra == kAddr_iGetTimerCount + 0x48u);
                    // The generated JAL has no active delay-slot state; branch_pc remains the prior BEQZ at +0x38.
                    GA2T_CHECK(g_dispatch[nestedIndex].from == kAddr_iGetTimerCount + 0x38u);
                    GA2T_CHECK(g_dispatch[nestedIndex].status == (kStatus & ~kEie));
                }
                if (test.enabled)
                {
                    const Dispatch &enable = g_dispatch[expectedDispatches - 1u];
                    GA2T_CHECK(enable.pc == kAddr_EIntr && enable.from == entry + 0x24u &&
                               enable.ra == entry + 0x34u && enable.sp == kFrame && !enable.delay);
                    GA2T_CHECK(enable.status == (kStatus & ~kEie));
                }

                GA2T_CHECK(low(*active, 2) == expected);
                if (test.mutateAtValueCall)
                {
                    GA2T_CHECK(low(*active, 4) == test.mutatedA0 && low(*active, 3) == 17u);
                }
                GA2T_CHECK(active->pc == kReturn && active->branch_pc == entry + 0x44u && !active->in_delay_slot);
                GA2T_CHECK(active->cop0_status == (kStatus | (test.enabled ? kEie : 0u)));
                GA2T_CHECK(low(*active, 29) == kStack && low(*active, 31) == kReturn);
                GA2T_CHECK(low(*active, 16) == kLow + 16u && low(*active, 17) == kLow + 17u);
                GA2T_CHECK(::ga2::load<uint64_t>(kFrame) == kLow + 16u &&
                           ::ga2::load<uint64_t>(kFrame + 0x10u) == kLow + 17u &&
                           ::ga2::load<uint64_t>(kFrame + 0x20u) == kReturn);
                for (unsigned reg = 1; reg < 32; ++reg)
                    GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(active->r[reg], 8))) == kHigh + reg);
            }

            ::ga2::abi::g_checkpointService = oldService;
            ::ga2::g_arena = oldArena;
            return counters().failures - before;
        }
    }

    int runTimerGetCountWrappers()
    {
        return runCases(Wrapper::BaseTime) + runCases(Wrapper::Count);
    }
    GA2T_REGISTER(runTimerGetCountWrappers);
}
GA2_END_DISC_NS
