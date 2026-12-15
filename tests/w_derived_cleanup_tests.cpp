#include "ga2gen.h"
#include "test_support.h"
#include "runtime/ee_scheduler.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    int runDerivedCleanup()
    {
        installArena();
        auto &ctx = installContext();
        PS2Runtime runtime;
        runtime.eeScheduler().reset(::ga2::g_arena, ctx);
        const ::ga2::abi::CallScope scope(::ga2::g_arena, &ctx, &runtime);
        constexpr uint32_t obj = 0x900000u, stack = 0xe00000u, ret = 0x123400u;
        struct Item
        {
            void (*destroy)(::ga2::gptr<void>, uint32_t);
            uint32_t pc, offset, baseTable[5];
        };
        constexpr Item items[] = {
            {&C03870, kAddr_C03870, 0xc8u, {0x2d3f98u, 0x2f0598u, 0x2d5a98u, 0x2fe698u, 0x2f1658u}},
            {&C06662, kAddr_C06662, 0x4u, {0x2d6750u, 0x2f2f68u, 0x2d8298u, 0x3011a8u, 0x2f4028u}},
            {&C06665, kAddr_C06665, 0x4u, {0x2d6750u, 0x2f2f68u, 0x2d8298u, 0x3011a8u, 0x2f4028u}},
            {&C06667, kAddr_C06667, 0x4u, {0x2d6750u, 0x2f2f68u, 0x2d8298u, 0x3011a8u, 0x2f4028u}},
            {&C06674, kAddr_C06674, 0x4u, {0x2d6750u, 0x2f2f68u, 0x2d8298u, 0x3011a8u, 0x2f4028u}},
            {&C06676, kAddr_C06676, 0x4u, {0x2d6750u, 0x2f2f68u, 0x2d8298u, 0x3011a8u, 0x2f4028u}},
            {&C06678, kAddr_C06678, 0x4u, {0x2d6750u, 0x2f2f68u, 0x2d8298u, 0x3011a8u, 0x2f4028u}},
            {&C06680, kAddr_C06680, 0x4u, {0x2d6750u, 0x2f2f68u, 0x2d8298u, 0x3011a8u, 0x2f4028u}},
            {&C06682, kAddr_C06682, 0x4u, {0x2d6750u, 0x2f2f68u, 0x2d8298u, 0x3011a8u, 0x2f4028u}},
            {&C06684, kAddr_C06684, 0x4u, {0x2d6750u, 0x2f2f68u, 0x2d8298u, 0x3011a8u, 0x2f4028u}},
            {&C06686, kAddr_C06686, 0x4u, {0x2d6750u, 0x2f2f68u, 0x2d8298u, 0x3011a8u, 0x2f4028u}},
        };
        for (const auto &item : items)
        {
            ctx.pc = item.pc;
            ctx.r[4] = _mm_cvtsi64_si128(obj);
            ctx.r[5] = _mm_cvtsi64_si128(2);
            ctx.r[16] = _mm_cvtsi64_si128(0x1234567887654321ull);
            ctx.r[17] = _mm_cvtsi64_si128(0xabcdef0176543210ull);
            ctx.r[29] = _mm_cvtsi64_si128(stack);
            ctx.r[31] = _mm_cvtsi64_si128(ret);
            ::ga2::store<uint32_t>(obj + item.offset, 0xfeedbeefu);
            const auto before = runtime.eeScheduler().eeCycleCount();
            item.destroy(::ga2::gptr<void>(obj), 2u);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - before == 8u);
            GA2T_CHECK(::ga2::load<uint32_t>(obj + item.offset) == item.baseTable[GA2_DISC]);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[16]) == 0x1234567887654321ull);
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[17])) == 0xabcdef0176543210ull);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[29]) == stack && _mm_cvtsi128_si64(ctx.r[4]) == obj);
            GA2T_CHECK(ctx.pc == ret && ctx.branch_pc == item.pc + 0x5cu && !ctx.in_delay_slot);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 48u) == item.pc + 0x30u);
        }
        return 0;
    }
    GA2T_REGISTER(runDerivedCleanup);
}
GA2_END_DISC_NS
