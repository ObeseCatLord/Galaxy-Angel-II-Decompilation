#include "ga2gen.h"

#include "test_support.h"

#include <array>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kOutput = 0x00010040u;
        constexpr uint32_t kReturnPc = 0x00100200u;
        constexpr int64_t kTopLane = 0x12345678abcdef01ll;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kDataFirst = 0x007f8df0u, kDataRest = 0x007f8f00u;
        constexpr uint32_t kTypeBase = 0x002d0000u, kType = 0x002d66b0u;
        constexpr uint32_t kWordBase = 0x002d0000u, kWordAddress = 0x002d20a0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kDataFirst = 0x00516930u, kDataRest = 0x00516a40u;
        constexpr uint32_t kTypeBase = 0x002f0000u, kType = 0x002f2ec8u;
        constexpr uint32_t kWordBase = 0x002f0000u, kWordAddress = 0x002ee6a0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kDataFirst = 0x007faa70u, kDataRest = 0x007fab80u;
        constexpr uint32_t kTypeBase = 0x002e0000u, kType = 0x002d81f8u;
        constexpr uint32_t kWordBase = 0x002d0000u, kWordAddress = 0x002d3ba0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kDataFirst = 0x005251b0u, kDataRest = 0x005252c0u;
        constexpr uint32_t kTypeBase = 0x00300000u, kType = 0x00301108u;
        constexpr uint32_t kWordBase = 0x00300000u, kWordAddress = 0x002fc7a0u;
#else
        constexpr uint32_t kDataFirst = 0x00517db0u, kDataRest = 0x00517ec0u;
        constexpr uint32_t kTypeBase = 0x002f0000u, kType = 0x002f3f88u;
        constexpr uint32_t kWordBase = 0x002f0000u, kWordAddress = 0x002ef760u;
