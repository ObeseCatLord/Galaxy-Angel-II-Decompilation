// Art-free synthetic tests for C05616 (atexit) of wave t78: every branch that does not reach Libc_Malloc (the allocation of a
// new block when the current one holds 0x20 entries needs the whole newlib heap state and is not covered here).
#include "ga2gen.h"

#include "ga2/data_addr.h"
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
        constexpr uint32_t kStackAx = 0x00980000u;
        constexpr uint32_t kRaAx = 0x00123450u;
        uint64_t regAx(const R5900Context &ctx, unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg])); }
        void wAx(uint32_t address, uint32_t value) { std::memcpy(mem(address), &value, 4); }
        uint32_t rAx(uint32_t address)
        {
            uint32_t value;
            std::memcpy(&value, mem(address), 4);
            return value;
        }
    }

    int runWT78Atexit()
    {
        const int before = counters().failures;
        constexpr uint32_t entry = kAddr_Libc_atexit;
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_ReentVar == 0x2d0000u + 0x20a0u);
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_ReentVar == 0x2f0000u - 0x1960u);
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_ReentVar == 0x2d0000u + 0x3ba0u);
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_ReentVar == 0x300000u - 0x3860u);
#else
        static_assert(kData_ReentVar == 0x2f0000u - 0x8a0u);
#endif
        constexpr uint32_t reent = 0x00650000u, node = 0x00651000u;
        // initial +0x148 word (0: the static block at +0x14c), the block's count, the function: the block, the slot, the new count
        struct Case { uint32_t head; uint32_t count; uint32_t function; };
        const Case cases[] = {
            {0u, 0u, 0x00201234u},          // no block yet: the static block is installed (its count was zero)
            {0u, 7u, 0x80000000u},          // no block yet, the static block already holds entries (a stale word is kept)
            {node, 0u, 0xdeadbeefu},        // first slot of an existing block
            {node, 5u, 0x00100000u},        // middle slot
            {node, 0x1fu, 0x00ffffffu},     // last slot: the count becomes 0x20
            {node, 0xffffffffu, 0x12345678u}, // negative count (signed compare): index -1 puts the function in the count word
            {node, 0xfffffff0u, 0x0badf00du},
        };
        for (int guest = 0; guest < 2; ++guest)
        {
            for (const Case &k : cases)
            {
                installArena();
                R5900Context &ctx = installContext();
                wAx(kData_ReentVar, reent);
                const uint32_t block = k.head == 0u ? reent + 0x14cu : node;
                wAx(reent + 0x148u, k.head);
                wAx(block + 4u, k.count);
                ctx.pc = guest ? entry : 0x00100000u;
                ctx.r[29] = _mm_set_epi64x(0x1234000000000000ll, kStackAx);
                ctx.r[31] = _mm_set_epi64x(0x9876000000000000ll, kRaAx);
                ctx.r[16] = _mm_set_epi64x(0x1111000000000000ll, 0x1122334455667788ll);
                ctx.r[17] = _mm_set_epi64x(0x2222000000000000ll, 0x0102030405060708ll);
                const int32_t result = Libc_atexit(k.function);
                GA2T_CHECK(result == 0);
                GA2T_CHECK(rAx(reent + 0x148u) == block);
                const uint32_t slot = block + 8u + (k.count << 2);
                if (k.count == 0xffffffffu)
                {
                    // the count word received count + 1 = 0 and then the function (slot address = block + 4)
                    GA2T_CHECK(slot == block + 4u && rAx(block + 4u) == k.function);
                }
                else
                {
                    GA2T_CHECK(rAx(block + 4u) == k.count + 1u);
                    GA2T_CHECK(rAx(slot) == k.function);
                }
                if (guest)
                {
                    GA2T_CHECK(regAx(ctx, 2) == 0u);
                    GA2T_CHECK(ctx.pc == kRaAx && ctx.branch_pc == entry + 0x98u && !ctx.in_delay_slot);
                    GA2T_CHECK(regAx(ctx, 29) == kStackAx && regAx(ctx, 31) == kRaAx);
                    GA2T_CHECK(regAx(ctx, 16) == 0x1122334455667788ull && regAx(ctx, 17) == 0x0102030405060708ull);
                }
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT78Atexit);
} // namespace tests
GA2_END_DISC_NS
