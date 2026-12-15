// Art-free tests for short C2 leaves.
#include "ga2gen.h"
#include "ga2/abi.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "test_support.h"

#include <array>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::field;
    using ::ga2::gptr;
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t kObject = 0x00810000u;
        constexpr uint32_t kAux = 0x00830000u;
        constexpr uint32_t kBitset = 0x00900000u;
        constexpr uint32_t kReturn = 0x00123450u;
        uint64_t lo(unsigned r, const R5900Context &c)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r]));
        }
        uint64_t hi(unsigned r, const R5900Context &c)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(c.r[r], 8)));
        }
        constexpr uint64_t highSeed(unsigned r) { return 0x4b5a690000000000ull + r; }
        void seedReturn(R5900Context &c)
        {
            ::ga2::abi::setScalarReg(c.r[31], kReturn);
        }
        uint32_t addr(uint32_t base, uint32_t offset)
        {
            return base + offset;
        }
    }

    int runWShortC2()
    {
        const int before = counters().failures;
        installArena();
        R5900Context &ctx = installContext();
        for (uint32_t i = 0; i < 8; ++i)
        {
            ctx = R5900Context{};
            for (unsigned r = 1; r < 32; ++r)
                ctx.r[r] = _mm_set_epi64x(static_cast<int64_t>(highSeed(r)), static_cast<int64_t>(0x1020304000000000ull + r));
            seedReturn(ctx);
            ctx.pc = kAddr_Game_C03363;
            GA2T_CHECK(Game_C03363() == 1u);
            GA2T_CHECK(lo(2u, ctx) == 1u && ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_C03363);
            GA2T_CHECK(hi(2u, ctx) == highSeed(2u));

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            std::memset(::ga2test::mem(kObject), 0xa5, 0x20u);
            ctx.pc = kAddr_Game_C01568;
            Game_C01568(gptr<void>(kObject));
            GA2T_CHECK(field<uint8_t>(gptr<void>(kObject), 6u) == 3u);
            GA2T_CHECK(field<uint8_t>(gptr<void>(kObject), 2u) == 1u && field<uint8_t>(gptr<void>(kObject), 1u) == 1u);
            GA2T_CHECK(field<uint8_t>(gptr<void>(kObject), 4u) == 3u && field<uint8_t>(gptr<void>(kObject), 5u) == 3u);
            GA2T_CHECK(lo(2u, ctx) == 3u && lo(3u, ctx) == 1u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C01568 + 0x18u && ctx.pc == kReturn && !ctx.in_delay_slot);
            GA2T_CHECK(hi(2u, ctx) == highSeed(2u) && hi(3u, ctx) == highSeed(3u));
#endif

            const std::array<uint32_t, 8> indices{0u, 31u, 32u, 63u, 0xffffffffu, 0xffffffe0u, 95u, 159u};
            const uint32_t index = indices[i];
            const uint64_t enabled = (i & 1u) ? 1u : 0u;
            const int32_t shiftedIndex = static_cast<int32_t>(index) >> 5;
            const uint32_t bitAddress = kBitset + static_cast<uint32_t>(shiftedIndex) * 4u + 0x100u;
            const uint32_t old = i == 4u ? 0u : (0x93847561u ^ (0x01010101u * i));
            field<uint32_t>(gptr<void>(bitAddress), 0u) = old;
            if (i == 4u)
                field<uint32_t>(gptr<void>(kBitset + 0x100u), 0u) = 0x92a10b38u;
            ctx.pc = kAddr_Game_C01610;
            ::ga2::abi::setScalarReg(ctx.r[4], kBitset);
            ::ga2::abi::setScalarReg(ctx.r[5], index);
            ::ga2::abi::setScalarReg(ctx.r[6], enabled);
            Game_C01610(gptr<void>(kBitset), index, enabled);
            const uint32_t mask = 1u << (index & 31u);
            const uint32_t updated = enabled ? old | mask : old & ~mask;
            GA2T_CHECK(field<uint32_t>(gptr<void>(bitAddress), 0u) == updated);
            GA2T_CHECK(lo(4u, ctx) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(bitAddress))));
            const uint32_t nextIndex = index + 31u;
            GA2T_CHECK(lo(5u, ctx) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(nextIndex))));
            GA2T_CHECK(lo(8u, ctx) == index);
            GA2T_CHECK(lo(2u, ctx) == (static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(enabled ? updated : ~mask)))));
            GA2T_CHECK(lo(3u, ctx) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(enabled ? mask : updated))));
            if (i == 4u)
                GA2T_CHECK(field<uint32_t>(gptr<void>(kBitset + 0x100u), 0u) == 0x92a10b38u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C01610 + (enabled ? 0x3cu : 0x5cu));
            GA2T_CHECK(ctx.pc == kReturn && !ctx.in_delay_slot);
            for (unsigned r : {2u, 3u, 4u, 5u, 8u, 9u})
                GA2T_CHECK(hi(r, ctx) == highSeed(r));

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t globalC02094 = 0x002cd168u, flag = 0x9b0u, zeroFlag = 0x9b4u, lower = 0x9bcu, upper = 0x9c0u, result = 0x5ecu;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t globalC02094 = 0x002e96f0u, flag = 0xaa0u, zeroFlag = 0xaa4u, lower = 0xaacu, upper = 0xab0u, result = 0x648u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t globalC02094 = 0x002cec88u, flag = 0x9b0u, zeroFlag = 0x9b4u, lower = 0x9bcu, upper = 0x9c0u, result = 0x5ecu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t globalC02094 = 0x002f77a0u, flag = 0xba0u, zeroFlag = 0xba4u, lower = 0xbacu, upper = 0xbb0u, result = 0x720u;
#else
            constexpr uint32_t globalC02094 = 0x002ea7a0u, flag = 0xaa0u, zeroFlag = 0xaa4u, lower = 0xaacu, upper = 0xab0u, result = 0x648u;