#endif

        int64_t low(const R5900Context &cpu, unsigned reg)
        {
            return _mm_cvtsi128_si64(cpu.r[reg]);
        }

        int64_t upper(const R5900Context &cpu, unsigned reg)
        {
            return _mm_cvtsi128_si64(_mm_srli_si128(cpu.r[reg], 8));
        }

        template<auto Function>
        void runLeaf(PS2Runtime &runtime, R5900Context &cpu, uint32_t entry)
        {
            cpu.pc = entry;
            cpu.r[2] = _mm_set_epi64x(kTopLane, -10);
            cpu.r[3] = _mm_set_epi64x(kTopLane, -20);
            cpu.r[31] = _mm_cvtsi64_si128(kReturnPc);
            const auto cycles = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<Function, 0u>(::ga2::g_arena, &cpu, &runtime);
            GA2T_CHECK(cpu.pc == kReturnPc);
            GA2T_CHECK(upper(cpu, 2) == kTopLane);
            GA2T_CHECK(upper(cpu, 3) == kTopLane);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == cycles);
        }

        void checkSelectedWord(PS2Runtime &runtime)
        {
            constexpr uint32_t pattern = 0x81357900u;
            for (uint32_t i = 0; i < 3; ++i)
                ::ga2::store<uint32_t>(kDataFirst + i*4u, pattern + i);
            for (uint32_t i = 0; i < 12; ++i)
                ::ga2::store<uint32_t>(kDataRest + i*4u, pattern + 3u + i);

            constexpr std::array<uint32_t, 15> values{1, 0, 2, 3, 5, 4, 6, 7, 8, 9, 10, 11, 12, 13, 14};
            R5900Context cpu{};
            cpu.r[5] = _mm_set_epi64x(kTopLane, 0x789abcde00000000ll | kOutput);
            for (uint32_t selector = 0; selector < values.size(); ++selector)
            {
                cpu.r[4] = _mm_set_epi64x(kTopLane, selector);
                runLeaf<&Axl_CopySelectedWord_C04624>(runtime, cpu, kAddr_Axl_CopySelectedWord_C04624);
                const uint32_t expected = pattern + values[selector];
                GA2T_CHECK(::ga2::load<uint32_t>(kOutput) == expected);
                GA2T_CHECK(low(cpu, 2) == 1 && low(cpu, 3) == static_cast<int32_t>(expected));
            }

            constexpr std::array<uint64_t, 3> outside{15u, 0x100000000ull, 0xffffffffffffffffull};
            for (const auto selector : outside)
            {
                ::ga2::store<uint32_t>(kOutput, 0xc0dec0deu);
                cpu.r[4] = _mm_set_epi64x(kTopLane, static_cast<int64_t>(selector));
                runLeaf<&Axl_CopySelectedWord_C04624>(runtime, cpu, kAddr_Axl_CopySelectedWord_C04624);
                GA2T_CHECK(low(cpu, 2) == 0 && low(cpu, 3) == -20);
                GA2T_CHECK(::ga2::load<uint32_t>(kOutput) == 0xc0dec0deu);
            }
        }

        void checkWords(PS2Runtime &runtime)
        {
            R5900Context cpu{};
            cpu.r[5] = _mm_set_epi64x(kTopLane, 0x11223344888899aall);
            cpu.r[6] = _mm_set_epi64x(kTopLane, 0x2233445599aabbccll);
            for (const bool null : {true, false})
            {
                for (unsigned offset : {0u, 4u, 8u, 12u})
                    ::ga2::store<uint32_t>(kOutput + offset, 0xfefefefeu);
                cpu.r[4] = _mm_set_epi64x(kTopLane, null ? 0 : 0x5678123400000000ll | kOutput);
                runLeaf<&Abi_SiTypeInfoInitialize>(runtime, cpu, kAddr_Abi_SiTypeInfoInitialize);
                GA2T_CHECK(low(cpu, 2) == static_cast<int64_t>(null ? kTypeBase : kType));
                GA2T_CHECK(low(cpu, 3) == -20);
                GA2T_CHECK(::ga2::load<uint32_t>(kOutput) == (null ? 0xfefefefeu : 0x888899aau));
                GA2T_CHECK(::ga2::load<uint32_t>(kOutput + 4u) == (null ? 0xfefefefeu : kType));
                GA2T_CHECK(::ga2::load<uint32_t>(kOutput + 8u) == (null ? 0xfefefefeu : 0x99aabbccu));
                GA2T_CHECK(::ga2::load<uint32_t>(kOutput + 12u) == 0xfefefefeu);
            }

            // The EE branch tests all 64 bits even though the stores use the low address word.
            cpu.r[4] = _mm_set_epi64x(kTopLane, 0x100000000ll);
            runLeaf<&Abi_SiTypeInfoInitialize>(runtime, cpu, kAddr_Abi_SiTypeInfoInitialize);
            GA2T_CHECK(low(cpu, 2) == kType);
            GA2T_CHECK(::ga2::load<uint32_t>(0u) == 0x888899aau);
            GA2T_CHECK(::ga2::load<uint32_t>(4u) == kType);
            GA2T_CHECK(::ga2::load<uint32_t>(8u) == 0x99aabbccu);

            for (const int32_t word : {int32_t{-12345}, int32_t{0x12345}})
            {
                ::ga2::store<int32_t>(kWordAddress, word);
                runLeaf<&Common_ReadGlobalWord_C06062>(runtime, cpu, kAddr_Common_ReadGlobalWord_C06062);
                GA2T_CHECK(low(cpu, 2) == word && low(cpu, 3) == kWordBase);
            }
        }

        int runFrontierPrimitives()
        {
            const int before = ::ga2test::counters().failures;
            ::ga2test::installArena();
            PS2Runtime runtime;
            checkWords(runtime);
            checkSelectedWord(runtime);
            return ::ga2test::counters().failures - before;
        }
        GA2T_REGISTER(runFrontierPrimitives);
    }
}
GA2_END_DISC_NS
