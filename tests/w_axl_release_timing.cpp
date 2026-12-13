#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "test_support.h"

#include <algorithm>
#include <cstdint>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        struct Checkpoint
        {
            uint32_t pc;
            uint32_t branchPc;
            uint32_t a0;
            uint32_t a1;
            uint64_t v0;
            uint64_t v1;
            uint64_t a2;
            uint64_t a3;
            uint64_t t0;
            bool inDelaySlot;
            uint64_t untouched;
        };

        std::vector<Checkpoint> *g_checkpoints = nullptr;

        uint64_t reg(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }

        bool recordReleaseCheckpoint(PS2Runtime &, R5900Context *ctx)
        {
            g_checkpoints->push_back({ctx->pc,
                                      ctx->branch_pc,
                                      static_cast<uint32_t>(reg(*ctx, 4)),
                                      static_cast<uint32_t>(reg(*ctx, 5)),
                                      reg(*ctx, 2),
                                      reg(*ctx, 3),
                                      reg(*ctx, 6),
                                      reg(*ctx, 7),
                                      reg(*ctx, 8),
                                      ctx->in_delay_slot,
                                      reg(*ctx, 9)});
            return true;
        }

        int runAxlReleaseRangeTiming()
        {
            const int beforeFailures = ::ga2test::counters().failures;
            ::ga2test::installArena();
            PS2Runtime runtime;
            R5900Context cpu = ::ga2test::installContext();

            constexpr uint32_t low = 0u;
            constexpr uint32_t count = 5u;
            constexpr uint32_t target = 0x00030000u;
            const uint32_t table = kData_BlockTable_7f96e8;
            ::ga2::store<int16_t>(table + 0x2004u, 0);
            ::ga2::store<int16_t>(table + 0x2008u, 0);
            ::ga2::store<int16_t>(table + 0x200au, static_cast<int16_t>(count));

            for (uint32_t i = 0; i < count; ++i)
            {
                const uint32_t entry = table + (i << 4);
                ::ga2::store<uint32_t>(entry + 4u, 0u);
                ::ga2::store<int16_t>(entry + 8u, 0);
                ::ga2::store<int16_t>(entry + 0xau, 0);
                ::ga2::store<uint32_t>(entry + 0xcu, 0u);
            }
            ::ga2::store<uint32_t>(table + 0x10u + 4u, 0x1u); // bit 0: clear this entry
            ::ga2::store<uint32_t>(table + 0x20u + 4u, 0x3u); // bits 0/1: clear the pointed-to word too
            // The loop's a1 points at the flag word (entry +4), and stock loads
            // the selected address from 8(a1), which is entry +0xc.
            ::ga2::store<uint32_t>(table + 0x20u + 0xcu, target);
            ::ga2::store<uint32_t>(target, 0x87654325u);
            ::ga2::store<uint32_t>(table + 0x30u + 4u, 0x2u); // bit 1 without bit 0: retain this entry

            std::vector<Checkpoint> checkpoints;
            g_checkpoints = &checkpoints;
            const auto previousService = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &recordReleaseCheckpoint;
            struct RestoreCheckpointService
            {
                ::ga2::abi::CheckpointService previous;
                ~RestoreCheckpointService()
                {
                    ::ga2::abi::g_checkpointService = previous;
                    g_checkpoints = nullptr;
                }
            } restore{previousService};

            // Keep the scheduler checkpoint pending so every taken guest loop edge reaches the callback.
            runtime.postEeEvent(EeEvent{EeEventType::ExternalWake, 0u, 0u});
            cpu.pc = kAddr_Axl_ReleaseBlockRange;
            cpu.branch_pc = 0u;
            cpu.in_delay_slot = false;
            cpu.r[4] = _mm_cvtsi64_si128(low);
            cpu.r[5] = _mm_cvtsi64_si128(count);
            cpu.r[9] = _mm_cvtsi64_si128(0x123456789abcdef0ll);
            cpu.r[31] = _mm_cvtsi64_si128(0x00100200u);
            const uint64_t cycleBefore = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<&Axl_ReleaseBlockRange, 0u>(::ga2::g_arena, &cpu, &runtime);
            const uint64_t cycleAfter = runtime.eeScheduler().eeCycleCount();

            GA2T_CHECK(checkpoints.size() == 4u);
            GA2T_CHECK(cycleAfter - cycleBefore == 4u * 32u);
            const uint32_t loopPc = kAddr_Axl_ReleaseBlockRange + 0xb0u;
            const uint32_t branchPc = kAddr_Axl_ReleaseBlockRange + 0xf0u;
            const uint64_t v0Expected[] = {0u, 1u, 0xffffffff87654321ull, 0u};
            const uint64_t v1Expected[] = {0u, 0u, target, 2u};
            for (size_t i = 0; i < std::min<size_t>(checkpoints.size(), 4u); ++i)
            {
                const Checkpoint &cp = checkpoints[i];
                GA2T_CHECK(cp.pc == loopPc);
                GA2T_CHECK(cp.branchPc == branchPc);
                GA2T_CHECK(!cp.inDelaySlot);
                GA2T_CHECK(cp.a0 == count - i - 1u);
                GA2T_CHECK(cp.a1 == table + 4u + ((i + 1u) << 4));
                GA2T_CHECK(cp.v0 == v0Expected[i]);
                GA2T_CHECK(cp.v1 == v1Expected[i]);
                GA2T_CHECK(cp.a2 == 0xffffffffffffffffull);
                GA2T_CHECK(cp.a3 == 0xfffffffffffffffbull);
                GA2T_CHECK(cp.t0 == table + 4u);
                GA2T_CHECK(cp.untouched == 0x123456789abcdef0ull);
            }
            GA2T_CHECK(::ga2::load<uint32_t>(target) == 0x87654321u);
            GA2T_CHECK(::ga2::load<uint32_t>(table + 0x10u + 4u) == 0u);
            GA2T_CHECK(::ga2::load<int16_t>(table + 0x10u + 8u) == -1);
            GA2T_CHECK(::ga2::load<int16_t>(table + 0x10u + 0xau) == 0);
            GA2T_CHECK(::ga2::load<uint32_t>(table + 0x20u + 4u) == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(table + 0x20u + 0xcu) == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(table + 0x30u + 4u) == 0x2u);
            GA2T_CHECK(cpu.pc == 0x00100200u);
            GA2T_CHECK(cpu.branch_pc == kAddr_Axl_ReleaseBlockRange + 0xf0u);
            GA2T_CHECK(reg(cpu, 2) == 0u && reg(cpu, 3) == 0u);
            GA2T_CHECK(reg(cpu, 4) == 0u && reg(cpu, 5) == table + 4u + (count << 4));
            GA2T_CHECK(reg(cpu, 6) == 0xffffffffffffffffull);
            GA2T_CHECK(reg(cpu, 7) == 0xfffffffffffffffbull && reg(cpu, 8) == table + 4u);

            auto clearEntries = [&](int32_t first, int32_t last)
            {
                for (int32_t i = first; i <= last; ++i)
                {
                    const uint32_t entry = table + (static_cast<uint32_t>(i) << 4);
                    ::ga2::store<uint32_t>(entry + 4u, 0u);
                    ::ga2::store<int16_t>(entry + 8u, 0);
                    ::ga2::store<int16_t>(entry + 0xau, 0);
                    ::ga2::store<uint32_t>(entry + 0xcu, 0u);
                }
            };

            // One entry executes the loop body but takes no backedge: the final branch_pc is still BNE +0xf0.
            clearEntries(-1, 1);
            ::ga2::store<int16_t>(table + 0x2008u, 0);
            ::ga2::store<int16_t>(table + 0x200au, 1);
            cpu = R5900Context{};
            cpu.pc = kAddr_Axl_ReleaseBlockRange;
            cpu.r[4] = _mm_cvtsi64_si128(0u);
            cpu.r[5] = _mm_cvtsi64_si128(1u);
            cpu.r[31] = _mm_cvtsi64_si128(0x00100200u);
            const uint64_t beforeOne = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<&Axl_ReleaseBlockRange, 0u>(::ga2::g_arena, &cpu, &runtime);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == beforeOne);
            GA2T_CHECK(cpu.pc == 0x00100200u);
            GA2T_CHECK(cpu.branch_pc == kAddr_Axl_ReleaseBlockRange + 0xf0u);
            GA2T_CHECK(reg(cpu, 2) == 0u && reg(cpu, 3) == 0u);
            GA2T_CHECK(reg(cpu, 4) == 0u && reg(cpu, 5) == table + 0x14u);
            GA2T_CHECK(reg(cpu, 6) == 0xffffffffffffffffull);
            GA2T_CHECK(reg(cpu, 7) == 0xfffffffffffffffbull && reg(cpu, 8) == table + 4u);

            // A zero-length request exits before the loop; the last executed branch is the signed range test at +0x98.
            clearEntries(-1, 0);
            ::ga2::store<int16_t>(table + 0x2008u, 0);
            ::ga2::store<int16_t>(table + 0x200au, 0);
            cpu = R5900Context{};
            cpu.pc = kAddr_Axl_ReleaseBlockRange;
            cpu.r[4] = _mm_cvtsi64_si128(0u);
            cpu.r[5] = _mm_cvtsi64_si128(0u);
            cpu.r[31] = _mm_cvtsi64_si128(0x00100200u);
            const uint64_t beforeEmpty = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<&Axl_ReleaseBlockRange, 0u>(::ga2::g_arena, &cpu, &runtime);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == beforeEmpty);
            GA2T_CHECK(cpu.pc == 0x00100200u);
            GA2T_CHECK(cpu.branch_pc == kAddr_Axl_ReleaseBlockRange + 0x98u);
            GA2T_CHECK(reg(cpu, 2) == 0u && reg(cpu, 3) == table - 12u);
            GA2T_CHECK(reg(cpu, 4) == 0u && reg(cpu, 5) == table);
            GA2T_CHECK(reg(cpu, 6) == 0u && reg(cpu, 7) == 0u);
            GA2T_CHECK(reg(cpu, 8) == table + 4u);
            auto checkEdgeCount = [&](int32_t start, int32_t requested, size_t expectedEdges)
            {
                checkpoints.clear();
                cpu = R5900Context{};
                cpu.pc = kAddr_Axl_ReleaseBlockRange;
                ::ga2::abi::setScalarReg(cpu.r[4], static_cast<int64_t>(start));
                ::ga2::abi::setScalarReg(cpu.r[5], static_cast<int64_t>(requested));
                ::ga2::abi::setScalarReg(cpu.r[31], 0x00100200u);
                const uint64_t before = runtime.eeScheduler().eeCycleCount();
                ::ga2::abi::callin<&Axl_ReleaseBlockRange, 0u>(::ga2::g_arena, &cpu, &runtime);
                GA2T_CHECK(checkpoints.size() == expectedEdges);
                GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - before == expectedEdges * 32u);
                GA2T_CHECK(cpu.pc == 0x00100200u);
            };

            // A negative count uses the configured range and ignores the incoming start.
            clearEntries(0, 5);
            ::ga2::store<int16_t>(table + 0x2008u, 1);
            ::ga2::store<int16_t>(table + 0x200au, 4);
            checkEdgeCount(99, -1, 2);

            // An occupied endpoint expands the one-entry request to its full block [1, 5).
            clearEntries(0, 5);
            ::ga2::store<int16_t>(table + 0x200au, 5);
            ::ga2::store<uint32_t>(table + 0x24u, 1u);
            ::ga2::store<int16_t>(table + 0x28u, 1);
            ::ga2::store<int16_t>(table + 0x2au, 4);
            checkEdgeCount(2, 1, 3);
            GA2T_CHECK(::ga2::load<uint32_t>(table + 0x24u) == 0u);
            return ::ga2test::counters().failures - beforeFailures;
        }
        GA2T_REGISTER(runAxlReleaseRangeTiming);
    }
}
GA2_END_DISC_NS
