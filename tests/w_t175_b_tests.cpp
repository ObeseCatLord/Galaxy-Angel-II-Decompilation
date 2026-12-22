// t175, part B: the group list insert and remove (C00079, C00080), the hash table insert (C04472 / C07241) and the buffer usage
// lines (C03240).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t39.h"
#include "ga2/data_addr_wave_t175.h"
#include "w_t112_support.h"

#include <cmath>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t112test;

    namespace
    {
        // ------------------------------------------------------------------------------------------ C00079 / C00080
        constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u,
                           kObjects = 0x00703000u;
        constexpr uint32_t kList = kPool + 0x30u + 3u * 12u; // group 3

        uint32_t node(unsigned i) { return kObjects + 0x100u * i + 0x1cu; }
        uint32_t object(unsigned i) { return kObjects + 0x100u * i; }

        // a pool whose free list holds the indices 0..3 (3 is taken first), no trees
        void seedPool()
        {
            std::memset(mem(kPool), 0, 0x4000u);
            put32(kPool + 4u, kSlots);
            put32(kPool + 8u, kSlots + 0x10u);
            put32(kPool + 0x14u, kTags);
            put32(kPool + 0x18u, kTags + 0x10u);
            put32(kPool + 0x20u, kFree);
            put32(kPool + 0x24u, kFree);
            put32(kPool + 0x28u, kFree + 0x10u);
            put32(kPool + 0x2cu, kFree + 0x20u);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
        }

        std::vector<uint32_t> walk()
        {
            std::vector<uint32_t> forward;
            uint32_t last = 0u;
            for (uint32_t n = get32(kList); n != 0u && forward.size() < 8u; n = get32(n))
            {
                GA2T_CHECK(get32(n + 4u) == last);
                forward.push_back(n);
                last = n;
            }
            GA2T_CHECK(get32(kList + 4u) == last && get32(kList + 8u) == forward.size());
            return forward;
        }

        void testGroupLists()
        {
            Fixture f(0);
            GA2T_CHECK(f.ready());
            seedPool();
            uint32_t handles[4];
            const auto link = [&](unsigned i, uint64_t atFront) {
                put32(node(i), 0x99u);
                put32(node(i) + 4u, 0x99u);
                return Common_LinkObjectIntoGroup_C00079(gptr<void>(kPool), gptr<void>(object(i)), 3u, atFront);
            };
            handles[0] = link(0, 0u); // append to the empty list
            GA2T_CHECK(walk() == (std::vector<uint32_t>{node(0)}));
            handles[1] = link(1, 0u); // append
            handles[2] = link(2, 0x100000000ull); // the whole register: front
            GA2T_CHECK(walk() == (std::vector<uint32_t>{node(2), node(0), node(1)}));
            for (unsigned i = 0; i < 3u; ++i)
            {
                GA2T_CHECK((handles[i] & 0xffffu) == 3u - i && get32(object(i) + 0x34u) == 3u);
                GA2T_CHECK(get32(kSlots + 4u * (3u - i)) == object(i));
                GA2T_CHECK(HandleTable_Get(gptr<void>(kPool), handles[i]).addr == kSlots + 4u * (3u - i));
            }
            // remove the middle, the head, then the tail
            const auto unlink = [&](unsigned i) {
                return Common_UnlinkObjectByHandle_C00080(gptr<void>(kPool), handles[i]);
            };
            GA2T_CHECK(unlink(0) == 1u);
            GA2T_CHECK(walk() == (std::vector<uint32_t>{node(2), node(1)}));
            GA2T_CHECK(get32(node(0)) == 0u && get32(node(0) + 4u) == 0u && get32(kTags + 12u) == 0u);
            GA2T_CHECK(unlink(0) == 0u); // the handle is stale now
            GA2T_CHECK(unlink(2) == 1u);
            GA2T_CHECK(walk() == (std::vector<uint32_t>{node(1)}));
            GA2T_CHECK(unlink(1) == 1u && walk().empty());
            GA2T_CHECK(Common_UnlinkObjectByHandle_C00080(gptr<void>(kPool), 0u) == 0u);
            // front insert into an empty list
            handles[3] = link(3, 1u);
            GA2T_CHECK(walk() == (std::vector<uint32_t>{node(3)}));
            // no slot: the reuse path with index 0 and no slot array gives 0
            seedPool();
            put32(kPool + 4u, 0u);
            put32(kPool + 0x28u, kFree + 4u);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            put32(node(0), 0x99u);
            GA2T_CHECK(Common_LinkObjectIntoGroup_C00079(gptr<void>(kPool), gptr<void>(object(0)), 3u, 1u) == 0x0badc0deu);
            GA2T_CHECK(get32(node(0)) == 0x99u && get32(kList) == 0u);
        }

        // the second list: flag word object +0x3c, node object +0x28, list at self +0x1430
        void testSecondList()
        {
            Fixture f(0);
            GA2T_CHECK(f.ready());
            const auto second = [](unsigned i) { return object(i) + 0x28u; };
            const auto run = [&](unsigned remove, unsigned members, uint32_t flags, uint32_t tail) {
                seedPool();
                uint32_t handle = 0u;
                for (unsigned i = 0; i < 4u; ++i)
                {
                    const uint32_t h =
                        Common_LinkObjectIntoGroup_C00079(gptr<void>(kPool), gptr<void>(object(i)), 3u, 0u);
                    if (i == remove)
                        handle = h;
                }
                put32(object(remove) + 0x3cu, flags);
                for (unsigned i = 0; i < members; ++i)
                    put32(second(i), i + 1u < members ? second(i + 1u) : 0u);
                put32(kPool + 0x1430u, members != 0u ? second(0) : 0u);
                put32(kPool + 0x1434u, tail);
                put32(kPool + 0x1438u, members);
                GA2T_CHECK(Common_UnlinkObjectByHandle_C00080(gptr<void>(kPool), handle) == 1u);
            };
            run(0, 3, 4u, second(2)); // the head
            GA2T_CHECK(get32(kPool + 0x1430u) == second(1) && get32(kPool + 0x1434u) == second(2));
            GA2T_CHECK(get32(kPool + 0x1438u) == 2u && get32(second(0)) == 0u);
            run(0, 1, 2u, second(0)); // the only member
            GA2T_CHECK(get32(kPool + 0x1430u) == 0u && get32(kPool + 0x1434u) == 0u && get32(kPool + 0x1438u) == 0u);
            run(1, 3, 4u, second(2)); // the middle
            GA2T_CHECK(get32(second(0)) == second(2) && get32(second(1)) == 0u && get32(kPool + 0x1434u) == second(2));
            GA2T_CHECK(get32(kPool + 0x1438u) == 2u && get32(kPool + 0x1430u) == second(0));
            run(2, 3, 2u, second(2)); // the tail moves back
            GA2T_CHECK(get32(second(1)) == 0u && get32(kPool + 0x1434u) == second(1) && get32(kPool + 0x1438u) == 2u);
            run(3, 3, 4u, second(2)); // not a member
            GA2T_CHECK(get32(kPool + 0x1438u) == 3u && get32(second(0)) == second(1) && get32(second(1)) == second(2));
            run(0, 0, 4u, 0x1234u); // empty
            GA2T_CHECK(get32(kPool + 0x1434u) == 0x1234u && get32(kPool + 0x1438u) == 0u);
            run(0, 3, 1u, second(2)); // flag bits clear: untouched
            GA2T_CHECK(get32(kPool + 0x1430u) == second(0) && get32(kPool + 0x1438u) == 3u);
        }

        // ------------------------------------------------------------------------------------------ the hash table insert
        constexpr uint32_t kHashTable = 0x00720000u, kTraits = 0x00720100u, kBuckets = 0x00720200u, kHeap = 0x00740000u,
                           kBlock = 0x00750000u;

        gptr<void> insert(uint64_t key, uint32_t value)
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            return Common_HashTableInsert_C04472(gptr<void>(kHashTable), key, value);
#else
            return Common_HashTableInsert_C07241(gptr<void>(kHashTable), key, value);
#endif
        }

        void testHashInsert()
        {
            constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            const uint32_t primes = kData_Obj_C04466_primes;
#else
            const uint32_t primes = kData_Obj_C07237_primes;
#endif
            for (const uint32_t elements : {0u, 17u, 17u * 6u - 1u, 17u * 6u, 0xfffffff0u})
            {
                Fixture f(1);
                GA2T_CHECK(f.ready());
                ::t36test::seedHeap(heaps[GA2_DISC], kBlock, 0x1000u);
                for (uint32_t i = 0; i < 64u; ++i)
                    put32(primes + 4u * i, 31u + 2u * i);
                put32(kHashTable, kTraits);
                put32(kTraits + 4u, stubAddress(0));
                put32(kHashTable + 4u, 17u);
                put32(kHashTable + 8u, elements);
                put32(kHashTable + 0xcu, kBuckets);
                for (uint32_t i = 0; i < 64u; ++i)
                    put32(kBuckets + 4u * i, 0x1000u + i);
                if (elements == 17u * 6u) // the rehash walks the chains: empty ones
                    std::memset(mem(kBuckets), 0, 0x100u);
                g_stubs[0].results = {0x80000123u};
                const uint32_t got = insert(0x1234567800abcdefull, 0x77u).addr;
                GA2T_CHECK(g_stubs[0].seen.size() == 1u && g_stubs[0].seen[0].a0 == 0x1234567800abcdefull);
                GA2T_CHECK(got != 0u && get32(got) == 0x80000123u && get32(got + 4u) == 0x00abcdefu && get32(got + 8u) == 0x77u);
                GA2T_CHECK(get32(kHashTable + 8u) == elements + 1u);
                // the load test is signed: 6 per bucket grows, fewer (or a negative count) does not
                const bool grows = static_cast<int32_t>(elements) / 17 >= 6;
                const uint32_t size = get32(kHashTable + 4u);
                const uint32_t buckets = get32(kHashTable + 0xcu);
                GA2T_CHECK(grows ? (size > 17u && buckets != kBuckets) : (size == 17u && buckets == kBuckets));
                const uint32_t slot = buckets + 4u * (0x80000123u % size);
                GA2T_CHECK(get32(slot) == got);
                GA2T_CHECK(get32(got + 0xcu) == (grows ? 0u : 0x1000u + 0x80000123u % 17u));
            }
        }

        // ------------------------------------------------------------------------------------------ C03240
        void testBufferUsage()
        {
            constexpr uint32_t self = 0x00760000u, a = 0x00761000u, b = 0x00762000u;
            struct Case
            {
                uint32_t used, total;
                float usedFloat, totalFloat;
                bool print;
            };
            const Case cases[]{{300u, 1200u, 300.0f, 1200.0f, true},
                               {0x80000003u, 0xfffffffbu, 2147483648.0f, 4294967296.0f, true},
                               {7u, 9u, 7.0f, 9.0f, false}};
            for (const Case &c : cases)
            {
                Fixture f(0);
                GA2T_CHECK(f.ready());
                put32(self, a);
                put32(self + 4u, b);
                put32(a + 0x80u, 11u);
                put32(a + 0x34u, 1u);
                put32(a + 0x24u, 2u);
                put32(b + 0x80u, 0x80000022u);
                put32(b + 0x34u, c.used);
                put32(b + 0x24u, c.total);
                put32(kData_Ptr_BufferNames_t175, 0x00111110u);
                put32(kData_Ptr_BufferNames_t175 + 4u, 0x80222220u);
                put32(kData_Word_DebugA_t175, 5u);
                put32(kData_Word_DebugB_t175, c.print ? 5u : 6u);
                put32(kData_Obj_DebugText_t175 + 0x14u, 0u); // disabled: the callee only spills its arguments
                const uint32_t callee = kStack - 0x80u - 0x480u;
                std::memset(mem(callee), 0x6b, 0x480u);
                Game_AppendBufferUsage_C03240(gptr<void>(self));
                if (!c.print)
                {
                    GA2T_CHECK(get32(callee + 0x450u) == 0x6b6b6b6bu);
                    continue;
                }
                const float percent = c.usedFloat / c.totalFloat * 100.0f;
                const uint64_t wide = Libgcc_extendsfdf2(percent);
                GA2T_CHECK(ld64(callee + 0x450u) == 0xffffffff80222220ull); // the second name
                GA2T_CHECK(ld64(callee + 0x458u) == 0xffffffff80000022ull);
                GA2T_CHECK(ld64(callee + 0x460u) == ::t36test::sx(c.used));
                GA2T_CHECK(ld64(callee + 0x468u) == ::t36test::sx(c.total));
                GA2T_CHECK(ld64(callee + 0x470u) == wide);
                GA2T_CHECK(get32(callee + 0x430u) == floatBitsOf(percent) && get32(callee + 0x434u) == 0u);
                GA2T_CHECK(get32(kStack - 0x80u + 0x10u) == c.used && get32(kStack - 0x80u + 0x14u) == c.total);
            }
        }
    }

    int runW175B()
    {
        const int before = counters().failures;
        testGroupLists();
        testSecondList();
        testHashInsert();
        testBufferUsage();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW175B);
}
GA2_END_DISC_NS
