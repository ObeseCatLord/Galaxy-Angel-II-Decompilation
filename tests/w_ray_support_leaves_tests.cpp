// Art-free register and memory checks for the two ray-parent support leaves.
#include "ga2gen.h"

#include "ga2/data_addr_n4_b.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kTable = 0x00140000u;
        constexpr uint32_t kObject = 0x00150000u;
        constexpr uint32_t kReturn = 0x00123456u;
        constexpr uint64_t kUpperLane = 0xa5a5c3c35a5a3c3cull;

        uint32_t readWord(uint32_t address)
        {
            uint32_t result;
            std::memcpy(&result, mem(address), sizeof(result));
            return result;
        }
        void writeWord(uint32_t address, uint32_t value)
        {
            std::memcpy(mem(address), &value, sizeof(value));
        }
        uint64_t lowLane(const __m128i &reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(reg)); }
        uint64_t highLane(const __m128i &reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(reg, reg)));
        }
        uint64_t sign32(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
        void seedRegisters(R5900Context &ctx)
        {
            ctx = R5900Context{};
            for (unsigned reg = 1; reg < 32; ++reg)
                ctx.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kUpperLane), static_cast<int64_t>(0x1122334400000000ull + reg));
            ctx.r[31] = _mm_set_epi64x(static_cast<int64_t>(kUpperLane), kReturn);
        }
        void checkUntouched(const R5900Context &ctx, unsigned changedA, unsigned changedB, uint64_t a0 = 0x1122334400000004ull)
        {
            for (unsigned reg = 1; reg < 32; ++reg)
            {
                if (reg == changedA || reg == changedB)
                    continue;
                const uint64_t expected = reg == 31 ? kReturn : reg == 4 ? a0 : 0x1122334400000000ull + reg;
                GA2T_CHECK(lowLane(ctx.r[reg]) == expected);
                GA2T_CHECK(highLane(ctx.r[reg]) == kUpperLane);
            }
        }

        void testC00901()
        {
            const uint32_t floatBits = 0x40490fdbu;
            writeWord(kData_KeyedEntryTablePtr, kTable);
            writeWord(kTable + 0xcu, floatBits);

            R5900Context &ctx = installContext();
            seedRegisters(ctx);
            ctx.pc = kAddr_Common_GetKeyedEntryTableFloat12;
            ctx.branch_pc = 0x76543210u;
            float result = Common_GetKeyedEntryTableFloat12();
            uint32_t resultBits;
            std::memcpy(&resultBits, &result, sizeof(resultBits));

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t wantV0 = 0x002c0000u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t wantV0 = 0x002d0000u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t wantV0 = 0x002e0000u;
#else
            constexpr uint32_t wantV0 = 0x002e0000u;
#endif
            GA2T_CHECK(resultBits == floatBits);
            GA2T_CHECK(lowLane(ctx.r[2]) == sign32(wantV0) && highLane(ctx.r[2]) == kUpperLane);
            GA2T_CHECK(lowLane(ctx.r[3]) == sign32(kTable) && highLane(ctx.r[3]) == kUpperLane);
            GA2T_CHECK(ctx.f[0] == result);
            checkUntouched(ctx, 2u, 3u);
            GA2T_CHECK(ctx.pc == kReturn);
            GA2T_CHECK(ctx.branch_pc == kAddr_Common_GetKeyedEntryTableFloat12 + 8u);
            GA2T_CHECK(!ctx.in_delay_slot);
        }

        void testC05864()
        {
            const uint32_t inputs[] = {0u, 1u, 0xffffffffu, 0x80000001u, 0x12345678u};
            R5900Context &ctx = installContext();
            for (uint32_t input : inputs)
            {
                writeWord(kObject + 0x10u, input);
                writeWord(kObject + 0x18u, 0xaabbccddu);
                seedRegisters(ctx);
                ctx.r[4] = _mm_set_epi64x(static_cast<int64_t>(kUpperLane), kObject);
                ctx.pc = kAddr_Sce_ClearWord18AndBit0At10;
                ctx.branch_pc = 0x76543210u;

                Sce_ClearWord18AndBit0At10(gptr<void>(kObject));

                const uint32_t expected = input & 0xfffffffeu;
                GA2T_CHECK(readWord(kObject + 0x18u) == 0u);
                GA2T_CHECK(readWord(kObject + 0x10u) == expected);
                GA2T_CHECK(lowLane(ctx.r[2]) == 0xfffffffffffffffeull);
                GA2T_CHECK(highLane(ctx.r[2]) == kUpperLane);
                GA2T_CHECK(lowLane(ctx.r[3]) == sign32(expected));
                GA2T_CHECK(highLane(ctx.r[3]) == kUpperLane);
                checkUntouched(ctx, 2u, 3u, kObject);
                GA2T_CHECK(lowLane(ctx.r[4]) == kObject && highLane(ctx.r[4]) == kUpperLane);
                GA2T_CHECK(ctx.pc == kReturn);
                GA2T_CHECK(ctx.branch_pc == kAddr_Sce_ClearWord18AndBit0At10 + 0x14u);
                GA2T_CHECK(!ctx.in_delay_slot);
            }
        }
    }

    int runWRaySupportLeaves()
    {
        installArena();
        const int before = counters().failures;
        testC00901();
        testC05864();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWRaySupportLeaves);
} // namespace tests
GA2_END_DISC_NS
