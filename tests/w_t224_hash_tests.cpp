// t224: the hash table put (C07231 / C04459), clone (C04461) and remove (C04462). The hash and compare functions are
// stubs (traits +4 and +0 hold them), the nodes come from the real default heap. Expectations follow the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t39.h"
#include "w_t115_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace hash224
    {
        using namespace ::t115test;

        constexpr uint32_t kTable = 0x00720000u, kTraits = 0x00720100u, kBuckets = 0x00720200u, kKey = 0x00720800u,
                           kValue = 0x00720810u, kBlock = 0x00750000u;
        constexpr uint32_t kHash = 0x80000123u; // bucket 0x80000123 % 17
        constexpr uint64_t kHash64 = 0xffffffff80000123ull;

        uint32_t bucketOf(uint32_t hash, uint32_t count) { return kBuckets + 4u * (hash % count); }

        void seed(uint32_t count, uint32_t elements, uint32_t heapSize = 0x1000u)
        {
            ::t36test::seedHeap(kData_Heap_Default_t157, kBlock, heapSize);
            std::memset(mem(kBuckets), 0, 0x400u);
            put32(kTraits, stubAddress(1));      // compare
            put32(kTraits + 4u, stubAddress(0)); // hash
            put32(kTable, kTraits);
            put32(kTable + 4u, count);
            put32(kTable + 8u, elements);
            put32(kTable + 0xcu, kBuckets);
        }
        uint32_t node(uint32_t hash, uint32_t key, uint32_t value, uint32_t next)
        {
            const uint32_t at = C04484(0x10u).addr;
            GA2T_CHECK(at != 0u);
            put32(at, hash);
            put32(at + 4u, key);
            put32(at + 8u, value);
            put32(at + 0xcu, next);
            return at;
        }

        void fresh(Env &env)
        {
            env.prepare();
            ::ga2::g_env.ctx = &env.ctx;
            stubs().reset();
        }

#if !GA2_FAMILY_IS(A)
        constexpr auto kPut = &Common_HashTablePut_C04459;
        constexpr uint32_t kPutEntry = kAddr_Common_HashTablePut_C04459;
#else
        constexpr auto kPut = &Common_HashTablePut_C07231;
        constexpr uint32_t kPutEntry = kAddr_Common_HashTablePut_C07231;
#endif

        // Three nodes in one bucket: chain head -> a -> b -> c.
        struct Chain
        {
            uint32_t a, b, c;
        };
        Chain chain(uint32_t hash)
        {
            Chain n;
            n.c = node(hash, 0x80000003u, 0x333u, 0u);
            n.b = node(hash, 2u, 0x222u, n.c);
            n.a = node(hash, 1u, 0x111u, n.b);
            put32(bucketOf(hash, 17u), n.a);
            return n;
        }

        void putCases(bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            const auto put = [&](uint64_t key, uint32_t value) {
                return static_cast<int32_t>(invoke<kPut>(env, guest, kPutEntry, gptr<void>(kTable), key, value));
            };
            // found by the key word (no compare), in each place of the chain
            for (unsigned which = 0; which < 3u; ++which)
            {
                fresh(env);
                seed(17u, 3u);
                const Chain n = chain(kHash);
                const uint32_t at[]{n.a, n.b, n.c};
                const uint64_t keys[]{1u, 2u, 0xffffffff80000003ull};
                stubs().results[0] = {kHash64};
                for (unsigned i = 0; i < 3u; ++i)
                    stubs().results[1].push_back(1u);
                GA2T_CHECK(put(keys[which], 0x999u) == 1);
                GA2T_CHECK(stubs().seen.size() == 1u + which);
                GA2T_CHECK(stubs().seen[0].stub == 0u && stubs().seen[0].a0 == keys[which]);
                for (unsigned i = 1; i < stubs().seen.size(); ++i)
                {
                    const uint32_t stored[]{1u, 2u};
                    GA2T_CHECK(stubs().seen[i].stub == 1u && stubs().seen[i].a0 == keys[which] &&
                               stubs().seen[i].a1 == stored[i - 1u]);
                }
                GA2T_CHECK(get32(at[which] + 8u) == 0x999u && get32(kTable + 8u) == 3u);
            }
            // found by compare() == 0: the key's upper half makes it differ from the sign-extended word
            fresh(env);
            seed(17u, 3u);
            {
                const Chain n = chain(kHash);
                stubs().results[0] = {kHash64};
                stubs().results[1] = {0u};
                GA2T_CHECK(put(0x100000001ull, 0x999u) == 1);
                GA2T_CHECK(stubs().seen.size() == 2u && stubs().seen[1].a0 == 0x100000001ull && stubs().seen[1].a1 == 1u);
                GA2T_CHECK(get32(n.a + 8u) == 0x999u);
            }
            // not in the chain: added at the head; a hash that only agrees in its low half matches nothing
            for (const bool lowOnly : {false, true})
            {
                fresh(env);
                seed(17u, 3u);
                const Chain n = chain(kHash);
                stubs().results[0] = {lowOnly ? uint64_t{kHash} : kHash64};
                stubs().results[1] = {1u, 1u, 1u};
                GA2T_CHECK(put(0x1234567800000009ull, 0x77u) == 0);
                GA2T_CHECK(stubs().seen.size() == (lowOnly ? 1u : 4u));
                const uint32_t added = get32(bucketOf(kHash, 17u));
                GA2T_CHECK(added != n.a && get32(added) == kHash && get32(added + 4u) == 9u && get32(added + 8u) == 0x77u);
                GA2T_CHECK(get32(added + 0xcu) == n.a && get32(kTable + 8u) == 4u && get32(kTable + 4u) == 17u);
            }
            // an empty bucket, below and at 6 elements per bucket, and a negative count of elements
#if GA2_FAMILY_IS(A)
            const uint32_t primes = kData_Obj_C07237_primes;
#else
            const uint32_t primes = kData_Obj_C04466_primes;
#endif
            for (const uint32_t elements : {0u, 17u * 6u - 1u, 17u * 6u, 0xfffffff0u})
            {
                fresh(env);
                seed(17u, elements);
                for (uint32_t i = 0; i < 64u; ++i)
                    put32(primes + 4u * i, 31u + 2u * i);
                stubs().results[0] = {kHash64};
                GA2T_CHECK(put(5u, 0x55u) == 0);
                GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a0 == 5u);
                const bool grows = static_cast<int32_t>(elements) / 17 >= 6;
                const uint32_t size = get32(kTable + 4u), buckets = get32(kTable + 0xcu);
                GA2T_CHECK(grows ? (size > 17u && buckets != kBuckets) : (size == 17u && buckets == kBuckets));
                const uint32_t added = get32(buckets + 4u * (kHash % size));
                GA2T_CHECK(added != 0u && get32(added) == kHash && get32(added + 4u) == 5u && get32(added + 8u) == 0x55u);
                GA2T_CHECK(get32(added + 0xcu) == 0u && get32(kTable + 8u) == elements + 1u);
            }
        }

