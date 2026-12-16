// Art-free test of t36 C06081 (slot acquisition); expected values come from the listing.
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
        constexpr uint32_t self = 0x00900000u, object = 0x00900100u, vecA = 0x00910000u, vecB = 0x00911000u,
                           freeStack = 0x00912000u, block = 0x00a00000u, stack = 0x01fc0000u;
        constexpr uint64_t returnAddress = 0xabcdef0012345000ull;
        constexpr uint32_t entry = kAddr_Common_AcquireSlot_C06081;

        // guest = true enters as the recompiled caller does (pc at the entry) and returns the register state
        uint32_t run(bool guest, R5900Context &ctx)
        {
            ctx = R5900Context{};
            set(ctx, 4u, self);
            set(ctx, 5u, object);
            set(ctx, 16u, 0x1111222233334444ull);
            set(ctx, 17u, 0x5555666677778888ull);
            set(ctx, 18u, 0x99990000aaaabbbbull);
            set(ctx, 19u, 0x0123456789abcdefull);
            set(ctx, 29u, stack);
            set(ctx, 31u, returnAddress);
            ctx.pc = guest ? entry : 0u;
            ctx.branch_pc = 0x123456u;
            ::ga2::g_env.ctx = &ctx;
            return Common_AcquireSlot_C06081(gptr<void>(self), gptr<void>(object));
        }

        void checkGuestExit(const R5900Context &ctx, uint32_t result, uint32_t a1)
        {
            GA2T_CHECK(get(ctx, 2u) == sx(result) && get(ctx, 5u) == sx(a1));
            GA2T_CHECK(get(ctx, 16u) == 0x1111222233334444ull && get(ctx, 17u) == 0x5555666677778888ull);
            GA2T_CHECK(get(ctx, 18u) == 0x99990000aaaabbbbull && get(ctx, 19u) == 0x0123456789abcdefull);
            GA2T_CHECK(get(ctx, 29u) == stack && get(ctx, 31u) == returnAddress);
            GA2T_CHECK(ctx.pc == static_cast<uint32_t>(returnAddress) && ctx.branch_pc == entry + 0x110u &&
                       !ctx.in_delay_slot);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x30u) == 0x1111222233334444ull);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x28u) == 0x5555666677778888ull);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x20u) == 0x99990000aaaabbbbull);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x18u) == 0x0123456789abcdefull);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x10u) == returnAddress);
        }

        uint16_t half(uint32_t a) { return ::ga2::load<uint16_t>(a); }

        void seed(uint32_t endA, uint32_t capA, uint32_t endB, uint32_t capB, uint32_t beginA = vecA,
                  uint32_t beginB = vecB)
        {
            installArena();
            seedHeap(kData_Heap_Default, block);
            put32(self + 4u, beginA);
            put32(self + 8u, endA);
            put32(self + 0xcu, capA);
            put32(self + 0x14u, beginB);
            put32(self + 0x18u, endB);
            put32(self + 0x1cu, capB);
            put32(self + 0x24u, freeStack);
            put32(self + 0x28u, freeStack);
            for (uint32_t i = 0; i < 0x40u; i += 4u)
            {
                put32(vecA + i, 0xdddddddd);
                put32(vecB + i, 0xeeeeeeee);
            }
        }
    }

    int runWT36SlotPoolTests()
    {
        std::fprintf(stderr, "[t36] runWT36SlotPoolTests %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        for (const bool guest : {false, true})
        {
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                continue;

            // free stack: the last index (7) is reused
            seed(vecA + 0x20u, vecA + 0x40u, vecB + 0x20u, vecB + 0x40u);
            put32(self + 0x28u, freeStack + 8u);
            put32(freeStack, 5u);
            put32(freeStack + 4u, 7u);
            uint32_t result = run(guest, ctx);
            GA2T_CHECK(result == vecA + 28u);
            GA2T_CHECK(get32(self + 0x28u) == freeStack + 4u && get32(self + 0x24u) == freeStack);
            GA2T_CHECK(half(object) == 7u && get32(vecB + 28u) == half(object + 2u));
            GA2T_CHECK(get32(self + 8u) == vecA + 0x20u && get32(self + 0x18u) == vecB + 0x20u);
            if (guest)
                checkGuestExit(ctx, result, 28u);

            // empty free stack with room in both vectors: index 3 = (end - begin) >> 2 of the second vector
            seed(vecA + 12u, vecA + 0x40u, vecB + 12u, vecB + 0x40u);
            result = run(guest, ctx);
            GA2T_CHECK(result == vecA + 12u);
            GA2T_CHECK(half(object) == 3u && get32(vecA + 12u) == 0u && get32(self + 8u) == vecA + 16u);
            GA2T_CHECK(get32(vecB + 12u) == half(object + 2u) && get32(self + 0x18u) == vecB + 16u);
            GA2T_CHECK(get32(vecA + 8u) == 0xddddddddu && get32(vecA + 16u) == 0xddddddddu);
            if (guest)
                checkGuestExit(ctx, result, 12u);

            // a negative element count shifts arithmetically (end below begin)
            seed(vecA + 0x20u, vecA + 0x40u, vecB - 8u + 0x20u, vecB + 0x40u);
            put32(self + 0x14u, vecB + 0x20u - 8u + 8u);
            put32(self + 0x18u, vecB + 0x20u - 8u);
            result = run(guest, ctx);
            GA2T_CHECK(half(object) == 0xfffeu && result == vecA - 8u);

            // both vectors full and empty: the growth callees allocate from the heap
            seed(0u, 0u, 0u, 0u, 0u, 0u);
            result = run(guest, ctx);
            const uint32_t newA = get32(self + 4u), newB = get32(self + 0x14u);
            GA2T_CHECK(result == newA && half(object) == 0u);
            GA2T_CHECK(newA >= block && newA < block + 0x400u && newB >= block && newB < block + 0x400u && newA != newB);
            GA2T_CHECK(get32(newA) == 0u && get32(self + 8u) == newA + 4u);
            GA2T_CHECK(get32(newB) == half(object + 2u) && get32(self + 0x18u) == newB + 4u);
            if (guest)
                checkGuestExit(ctx, result, 0u);

            // only the index vector empty: slot 0, the slot vector has room
            seed(vecA + 4u, vecA + 0x40u, 0u, 0u, vecA, 0u);
            result = run(guest, ctx);
            GA2T_CHECK(result == vecA && half(object) == 0u && get32(self + 8u) == vecA + 8u);
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT36SlotPoolTests);
}
GA2_END_DISC_NS
