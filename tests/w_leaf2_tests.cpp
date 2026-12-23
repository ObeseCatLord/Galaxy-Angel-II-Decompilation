#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "test_support.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <utility>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    void putFloatBits(uint32_t address, uint32_t bits)
    {
        at<uint32_t>(address) = bits;
    }

    int runWLeaf2()
    {
        installArena();
        R5900Context &ctx = installContext();
        const int before = counters().failures;
        constexpr uint32_t self = 0x00100000u;
        constexpr uint32_t output = 0x00110000u;

        // C01209: all four FPR argument words, in the stock stores' order.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t tuple = 0x6cu;
#else
        constexpr uint32_t tuple = 0x7cu;
#endif
        field<uint32_t>(gptr<void>(self), tuple - 4u) = 0xaaaaaaaa;
        ctx.pc = kAddr_Game_StoreFloatTuple_C01209;
        Game_StoreFloatTuple_C01209(gptr<void>(self), ::ga2::floatFromBits(0x3f123456u),
                                    ::ga2::floatFromBits(0x40012345u), ::ga2::floatFromBits(0x7fc12345u),
                                    ::ga2::floatFromBits(0xbf654321u));
        GA2T_CHECK(field<uint32_t>(gptr<void>(self), tuple + 0u) == 0x3f123456u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(self), tuple + 4u) == 0x40012345u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(self), tuple + 8u) == 0x7fc12345u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(self), tuple + 12u) == 0xbf654321u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(self), tuple - 4u) == 0xaaaaaaaau);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_StoreFloatTuple_C01209 + 0x0cu);
        ctx.pc = 0;

        // C01297: signed LW index, scaled with 32-bit wrap and a signed word result.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t indexOff = 0x174u, valueOff = 0xe0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t indexOff = 0x1acu, valueOff = 0x100u;
#else
        constexpr uint32_t indexOff = 0x19cu, valueOff = 0xf0u;
#endif
        field<int32_t>(gptr<void>(self), indexOff) = 3;
        const uint32_t indexAddress = self + 12u + valueOff;
        at<int32_t>(indexAddress) = -1234567;
        ctx.pc = kAddr_Game_GetIndexedWord_C01297;
        const uint32_t expectedIndexedBase = self + 12u;
        ctx.r[3] = _mm_set_epi64x(0x1122334455667788ll, 0x8877665544332211ll);
        ctx.r[31] = _mm_cvtsi64_si128(0x00123450u);
        GA2T_CHECK(Game_GetIndexedWord_C01297(gptr<void>(self)) == -1234567);
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == static_cast<int64_t>(static_cast<int32_t>(expectedIndexedBase)));
        GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[3], ctx.r[3]))) ==
                   0x1122334455667788ull);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_GetIndexedWord_C01297 + 0x0cu && !ctx.in_delay_slot);
        ctx.pc = 0;

#if GA2_DISC_IS(EIGOU_1)
        // C01388 is present only on Eigou 1.
        ctx.pc = kAddr_Game_StoreWords_C01388;
        Game_StoreWords_C01388(0x13572468u, 0x89abcdefu);
        GA2T_CHECK(at<uint32_t>(0x2e74d4u) == 0x13572468u && at<uint32_t>(0x2e74d8u) == 0x89abcdefu);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_StoreWords_C01388 + 0x0cu);
        ctx.pc = 0;
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t globalModel = 0x2f7070u, srcModel = 0x658u, dstModel = 0x2b8u;
#else
        constexpr uint32_t globalModel = GA2_DISC_IS(EIGOU_2) ? 0x2ea06cu : 0x2e8fbcu, srcModel = 0x5acu, dstModel = 0x2a8u;
