// t165: art-free tests of the prime-table rehash (C07244 on Zettai / Mugen 2, C04460 on Mugen 1 / Eigou). The prime list is
// synthetic (64 bit words with junk above), the heap is the seeded pool of the t57 environment; the expected chains are
// built here from the listing's rule (walk bucket by bucket, push each node on the head of bucket key % count).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t39.h"
#include "test_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace t165c
    {
        using namespace t57env;
        using ::ga2::gptr;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr auto kRehash = &Common_RehashPrimeTable_C07244;
        constexpr uint32_t kRehashEntry = kAddr_Common_RehashPrimeTable_C07244;
        constexpr uint32_t kBreak = 0x8cu;
        const uint32_t kPrimes = kData_Obj_C07237_primes;
        void guestCall(R5900Context &ctx, PS2Runtime &rt)
        {
            ::ga2::abi::callin<&Common_RehashPrimeTable_C07244, 0u>(::ga2::g_arena, &ctx, &rt);
        }
#else
        constexpr auto kRehash = &Common_RehashPrimeTable_C04460;
        constexpr uint32_t kRehashEntry = kAddr_Common_RehashPrimeTable_C04460;
        constexpr uint32_t kBreak = 0xa4u;
        const uint32_t kPrimes = kData_Obj_C04466_primes;
        void guestCall(R5900Context &ctx, PS2Runtime &rt)
        {
            ::ga2::abi::callin<&Common_RehashPrimeTable_C04460, 0u>(::ga2::g_arena, &ctx, &rt);
        }
#endif
        constexpr uint32_t kTable = 0x00c70000u, kOld = 0x00c71000u, kNodes = 0x00c72000u;

        void seedPrimes(uint32_t first)
        {
            uint32_t value = first;
            for (uint32_t i = 0; i < 0x1du; ++i, value = value * 2u + 1u)
            {
                put32(kPrimes + i * 8u, value);
                put32(kPrimes + i * 8u + 4u, 0xdeadbeefu);
            }
        }
    }

    int runW165Rehash()
    {
        using namespace t165c;
        const int before = ::ga2test::counters().failures;
        struct Case
        {
            int32_t buckets;
            uint32_t nodes;
            int32_t expected; // the new count: the entry of the first limit (8 << i) above buckets + 1
        };
        // the synthetic list is 11, 23, 47, 95 ... for the limits 8, 16, 32, 64
        const Case cases[]{{0, 0u, 11}, {-5, 0u, 11}, {3, 7u, 11}, {6, 9u, 11}, {7, 12u, 23}, {14, 30u, 23}, {15, 30u, 47},
                           {33, 50u, 95}};
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                Env57 env;
                seedPrimes(11u);
                std::memset(mem(kOld), 0, 0x400u);
                put32(kTable, 0x11111111u);
                put32(kTable + 4u, static_cast<uint32_t>(c.buckets));
                put32(kTable + 8u, c.nodes);
                put32(kTable + 0xcu, kOld);
                std::vector<std::vector<uint32_t>> old(c.buckets > 0 ? c.buckets : 0);
                for (uint32_t i = 0; i < c.nodes; ++i)
                {
                    const uint32_t node = kNodes + i * 0x10u;
                    const uint32_t key = i * 0x9e3779b9u + (i % 3u); // many above 0x80000000
                    const uint32_t bucket = key % static_cast<uint32_t>(c.buckets);
                    put32(node, key);
                    put32(node + 0xcu, get32(kOld + bucket * 4u));
                    put32(kOld + bucket * 4u, node);
                    old[bucket].insert(old[bucket].begin(), node);
                }
                std::vector<std::vector<uint32_t>> expected(c.expected);
                for (const auto &chain : old)
                    for (const uint32_t node : chain)
                        expected[get32(node) % static_cast<uint32_t>(c.expected)].insert(
                            expected[get32(node) % static_cast<uint32_t>(c.expected)].begin(), node);
                auto &ctx = env.ctx;
                const uint32_t frees = get32(kData_Word_AsnFreeCount_t157);
                const uint32_t frame = kStack57 - 0x30u;
                set(ctx, 16u, 0x1111222233334444ull);
                set(ctx, 19u, 0x5555666677778888ull);
                if (guest)
                {
                    set(ctx, 4u, kTable);
                    ctx.pc = kRehashEntry;
                    guestCall(ctx, env.scope.runtime);
                    GA2T_CHECK(ctx.pc == 0x12345678u);
                }
                else
                    kRehash(gptr<void>(kTable));
                GA2T_CHECK(get(ctx, 29u) == kStack57);
                GA2T_CHECK(::ga2::load<uint64_t>(frame) == 0x1111222233334444ull);
                GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x18u) == 0x5555666677778888ull);
                GA2T_CHECK(get32(kTable) == 0x11111111u && get32(kTable + 8u) == c.nodes);
                GA2T_CHECK(get32(kTable + 4u) == static_cast<uint32_t>(c.expected));
                GA2T_CHECK(get32(kData_Word_AsnFreeCount_t157) == frees + 1u);
                const uint32_t array = get32(kTable + 0xcu);
                GA2T_CHECK(array != kOld && array >= kBlock57 && array < kBlock57 + kBlockSize57);
                for (int32_t b = 0; b < c.expected; ++b)
                {
                    std::vector<uint32_t> chain;
                    for (uint32_t node = get32(array + b * 4u); node != 0u && chain.size() <= c.nodes; node = get32(node + 0xcu))
                        chain.push_back(node);
                    GA2T_CHECK(chain == expected[b]);
                }
            }
        // a zero list entry: the divide trap, then the code goes on with the dividend as the remainder
        {
            Env57 env;
            seedPrimes(11u);
            put32(kPrimes, 0u);
            std::memset(mem(kOld), 0, 0x400u);
            put32(kTable + 4u, 1u);
            put32(kTable + 0xcu, kOld);
            put32(kOld, kNodes);
            put32(kNodes, 3u);
            put32(kNodes + 0xcu, 0u);
            env.ctx.cop0_cause = 0u;
            env.ctx.cop0_epc = 0u;
            env.ctx.pc = 0x00104000u;
            kRehash(gptr<void>(kTable));
            GA2T_CHECK(env.ctx.cop0_epc == kRehashEntry + kBreak - 4u); // the break sits in a delay slot: EPC is the branch
            GA2T_CHECK(((env.ctx.cop0_cause >> 2) & 0x1fu) == 9u);
            GA2T_CHECK(env.ctx.pc == 0x00104000u);
            GA2T_CHECK(get32(kTable + 4u) == 0u);
            const uint32_t array = get32(kTable + 0xcu);
            GA2T_CHECK(get32(array + 12u) == kNodes);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW165Rehash);
}
GA2_END_DISC_NS
