#include "ga2gen.h"

#include "test_support.h"
#include "runtime/ee_scheduler.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kOutput = 0x00012000u;
        constexpr uint32_t kReturnPc = 0x00100200u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kWordBase = 0x007f8df0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kWordBase = 0x00516930u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kWordBase = 0x007faa70u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kWordBase = 0x005251b0u;
#else
        constexpr uint32_t kWordBase = 0x00517db0u;
#endif
        constexpr uint32_t kWord6 = kWordBase + 0x11cu;
        constexpr uint32_t kWord7 = kWordBase + 0x120u;
        constexpr uint32_t kWord8 = kWordBase + 0x124u;
        constexpr uint32_t kWord11 = kWordBase + 0x130u;
        constexpr uint32_t kEntrySp = 0x00f00000u;
        constexpr uint32_t kFrameSp = kEntrySp - 0x40u;

        struct CheckpointProbe
        {
            uint32_t calls = 0;
            uint64_t flags = 0;
            uint64_t optional = 0;
            uint64_t output = 0;
            uint64_t originalV0 = 0;
            uint64_t originalV1 = 0;
            uint64_t originalA3 = 0;
            uint64_t originalT0 = 0;
        };
        CheckpointProbe *g_checkpointProbe = nullptr;

        int64_t low(const R5900Context &cpu, unsigned reg)
        {
            return _mm_cvtsi128_si64(cpu.r[reg]);
        }

        bool observeCheckpoint(PS2Runtime &, R5900Context *ctx)
        {
            static constexpr uint32_t kJalOffsets[4]{0x2cu, 0x38u, 0x44u, 0x50u};
            static constexpr uint32_t kContinuations[4]{0x34u, 0x40u, 0x4cu, 0x58u};
            static constexpr uint64_t kSelectors[4]{6u, 7u, 8u, 11u};
            const uint32_t pass = g_checkpointProbe->calls++;
            const uint32_t index = pass / 3u;
            const uint32_t phase = pass % 3u;
            GA2T_CHECK(index < 4u);
            if (index >= 4u)
                return true;
            constexpr uint32_t kStoreBranches[4]{0x90u, 0xa0u, 0xb0u, 0xe0u};
            constexpr uint32_t success = kAddr_Axl_CopySelectedWord_C04624 + 0x120u;
            if (phase == 0u)
            {
                GA2T_CHECK(ctx->pc == kAddr_Axl_CopySelectedWord_C04624);
                GA2T_CHECK(ctx->branch_pc == kAddr_Axl_FrontierFlag_C04989 + kJalOffsets[index]);
            }
            else
            {
                GA2T_CHECK(ctx->pc == (phase == 1u ? success : kAddr_Axl_FrontierFlag_C04989 + kContinuations[index]));
                GA2T_CHECK(ctx->branch_pc == (phase == 1u ? kAddr_Axl_CopySelectedWord_C04624 + kStoreBranches[index] : success));
                GA2T_CHECK(::ga2::load<uint32_t>(kFrameSp + index * 4u) == 1u);
            }
            GA2T_CHECK(static_cast<uint32_t>(low(*ctx, 31)) ==
                       kAddr_Axl_FrontierFlag_C04989 + kContinuations[index]);
            GA2T_CHECK(!ctx->in_delay_slot);
            GA2T_CHECK(static_cast<uint32_t>(low(*ctx, 29)) == kFrameSp);
            GA2T_CHECK(static_cast<uint64_t>(low(*ctx, 4)) == kSelectors[index]);
            GA2T_CHECK(static_cast<uint64_t>(low(*ctx, 5)) == kFrameSp + index * 4u);
            GA2T_CHECK(static_cast<uint64_t>(low(*ctx, 6)) == g_checkpointProbe->optional);
            GA2T_CHECK(static_cast<uint64_t>(low(*ctx, 16)) == g_checkpointProbe->flags);
            GA2T_CHECK(static_cast<uint64_t>(low(*ctx, 17)) == g_checkpointProbe->flags);
            GA2T_CHECK(static_cast<uint64_t>(low(*ctx, 18)) == g_checkpointProbe->optional);
            GA2T_CHECK(static_cast<uint64_t>(low(*ctx, 19)) == g_checkpointProbe->output);
            GA2T_CHECK(static_cast<uint64_t>(low(*ctx, 7)) == g_checkpointProbe->originalA3);
            GA2T_CHECK(static_cast<uint64_t>(low(*ctx, 2)) == (phase == 1u ? (kWordBase + 0x8000u) & 0xffff0000u : pass == 0u ? g_checkpointProbe->originalV0 : 1u));
            GA2T_CHECK(static_cast<uint64_t>(low(*ctx, 3)) == (pass == 0u ? g_checkpointProbe->originalV1 : 1u));
            GA2T_CHECK(static_cast<uint64_t>(low(*ctx, 8)) == g_checkpointProbe->originalT0);
            return true;
        }

        void run(PS2Runtime &runtime, R5900Context &cpu, uint64_t flags, uint64_t optional,
                 uint64_t output = kOutput)
        {
            cpu.pc = kAddr_Axl_FrontierFlag_C04989;
            cpu.r[4] = _mm_cvtsi64_si128(static_cast<int64_t>(output));
            cpu.r[5] = _mm_cvtsi64_si128(static_cast<int64_t>(flags));
            cpu.r[6] = _mm_cvtsi64_si128(static_cast<int64_t>(optional));
            cpu.r[31] = _mm_cvtsi64_si128(kReturnPc);
            ::ga2::abi::callin<&Axl_FrontierFlag_C04989, 0u>(::ga2::g_arena, &cpu, &runtime);
            GA2T_CHECK(cpu.pc == kReturnPc);
            GA2T_CHECK(cpu.branch_pc == kAddr_Axl_FrontierFlag_C04989 + 0x100u && !cpu.in_delay_slot);
            GA2T_CHECK(low(cpu, 2) == 1);
        }

        void setWords(int32_t six, int32_t seven, int32_t eight, int32_t eleven)
        {
            ::ga2::store<int32_t>(kWord6, six);
            ::ga2::store<int32_t>(kWord7, seven);
            ::ga2::store<int32_t>(kWord8, eight);
            ::ga2::store<int32_t>(kWord11, eleven);
        }
    }

    int runFrontierFlag()
    {
        const int before = ::ga2test::counters().failures;
        ::ga2test::installArena();
        R5900Context &cpu = ::ga2test::installContext();
        cpu.r[29] = _mm_cvtsi64_si128(kEntrySp);
        cpu.r[16] = _mm_cvtsi64_si128(0x11111111);
        cpu.r[17] = _mm_cvtsi64_si128(0x22222222);
        cpu.r[18] = _mm_cvtsi64_si128(0x33333333);
        cpu.r[19] = _mm_cvtsi64_si128(0x44444444);
        cpu.r[31] = _mm_cvtsi64_si128(kReturnPc);
        PS2Runtime runtime;

        // Clear low two bits, select bit 1 for word6 == 1, and set bit 2 on the equal-word branch.
        setWords(1, 1, 0, 0);
        const uint64_t cycles = runtime.eeScheduler().eeCycleCount();
        run(runtime, cpu, 0x1234567800000000ull, 0u);
        GA2T_CHECK(::ga2::load<uint32_t>(kOutput) == 6u);
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles == 4u * 3u * 8u);
        GA2T_CHECK(low(cpu, 16) == 0x11111111 && low(cpu, 17) == 0x22222222);
        GA2T_CHECK(low(cpu, 18) == 0x33333333 && low(cpu, 19) == 0x44444444);
        GA2T_CHECK(low(cpu, 29) == kEntrySp);
        GA2T_CHECK(low(cpu, 4) == -0x101 && low(cpu, 5) == 0x1234567800000001ll);
        GA2T_CHECK(low(cpu, 6) == 1 && low(cpu, 7) == 1 && low(cpu, 3) == 0 && low(cpu, 8) == 0);

        // Output is an unconditional sw, so a null pointer still writes guest address zero.
        run(runtime, cpu, 0u, 0u, 0u);
        GA2T_CHECK(::ga2::load<uint32_t>(0u) == 6u);

        // Equal zero words do not take the movz block: the branch skips it when word6 != 1.
        setWords(0, 0, 0, 0);
        run(runtime, cpu, 0u, 0u);
        GA2T_CHECK(::ga2::load<uint32_t>(kOutput) == 1u);

        // When bit zero starts set the low-bit selection branch is skipped; each enabled toggle clears or restores its bit.
        setWords(7, 8, 1, 0);
        run(runtime, cpu, 0xfedcba9876543901ull, 0u, uint64_t{0x100000000u} | kOutput);
        GA2T_CHECK(::ga2::load<uint32_t>(kOutput) == 0x76543801u);
        GA2T_CHECK(static_cast<uint64_t>(low(cpu, 4)) == 0xfedcba9876543901ull && low(cpu, 5) == kFrameSp + 12u);
        GA2T_CHECK(low(cpu, 6) == 0 && low(cpu, 7) == 1 && low(cpu, 3) == 1 && low(cpu, 8) == 0x100);
        setWords(7, 8, 0, 1);
        run(runtime, cpu, 0x0000000000000900ull, 0u);
        GA2T_CHECK(::ga2::load<uint32_t>(kOutput) == 0x00000101u);
        GA2T_CHECK(low(cpu, 4) == 0x101 && low(cpu, 5) == 0x901);
        GA2T_CHECK(low(cpu, 6) == 7 && low(cpu, 7) == 1 && low(cpu, 3) == 0 && low(cpu, 8) == 0x100);

        // The 64-bit optional register is tested before its low 32-bit address is used; the second store wins on alias.
        setWords(0, 0, 0, 0);
        ::ga2::store<uint32_t>(kOutput + 4u, 0xfeedfaceu);
        run(runtime, cpu, 0x8000000000000001ull, uint64_t{0x100000000u} | (kOutput + 4u));
        GA2T_CHECK(::ga2::load<uint32_t>(kOutput) == 1u);
        GA2T_CHECK(::ga2::load<uint32_t>(kOutput + 4u) == 1u);
        run(runtime, cpu, 0x8000000000000001ull, uint64_t{0x100000000u} | kOutput);
        GA2T_CHECK(::ga2::load<uint32_t>(kOutput) == 1u);

        // Keep an event pending so the call, return and continuation checkpoints are observed by this test hook.
        setWords(1, 1, 1, 1);
        cpu.r[2] = _mm_cvtsi64_si128(0x55u);
        cpu.r[3] = _mm_cvtsi64_si128(0x33u);
        cpu.r[7] = _mm_cvtsi64_si128(0x77u);
        cpu.r[8] = _mm_cvtsi64_si128(0x88u);
        CheckpointProbe probe{0u, 0x1234000000000000ull, 0x200010000u,
                              uint64_t{0x100000000u} | kOutput, 0x55u, 0x33u, 0x77u, 0x88u};
        g_checkpointProbe = &probe;
        const auto oldCheckpointService = ::ga2::abi::g_checkpointService;
        ::ga2::abi::g_checkpointService = &observeCheckpoint;
        runtime.eeScheduler().postEvent(EeEvent{});
        run(runtime, cpu, probe.flags, probe.optional, probe.output);
        ::ga2::abi::g_checkpointService = oldCheckpointService;
        g_checkpointProbe = nullptr;
        GA2T_CHECK(probe.calls == 12u);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runFrontierFlag);
}
GA2_END_DISC_NS
