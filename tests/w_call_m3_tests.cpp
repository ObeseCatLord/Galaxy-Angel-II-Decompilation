#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t base = 0x00900000u;
        constexpr uint32_t stack = 0x01ff0000u;
        constexpr uint32_t ret = 0x00100400u;

        struct RuntimeScope
        {
            PS2Runtime runtime;
            R5900Context initial{};
            R5900Context *ctx = nullptr;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            uint8_t *oldArena = ::ga2::g_arena;
            bool ready = false;

            RuntimeScope()
            {
                ready = runtime.memory().initialize();
                if (!ready)
                    return;
                uint8_t *ram = runtime.memory().getRDRAM();
                auto &scheduler = runtime.eeScheduler();
                scheduler.reset(ram, initial);
                scheduler.bindMainContextForSyscall(initial, ram);
                ctx = scheduler.currentContext();
                if (!ctx)
                    return;
                ::ga2::g_env.runtime = &runtime;
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = ram;
                ::ga2::g_arena = ram;
            }

            ~RuntimeScope()
            {
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_arena = oldArena;
            }
        };

        void put32(uint32_t address, uint32_t value)
        {
            std::memcpy(mem(address), &value, sizeof(value));
        }

        uint32_t get32(uint32_t address)
        {
            uint32_t value;
            std::memcpy(&value, mem(address), sizeof(value));
            return value;
        }

        uint64_t get64(uint32_t address)
        {
            uint64_t value;
            std::memcpy(&value, mem(address), sizeof(value));
            return value;
        }

        void set(R5900Context &ctx, unsigned index, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[index], value);
        }

        uint64_t reg(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t c048Semaphore = 0x002cf77cu;
        constexpr uint32_t c048Flag = 0x002cf770u;
        constexpr uint32_t c058Global = 0x002d25c4u;
        constexpr uint32_t c058Label = 0x004e5b08u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t c048Semaphore = 0x002ebd7cu;
        constexpr uint32_t c048Flag = 0x002ebd70u;
        constexpr uint32_t c058Global = 0x002eebc4u;
        constexpr uint32_t c058Label = 0x005036d8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t c048Semaphore = 0x002d127cu;
        constexpr uint32_t c048Flag = 0x002d1270u;
        constexpr uint32_t c058Global = 0x002d40c4u;
        constexpr uint32_t c058Label = 0x004e77a8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t c048Semaphore = 0x002f9e7cu;
        constexpr uint32_t c048Flag = 0x002f9e70u;
        constexpr uint32_t c058Global = 0x002fccc4u;
        constexpr uint32_t c058Label = 0x00511f48u;
#else
        constexpr uint32_t c048Semaphore = 0x002ece3cu;
        constexpr uint32_t c048Flag = 0x002ece30u;
        constexpr uint32_t c058Global = 0x002efc84u;
        constexpr uint32_t c058Label = 0x00504b68u;
#endif

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t m3Heap = 0x002b6420u, m3HeapDebug = 0x002b6408u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t m3Heap = 0x002d2920u, m3HeapDebug = 0x002d2908u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t m3Heap = 0x002b7f20u, m3HeapDebug = 0x002b7f08u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t m3Heap = 0x002e09a0u, m3HeapDebug = 0x002e0988u;
#else
        constexpr uint32_t m3Heap = 0x002d39a0u, m3HeapDebug = 0x002d3988u;
#endif

        void seedM3Heap()
        {
            constexpr uint32_t block = base + 0x10000u;
            constexpr uint32_t node = block + 0x10u;
            constexpr uint32_t size = 0x400u;
            put32(m3HeapDebug, 0xffffffffu); // disable allocator name diagnostics
            put32(m3HeapDebug + 4u, 0u);
            put32(m3HeapDebug + 8u, 0u);
            put32(m3Heap - 0xa0u, 0u);
            put32(m3Heap + 0x20u, block);
            put32(m3Heap + 0x24u, size + 0x10u);
            put32(m3Heap + 0x28u, node);
            put32(m3Heap + 0x2cu, 1u);
            put32(m3Heap + 0x30u, 0x100u);
            put32(m3Heap + 0x34u, size - 0x10u);
            put32(m3Heap + 0x38u, 1u);
            put32(m3Heap + 0x3cu, size);
            put32(m3Heap + 0x40u, size + 0x10u);
            put32(m3Heap + 0x44u, size);
            put32(m3Heap + 0x48u, 1u);
            put32(block, 0u);
            put32(block + 4u, size);
            put32(block + 8u, 3u);
            put32(block + 12u, size);
            put32(node, 0u);
            put32(node + 4u, 0u);
            put32(node + 8u, 0u);
            put32(node + 12u, size);
            put32(block + size + 0x10u + 8u, 1u); // terminal block marker
        }

        void testC04835()
        {
            RuntimeScope scope;
            GA2T_CHECK(scope.ready && scope.ctx != nullptr);
            if (!scope.ready || !scope.ctx)
                return;
            uint8_t *ram = scope.runtime.memory().getRDRAM();
            auto &ctx = *scope.ctx;
            const int sema = scope.runtime.eeScheduler().createSemaphore(1, 2, 0u, 0u);
            GA2T_CHECK(sema > 0);
            if (sema <= 0)
                return;
            put32(c048Semaphore, static_cast<uint32_t>(sema));
            set(ctx, 29u, stack);
            set(ctx, 31u, 0x1234567800100400ull);
            set(ctx, 16u, 0x8877665544332211ull);
            ctx.pc = kAddr_Game_C04835;
            ctx.branch_pc = 0x123400u;
            const uint64_t csr = ::ga2::load<uint64_t>(0x12001000u);
            const int32_t expected = ((csr >> 13u) & 1u) ? -1 : 0;
            const uint64_t before = scope.runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<&Game_C04835, 0u>(ram, &ctx, &scope.runtime);
            GA2T_CHECK(get32(c048Flag) == 1u);
            GA2T_CHECK(reg(ctx, 2u) == static_cast<uint64_t>(static_cast<int64_t>(expected)));
            GA2T_CHECK(reg(ctx, 3u) == 0x12001000u && reg(ctx, 4u) == static_cast<uint32_t>(sema));
            GA2T_CHECK(reg(ctx, 16u) == 0x8877665544332211ull);
            GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == 0x1234567800100400ull);
            GA2T_CHECK(get64(stack - 0x10u) == 0x1234567800100400ull);
            GA2T_CHECK(ctx.pc == ret && ctx.branch_pc == kAddr_Game_C04835 + 0x48u && !ctx.in_delay_slot);
            GA2T_CHECK(scope.runtime.eeScheduler().eeCycleCount() - before == 8u);
        }

        void testC05083()
        {
            RuntimeScope scope;
            GA2T_CHECK(scope.ready && scope.ctx != nullptr);
            if (!scope.ready || !scope.ctx)
                return;
            uint8_t *ram = scope.runtime.memory().getRDRAM();
            auto &ctx = *scope.ctx;
            const int sema = scope.runtime.eeScheduler().createSemaphore(1, 1, 0u, 0u);
            GA2T_CHECK(sema > 0);
            if (sema <= 0)
                return;
            constexpr uint32_t initialCount = 0xfffffffdu;
            constexpr uint64_t initialTotal = 0x12345678fffffffeull;
            constexpr uint64_t amount = 0x0000000200000005ull;
            put32(base + 0x40u, static_cast<uint32_t>(sema));
            put32(base + 0x14u, initialCount);
            std::memcpy(mem(base + 0x48u), &initialTotal, sizeof(initialTotal));
            ctx = R5900Context{};
            set(ctx, 4u, base);
            set(ctx, 5u, amount);
            set(ctx, 16u, 0xaaaabbbbccccddddull);
            set(ctx, 17u, 0x1111222233334444ull);
            set(ctx, 29u, stack);
            set(ctx, 31u, 0xabcdef0000100400ull);
            ctx.pc = kAddr_Game_C05083;
            ctx.branch_pc = 0x123400u;
            const uint64_t before = scope.runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<&Game_C05083, 0u>(ram, &ctx, &scope.runtime);
            const uint32_t expectedCount = initialCount + static_cast<uint32_t>(amount);
            const uint64_t expectedTotal = initialTotal + amount;
            GA2T_CHECK(get32(base + 0x14u) == expectedCount);
            GA2T_CHECK(get64(base + 0x48u) == expectedTotal);
            GA2T_CHECK(reg(ctx, 2u) == static_cast<uint32_t>(sema) &&
                       reg(ctx, 3u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(expectedCount))));
            GA2T_CHECK(reg(ctx, 4u) == static_cast<uint32_t>(sema));
            GA2T_CHECK(reg(ctx, 16u) == 0xaaaabbbbccccddddull && reg(ctx, 17u) == 0x1111222233334444ull);
            GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == 0xabcdef0000100400ull);
            GA2T_CHECK(ctx.pc == ret && ctx.branch_pc == kAddr_Game_C05083 + 0x48u && !ctx.in_delay_slot);
            GA2T_CHECK(scope.runtime.eeScheduler().eeCycleCount() - before == 8u);
            GA2T_CHECK(scope.runtime.eeScheduler().semaphore(sema)->count == 1);
            GA2T_CHECK(get64(stack - 0x20u) == 0xaaaabbbbccccddddull);
            GA2T_CHECK(get64(stack - 0x18u) == 0x1111222233334444ull);
            GA2T_CHECK(get64(stack - 0x10u) == 0xabcdef0000100400ull);
        }

        void testC05890()
        {
            RuntimeScope scope;
            GA2T_CHECK(scope.ready && scope.ctx != nullptr);
            if (!scope.ready || !scope.ctx)
                return;
            uint8_t *ram = scope.runtime.memory().getRDRAM();
            auto &ctx = *scope.ctx;

            put32(c058Global, 0x12345678u); // already initialized: bne taken, no CreateSema call
            ctx = R5900Context{};
            set(ctx, 4u, 0x7777888890000000ull);
            set(ctx, 16u, 0x1122334455667788ull);
            set(ctx, 29u, stack);
            set(ctx, 31u, 0x1234567800100400ull);
            ctx.pc = kAddr_SceFsSemInit_C05890;
            const uint64_t beforeSkip = scope.runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<&SceFsSemInit_C05890, 0u>(ram, &ctx, &scope.runtime);
            GA2T_CHECK(get32(c058Global) == 0x12345678u);
            GA2T_CHECK(reg(ctx, 2u) == 0x12345678u && reg(ctx, 3u) == UINT64_MAX);
            GA2T_CHECK(reg(ctx, 4u) == 0x7777888890000000ull);
            GA2T_CHECK(reg(ctx, 16u) == 0x1122334455667788ull);
            GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == 0x1234567800100400ull);
            GA2T_CHECK(ctx.pc == ret && ctx.branch_pc == kAddr_SceFsSemInit_C05890 + 0x4cu);
            GA2T_CHECK(scope.runtime.eeScheduler().eeCycleCount() == beforeSkip);

            put32(c058Global, 0xffffffffu); // uninitialized: create descriptor and store returned ID
            ctx = R5900Context{};
            set(ctx, 4u, 0x7777888890000000ull);
            set(ctx, 16u, 0x8877665544332211ull);
            set(ctx, 29u, stack);
            set(ctx, 31u, 0xabcdef0000100400ull);
            ctx.pc = kAddr_SceFsSemInit_C05890;
            const uint64_t beforeCreate = scope.runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<&SceFsSemInit_C05890, 0u>(ram, &ctx, &scope.runtime);
            const uint32_t id = get32(c058Global);
            GA2T_CHECK(id != 0xffffffffu && scope.runtime.eeScheduler().semaphore(static_cast<int32_t>(id)) != nullptr);
            GA2T_CHECK(get32(stack - 0x40u + 4u) == 1u && get32(stack - 0x40u + 8u) == 1u);
            GA2T_CHECK(get32(stack - 0x40u + 0x14u) == c058Label);
            GA2T_CHECK(reg(ctx, 2u) == id && reg(ctx, 3u) == 0x40u && reg(ctx, 4u) == stack - 0x40u);
            GA2T_CHECK(reg(ctx, 16u) == 0x8877665544332211ull);
            GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == 0xabcdef0000100400ull);
            GA2T_CHECK(ctx.pc == ret && ctx.branch_pc == kAddr_SceFsSemInit_C05890 + 0x4cu);
            GA2T_CHECK(scope.runtime.eeScheduler().eeCycleCount() - beforeCreate == 8u);
        }

        void seedLiveHeap()
        {
            constexpr uint32_t oldHeader = base + 0x200u;
            constexpr uint32_t oldBuffer = base + 0x210u;
            constexpr uint32_t freeHeader = base + 0x230u;
            constexpr uint32_t node = base + 0x240u;
            put32(m3HeapDebug, 0xffffffffu); // disable allocator name diagnostics
            put32(m3HeapDebug + 4u, 0u);
            put32(m3HeapDebug + 8u, 0u);
            put32(m3Heap - 0xa0u, 0u);
            put32(m3Heap + 0x20u, oldHeader);
            put32(m3Heap + 0x24u, 0x1a0u);
            put32(m3Heap + 0x28u, node);
            put32(m3Heap + 0x2cu, 1u);
            for (uint32_t offset = 0x30u; offset <= 0x6cu; offset += 4u)
                put32(m3Heap + offset, 0u);
            put32(m3Heap + 0x3cu, 0x150u);
            put32(m3Heap + 0x40u, 0x160u);
            put32(m3Heap + 0x44u, 0x150u);
            put32(m3Heap + 0x48u, 1u);
            put32(m3Heap + 0x5cu, 0xffffu);
            put32(m3Heap + 0x60u, 0xffffu);
            put32(oldHeader, 0u);
            put32(oldHeader + 4u, 0x20u);
            put32(oldHeader + 8u, 2u);
            put32(oldHeader + 12u, 0x20u);
            put32(freeHeader, 0x20u);
            put32(freeHeader + 4u, 0u);
            put32(freeHeader + 8u, 3u);
            put32(freeHeader + 12u, 0x150u);
            put32(node, 0u);
            put32(node + 4u, 0u);
            put32(node + 8u, 0u);
            put32(node + 12u, 0x150u);
            put32(base + 0x390u, 0x150u);
            put32(base + 0x398u, 1u);
            put32(base + 0x39cu, 0u);
            for (uint32_t word = 0u; word < 8u; ++word)
                put32(oldBuffer + 4u * word, 0xabc00000u + word);
        }

        void testLiveGrowth()
        {
            RuntimeScope scope;
            GA2T_CHECK(scope.ready && scope.ctx != nullptr);
            if (!scope.ready || !scope.ctx)
                return;
            uint8_t *ram = scope.runtime.memory().getRDRAM();
            auto &ctx = *scope.ctx;

            // Ordinary append: the index slot is cleared, then the word is
            // written at end and the end pointer advances by one element.
            constexpr uint32_t vector = base + 0x20u;
            constexpr uint32_t items = base + 0x400u;
            put32(base + 0x14u, items);
            put32(vector + 4u, base + 0x100u);
            put32(vector + 8u, base + 0x108u);
            put32(vector + 0xcu, base + 0x180u);
            put32(base + 0x40u, 0xfeedu);
            put32(items + 12u, 0xdeadbeefu);
            ctx = R5900Context{};
            set(ctx, 4u, base);
            set(ctx, 5u, 3u);
            set(ctx, 29u, stack);
            set(ctx, 31u, 0x1234567800100400ull);
            ctx.pc = kAddr_Game_C06100;
            ::ga2::abi::callin<&Game_C06100, 0u>(ram, &ctx, &scope.runtime);
            GA2T_CHECK(get32(items + 12u) == 0u);
            GA2T_CHECK(get32(base + 0x108u) == 3u);
            GA2T_CHECK(get32(vector + 8u) == base + 0x10cu);
            GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == 0x1234567800100400ull);
            GA2T_CHECK(ctx.pc == ret && ctx.branch_pc == kAddr_Game_C06100 + 0x6cu);

            // Empty-but-reserved buffer: the BEQL delay slot initializes end
            // to one word without touching the null end address.
            put32(vector + 4u, base + 0x100u);
            put32(vector + 8u, 0u);
            put32(vector + 0xcu, base + 0x180u);
            put32(items + 8u, 0xabcdef01u);
            ctx = R5900Context{};
            set(ctx, 4u, base);
            set(ctx, 5u, 2u);
            set(ctx, 29u, stack);
            set(ctx, 31u, 0x1234567800100400ull);
            ctx.pc = kAddr_Game_C06100;
            ::ga2::abi::callin<&Game_C06100, 0u>(ram, &ctx, &scope.runtime);
            GA2T_CHECK(get32(items + 8u) == 0u && get32(vector + 8u) == 4u);
            GA2T_CHECK(reg(ctx, 29u) == stack && ctx.pc == ret);

            // Full live buffer: eight existing words occupy an allocated heap
            // block, followed by a valid free size-tree node for growth. This
            // exercises C06103 allocation, copy, and release of the old block.
            seedLiveHeap();
            put32(base + 0x14u, items);
            put32(vector + 4u, base + 0x210u);
            put32(vector + 8u, base + 0x230u);
            put32(vector + 0xcu, base + 0x230u);
            put32(items + 16u, 0xabcdef01u);
            ctx = R5900Context{};
            set(ctx, 4u, base);
            set(ctx, 5u, 4u);
            set(ctx, 29u, stack);
            set(ctx, 31u, 0xabcdef0000100400ull);
            ctx.pc = kAddr_Game_C06100;
            ::ga2::abi::callin<&Game_C06100, 0u>(ram, &ctx, &scope.runtime);
            const uint32_t grown = get32(vector + 4u);
            GA2T_CHECK(grown != base + 0x210u && get32(vector + 8u) == grown + 0x24u);
            GA2T_CHECK(get32(vector + 0xcu) == grown + 0x40u);
            for (uint32_t word = 0u; word < 8u; ++word)
                GA2T_CHECK(get32(grown + 4u * word) == 0xabc00000u + word);
            GA2T_CHECK(get32(grown + 0x20u) == 4u && get32(items + 16u) == 0u);
            GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == 0xabcdef0000100400ull);
            GA2T_CHECK(ctx.pc == ret && ctx.branch_pc == kAddr_Game_C06100 + 0x6cu);
        }

        void testC06100()
        {
            RuntimeScope scope;
            GA2T_CHECK(scope.ready && scope.ctx != nullptr);
            if (!scope.ready || !scope.ctx)
                return;
            uint8_t *ram = scope.runtime.memory().getRDRAM();
            auto &ctx = *scope.ctx;

            // Ordinary append: the index slot is cleared, then the word is
            // written at end and the end pointer advances by one element.
            constexpr uint32_t vector = base + 0x20u;
            constexpr uint32_t items = base + 0x400u;
            put32(base + 0x14u, items);
            put32(vector + 4u, base + 0x100u);
            put32(vector + 8u, base + 0x108u);
            put32(vector + 0xcu, base + 0x180u);
            put32(base + 0x40u, 0xfeedu);
            put32(items + 12u, 0xdeadbeefu);
            ctx = R5900Context{};
            set(ctx, 4u, base);
            set(ctx, 5u, 3u);
            set(ctx, 29u, stack);
            set(ctx, 31u, 0x1234567800100400ull);
            ctx.pc = kAddr_Game_C06100;
            ::ga2::abi::callin<&Game_C06100, 0u>(ram, &ctx, &scope.runtime);
            GA2T_CHECK(get32(items + 12u) == 0u);
            GA2T_CHECK(get32(base + 0x108u) == 3u);
            GA2T_CHECK(reg(ctx, 2u) == 3u);
            GA2T_CHECK(get32(vector + 8u) == base + 0x10cu);
            GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == 0x1234567800100400ull);
            GA2T_CHECK(ctx.pc == ret && ctx.branch_pc == kAddr_Game_C06100 + 0x6cu);

            // Full empty buffer: equal zero end/capacity enters C06103. A
            // valid synthetic free block lets its nested allocation grow the
            // vector; no stale buffer is freed because begin is null.
            seedM3Heap();
            put32(base + 0x14u, items);
            put32(vector + 4u, 0u);
            put32(vector + 8u, 0u);
            put32(vector + 0xcu, 0u);
            put32(items + 16u, 0xabcdef01u);
            ctx = R5900Context{};
            set(ctx, 4u, base);
            set(ctx, 5u, 4u);
            set(ctx, 29u, stack);
            set(ctx, 31u, 0xabcdef0000100400ull);
            ctx.pc = kAddr_Game_C06100;
            ::ga2::abi::callin<&Game_C06100, 0u>(ram, &ctx, &scope.runtime);
            const uint32_t grown = get32(vector + 4u);
            GA2T_CHECK(grown != 0u && get32(vector + 8u) == grown + 4u);
            GA2T_CHECK(get32(vector + 0xcu) == grown + 4u);
            GA2T_CHECK(get32(grown) == 4u && get32(items + 16u) == 0u);
            GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == 0xabcdef0000100400ull);
            GA2T_CHECK(ctx.pc == ret && ctx.branch_pc == kAddr_Game_C06100 + 0x6cu);
        }
    }

    int runWCallM3()
    {
        testC04835();
        testC05083();
        testC05890();
        testC06100();
        testLiveGrowth();
        return 0;
    }
    GA2T_REGISTER(runWCallM3);
}
GA2_END_DISC_NS