#endif
            field<float>(gptr<void>(globalC02094), 0u) = 1.25f;
            field<float>(gptr<void>(globalC02094 + 4u), 0u) = 2.0f;
            const float input = static_cast<float>(static_cast<int32_t>(i) - 3);
            ctx.f[12] = input;
            ctx.pc = kAddr_Game_C02094;
            Game_C02094(input, gptr<void>(kObject));
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), zeroFlag) == 0u && field<uint32_t>(gptr<void>(kObject), flag) == 1u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), lower) == 0x3fa00000u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), upper) == 0x40000000u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), result) == (input <= 2.0f ? 0x36u : 0x35u));
            GA2T_CHECK(lo(2u, ctx) == (input <= 2.0f ? 0x36u : 0x35u));
            GA2T_CHECK(lo(3u, ctx) == (GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) ? 0x002d0000u : 0x002f0000u));
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C02094 + (input <= 2.0f ? 0x30u : 0x3cu));
            GA2T_CHECK(ctx.pc == kReturn && !ctx.in_delay_slot);
            GA2T_CHECK(ctx.f[0] == 1.25f && ctx.f[1] == 2.0f);
            GA2T_CHECK(((ctx.fcr31 & 0x800000u) != 0) == (input <= 2.0f));
            GA2T_CHECK(hi(2u, ctx) == highSeed(2u) && hi(3u, ctx) == highSeed(3u));
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t globalC02730 = 0x002e9ad8u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t globalC02730 = 0x002f7b88u;
#else
            constexpr uint32_t globalC02730 = 0x002eab88u;
