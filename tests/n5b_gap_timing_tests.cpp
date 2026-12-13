// Directed checks for C00681's generated backward-edge checkpoints and live guest registers.
#include "ga2gen.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace
    {
        struct Snapshot
        {
            uint32_t pc;
            uint32_t branchPc;
            bool inDelaySlot;
            uint64_t at, v0, v1, a0, a1, a2, a3, t0, t1;
            uint64_t highAt, highV0, highV1, highA0, highA1, highA2, highA3, highT0, highT1;
            uint32_t f0, f1, f12, f13, f20, fcr31;
            uint64_t cycles;
        };
        Snapshot g_snapshots[8]{};
        uint32_t g_snapshotCount = 0;

        uint64_t gpr64(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }
        uint64_t gprHigh64(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[reg], ctx.r[reg])));
        }
        uint32_t floatBits(float value)
        {
            uint32_t bits;
            std::memcpy(&bits, &value, sizeof(bits));
            return bits;
        }
        bool observeCheckpoint(PS2Runtime &runtime, R5900Context *ctx)
        {
            if (g_snapshotCount < 8u)
            {
                Snapshot &s = g_snapshots[g_snapshotCount++];
                s.pc = ctx->pc;
                s.branchPc = ctx->branch_pc;
                s.inDelaySlot = ctx->in_delay_slot;
                s.at = gpr64(*ctx, 1);
                s.v0 = gpr64(*ctx, 2);
                s.v1 = gpr64(*ctx, 3);
                s.a0 = gpr64(*ctx, 4);
                s.a1 = gpr64(*ctx, 5);
                s.a2 = gpr64(*ctx, 6);
                s.a3 = gpr64(*ctx, 7);
                s.t0 = gpr64(*ctx, 8);
                s.t1 = gpr64(*ctx, 9);
                s.highAt = gprHigh64(*ctx, 1);
                s.highV0 = gprHigh64(*ctx, 2);
                s.highV1 = gprHigh64(*ctx, 3);
                s.highA0 = gprHigh64(*ctx, 4);
                s.highA1 = gprHigh64(*ctx, 5);
                s.highA2 = gprHigh64(*ctx, 6);
                s.highA3 = gprHigh64(*ctx, 7);
                s.highT0 = gprHigh64(*ctx, 8);
                s.highT1 = gprHigh64(*ctx, 9);
                s.f0 = floatBits(ctx->f[0]);
                s.f1 = floatBits(ctx->f[1]);
                s.f12 = floatBits(ctx->f[12]);
                s.f13 = floatBits(ctx->f[13]);
                s.f20 = floatBits(ctx->f[20]);
                s.fcr31 = ctx->fcr31;
                s.cycles = runtime.eeScheduler().eeCycleCount();
            }
            return true;
        }
        void W8(uint32_t address, uint32_t value) { *ga2test::mem(address) = static_cast<uint8_t>(value); }
        void W16(uint32_t address, uint32_t value)
        {
            const uint16_t v = static_cast<uint16_t>(value);
            std::memcpy(ga2test::mem(address), &v, sizeof(v));
        }
        uint32_t checkpointEntry()
        {
#if GA2_DISC_IS(ZETTAI)
            return 0x00127620u;
#elif GA2_DISC_IS(MUGEN_1)
            return 0x00127820u;
#elif GA2_DISC_IS(MUGEN_2)
            return 0x001276b0u;
#elif GA2_DISC_IS(EIGOU_1)
            return 0x00127968u;
#else
            return 0x00127820u;
#endif
        }
    } // namespace

    int runN5BGapTiming()
    {
        using namespace ::ga2test;
        installArena();
        R5900Context &ctx = installContext();
        PS2Runtime runtime;
        runtime.eeScheduler().reset(::ga2::g_arena, ctx);
        PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
        auto oldCheckpoint = ::ga2::abi::g_checkpointService;
        ::ga2::g_env.runtime = &runtime;
        ::ga2::abi::g_checkpointService = &observeCheckpoint;
        constexpr uint32_t object = 0x00810000u;
        const int before = counters().failures;

        // The original's 32-bit writes preserve each register's upper 64 bits.
        for (unsigned r = 1; r <= 9; ++r)
            ctx.r[r] = _mm_set_epi64x(static_cast<int64_t>(0x1bc0000000000000ull + r), 0);
        ctx.r[4] = _mm_set_epi64x(static_cast<int64_t>(0x1bc0000000000004ull), object);
        ctx.r[31] = _mm_set_epi64x(0x2345000000000000ll, 0x00123456u);
        ctx.f[13] = 3.25f;
        ctx.f[20] = -7.5f;
        ctx.fcr31 = 0x00abcde0u;

        // A zero-span object has no backward edges even with a pending scheduler stop.
        std::memset(mem(object), 0, 0x40);
        W16(object + 2u, 200u);
        runtime.eeScheduler().requestStop();
        const uint64_t noLoopStart = runtime.eeScheduler().eeCycleCount();
        g_snapshotCount = 0;
        GA2T_CHECK(Common_IsTimeInGap(gptr<void>(object), 0.0f) == 1u);
        GA2T_CHECK(g_snapshotCount == 0u);
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == noLoopStart);

        // Frame 6 passes (0,2), then enters (5,25): checkpoints occur after the +0x84 and +0x5c delay slots.
        W8(object, 2u);
        W16(object + 2u, 200u);
        W16(object + 4u, 0u);
        W16(object + 6u, 2u);
        W16(object + 8u, 5u);
        W16(object + 10u, 20u);
        const uint64_t start = runtime.eeScheduler().eeCycleCount();
        g_snapshotCount = 0;
        GA2T_CHECK(Common_IsTimeInGap(gptr<void>(object), 0.1f) == 0u);
        GA2T_CHECK(g_snapshotCount == 3u);
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - start == 96u);
        GA2T_CHECK(ctx.pc == 0x00123456u && ctx.branch_pc == checkpointEntry() + 0x30u);
        if (g_snapshotCount >= 3u)
        {
            const uint32_t entry = checkpointEntry();
            const Snapshot &first = g_snapshots[0];
            GA2T_CHECK(first.pc == entry + 0x58u && first.branchPc == entry + 0x84u && !first.inDelaySlot);
            GA2T_CHECK(first.v0 == 2u && first.v1 == 0u && first.a0 == object + 6u && first.a1 == 0u);
            GA2T_CHECK(first.a2 == 0u && first.a3 == 6u && first.t0 == object + 4u && first.t1 == 2u);
            GA2T_CHECK(first.f0 == 6u && first.f1 == 0x3f000000u && first.f12 == floatBits(6.5f));
            GA2T_CHECK(first.f13 == floatBits(3.25f) && first.f20 == floatBits(-7.5f) && first.fcr31 == 0x00abcde0u);
            GA2T_CHECK(first.at == 0x3f000000u);
            GA2T_CHECK(first.highAt == 0x1bc0000000000001ull && first.highV0 == 0x1bc0000000000002ull);
            GA2T_CHECK(first.highV1 == 0x1bc0000000000003ull && first.highA0 == 0x1bc0000000000004ull);
            GA2T_CHECK(first.highA1 == 0x1bc0000000000005ull && first.highA2 == 0x1bc0000000000006ull);
            GA2T_CHECK(first.highA3 == 0x1bc0000000000007ull && first.highT0 == 0x1bc0000000000008ull);
            GA2T_CHECK(first.highT1 == 0x1bc0000000000009ull);
            GA2T_CHECK(first.cycles == start + 32u);

            const Snapshot &second = g_snapshots[1];
            GA2T_CHECK(second.pc == entry + 0x58u && second.branchPc == entry + 0x84u && !second.inDelaySlot);
            GA2T_CHECK(second.v0 == 25u && second.v1 == 0u && second.a0 == object + 6u && second.a1 == 5u);
            GA2T_CHECK(second.a2 == 1u && second.a3 == 6u && second.t0 == object + 4u && second.t1 == 2u);
            GA2T_CHECK(second.f0 == 6u && second.f1 == 0x3f000000u && second.f12 == floatBits(6.5f));
            GA2T_CHECK(second.cycles == start + 64u);

            const Snapshot &third = g_snapshots[2];
            GA2T_CHECK(third.pc == entry + 0x30u && third.branchPc == entry + 0x5cu && !third.inDelaySlot);
            GA2T_CHECK(third.v0 == 1u && third.v1 == 0u && third.a0 == object + 6u && third.a1 == 5u);
            GA2T_CHECK(third.a2 == 2u && third.a3 == 6u && third.t0 == object + 4u && third.t1 == 2u);
            GA2T_CHECK(third.f0 == 6u && third.f1 == 0x3f000000u && third.f12 == floatBits(6.5f));
            GA2T_CHECK(third.cycles == start + 96u);
        }

        // A frame after the only span takes the start-comparison checkpoint once, then exits with a gap result.
        W8(object, 1u);
        W16(object + 4u, 0u);
        W16(object + 6u, 2u);
        const uint64_t oneEdgeStart = runtime.eeScheduler().eeCycleCount();
        g_snapshotCount = 0;
        GA2T_CHECK(Common_IsTimeInGap(gptr<void>(object), 0.05f) == 1u); // frame 3
        GA2T_CHECK(g_snapshotCount == 1u);
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - oneEdgeStart == 32u);
        if (g_snapshotCount == 1u)
        {
            GA2T_CHECK(g_snapshots[0].pc == checkpointEntry() + 0x58u);
            GA2T_CHECK(g_snapshots[0].branchPc == checkpointEntry() + 0x84u);
            GA2T_CHECK(g_snapshots[0].cycles == oneEdgeStart + 32u);
        }
        GA2T_CHECK(ctx.pc == 0x00123456u && ctx.branch_pc == checkpointEntry() + 0x8cu);

        // CVT.W.S reaches the exclusive end bound exactly; the initial check returns before reading count or spinning.
        W16(object + 2u, 200u);
        g_snapshotCount = 0;
        const uint64_t edgeStart = runtime.eeScheduler().eeCycleCount();
        GA2T_CHECK(Common_IsTimeInGap(gptr<void>(object), 199.5f / 60.0f) == 0u);
        GA2T_CHECK(g_snapshotCount == 0u);
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == edgeStart);

        ::ga2::abi::g_checkpointService = oldCheckpoint;
        ::ga2::g_env.runtime = oldRuntime;
        return counters().failures - before;
    }
    GA2T_REGISTER(runN5BGapTiming);
} // namespace tests
GA2_END_DISC_NS
