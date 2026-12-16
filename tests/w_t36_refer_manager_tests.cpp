// Art-free tests of the t36 CReferManager constructors (C06143, C06145); expected values come from the listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "w_t36_support.h"
#include <cstdio>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    namespace
    {
        constexpr uint32_t self = 0x00900000u, block = 0x00a00000u, stack = 0x01fc0000u;
        constexpr uint64_t returnAddress = 0xabcdef0012345000ull;

        struct Case
        {
            void (*fn)(gptr<void>);
            uint32_t entry, vtbl, baseCtor;
        };

        void checkObject(uint32_t vtbl)
        {
            const uint32_t node = get32(self + 8u);
            GA2T_CHECK(get32(self) == vtbl);
            GA2T_CHECK(::ga2::load<uint8_t>(self + 0x10u) == 0u);
            GA2T_CHECK(get32(self + 0xcu) == 0u);
            GA2T_CHECK(node >= block && node < block + 0x400u);
            GA2T_CHECK(get32(node) == 0u && get32(node + 4u) == 0u);
            GA2T_CHECK(get32(node + 8u) == node && get32(node + 0xcu) == node);
        }

        void dirty()
        {
            for (uint32_t off = 0; off < 0x20u; off += 4u)
                put32(self + off, 0xa5a5a5a5u);
            ::ga2::store<uint8_t>(self + 0x10u, 0x77u);
        }
    }

    int runWT36ReferManagerTests()
    {
        std::fprintf(stderr, "[t36] runWT36ReferManagerTests %s\n", GA2_DISC_NAME);
        installArena();
        const int before = counters().failures;
        ::ga2::g_env.ctx = nullptr;
        const Case cases[] = {
            {&Common_ReferManagerCAxo_Construct_C06143, kAddr_Common_ReferManagerCAxo_Construct_C06143,
             kData_Vtbl_ReferManager_CAxo, kAddr_ReturnImmediately_C06156},
            {&Common_ReferManagerCAmt_Construct_C06145, kAddr_Common_ReferManagerCAmt_Construct_C06145,
             kData_Vtbl_ReferManager_CAmt, kAddr_ReturnImmediately_C06158},
        };
        for (const auto &c : cases)
        {
            // called from C++: the constructor's memory effects
            installArena();
            ::ga2::g_env.ctx = nullptr;
            seedHeap(kData_Heap_Default, block);
            dirty();
            c.fn(gptr<void>(self));
            checkObject(c.vtbl);

            // entered from guest code: registers, frame and control state of the stock body
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                continue;
            installArena();
            seedHeap(kData_Heap_Default, block);
            dirty();
            ctx = R5900Context{};
            set(ctx, 4u, self);
            set(ctx, 16u, 0x1111222233334444ull);
            set(ctx, 17u, 0x5555666677778888ull);
            set(ctx, 18u, 0x99990000aaaabbbbull);
            set(ctx, 29u, stack);
            set(ctx, 31u, returnAddress);
            ctx.pc = c.entry;
            ctx.branch_pc = 0x123456u;
            ::ga2::g_env.ctx = &ctx;
            c.fn(gptr<void>(self));
            checkObject(c.vtbl);
            const uint32_t node = get32(self + 8u);
            GA2T_CHECK(get(ctx, 2u) == sx(node) && get(ctx, 3u) == sx(node) && get(ctx, 4u) == sx(self));
            GA2T_CHECK(get(ctx, 16u) == 0x1111222233334444ull && get(ctx, 17u) == 0x5555666677778888ull &&
                       get(ctx, 18u) == 0x99990000aaaabbbbull);
            GA2T_CHECK(get(ctx, 29u) == stack && get(ctx, 31u) == returnAddress);
            GA2T_CHECK(ctx.pc == static_cast<uint32_t>(returnAddress) && ctx.branch_pc == c.entry + 0x9cu &&
                       !ctx.in_delay_slot);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x40u + 0x20u) == 0x1111222233334444ull);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x40u + 0x28u) == 0x5555666677778888ull);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x40u + 0x30u) == 0x99990000aaaabbbbull);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x40u + 0x38u) == returnAddress);
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT36ReferManagerTests);
}
GA2_END_DISC_NS