#endif
            field<uint32_t>(gptr<void>(globalC02730), 0u) = kAux;
            const __m128i templateVector = _mm_set_epi32(0x3f800000, 0x40000000 + static_cast<int>(i),
                                                        0xbf000000, 0x3f000000 + static_cast<int>(i));
            ::ga2::store128(kAux + 0x190u, templateVector);
            ctx.pc = kAddr_Game_C02730;
            Game_C02730(gptr<void>(kObject));
            GA2T_CHECK(std::memcmp(::ga2test::mem(kObject + 0x1c0u), &templateVector, sizeof(templateVector)) == 0);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x1b0u) == 0u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x1b4u) == 0x3f800000u);
            GA2T_CHECK(lo(1u, ctx) == 0x3f800000u && lo(2u, ctx) == kAux + 0x190u);
            GA2T_CHECK(lo(3u, ctx) == kObject + 0x1b0u && lo(5u, ctx) == kObject + 0x1c0u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C02730 + 0x28u && ctx.pc == kReturn);
            GA2T_CHECK(std::memcmp(&ctx.r[25], &templateVector, sizeof(templateVector)) == 0);
            GA2T_CHECK(hi(1u, ctx) == highSeed(1u) && hi(2u, ctx) == highSeed(2u) && hi(3u, ctx) == highSeed(3u));
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            const uint32_t out = kObject + 0x400u;
            const uint32_t self = kObject + 0x800u;
            const uint32_t table = kAux + 0x400u;
            const bool fast = (i & 1u) != 0;
            field<uint32_t>(gptr<void>(self), 0x58u) = fast ? 1u : 0u;
            field<uint32_t>(gptr<void>(self), 0x2cu) = table;
            const __m128 selfVector = _mm_set_ps(4.0f, 3.0f, 2.0f, 1.0f);
            const __m128 pointVector = _mm_set_ps(2.0f, 0.5f, -1.0f, 5.0f);
            const __m128 templateVec = _mm_set_ps(0.25f, 1.5f, 2.0f, -0.5f);
            ::ga2::store128(self, _mm_castps_si128(selfVector));
            ::ga2::store128(self + 0x40u, _mm_castps_si128(pointVector));
            ::ga2::store128(table + 0x190u, _mm_castps_si128(templateVec));
            ctx.pc = kAddr_Game_C03083;
            ::ga2::abi::setScalarReg(ctx.r[4], out);
            ::ga2::abi::setScalarReg(ctx.r[5], self);
            Game_C03083(gptr<void>(out), gptr<void>(self));
            const __m128 expected = fast ? _mm_sub_ps(pointVector, selfVector)
                                         : _mm_sub_ps(_mm_add_ps(templateVec, pointVector), selfVector);
            const __m128 expectedVf5 = selfVector;
            __m128i expectedBits = _mm_castps_si128(expected);
            GA2T_CHECK(std::memcmp(::ga2test::mem(out), &expectedBits, sizeof(expectedBits)) == 0);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C03083 + 8u && ctx.pc == kReturn);
            GA2T_CHECK(lo(3u, ctx) == self + 0x40u && lo(6u, ctx) == self + 0x40u);
            GA2T_CHECK(hi(2u, ctx) == highSeed(2u) && hi(3u, ctx) == highSeed(3u) && hi(6u, ctx) == highSeed(6u));
            GA2T_CHECK(std::memcmp(&ctx.vu0_vf[4], &expected, sizeof(expected)) == 0);
            GA2T_CHECK(std::memcmp(&ctx.vu0_vf[5], &expectedVf5, sizeof(expectedVf5)) == 0);
#endif

#if GA2_DISC_IS(EIGOU_1)
            const auto beforeLo = lo(2u, ctx);
            const auto beforeHi = hi(2u, ctx);
            ctx.pc = kAddr_CUnit_vfn_8;
            ctx.branch_pc = 0x0055aau;
            CUnit_vfn_8(gptr<void>(kObject));
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == 0x0055aau && !ctx.in_delay_slot);
            GA2T_CHECK(hi(2u, ctx) == beforeHi && lo(2u, ctx) == beforeLo);
#endif
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWShortC2);
}
GA2_END_DISC_NS
