#include "ga2gen.h"
#include "test_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    int runShortPairs()
    {
        using namespace ::ga2test;
        using ::ga2::gptr;
        const auto before = counters().failures;
        installArena();
        auto &ctx = installContext();
        constexpr uint32_t base = 0x00a00000;
        for (uint64_t flag : {0ull, 1ull, 0x100000000ull})
        {
            ctx.pc = kAddr_Game_StoreTriples_C02945;
            std::memset(mem(base), 0x55, 0x1a8);
            Game_StoreTriples_C02945(gptr<void>(base), 77, flag, -1, 2, 3, 4, 5, 6);
            GA2T_CHECK(::ga2::load<uint32_t>(base + 0x160) == (flag ? 77u : 0x55555555u));
            GA2T_CHECK(::ga2::load<uint32_t>(base + 0x18c) == 0x55555555u);
            GA2T_CHECK(::ga2::load<uint32_t>(base + 0x1a0) == static_cast<uint32_t>(flag));
            GA2T_CHECK(::ga2::load<uint32_t>(base + 0x1a4) == 0u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_StoreTriples_C02945 + 0x28);
            for (unsigned i = 0; i < 6; ++i)
            {
                const auto p = base + 0x180 + (i + i / 3) * 4;
                if (flag)
                    GA2T_CHECK(::ga2::load<float>(p) == (i == 0 ? -1.0f : static_cast<float>(i + 1)));
                else
                    GA2T_CHECK(::ga2::load<uint32_t>(p) == 0x55555555u);
            }
        }
#if GA2_DISC_IS(EIGOU_1)
        ctx.pc = kAddr_Game_LoadPair_C03479;
        ::ga2::abi::setScalarReg(ctx.r[3], 12);
        ::ga2::store<uint32_t>(base + 0x5c, base + 0x100);
        ::ga2::store<float>(base + 0x11c, -2.25f);
        ::ga2::store<float>(base + 0x120, 4.5f);
        const auto result = Game_LoadPair_C03479(gptr<void>(base), 0, gptr<float>(base + 0x120), gptr<float>(base));
        GA2T_CHECK(result == 1 && ctx.f[0] == -2.25f && ctx.f[1] == -2.25f);
        GA2T_CHECK(::ga2::load<float>(base) == -2.25f && ::ga2::load<float>(base + 0x120) == -2.25f);
        GA2T_CHECK(_mm_cvtsi128_si32(ctx.r[3]) == base + 12 && _mm_cvtsi128_si32(ctx.r[4]) == base + 0x100);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_LoadPair_C03479 + 0x18);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runShortPairs);
#endif
}
GA2_END_DISC_NS

