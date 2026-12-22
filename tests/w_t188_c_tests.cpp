// t188, part C: insert-if-absent (C07247 / C04510), the split buffer set-up (C04574) and the end of a catch handler (C05594).
#include "w_t115_support.h"
#include "w_t169_support.h"

#include "ga2/data_addr_wave_t111.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t184.h"

#include <array>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        // ------------------------------------------------------------------------------------------ insert if absent
        constexpr uint32_t kSelf188 = 0x00720000u, kTableA188 = 0x00721000u, kTableB188 = 0x00722000u,
                           kTraits188 = 0x00723000u, kBucketsA188 = 0x00724000u, kBucketsB188 = 0x00725000u,
                           kBlock188 = 0x00750000u;
        constexpr uint64_t kKey188 = 0x1234567800abcdefull;

        int32_t insertIfAbsent(uint32_t self, uint32_t first, uint32_t second)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            return Common_InsertPairIfAbsent_C07247(gptr<void>(self), kKey188, first, second);
#else
            return Common_InsertPairIfAbsent_C04510(gptr<void>(self), kKey188, first, second);
#endif
        }

        void seedTables188()
        {
            const uint32_t heap = std::array<uint32_t, 5>{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u}[GA2_DISC];
            std::memset(mem(kBlock188), 0, 0x1040u);
            ::t36test::seedHeap(heap, kBlock188, 0x1000u);
            put32(kTraits188, stubAddress(1)); // compare
            put32(kTraits188 + 4u, stubAddress(0));
            for (const uint32_t table : {kTableA188, kTableB188})
            {
                const uint32_t buckets = table == kTableA188 ? kBucketsA188 : kBucketsB188;
                put32(table, kTraits188);
                put32(table + 4u, 17u);
                put32(table + 8u, 3u);
                put32(table + 0xcu, buckets);
                std::memset(mem(buckets), 0, 17u * 4u);
            }
        }

        void testInsertIfAbsent()
        {
            const uint32_t hash = 0x80000123u, bucket = 4u * (hash % 17u);
            {
                Env env;
                GA2T_CHECK(env.ok);
                env.prepare();
                seedTables188();
                put32(kSelf188 + 0x68u, kTableA188);
                stubs().results[0] = {hash, hash};
                GA2T_CHECK(insertIfAbsent(kSelf188, 0x11u, 0x22u) == 1);
                const uint32_t node = get32(kBucketsA188 + bucket);
                GA2T_CHECK(node != 0u && get32(node) == hash && get32(node + 4u) == 0x00abcdefu);
                const uint32_t record = get32(node + 8u);
                GA2T_CHECK(record != 0u && get32(record) == 0x11u && get32(record + 4u) == 0x22u);
                GA2T_CHECK(get32(kTableA188 + 8u) == 4u && stubs().seen.size() == 2u);
                GA2T_CHECK(stubs().seen[0].a0 == kKey188);
            }
            { // present: nothing is allocated or inserted
                Env env;
                GA2T_CHECK(env.ok);
                env.prepare();
                seedTables188();
                put32(kSelf188 + 0x68u, kTableA188);
                constexpr uint32_t node = 0x00726000u;
                put32(node, hash);
                put32(node + 4u, static_cast<uint32_t>(kKey188));
                put32(node + 8u, 0x99u);
                put32(node + 0xcu, 0u);
                put32(kBucketsA188 + bucket, node);
                // the node's stored key is 32 bits: the compare function (0) says equal
                stubs().results[0] = {sx(hash)}; // Find compares the stored word sign-extended
                const std::vector<uint8_t> heap(mem(kBlock188), mem(kBlock188) + 0x1040u);
                GA2T_CHECK(insertIfAbsent(kSelf188, 0x11u, 0x22u) == 0);
                GA2T_CHECK(std::memcmp(mem(kBlock188), heap.data(), heap.size()) == 0);
                GA2T_CHECK(get32(kBucketsA188 + bucket) == node && get32(kTableA188 + 8u) == 3u);
            }
        }

        // ------------------------------------------------------------------------------------------ C04574
        void testSplitBuffer()
        {
            const uint32_t block = std::array<uint32_t, 5>{0x7f8d20u, 0x516860u, 0x7fa9a0u, 0x5250e0u, 0x517ce0u}[GA2_DISC];
            const uint32_t pair = std::array<uint32_t, 5>{0x2cf940u, 0x2ebf40u, 0x2d1440u, 0x2fa040u, 0x2ed000u}[GA2_DISC];
            for (const uint32_t size : {0x12345u, 0x1fu, 0xffffffffu})
                for (const bool guest : {false, true})
                {
                    ::t169test::World world;
                    std::memset(mem(block - 0x10u), 0xee, 0xf0u);
                    std::memset(mem(pair), 0x77, 0x1cu);
                    world.ctx.r[29] = _mm_cvtsi64_si128(::t169test::kSp);
                    GsPutIMR(0xff00u);
                    constexpr uint32_t buffer = 0x00800004u;
                    if (guest)
                        (void)::t169test::enter<&Common_InitSplitBuffer_C04574>(kAddr_Common_InitSplitBuffer_C04574, world.ctx,
                                                                                world.runtime, {buffer, size});
                    else
                        Common_InitSplitBuffer_C04574(buffer, size);
                    const uint32_t whole = size / 32u * 32u, half = whole / 2u;
                    std::vector<uint8_t> want(0xf0u, 0xeeu);
                    const auto word = [&](uint32_t offset, uint32_t value) { std::memcpy(&want[0x10u + offset], &value, 4); };
                    for (const uint32_t o : {0x0cu, 0x18u, 0x1cu, 0x28u, 0x2cu, 0x3cu, 0x40u, 0x48u, 0x4cu, 0x50u, 0x54u, 0x58u,
                                             0x5cu, 0x60u, 0x64u, 0x68u, 0x6cu, 0x88u, 0x8cu, 0x90u, 0xc0u, 0xc4u, 0xc8u, 0xccu})
                        word(o, 0u);
                    for (const uint32_t o : {0x30u, 0x34u, 0x38u, 0x94u})
                        word(o, 0xffffffffu);
                    word(0x00u, 4u);
                    word(0x04u, buffer);
                    word(0x08u, whole);
                    word(0x10u, buffer);
                    word(0x14u, half);
                    word(0x20u, buffer + half);
                    word(0x24u, half);
                    // the two handler ids, stored by C04579 over the -1 this routine left there
                    const uint32_t dmac = get32(block + 0x80u), intc = get32(block + 0x84u);
                    GA2T_CHECK(static_cast<int32_t>(dmac) >= 0 && static_cast<int32_t>(intc) >= 0);
                    word(0x80u, dmac);
                    word(0x84u, intc);
                    GA2T_CHECK(std::memcmp(mem(block - 0x10u), want.data(), want.size()) == 0);
                    GA2T_CHECK(GsGetIMR() == 0xfd00u);
                    for (uint32_t i = 0; i < 6u; ++i)
                        GA2T_CHECK(get32(pair + 4u * i) == 0u);
                }
        }

        // ------------------------------------------------------------------------------------------ C05594
        constexpr uint32_t kEh188 = 0x00730000u, kHead188 = kEh188 + 8u, kRecord188 = kEh188 + 0xa0u,
                           kPayload188 = kEh188 + 0x40u, kFar188 = 0x00740000u;
        constexpr uint32_t node188(unsigned i) { return kFar188 + 0x40u * i; }

        struct Left188
        {
        };
        void leave188(unsigned stub, R5900Context *)
        {
            if (stub == 3u)
                throw Left188{};
        }

        struct Catch188
        {
            uint64_t info;
            uint64_t count;
            uint32_t flagged;
            std::vector<uint32_t> list;  // the caught list from the head
            std::vector<uint32_t> marks; // +0x14 of each (the record's own comes from `flagged`)
            std::vector<uint32_t> after; // the list afterwards
            bool destroyed;
        };

        void seedCatch(const Catch188 &c, uint32_t destructor)
        {
            std::memset(mem(kEh188), 0, 0x100u);
            std::memset(mem(kFar188), 0, 0x200u);
            put32(kData_Word_EhInfoFn_t111, stubAddress(0));
            stubs().results[0] = {kEh188, kEh188, kEh188, kEh188};
            put32(kHead188, c.list.empty() ? 0u : c.list[0]);
            for (size_t i = 0; i < c.list.size(); ++i)
            {
                put32(c.list[i] + 0x18u, i + 1u < c.list.size() ? c.list[i + 1u] : 0u);
                put32(c.list[i] + 0x14u, c.marks[i]);
            }
            put32(kRecord188 + 0x10u, destructor);
            put32(kRecord188 + 0x14u, c.flagged);
            put32(kRecord188 + 0x28u, kPayload188);
            put64(kRecord188 + 0x20u, c.count);
        }

        std::vector<uint32_t> listed188()
        {
            std::vector<uint32_t> out;
            for (uint32_t n = get32(kHead188); n != 0u && out.size() < 8u; n = get32(n + 0x18u))
                out.push_back(n);
            return out;
        }

        void testEndCatch()
        {
            const uint32_t r = kRecord188, a = node188(0), b = node188(1), c = node188(2);
            const std::vector<Catch188> cases{
                // still handled, unflagged head: only the count (also when it reaches zero)
                {r, 3u, 0u, {r, a}, {0u, 0u}, {r, a}, false},
                {r, 1u, 0u, {r, a}, {0u, 0u}, {r, a}, false},
                // flagged head, handlers left: nothing to move behind
                {r, 3u, 1u, {r}, {1u}, {r}, false},
                {r, 3u, 1u, {r, a, b}, {1u, 1u, 0u}, {r, a, b}, false},
                // moved behind the unflagged records that follow
                {r, 3u, 1u, {r, a}, {1u, 0u}, {a, r}, false},
                {r, 3u, 1u, {r, a, b}, {1u, 0u, 0u}, {a, b, r}, false},
                {r, 3u, 1u, {r, a, b, c}, {1u, 0u, 0u, 1u}, {a, b, r, c}, false},
                {r, 2u, 1u, {r, a, b}, {1u, 0u, 1u}, {a, r, b}, false},
                // not the head, handlers left
                {r, 3u, 1u, {a, r, b}, {0u, 1u, 0u}, {a, r, b}, false},
                // the count is a doubleword
                {r, 0x100000001ull, 1u, {r}, {1u}, {r}, false},
                // destroyed: the flagged head, or anywhere further down
                {r, 1u, 1u, {r, a}, {1u, 0u}, {a}, true},
                {r, 1u, 0u, {a, r, b}, {0u, 0u, 0u}, {a, b}, true},
                {r, 1u, 1u, {a, b, r}, {0u, 0u, 1u}, {a, b}, true}};
            for (const Catch188 &k : cases)
                for (const bool guest : {false, true})
                    for (const uint32_t destructor : {0u, stubAddress(1)})
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        seedCatch(k, destructor);
                        env.prepare();
                        stubs().peekAddress = kHead188;
                        invoke<&Libc_EndCatch_C05594>(env, guest, kAddr_Libc_EndCatch_C05594, k.info);
                        GA2T_CHECK(get64(kRecord188 + 0x20u) == k.count - 1u);
                        GA2T_CHECK(listed188() == k.after);
                        // the payload is slot 3 and the record slot 9 of the emergency area: their bits in the map at +0xd0
                        GA2T_CHECK(get32(kEh188 + 0xd0u) == (k.destroyed ? 0x208u : 0u));
                        unsigned destroyed = 0u;
                        for (const Seen &s : stubs().seen)
                            if (s.stub == 1u)
                            {
                                ++destroyed;
                                GA2T_CHECK(s.a0 == kPayload188 && s.a1 == 2u);
                                GA2T_CHECK(s.peek == k.after[0]); // unlinked before the destructor runs
                            }
                        GA2T_CHECK(destroyed == (k.destroyed && destructor != 0u ? 1u : 0u));
                        GA2T_CHECK(env.preserved());
                    }
            // not on the list (also when only the low word matches): terminate
            const std::vector<Catch188> lost{{r, 1u, 1u, {}, {}, {}, false},
                                             {r, 1u, 1u, {a, b}, {0u, 0u}, {a, b}, false},
                                             {0x100000000ull | r, 1u, 0u, {r}, {0u}, {r}, false}};
            for (const Catch188 &k : lost)
            {
                Env env;
                seedCatch(k, stubAddress(1));
                put32(kData_Ptr_TerminateHandler_t184, stubAddress(3));
                stubs().effect = &leave188;
                env.prepare();
                bool left = false;
                try
                {
                    Libc_EndCatch_C05594(k.info);
                }
                catch (const Left188 &)
                {
                    left = true;
                }
                GA2T_CHECK(left && listed188() == k.after && get32(kEh188 + 0xd0u) == 0u);
            }
            // a 64-bit mismatch with handlers left does nothing but count
            {
                Env env;
                const Catch188 k{0x100000000ull | r, 3u, 1u, {r, a}, {1u, 0u}, {r, a}, false};
                seedCatch(k, 0u);
                env.prepare();
                Libc_EndCatch_C05594(k.info);
                GA2T_CHECK(get64(kRecord188 + 0x20u) == 2u && listed188() == k.after);
            }
