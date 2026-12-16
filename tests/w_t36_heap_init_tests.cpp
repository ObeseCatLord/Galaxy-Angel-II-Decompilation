// Art-free test of t36 C00012 (heap descriptor initialisation); expected values come from the listing.
#include "ga2gen.h"

#include "w_t36_support.h"
#include <cstdio>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    namespace
    {
        constexpr uint32_t self = 0x00900000u, stack = 0x01fc0000u;
        constexpr uint64_t returnAddress = 0xabcdef0012345000ull;

        void checkHeap(uint32_t base, uint32_t length, uint32_t tag)
        {
            const uint32_t aligned = ((base + 0xfu) / 16u) * 16u;
            const uint32_t size = (length - (aligned - base)) & ~0xfu;
            const uint32_t block = aligned;
            GA2T_CHECK(get32(self + 0x1cu) == tag);
            GA2T_CHECK(get32(self + 0x20u) == aligned);
            GA2T_CHECK(get32(self + 0x24u) == size);
            GA2T_CHECK(get32(self + 0x64u) == 1u);
            GA2T_CHECK(get32(self + 0x6cu) == 0u);
            GA2T_CHECK(get32(block + 8u) == 3u);
            GA2T_CHECK(get32(block + 0xcu) == size - 0x20u);
            GA2T_CHECK(get32(block + size - 0x10u) == size - 0x20u);
            GA2T_CHECK(get32(block + size - 0x10u + 4u) == 0u);
            GA2T_CHECK(get32(block + size - 0x10u + 8u) == 1u);
            GA2T_CHECK(get32(block + size - 0x10u + 0xcu) == 0u);
            GA2T_CHECK(get32(self + 0x5cu) == size - 0x20u && get32(self + 0x60u) == size - 0x20u);
            // the arena is filled with 0xcb outside the block headers; the bytes around it are untouched
            GA2T_CHECK(::ga2::load<uint8_t>(block + 0x40u) == 0xcbu);
            GA2T_CHECK(::ga2::load<uint8_t>(block + size - 0x11u) == 0xcbu);
            GA2T_CHECK(::ga2::load<uint8_t>(block + size) == 0u);
            if (aligned != base)
                GA2T_CHECK(::ga2::load<uint8_t>(base) == 0u);
        }
    }

    int runWT36HeapInitTests()
    {
        std::fprintf(stderr, "[t36] runWT36HeapInitTests %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        const uint32_t bases[] = {0x00a00000u, 0x00a00007u, 0x00a0000fu};
        for (const uint32_t base : bases)
        {
            const uint32_t length = 0x1000u;
            auto &ctx = installContext(); // the fill callee needs a native-call context even for a plain call
            RuntimeScope scope(ctx);
            installArena();
            ctx.pc = 0u;
            Common_HeapInit_C00012(gptr<void>(self), base, length, 0x1234u);
            checkHeap(base, length, 0x1234u);

            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                continue;
            // the stock fill sweeps the cache through the uncached alias: it needs the runtime's own RAM mapping
            uint8_t *ram = scope.runtime.memory().getRDRAM();
            uint8_t *oldArena = ::ga2::g_arena, *oldRdram = ::ga2::g_env.rdram;
            ::ga2::g_arena = ram;
            ::ga2::g_env.rdram = ram;
            std::memset(ram + self, 0, 0x100);
            std::memset(ram + 0x00a00000u, 0, 0x2000);
            ctx = R5900Context{};
            set(ctx, 4u, self);
            set(ctx, 5u, 0xdead0000ull << 32 | base);
            set(ctx, 6u, 0xbeef0000ull << 32 | length);
            set(ctx, 7u, 0x5555ull << 32 | 0x1234u);
            set(ctx, 16u, 0x1111222233334444ull);
            set(ctx, 17u, 0x5555666677778888ull);
            set(ctx, 29u, stack);
            set(ctx, 31u, returnAddress);
            ctx.pc = kAddr_Common_HeapInit_C00012;
            ctx.branch_pc = 0x123456u;
            ::ga2::g_env.ctx = &ctx;
            Common_HeapInit_C00012(gptr<void>(self), base, length, 0x1234u);
            checkHeap(base, length, 0x1234u);
            const uint32_t aligned = ((base + 0xfu) / 16u) * 16u;
            const uint32_t size = (length - (aligned - base)) & ~0xfu;
            GA2T_CHECK(get(ctx, 2u) == sx(size - 0x20u) && get(ctx, 3u) == sx(size - 0x20u));
            GA2T_CHECK(get(ctx, 16u) == 0x1111222233334444ull && get(ctx, 17u) == 0x5555666677778888ull);
            GA2T_CHECK(get(ctx, 29u) == stack && get(ctx, 31u) == returnAddress);
            GA2T_CHECK(ctx.pc == static_cast<uint32_t>(returnAddress) && ctx.branch_pc == kAddr_Common_HeapInit_C00012 + 0x11cu &&
                       !ctx.in_delay_slot);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x20u) == 0x1111222233334444ull);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x18u) == 0x5555666677778888ull);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x10u) == returnAddress);
            ::ga2::g_arena = oldArena;
            ::ga2::g_env.rdram = oldRdram;
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT36HeapInitTests);
}
GA2_END_DISC_NS