// Check distinct RAM values, overlapping vector inputs, and index bounds separately from the stock comparisons.
GA2_BEGIN_DISC_NS
namespace tests
{
    int runShortBoundaries()
    {
        using namespace ::ga2test;
        using ::ga2::gptr;
        using ::ga2::load;
        using ::ga2::store;
        const auto before = counters().failures;
        installArena();
        installContext();
        constexpr uint32_t base = 0x00b00000, row = 0x00b02000;
        const gptr<void> obj(base), out(row);
        store<uint32_t>(base + 0x70, 0x80000000u);
        Game_C04120(obj, 1);
        GA2T_CHECK(load<uint32_t>(base + 0x70) == 0x80000001u);
        Game_C04120(obj, 0);
        GA2T_CHECK(load<uint32_t>(base + 0x70) == 0x80000000u);

        constexpr uint32_t ready[]{0x7eb7ac, 0x50925c, 0x7ed43c, 0x517ae4, 0x50a6dc};
        constexpr uint32_t angles[]{0x2cd5d0, 0x2e9a98, 0x2cf0f0, 0x2f7b48, 0x2eab48};
        store<uint32_t>(ready[GA2_DISC], 0);
        ShortB3_C02713();
        GA2T_CHECK(load<uint32_t>(ready[GA2_DISC]) == 1 && load<uint32_t>(angles[GA2_DISC]) == 0x3fc90fdau);
        store<uint32_t>(angles[GA2_DISC], 42);
        ShortB3_C02713();
        GA2T_CHECK(load<uint32_t>(angles[GA2_DISC]) == 42);

        constexpr uint32_t globals[]{0x2cca6c, 0x2e8fbc, 0x2ce58c, 0x2f7070, 0x2ea06c};
        constexpr uint32_t links[]{0x514, 0x524, 0x514, 0x5c4, 0x524};
        constexpr uint32_t fields[]{0x6f0, 0xb94, 0x6f0, 0xd80, 0xb94};
        store<uint32_t>(globals[GA2_DISC], base);
        store<uint32_t>(base + links[GA2_DISC], row);
        GA2T_CHECK(ShortB3_C02880() == 0 && load<uint32_t>(row + 0x30) == 1);
        GA2T_CHECK(ShortB3_C02903() == 0 && load<uint32_t>(base + fields[GA2_DISC]) == 1);
        GA2T_CHECK(load<uint32_t>(base + fields[GA2_DISC] + 4) == 1);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        store<float>(base - 4, 2);
        store<float>(base, 1);
        store<float>(base + 4, 3);
        store<float>(base + 8, 4);
        store<float>(base + 0x20, 0.5f);
        ShortB3_C03084(2, obj, gptr<void>(base - 4));
        GA2T_CHECK(load<float>(base) == 3 && load<float>(base + 4) == 6 && load<float>(base + 8) == 10);
        store<uint32_t>(base + 0x38, 31);
        store<uint32_t>(base + 0x3c, 32);
        ShortB3_C03324(obj, 3, out, gptr<void>(row + 4));
        GA2T_CHECK(load<uint32_t>(row) == 31 && load<uint32_t>(row + 4) == 32);
        ShortB3_C03324(obj, 4, out, gptr<void>(row + 4));
        GA2T_CHECK(load<uint32_t>(row) == 0 && load<uint32_t>(row + 4) == 0);
#endif
        constexpr auto offset = GA2_DISC_IS(EIGOU_1) ? 0x48u : 0x44u;
        store<float>(base + offset, -1);
        store<float>(base + offset + 12, 0);
        GA2T_CHECK(ShortB3_C03797(obj) == 0);
        store<float>(base + offset + 12, 2);
        GA2T_CHECK(ShortB3_C03797(obj) == 1);
        store<float>(base + offset, 1);
        store<float>(base + offset + 12, -2);
        GA2T_CHECK(ShortB3_C03797(obj) == 1);
#if GA2_DISC_IS(EIGOU_1)
        store<int32_t>(row, -2500);
        GA2T_CHECK(ShortB3_C03832(obj, 0, 0, 0, gptr<int32_t>(row)) == 4);
        GA2T_CHECK(ShortB3_C03832(obj, 0, 0, 1, gptr<int32_t>(row)) == 0 && load<float>(base + 0x120) == -2.5f);
#else
        constexpr auto table = base + ((GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)) ? 0x8554u : 0x89e4u);
        store<uint8_t>(table + 3, 0x14);
        GA2T_CHECK(ShortB3_C06798(base, 1) == 1 && ShortB3_C06799(base, 1) == 0 && ShortB3_C06800(base, 1) == 1);
        GA2T_CHECK(ShortB3_C06798(base, 20) == 0 && ShortB3_C06799(base, 20) == 0 && ShortB3_C06800(base, 20) == 0);
#endif
        ShortB3_C03896(1, 2, 3, 4, obj, 2);
        for (unsigned i = 0; i < 4; ++i)
            GA2T_CHECK(load<float>(base + 0x3c + 4 * i) == float(i + 1));
        for (unsigned i = 0; i < 5; ++i)
        {
            store<uint16_t>(base + 10, i);
            GA2T_CHECK(ShortB3_C04011(obj) == (i >= 1 && i <= 3 ? i - 1 : 3u));
        }
        store<uint32_t>(base + 0x50, 0);
        store<uint32_t>(base + 0x58, row);
        store<uint32_t>(row + 4, 0);
        store<uint32_t>(row + 16, 4);
        store<uint32_t>(row + 20, 2);
        store<uint32_t>(row + 24, 8);
        ShortB3_C04089(obj, -3);
        GA2T_CHECK(load<uint32_t>(row + 16) == 8);
        ShortB3_C04089(obj, 1);
        GA2T_CHECK(load<uint32_t>(row + 16) == 2);
        ShortB3_C04089(obj, 3);
        GA2T_CHECK(load<uint32_t>(row + 16) == 5);
        store<uint32_t>(row + 4, 2);
        ShortB3_C04089(obj, 0);
        GA2T_CHECK(load<uint32_t>(row + 16) == 5);
        ShortB3_C04089(obj, 1);
        GA2T_CHECK(load<uint32_t>(row + 16) == 0);
        ShortB3_C04089(obj, -1);
        GA2T_CHECK(load<uint32_t>(row + 16) == 1);
        store<uint32_t>(base + 0x4c, 10);
        store<uint32_t>(base + 0x50, 30);
        ShortB3_C04098(obj);
        GA2T_CHECK(load<uint32_t>(base + 0x4c) == 11);
        store<uint32_t>(base + 0x50, 15);
        ShortB3_C04098(obj);
        GA2T_CHECK(load<uint32_t>(base + 0x4c) == 11);
        store<uint32_t>(base + 0x50, 4);
        ShortB3_C04098(obj);
        GA2T_CHECK(load<uint32_t>(base + 0x4c) == 4);
        return counters().failures - before;
    }
    GA2T_REGISTER(runShortBoundaries);
}
GA2_END_DISC_NS
