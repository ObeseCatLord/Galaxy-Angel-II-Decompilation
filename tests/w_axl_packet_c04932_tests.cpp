#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "runtime/ee_scheduler.h"
#include "test_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kOutput = 0x00010040u;
        constexpr uint32_t kReturnPc = 0x00100200u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kPrefix = 0x007fe0d0u, kMode = 0x002cf7c8u;
        constexpr uint32_t kWordAddress = 0x007f8f00u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kPrefix = 0x0051bc10u, kMode = 0x002ebdc8u;
        constexpr uint32_t kWordAddress = 0x00516a40u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kPrefix = 0x007ffd50u, kMode = 0x002d12c8u;
        constexpr uint32_t kWordAddress = 0x007fab80u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kPrefix = 0x0052a490u, kMode = 0x002f9ec8u;
        constexpr uint32_t kWordAddress = 0x005252c0u;
#else
        constexpr uint32_t kPrefix = 0x0051d090u, kMode = 0x002ece88u;
        constexpr uint32_t kWordAddress = 0x00517ec0u;
#endif
        constexpr uint32_t kFlags = kData_AxlBss + 0x1d90u;

        uint64_t low(const R5900Context &cpu, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(cpu.r[reg]));
        }

        uint64_t upper(const R5900Context &cpu, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(cpu.r[reg], 8)));
        }

        uint64_t sign32(uint32_t value)
        {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        }

        int32_t expectedMapped(int32_t selector)
        {
            switch (selector)
            {
            case 1: return 0;
            case 2: return 1;
            case 3: return 3;
            case 18:
            case 34: return 2;
            case 19: return 4;
            case 35: return 5;
            default: return -1;
            }
        }

        void prepare(R5900Context &cpu, uint32_t output, int32_t selector, uint64_t special)
        {
            cpu = R5900Context{};
            cpu.pc = kAddr_Axl_BuildDefaultPacket_C04932;
            cpu.r[4] = _mm_set_epi64x(0x7123456789abcdefll, static_cast<int64_t>(output));
            cpu.r[5] = _mm_set_epi64x(0x6123456789abcdefll, selector);
            cpu.r[6] = _mm_cvtsi64_si128(static_cast<int64_t>(special));
            cpu.r[7] = _mm_set_epi64x(0x4123456789abcdefll, 0x87654321u);
            cpu.r[8] = _mm_set_epi64x(0x3123456789abcdefll, 0x55667788u);
            cpu.r[16] = _mm_set_epi64x(0x2123456789abcdefll, 0x11112222u);
            cpu.r[17] = _mm_set_epi64x(0x2223456789abcdefll, 0x33334444u);
            cpu.r[18] = _mm_set_epi64x(0x2323456789abcdefll, 0x55556666u);
            cpu.r[19] = _mm_set_epi64x(0x2423456789abcdefll, 0x77778888u);
            cpu.r[20] = _mm_set_epi64x(0x2523456789abcdefll, 0x9999aaaau);
            cpu.r[29] = _mm_cvtsi64_si128(0x0001f000);
            cpu.r[31] = _mm_cvtsi64_si128(kReturnPc);
        }

        void invoke(PS2Runtime &runtime, R5900Context &cpu)
        {
            ::ga2::abi::callin<&Axl_BuildDefaultPacket_C04932, 0u>(::ga2::g_arena, &cpu, &runtime);
        }

        void checkAllSelectors(PS2Runtime &runtime)
        {
            const uint32_t flags = 0x89abcdefu;
            ::ga2::store<uint32_t>(kFlags, flags);
            ::ga2::store<int32_t>(kMode, 5);
            for (int32_t selector = 1; selector <= 35; ++selector)
            {
                constexpr uint32_t canary = 0xc0dec0deu;
                ::ga2::store<uint32_t>(kOutput - 4u, canary);
                for (uint32_t i = 0; i < 16; ++i)
                    ::ga2::store<uint32_t>(kOutput + i * 4u, canary);
                R5900Context cpu{};
                prepare(cpu, kOutput, selector, 0u);
                const uint64_t cycles = runtime.eeScheduler().eeCycleCount();
                invoke(runtime, cpu);
                const int32_t mapped = expectedMapped(selector);
                const uint32_t elapsed = static_cast<uint32_t>(runtime.eeScheduler().eeCycleCount() - cycles);
                const uint32_t expectedCycles = mapped < 0 ? 32u : 72u;
                GA2T_CHECK(elapsed == expectedCycles);
                GA2T_CHECK(low(cpu, 2) == static_cast<uint64_t>(mapped < 0 ? 0 : 12));
                GA2T_CHECK(low(cpu, 3) == (mapped < 0 ? 1u : sign32((((flags & ~7u) | static_cast<uint32_t>(mapped)) << 15) | 0x30004000u)));
                GA2T_CHECK(low(cpu, 4) == (mapped < 0 ? kOutput : 0x30000000u));
                GA2T_CHECK(low(cpu, 5) == sign32(static_cast<uint32_t>(selector) - 1u));
                GA2T_CHECK(low(cpu, 6) == 0u);
                GA2T_CHECK(low(cpu, 7) == 0x87654321u);
                GA2T_CHECK(low(cpu, 8) == 0x55667788u);
                GA2T_CHECK(cpu.pc == kReturnPc && low(cpu, 29) == 0x1f000u && low(cpu, 31) == kReturnPc);
                GA2T_CHECK(upper(cpu, 4) == 0x7123456789abcdefll && upper(cpu, 7) == 0x4123456789abcdefll);
                GA2T_CHECK(::ga2::load<uint32_t>(kOutput - 4u) == canary);
                if (mapped < 0)
                    GA2T_CHECK(::ga2::load<uint32_t>(kOutput) == canary);
                else
                {
                    GA2T_CHECK(::ga2::load<uint32_t>(kOutput) == 0u);
                    GA2T_CHECK(::ga2::load<uint32_t>(kOutput + 4u) == (((flags & ~7u) | static_cast<uint32_t>(mapped)) << 15 | 0x30004000u));
                    GA2T_CHECK(::ga2::load<uint32_t>(kOutput + 8u) == 0x412u);
                    GA2T_CHECK(::ga2::load<uint32_t>(kOutput + 40u) == 0u);
                    GA2T_CHECK(::ga2::load<uint32_t>(kOutput + 44u) == 0u);
                    GA2T_CHECK(::ga2::load<uint32_t>(kOutput + 48u) == canary);
                }
            }
        }

        void checkModesAndAliasing(PS2Runtime &runtime)
        {
            const uint32_t flags = 0x1234567bu;
            const uint32_t selectedWord = 0x87654321u;
            ::ga2::store<uint32_t>(kFlags, flags);
            ::ga2::store<uint32_t>(kWordAddress, selectedWord);
            for (const int32_t mode : {1, 5})
            {
                ::ga2::store<int32_t>(kMode, mode);
                for (const bool alias : {false, true})
                {
                    const uint32_t output = alias ? kPrefix : kOutput;
                    ::ga2::store<uint32_t>(output - 4u, 0xcafebabeu);
                    for (uint32_t i = 0; i < 21; ++i)
                        ::ga2::store<uint32_t>(output + i * 4u, 0xcafebabeu);
                    for (uint32_t i = 0; i < 4; ++i)
                        ::ga2::store<uint32_t>(kPrefix + i * 4u, 0xa0b0c000u + i);
                    R5900Context cpu{};
                    prepare(cpu, output, 3, 0x100000000ull); // the original tests the full 64-bit a2
                    const uint64_t cycles = runtime.eeScheduler().eeCycleCount();
                    invoke(runtime, cpu);
                    const uint32_t elapsed = static_cast<uint32_t>(runtime.eeScheduler().eeCycleCount() - cycles);
                    GA2T_CHECK(elapsed == (mode == 5 ? 96u : 88u));
                    GA2T_CHECK(low(cpu, 2) == 16u && low(cpu, 4) == (mode == 5 ? 0x30000000u : 0x30004000u) &&
                                low(cpu, 5) == (mode == 5 ? 0x1efc0u : 0x412u));
                    GA2T_CHECK(low(cpu, 6) == kPrefix && low(cpu, 7) == 0x87654321u);
                    GA2T_CHECK(::ga2::load<uint32_t>(output - 4u) == 0xcafebabeu);
                    for (uint32_t i = 0; i < 4; ++i)
                        GA2T_CHECK(::ga2::load<uint32_t>(output + i * 4u) == 0xa0b0c000u + i);
                    const uint32_t flagsForPacket = (flags & ~0x27u) | 3u | ((selectedWord & 1u) << 5);
                    const uint32_t packet = output + 0x10u;
                    GA2T_CHECK(::ga2::load<uint32_t>(packet) == 0u);
                    GA2T_CHECK(::ga2::load<uint32_t>(packet + 4u) == ((flagsForPacket << 15) | 0x30004000u));
                    GA2T_CHECK(::ga2::load<uint32_t>(packet + 8u) == 0x412u);
                    GA2T_CHECK(::ga2::load<uint32_t>(packet + 20u) == (mode == 5 ? 0u : 0x30000000u));
                    GA2T_CHECK(::ga2::load<uint32_t>(packet + 36u) == (mode == 5 ? 0u : ((((flagsForPacket & ~7u) | 5u) << 15) | 0x30004000u)));
                    GA2T_CHECK(::ga2::load<uint32_t>(packet + 40u) == (mode == 5 ? 0u : 0x412u));
                    GA2T_CHECK(::ga2::load<uint32_t>(packet + 44u) == 0u);
                    GA2T_CHECK(::ga2::load<uint32_t>(packet + 64u) == 0xcafebabeu);
                }
            }
        }

        struct SelectedWordDispatch
        {
            uint64_t v0{};
            uint64_t v1{};
            uint32_t branch{};
            unsigned visits{};
        } g_selectedEpilogue, g_selectedReturn;

        bool observeSelectedWord(PS2Runtime &, R5900Context *ctx)
        {
            constexpr uint32_t entry = kAddr_Axl_CopySelectedWord_C04624;
            if (ctx->pc == entry + 0x120u)
                g_selectedEpilogue = {low(*ctx, 2), low(*ctx, 3), ctx->branch_pc, g_selectedEpilogue.visits + 1u};
            if (ctx->pc == kAddr_Axl_BuildDefaultPacket_C04932 + 0xe4u && ctx->branch_pc == entry + 0x120u)
                g_selectedReturn = {low(*ctx, 2), low(*ctx, 3), ctx->branch_pc, g_selectedReturn.visits + 1u};
            return true;
        }

        void checkSelectedWordContinuation()
        {
            PS2Runtime runtime;
            runtime.eeScheduler().requestStop();
            const auto oldService = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &observeSelectedWord;
            g_selectedEpilogue = {};
            g_selectedReturn = {};
            ::ga2::store<int32_t>(kMode, 1);
            constexpr uint32_t word = 0x87654321u;
            ::ga2::store<uint32_t>(kWordAddress, word);
            R5900Context cpu{};
            prepare(cpu, kOutput, 3, 1);
            invoke(runtime, cpu);
            ::ga2::abi::g_checkpointService = oldService;

            constexpr uint32_t entry = kAddr_Axl_CopySelectedWord_C04624;
            const uint32_t loadedBase = (kWordAddress + 0x8000u) & 0xffff0000u;
            GA2T_CHECK(g_selectedEpilogue.visits == 1u && g_selectedEpilogue.branch == entry + 0x60u);
            GA2T_CHECK(g_selectedEpilogue.v0 == loadedBase && g_selectedEpilogue.v1 == sign32(word));
            GA2T_CHECK(g_selectedReturn.visits == 1u && g_selectedReturn.v0 == 1u && g_selectedReturn.v1 == sign32(word));
        }

        void checkOutOfRange(PS2Runtime &runtime)
        {
            for (const int32_t selector : {0, 36, -1, INT32_MIN})
            {
                constexpr uint32_t canary = 0xdeadbeefu;
                ::ga2::store<uint32_t>(kOutput, canary);
                R5900Context cpu{};
                prepare(cpu, kOutput, selector, 0u);
                const uint64_t cycles = runtime.eeScheduler().eeCycleCount();
                invoke(runtime, cpu);
                GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles == 24u);
                GA2T_CHECK(low(cpu, 2) == 0u && low(cpu, 3) == 1u);
                GA2T_CHECK(low(cpu, 5) == sign32(static_cast<uint32_t>(selector) - 1u));
                GA2T_CHECK(::ga2::load<uint32_t>(kOutput) == canary);
            }
        }

        int runAxlPacketC04932()
        {
            const int before = ::ga2test::counters().failures;
            ::ga2test::installArena();
            PS2Runtime runtime;
            checkAllSelectors(runtime);
            checkModesAndAliasing(runtime);
            checkSelectedWordContinuation();
            checkOutOfRange(runtime);
            return ::ga2test::counters().failures - before;
        }
        GA2T_REGISTER(runAxlPacketC04932);
    }
}
GA2_END_DISC_NS