#if !GA2_DISC_IS(EIGOU_1)
            // C05610 answers for the type word: the thrown object is kept, only the record is freed. (eigou-1's thunk
            // addresses lie outside the test function table.)
            {
                constexpr uint32_t self = 0x00750000u, table = self + 0x100u, object = self + 0x200u, vtable = self + 0x300u;
                const uint32_t second =
                    std::array<uint32_t, 5>{0x2989c8u, 0x2b4e80u, 0x29a4d8u, 0x2c2ef0u, 0x2b5f00u}[GA2_DISC];
                const uint32_t third =
                    std::array<uint32_t, 5>{0x298360u, 0x2b4818u, 0x299e70u, 0x2c2888u, 0x2b5898u}[GA2_DISC];
                Env env;
                const auto old2 = env.scope.runtime.hasFunction(second) ? env.scope.runtime.lookupFunction(second)
                                                                         : PS2Runtime::RecompiledFunction{};
                const auto old3 = env.scope.runtime.hasFunction(third) ? env.scope.runtime.lookupFunction(third)
                                                                        : PS2Runtime::RecompiledFunction{};
                const bool bound = env.scope.runtime.registerFunction(second, &::t115test::stubHandler<2>) &&
                                   env.scope.runtime.registerFunction(third, &::t115test::stubHandler<2>);
                GA2T_CHECK(bound);
                const Catch188 k{r, 1u, 1u, {r}, {1u}, {}, true};
                seedCatch(k, 0u);
                put32(kRecord188 + 0xcu, self);
                put32(self + 4u, table);
                put16(table, 0u);
                put32(table + 4u, stubAddress(2));
                put32(object + 4u, vtable);
                put16(vtable + 0x18u, 0u);
                put32(vtable + 0x1cu, stubAddress(3));
                stubs().results[2] = {object, 1u, 2u};
                stubs().effect = [](unsigned stub, R5900Context *ctx) {
                    if (stub == 3u)
                    {
                        put32(static_cast<uint32_t>(get(*ctx, 11u)), 1u);
                        put32(static_cast<uint32_t>(get(*ctx, 11u)) + 0xcu, 7u);
                    }
                };
                env.prepare();
                if (bound)
                    Libc_EndCatch_C05594(k.info);
                GA2T_CHECK(listed188().empty() && get32(kEh188 + 0xd0u) == 0x200u);
                env.scope.runtime.registerFunction(second, old2);
                env.scope.runtime.registerFunction(third, old3);
            }
#endif
        }
    }

    int runW188C()
    {
        const int before = counters().failures;
        testInsertIfAbsent();
        testSplitBuffer();
        testEndCatch();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW188C);
}
GA2_END_DISC_NS
