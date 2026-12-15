#include "ga2gen.h"
#include "test_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        struct CleanupCase
        {
            void (*run)(::ga2::gptr<void>, uint32_t);
            uint32_t entry, offset, restored[5];
        };
        constexpr CleanupCase cases[] = {
            {&C00438, kAddr_C00438, 0x1cu, {0x2d3ea0u, 0x2f04a0u, 0x2d59a0u, 0x2fe5a0u, 0x2f1560u}},
            {&C00442, kAddr_C00442, 0x80u, {0x2d3f80u, 0x2f0580u, 0x2d5a80u, 0x2fe680u, 0x2f1640u}},
            {&C00488, kAddr_C00488, 0x0u, {0x2d3fd8u, 0x2f05d8u, 0x2d5ad8u, 0x2fe6d8u, 0x2f2758u}},
            {&C00995, kAddr_C00995, 0x4u, {0x2d3c68u, 0x2f0268u, 0x2d5768u, 0x2fe368u, 0x2f1328u}},
            {&C01393, kAddr_C01393, 0x4u, {0x2d3c68u, 0x2f0268u, 0x2d5768u, 0x2fe368u, 0x2f1328u}},
            {&C01399, kAddr_C01399, 0x4u, {0x2d3c68u, 0x2f0268u, 0x2d5768u, 0x2fe368u, 0x2f1328u}},
            {&C02566, kAddr_C02566, 0x0u, {0x2d5900u, 0x2f20d8u, 0x2d7448u, 0x300318u, 0x2f3198u}},
            {&C02626, kAddr_C02626, 0x0u, {0x2d5900u, 0x2f20d8u, 0x2d7448u, 0x300318u, 0x2f3198u}},
            {&C02660, kAddr_C02660, 0x0u, {0x2d5900u, 0x2f20d8u, 0x2d7448u, 0x300318u, 0x2f3198u}},
            {&C02701, kAddr_C02701, 0x0u, {0x2d5900u, 0x2f20d8u, 0x2d7448u, 0x300318u, 0x2f3198u}},
            {&C02757, kAddr_C02757, 0x0u, {0x2d5900u, 0x2f20d8u, 0x2d7448u, 0x300318u, 0x2f3198u}},
            {&C05570, kAddr_C05570, 0x4u, {0x2d6750u, 0x2f2f68u, 0x2d8298u, 0x3011a8u, 0x2f4028u}},
            {&C06087, kAddr_C06087, 0x8u, {0x2d3d38u, 0x2f0338u, 0x2d5838u, 0x2fe438u, 0x2f13f8u}},
            {&C06140, kAddr_C06140, 0x1cu, {0x2d3ea0u, 0x2f04a0u, 0x2d59a0u, 0x2fe5a0u, 0x2f1560u}},
            {&C06149, kAddr_C06149, 0x1cu, {0x2d3ea0u, 0x2f04a0u, 0x2d59a0u, 0x2fe5a0u, 0x2f1560u}},
            {&C06202, kAddr_C06202, 0x0u, {0x2d4080u, 0x2f0680u, 0x2d5b80u, 0x2fe780u, 0x2f1740u}},
            {&C06248, kAddr_C06248, 0x18u, {0x2d4570u, 0x2f0bc0u, 0x2d6070u, 0x2fecc0u, 0x2f1c80u}},
            {&C06270, kAddr_C06270, 0x10u, {0x2d4780u, 0x2f0dd0u, 0x2d6280u, 0x2fef60u, 0x2f1e90u}},
            {&C06355, kAddr_C06355, 0x78u, {0x2d4dc8u, 0x2f14c0u, 0x2d6910u, 0x2ff650u, 0x2f2580u}},
            {&C06403, kAddr_C06403, 0x0u, {0x2d4fa0u, 0x2f1698u, 0x2d6ae8u, 0x2ff828u, 0x2f1698u}},
            {&C06493, kAddr_C06493, 0x0u, {0x2d5900u, 0x2f20d8u, 0x2d7448u, 0x300318u, 0x2f3198u}},
            {&C06573, kAddr_C06573, 0x18u, {0x2d5e78u, 0x2f2690u, 0x2d79c0u, 0x3008d0u, 0x2f3750u}},
            {&C06658, kAddr_C06658, 0x0u, {0x2d6788u, 0x2f2fa0u, 0x2d82d0u, 0x3011e0u, 0x2f4060u}},
            {&C06661, kAddr_C06661, 0x0u, {0x2d6788u, 0x2f2fa0u, 0x2d82d0u, 0x3011e0u, 0x2f4060u}},
            {&C06670, kAddr_C06670, 0x0u, {0x2d6788u, 0x2f2fa0u, 0x2d82d0u, 0x3011e0u, 0x2f4060u}},
            {&C06673, kAddr_C06673, 0x0u, {0x2d6788u, 0x2f2fa0u, 0x2d82d0u, 0x3011e0u, 0x2f4060u}},
            {&C00714, kAddr_C00714, 0x0u, {0x0u, 0x0u, 0x0u, 0x0u, 0x0u}},
            {&C00912, kAddr_C00912, 0x0u, {0x0u, 0x0u, 0x0u, 0x0u, 0x0u}},
            {&C01795, kAddr_C01795, 0x0u, {0x0u, 0x0u, 0x0u, 0x0u, 0x0u}},
            {&C04178, kAddr_C04178, 0x0u, {0x0u, 0x0u, 0x0u, 0x0u, 0x0u}},
            {&C06097, kAddr_C06097, 0x0u, {0x0u, 0x0u, 0x0u, 0x0u, 0x0u}},
            {&C06098, kAddr_C06098, 0x0u, {0x0u, 0x0u, 0x0u, 0x0u, 0x0u}},
            {&C06235, kAddr_C06235, 0x0u, {0x0u, 0x0u, 0x0u, 0x0u, 0x0u}},
        };
    }

    int runHeapCleanupTests()
    {
        installArena();
        constexpr uint32_t obj = 0x900000u, stack = 0xe00000u, ret = 0x112234u;
        for (const auto &item : cases)
        {
            auto &ctx = installContext();
            ctx.pc = item.entry;
            ctx.r[29] = _mm_set_epi64x(0, stack);
            ctx.r[31] = _mm_set_epi64x(0, ret);
            ctx.r[5] = _mm_set_epi64x(0, 0x80000002u);
            ctx.r[2] = _mm_set_epi64x(0, 0x1234u);
            const auto value = item.restored[GA2_DISC];
            ::ga2::store<uint32_t>(obj + item.offset, 0xfeedbeefu);
            ::ga2::store<uint32_t>(obj + item.offset + 4u, 0xcafef00du);
            item.run(::ga2::gptr<void>(obj), 0x80000002u);
            GA2T_CHECK(::ga2::load<uint32_t>(obj + item.offset) == (value ? value : 0xfeedbeefu));
            GA2T_CHECK(::ga2::load<uint32_t>(obj + item.offset + 4u) == 0xcafef00du);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2]) == (value ? value : 0x1234u));
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[5]) == 0);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[29]) == stack);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 16u) == ret);
            GA2T_CHECK(ctx.branch_pc == item.entry + (value ? 0x2cu : 0x24u));
            GA2T_CHECK(!ctx.in_delay_slot && ctx.pc == ret);
        }
        return 0;
    }
    GA2T_REGISTER(runHeapCleanupTests);
}
GA2_END_DISC_NS