#endif
        constexpr uint32_t model = 0x00120000u;
        at<uint32_t>(globalModel) = model;
        putFloatBits(model + srcModel, 0x7fc45678u);
        ctx.pc = kAddr_Game_CopyGlobalFloat_C01947;
        Game_CopyGlobalFloat_C01947(gptr<void>(self));
        GA2T_CHECK(field<uint32_t>(gptr<void>(self), dstModel) == 0x7fc45678u);
        uint32_t copiedFloatBits = 0;
        std::memcpy(&copiedFloatBits, &ctx.f[0], sizeof(copiedFloatBits));
        GA2T_CHECK(copiedFloatBits == 0x7fc45678u);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_CopyGlobalFloat_C01947 + 0x0cu);
        ctx.pc = 0;

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t s0 = 0xd58u, s1 = 0xd6cu, d0 = 0xd54u, d1 = 0xd68u;
#else
        constexpr uint32_t s0 = 0xc58u, s1 = 0xc6cu, d0 = 0xc54u, d1 = 0xc68u;
#endif
        putFloatBits(self + s0, 0x3f800001u);
        putFloatBits(self + s1, 0xc1234567u);
        ctx.pc = kAddr_Game_CopyFloatPair_C01998;
        Game_CopyFloatPair_C01998(gptr<void>(self));
        GA2T_CHECK(field<uint32_t>(gptr<void>(self), d0) == 0x3f800001u &&
                   field<uint32_t>(gptr<void>(self), d1) == 0xc1234567u);
        uint32_t pairF0 = 0, pairF1 = 0;
        std::memcpy(&pairF0, &ctx.f[0], sizeof(pairF0));
        std::memcpy(&pairF1, &ctx.f[1], sizeof(pairF1));
        GA2T_CHECK(pairF0 == 0x3f800001u && pairF1 == 0xc1234567u);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_CopyFloatPair_C01998 + 0x0cu);
        ctx.pc = 0;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t s0b = 0xd5cu, s1b = 0xd70u;
#else
        constexpr uint32_t s0b = 0xc5cu, s1b = 0xc70u;
#endif
        putFloatBits(self + s0b, 0x40000001u);
        putFloatBits(self + s1b, 0xc2345678u);
        ctx.pc = kAddr_Game_CopyFloatPair_C01999;
        Game_CopyFloatPair_C01999(gptr<void>(self));
        GA2T_CHECK(field<uint32_t>(gptr<void>(self), d0) == 0x40000001u &&
                   field<uint32_t>(gptr<void>(self), d1) == 0xc2345678u);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_CopyFloatPair_C01999 + 0x0cu);
        ctx.pc = 0;
#endif

        // C02714: xori/sltiu returns one only for an exactly-one global word.
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t globalFlag = 0x7eb7acu;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t globalFlag = 0x50925cu;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t globalFlag = 0x7ed43cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t globalFlag = 0x517ae4u;
#else
        constexpr uint32_t globalFlag = 0x50a6dcu;
#endif
        for (const auto &c : std::array<std::pair<uint32_t, uint32_t>, 3>{{{0u, 0u}, {1u, 1u}, {2u, 0u}}})
        {
            at<uint32_t>(globalFlag) = c.first;
            ctx.pc = kAddr_Game_IsGlobalWordOne_C02714;
            GA2T_CHECK(Game_IsGlobalWordOne_C02714() == c.second);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_IsGlobalWordOne_C02714 + 0x0cu);
        }
        ctx.pc = 0;

        // C02893 and C02919 clear their distinct target offsets through the disc's global pointer.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t globalObject = GA2_DISC_IS(ZETTAI) ? 0x2cca6cu : 0x2ce58cu;
        constexpr uint32_t clear28 = 0x6f4u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t globalObject = 0x2f7070u;
        constexpr uint32_t clear28 = 0xd84u;
#else
        constexpr uint32_t globalObject = GA2_DISC_IS(EIGOU_2) ? 0x2ea06cu : 0x2e8fbcu;
        constexpr uint32_t clear28 = 0xb98u;
#endif
        constexpr uint32_t object = 0x00130000u;
        at<uint32_t>(globalObject) = object;
        field<uint32_t>(gptr<void>(object), clear28) = 0xabcdef01u;
        ctx.pc = kAddr_Game_ClearGlobalObjectWord_C02893;
        GA2T_CHECK(Game_ClearGlobalObjectWord_C02893() == 0u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(object), clear28) == 0u);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_ClearGlobalObjectWord_C02893 + 0x0cu);
        ctx.pc = 0;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t clear29 = 0xba4u;