#if !GA2_FAMILY_IS(A)
        std::vector<uint32_t> keysOf(uint32_t head)
        {
            std::vector<uint32_t> keys;
            for (uint32_t n = head; n != 0u && keys.size() < 16u; n = get32(n + 0xcu))
                keys.push_back(get32(n + 4u));
            return keys;
        }

        void cloneCases(bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            const auto clone = [&] {
                return static_cast<uint32_t>(invoke<&Common_HashTableClone_C04461>(
                    env, guest, kAddr_Common_HashTableClone_C04461, gptr<void>(kTable)));
            };
            fresh(env);
            seed(5u, 4u);
            const uint32_t c = node(10u, 3u, 0x333u, 0u);
            const uint32_t b = node(10u, 2u, 0x222u, c);
            const uint32_t a = node(10u, 1u, 0x111u, b);
            const uint32_t d = node(14u, 4u, 0x444u, 0u);
            put32(kBuckets, a);
            put32(kBuckets + 16u, d);
            const uint32_t got = clone();
            GA2T_CHECK(got != 0u && got != kTable && get32(got) == kTraits && get32(got + 4u) == 5u && get32(got + 8u) == 4u);
            const uint32_t array = get32(got + 0xcu);
            GA2T_CHECK(array != 0u && array != kBuckets);
            GA2T_CHECK(keysOf(get32(array)) == (std::vector<uint32_t>{3u, 2u, 1u})); // reversed
            GA2T_CHECK(keysOf(get32(array + 16u)) == (std::vector<uint32_t>{4u}));
            for (const uint32_t i : {1u, 2u, 3u})
                GA2T_CHECK(get32(array + 4u * i) == 0u);
            const uint32_t first = get32(array);
            GA2T_CHECK(first != c && get32(first) == 10u && get32(first + 8u) == 0x333u);
            GA2T_CHECK(keysOf(a) == (std::vector<uint32_t>{1u, 2u, 3u}));

            // the bucket array does not fit: the table is released
            fresh(env);
            seed(0x100u, 0u, 0x100u);
            uint32_t freed = get32(kData_Word_AsnFreeCount_t157);
            GA2T_CHECK(clone() == 0u);
            GA2T_CHECK(get32(kData_Word_AsnFreeCount_t157) == freed + 1u);
            // a node does not fit: the array and the table are released
            fresh(env);
            seed(4u, 16u, 0x140u);
            uint32_t head = 0u;
            static uint32_t source[16];
            for (unsigned i = 0; i < 16u; ++i) // the source nodes live outside the heap
            {
                source[i] = 0x00760000u + 0x10u * i;
                put32(source[i], 0u);
                put32(source[i] + 4u, i);
                put32(source[i] + 8u, i);
                put32(source[i] + 0xcu, head);
                head = source[i];
            }
            put32(kBuckets, head);
            freed = get32(kData_Word_AsnFreeCount_t157);
            GA2T_CHECK(clone() == 0u);
            GA2T_CHECK(get32(kData_Word_AsnFreeCount_t157) == freed + 2u);
        }

        void removeCases(bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            const auto remove = [&](uint32_t valueAt) {
                return static_cast<int32_t>(invoke<&Common_HashTableRemove_C04462>(
                    env, guest, kAddr_Common_HashTableRemove_C04462, gptr<void>(kTable), gptr<uint32_t>(kKey),
                    gptr<uint32_t>(valueAt)));
            };
            Chain n{};
            const auto start = [&](uint32_t key, std::vector<uint64_t> compares) {
                fresh(env);
                seed(17u, 3u);
                n = chain(kHash);
                put32(kKey, key);
                put32(kValue, 0xabababu);
                stubs().results[0] = {kHash64};
                stubs().results[1] = std::move(compares);
            };
            uint32_t freed = 0u;
            // the head by its word
            start(1u, {});
            freed = get32(kData_Word_AsnFreeCount_t157);
            GA2T_CHECK(remove(kValue) == 1);
            GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a0 == 1u);
            GA2T_CHECK(get32(bucketOf(kHash, 17u)) == n.b && get32(kTable + 8u) == 2u);
            GA2T_CHECK(get32(kValue) == 0x111u && get32(kKey) == 1u);
            GA2T_CHECK(get32(kData_Word_AsnFreeCount_t157) == freed + 1u);
            // the head by compare(searched, stored); the stored key comes back
            start(0x80000009u, {0u});
            GA2T_CHECK(remove(kValue) == 1);
            GA2T_CHECK(stubs().seen.size() == 2u && stubs().seen[0].a0 == 0xffffffff80000009ull);
            GA2T_CHECK(stubs().seen[1].a0 == 0xffffffff80000009ull && stubs().seen[1].a1 == 1u);
            GA2T_CHECK(get32(bucketOf(kHash, 17u)) == n.b && get32(kKey) == 1u && get32(kValue) == 0x111u);
            // the third by its word; no value pointer
            start(0x80000003u, {1u, 1u});
            GA2T_CHECK(remove(0u) == 1);
            GA2T_CHECK(stubs().seen.size() == 3u);
            GA2T_CHECK(stubs().seen[1].a0 == 0xffffffff80000003ull && stubs().seen[1].a1 == 1u);
            GA2T_CHECK(stubs().seen[2].a0 == 2u && stubs().seen[2].a1 == 0xffffffff80000003ull); // (stored, searched)
            GA2T_CHECK(get32(n.b + 0xcu) == 0u && get32(bucketOf(kHash, 17u)) == n.a && get32(kTable + 8u) == 2u);
            GA2T_CHECK(get32(kValue) == 0xabababu);
            // the second by compare
            start(0x70u, {1u, 0u});
            GA2T_CHECK(remove(kValue) == 1);
            GA2T_CHECK(stubs().seen.size() == 3u && stubs().seen[2].a0 == 2u && stubs().seen[2].a1 == 0x70u);
            GA2T_CHECK(get32(n.a + 0xcu) == n.c && get32(kKey) == 2u && get32(kValue) == 0x222u);
            // not there: nothing written
            start(0x70u, {1u, 1u, 1u});
            GA2T_CHECK(remove(kValue) == 0);
            GA2T_CHECK(stubs().seen.size() == 4u && get32(kTable + 8u) == 3u);
            GA2T_CHECK(get32(kValue) == 0xabababu && get32(kKey) == 0x70u);
            // an empty bucket clears the value
            for (const bool withValue : {true, false})
            {
                start(1u, {});
                put32(bucketOf(kHash, 17u), 0u);
                GA2T_CHECK(remove(withValue ? kValue : 0u) == 0);
                GA2T_CHECK(get32(kValue) == (withValue ? 0u : 0xabababu) && get32(kTable + 8u) == 3u);
            }
        }
#endif
    }

    int runW224Hash()
    {
        using namespace hash224;
        const int before = ::ga2test::counters().failures;
        for (const bool guest : {false, true})
        {
            putCases(guest);
#if !GA2_FAMILY_IS(A)
            cloneCases(guest);
            removeCases(guest);
#endif
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW224Hash);
} // namespace tests
GA2_END_DISC_NS
