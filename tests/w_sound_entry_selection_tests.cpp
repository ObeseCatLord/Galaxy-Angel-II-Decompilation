// Art-free vector, spill, and forwarding checks for C00762 and C00906.
#include "ga2gen.h"
#include "runtime/ee_scheduler.h"

#include "ga2/data_addr_n4_b.h"
#include "test_support.h"

#include <cmath>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kFirst = 0x00100000u;
        constexpr uint32_t kSecond = 0x00100010u;
        constexpr uint32_t kSelf = 0x00160000u;
        constexpr uint32_t kTableAlias = 0x80130000u;
        constexpr uint32_t kFirstAlias = 0x80120000u;
        constexpr uint32_t kSecondAlias = 0x80120020u;
        constexpr uint32_t kStack = 0x00180000u;
        constexpr uint32_t kReturn = 0x00123456u;
        constexpr uint64_t kUpperLane = 0xa5a5c3c35a5a3c3cull;

        void writeWord(uint32_t address, uint32_t value)
        {
            std::memcpy(mem(address), &value, sizeof(value));
        }
        void writeVector(uint32_t address, const float (&values)[4])
        {
            std::memcpy(mem(address), values, sizeof(values));
        }
        uint64_t lowLane(const __m128i &reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(reg)); }
        uint64_t highLane(const __m128i &reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(reg, reg)));
        }
        uint64_t signWord(uint32_t bits) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(bits))); }
        uint64_t f32Pair(float low, float high)
        {
            uint32_t loBits;
            uint32_t hiBits;
            std::memcpy(&loBits, &low, sizeof(loBits));
            std::memcpy(&hiBits, &high, sizeof(hiBits));
            return static_cast<uint64_t>(loBits) | (static_cast<uint64_t>(hiBits) << 32u);
        }
        void seedContext(R5900Context &ctx)
        {
            ctx = R5900Context{};
            for (unsigned reg = 1; reg < 32; ++reg)
                ctx.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kUpperLane), static_cast<int64_t>(0x1122334400000000ull + reg));
            ctx.r[29] = _mm_set_epi64x(static_cast<int64_t>(kUpperLane), kStack);
            ctx.r[31] = _mm_set_epi64x(static_cast<int64_t>(kUpperLane), kReturn);
            for (unsigned f = 0; f < 32; ++f)
                ctx.f[f] = static_cast<float>(f) + 0.25f;
            for (unsigned vf = 0; vf < 32; ++vf)
                ctx.vu0_vf[vf] = _mm_set1_ps(static_cast<float>(vf) + 0.5f);
            ctx.vu0_acc = _mm_set1_ps(19.25f);
            ctx.vu0_q = 23.5f;
            ctx.pc = 0x77777777u;
            ctx.branch_pc = 0x66666666u;
        }
        void checkRegisterUntouched(const R5900Context &ctx, unsigned reg)
        {
            GA2T_CHECK(lowLane(ctx.r[reg]) == (reg == 31u ? kReturn : 0x1122334400000000ull + reg));
            GA2T_CHECK(highLane(ctx.r[reg]) == kUpperLane);
        }
        void checkFloatBits(float value, uint32_t expected)
        {
            uint32_t got;
            std::memcpy(&got, &value, sizeof(got));
            GA2T_CHECK(got == expected);
        }

        void testDistanceLeaf()
        {
            const float first[4] = {1.0f, 2.0f, 2.0f, 0.0f};
            const float second[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            writeVector(kFirst, first);
            writeVector(kSecond, second);
            R5900Context &ctx = installContext();
            seedContext(ctx);
            ctx.pc = kAddr_Common_DistanceBetweenVec4_C00762;

            // LQC2 masks the low address nibble on both source pointers.
            const float result = Common_DistanceBetweenVec4_C00762(gptr<const void>(kFirst + 7u),
                                                                     gptr<const void>(kSecond + 0xfu));

            GA2T_CHECK(result == 3.0f);
            checkFloatBits(ctx.f[0], 0x40400000u);
            checkFloatBits(ctx.f[1], 0x00000000u);
            checkFloatBits(ctx.f[2], 0x40800000u);
            checkFloatBits(ctx.f[3], 0x40800000u);
            for (unsigned f = 4; f < 32; ++f)
                GA2T_CHECK(ctx.f[f] == static_cast<float>(f) + 0.25f);

            const uint32_t frameSp = kStack - 0x30u;
            const float difference[4] = {1.0f, 2.0f, 2.0f, 0.0f};
            GA2T_CHECK(std::memcmp(mem(frameSp), difference, sizeof(difference)) == 0);
            GA2T_CHECK(std::memcmp(mem(frameSp + 0x10u), difference, sizeof(difference)) == 0);
            GA2T_CHECK(std::memcmp(mem(frameSp + 0x20u), difference, sizeof(difference)) == 0);
            GA2T_CHECK(lowLane(ctx.r[2]) == f32Pair(2.0f, 0.0f));
            GA2T_CHECK(lowLane(ctx.r[3]) == signWord(frameSp + 0x10u));
            GA2T_CHECK(lowLane(ctx.r[4]) == f32Pair(1.0f, 2.0f));
            GA2T_CHECK(lowLane(ctx.r[29]) == signWord(kStack));
            GA2T_CHECK(highLane(ctx.r[2]) == kUpperLane && highLane(ctx.r[3]) == kUpperLane &&
                       highLane(ctx.r[4]) == kUpperLane && highLane(ctx.r[29]) == kUpperLane);
            GA2T_CHECK(std::memcmp(&ctx.r[25], mem(frameSp), 16u) == 0);
            for (unsigned reg = 1; reg < 32; ++reg)
            {
                if (reg != 2u && reg != 3u && reg != 4u && reg != 25u && reg != 29u)
                    checkRegisterUntouched(ctx, reg);
            }
            for (unsigned vf = 0; vf < 32; ++vf)
            {
                if (vf == 4u || vf == 5u)
                    continue;
                const __m128 expected = _mm_set1_ps(static_cast<float>(vf) + 0.5f);
                GA2T_CHECK(std::memcmp(&ctx.vu0_vf[vf], &expected, sizeof(expected)) == 0);
            }
            const float resultVec[4] = {1.0f, 2.0f, 2.0f, 0.0f};
            GA2T_CHECK(std::memcmp(&ctx.vu0_vf[4], resultVec, sizeof(resultVec)) == 0);
            GA2T_CHECK(std::memcmp(&ctx.vu0_vf[5], second, sizeof(second)) == 0);
            GA2T_CHECK(ctx.vu0_q == 23.5f);
            const __m128 expectedAcc = _mm_set1_ps(19.25f);
            GA2T_CHECK(std::memcmp(&ctx.vu0_acc, &expectedAcc, sizeof(ctx.vu0_acc)) == 0);
            GA2T_CHECK(ctx.pc == kReturn);
            GA2T_CHECK(ctx.branch_pc == kAddr_Common_DistanceBetweenVec4_C00762 + 0x64u);
            GA2T_CHECK(!ctx.in_delay_slot);
        }

        void testDistanceWrapper()
        {
            const float first[4] = {4.0f, 3.0f, 0.0f, 0.0f};
            const float second[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            writeVector(kFirstAlias, first);
            writeVector(kSecondAlias, second);
            writeWord(kData_KeyedEntryTablePtr, kTableAlias);
            writeWord(kTableAlias + 4u, kSecondAlias);
            writeWord(kSelf + 0x10u, kFirstAlias);

            R5900Context &ctx = installContext();
            seedContext(ctx);
            ctx.r[16] = _mm_set_epi64x(static_cast<int64_t>(kUpperLane), 0xfedcba9876543210ull);
            ctx.pc = kAddr_Common_DistanceToKeyedEntry_C00906;

            const float result = Common_DistanceToKeyedEntry_C00906(gptr<void>(kSelf));

            GA2T_CHECK(result == 5.0f);
            checkFloatBits(ctx.f[0], 0x40a00000u);
            GA2T_CHECK(lowLane(ctx.r[5]) == signWord(kSecondAlias)); // C00915's complete sign-extended u64 result.
            GA2T_CHECK(highLane(ctx.r[5]) == kUpperLane);
            GA2T_CHECK(lowLane(ctx.r[16]) == 0xfedcba9876543210ull && highLane(ctx.r[16]) == kUpperLane);
            const uint32_t frameSp = kStack - 0x30u;
            const float difference[4] = {4.0f, 3.0f, 0.0f, 0.0f};
            GA2T_CHECK(std::memcmp(mem(frameSp), difference, sizeof(difference)) == 0);
            GA2T_CHECK(lowLane(ctx.r[2]) == 0u);
            GA2T_CHECK(lowLane(ctx.r[3]) == signWord(frameSp + 0x10u));
            GA2T_CHECK(lowLane(ctx.r[4]) == f32Pair(4.0f, 3.0f));
            GA2T_CHECK(lowLane(ctx.r[29]) == signWord(kStack));
            GA2T_CHECK(highLane(ctx.r[2]) == kUpperLane && highLane(ctx.r[3]) == kUpperLane &&
                       highLane(ctx.r[4]) == kUpperLane && highLane(ctx.r[29]) == kUpperLane);
            GA2T_CHECK(std::memcmp(&ctx.r[25], mem(frameSp), 16u) == 0);
            GA2T_CHECK(ctx.pc == kReturn);
            GA2T_CHECK(ctx.branch_pc == kAddr_Common_DistanceBetweenVec4_C00762 + 0x64u);
            GA2T_CHECK(!ctx.in_delay_slot);
            for (unsigned reg = 1; reg < 32; ++reg)
            {
                if (reg == 2u || reg == 3u || reg == 4u || reg == 5u || reg == 25u || reg == 29u || reg == 16u)
                    continue;
                checkRegisterUntouched(ctx, reg);
            }
        }
    }

    int runWSoundEntrySelection()
    {
        const int before = counters().failures;
        const auto previous = ::ga2::g_env;
        auto *previousArena = ::ga2::g_arena;
        PS2Runtime runtime;
        const bool initialized = runtime.memory().initialize();
        GA2T_CHECK(initialized);
        if (!initialized)
            return counters().failures - before;
        ::ga2::g_arena = runtime.memory().getRDRAM();
        auto &initial = installContext();
        runtime.eeScheduler().reset(::ga2::g_arena, initial);
        runtime.eeScheduler().bindMainContextForSyscall(initial, ::ga2::g_arena);
        ::ga2::g_env.runtime = &runtime;
        testDistanceLeaf();
        testDistanceWrapper();
        ::ga2::g_env = previous;
        ::ga2::g_arena = previousArena;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWSoundEntrySelection);
} // namespace tests
GA2_END_DISC_NS