#else
        constexpr uint32_t clear29 = 0xa98u;
#endif
        field<uint32_t>(gptr<void>(object), clear29) = 0x87654321u;
        ctx.pc = kAddr_Game_ClearGlobalObjectWord_C02919;
        GA2T_CHECK(Game_ClearGlobalObjectWord_C02919() == 0u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(object), clear29) == 0u);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_ClearGlobalObjectWord_C02919 + 0x0cu);
        ctx.pc = 0;
#endif

#if GA2_DISC_IS(EIGOU_1)
        ctx.pc = kAddr_Game_StoreWord70_C03446;
        Game_StoreWord70_C03446(gptr<void>(self), 0x7531abcdu);
        GA2T_CHECK(field<uint32_t>(gptr<void>(self), 0x70u) == 0x7531abcdu);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_StoreWord70_C03446);
        ctx.pc = 0;
#endif

        // C03810 is SUBU: low-word wrap followed by sign extension.
        field<uint32_t>(gptr<void>(self), 4u) = 0xffffffffu;
        field<uint32_t>(gptr<void>(output), 4u) = 1u;
        ctx.pc = kAddr_Game_SubtractWord4_C03810;
        GA2T_CHECK(Game_SubtractWord4_C03810(gptr<void>(self), gptr<void>(output)) == 2);
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == 1);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_SubtractWord4_C03810 + 8u);
        ctx.pc = 0;

        ctx.pc = kAddr_Game_StoreWord78_C03860;
        Game_StoreWord78_C03860(gptr<void>(self), 0x10203040u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(self), 0x78u) == 0x10203040u);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_StoreWord78_C03860);
        ctx.pc = kAddr_Game_StoreWord88_C03862;
        Game_StoreWord88_C03862(gptr<void>(self), 0x50607080u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(self), 0x88u) == 0x50607080u);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_StoreWord88_C03862 + 8u);
        ctx.pc = 0;

        // C03878 uses aligned LQ/SQ addresses and is safe for overlapping source/destination.
        constexpr uint32_t qsrc = self + 0x110u;
        const std::array<uint32_t, 4> qwords{0x11223344u, 0x55667788u, 0x99aabbccu, 0xddeeff00u};
        for (uint32_t i = 0; i < 4u; ++i)
            at<uint32_t>(qsrc + 4u * i) = qwords[i];
        ctx.pc = kAddr_Game_CopyQuadword110_C03878;
        ctx.branch_pc = 0x00123448u;
        Game_CopyQuadword110_C03878(gptr<void>(self), gptr<void>(output + 3u));
        for (uint32_t i = 0; i < 4u; ++i)
            GA2T_CHECK(at<uint32_t>(output + 4u * i) == qwords[i]);
        GA2T_CHECK(ctx.branch_pc == 0x00123448u);
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[25]) == 0x5566778811223344ull);
        GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[25], ctx.r[25]))) ==
                   0xddeeff0099aabbccull);
        ctx.pc = 0;

        // C04112's LB tests zero, not positivity; negative nonzero bytes still return the address.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t flagOff = 0x30u;
#else
        constexpr uint32_t flagOff = 0x34u;
#endif
        field<uint8_t>(gptr<void>(self), flagOff) = 0u;
        ctx.pc = kAddr_Game_GetWord30WhenFlag_C04112;
        GA2T_CHECK(Game_GetWord30WhenFlag_C04112(gptr<void>(self)).addr == 0u);
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == 0);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_GetWord30WhenFlag_C04112 + 8u);
        field<uint8_t>(gptr<void>(self), flagOff) = 0x80u;
        ctx.pc = kAddr_Game_GetWord30WhenFlag_C04112;
        GA2T_CHECK(Game_GetWord30WhenFlag_C04112(gptr<void>(self)).addr == self + flagOff);
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == -128);
        ctx.pc = 0;

        return counters().failures - before;
    }
    GA2T_REGISTER(runWLeaf2);
}
GA2_END_DISC_NS
