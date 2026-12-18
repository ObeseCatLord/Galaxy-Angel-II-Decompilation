// Art-free tests of the wave t91 natives (compiled once per disc): the slot object clear C03924 and header reset C04197, the node
// chain push C01736, the state-gated projected-items filter C02224 (mugen-1, eigou-1, eigou-2), the two-vector singleton release
// C01870, the keyed slot lookup C03463, the int-map payload lookup C03882, the page step C04160, the entry flag test C00670 and the
// _search_svdata table search C05871 (src/game/w_t91_game.cpp, src/common/w_t91_common.cpp, src/sdk/w_t91_sce.cpp). Expected values
// are written from the dossier listings (models of the listing, not calls of the natives); the per-disc numbers are the listings'.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t91.h"
#include "ga2/ee.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    using namespace t57env;

    namespace
    {
        constexpr uint32_t kStack91 = 0x01fc0000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        void fillRandom(uint32_t a, uint32_t n, uint32_t seed)
        {
            uint32_t s = seed * 2654435761u + 12345u;
            for (uint32_t i = 0; i != n; ++i)
            {
                s ^= s << 13;
                s ^= s >> 17;
                s ^= s << 5;
                *mem(a + i) = static_cast<uint8_t>(s >> 11);
            }
        }
        // A word of a host image of the arena window [0, size) with the guest's 32 bit address wrap.
        struct Image
        {
            std::vector<uint8_t> bytes;
            explicit Image(uint32_t size) : bytes(mem(0), mem(0) + size) {}
            uint32_t word(uint32_t a) const { uint32_t v; std::memcpy(&v, &bytes[a & 0x1ffffffu], 4); return v; }
            void put(uint32_t a, uint32_t v) { std::memcpy(&bytes[a & 0x1ffffffu], &v, 4); }
        };

        // A scheduler-less context with a valid sp (natives that open a GuestFrame or call recompiled-style callees); the served
        // context is taken away again afterwards.
        struct Ctx91
        {
            R5900Context *old = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            R5900Context &ctx;
            Ctx91() : ctx(installContext()) { set(ctx, 29u, kStack91); }
            ~Ctx91()
            {
                ::ga2::g_env.ctx = old;
                ::ga2::g_env.rdram = oldRdram;
            }
        };
    }

    // ------------------------------------------------------------------------------------------------ C03924 / C04197
    int runW91SlotObjects()
    {
        std::fprintf(stderr, "[t91] runW91SlotObjects %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        constexpr uint32_t self = 0x00100000u, objects = 0x00200000u, kSize = 0x300000u;
        // C03924: sixteen pointers at +0x18 (some null); each object gets -1 at +0x12c and 0 at +0x124, the 17th word is not read
        for (const uint32_t pattern : {0x0000u, 0xFFFFu, 0x5555u, 0xAAAAu, 0x0001u, 0x8000u, 0x0F0Fu})
        {
            installArena();
            fillRandom(objects, 0x8000u, 0x91u + pattern);
            fillRandom(self, 0x100u, 0x92u);
            Image expect(kSize);
            for (uint32_t i = 0; i < 16u; ++i)
                W32(self + 0x18u + 4u * i, ((pattern >> i) & 1u) ? objects + 0x400u * i : 0u);
            W32(self + 0x58u, objects + 0x7000u); // the seventeenth word names an object that must stay as it is
            expect = Image(kSize);
            for (uint32_t i = 0; i < 16u; ++i)
                if ((pattern >> i) & 1u)
                {
                    expect.put(objects + 0x400u * i + 0x12Cu, 0xFFFFFFFFu);
                    expect.put(objects + 0x400u * i + 0x124u, 0u);
                }
            Game_ClearSlotObjects_C03924(gptr<void>(self));
            GA2T_CHECK(snap(0, kSize) == expect.bytes);
        }
        // a pointer is read after the stores of the objects before it: object 0 overlaps the table so that its +0x124 zeroes slot 14
        // (which is then skipped, its object stays as it was) and its +0x12c lands on the unused word after the table (set to -1)
        {
            installArena();
            fillRandom(0, 0x400u, 0x93u);
            fillRandom(objects, 0x8000u, 0x94u);
            const uint32_t overlap = self + 0x18u + 4u * 14u - 0x124u;
            for (uint32_t i = 0; i < 16u; ++i)
                W32(self + 0x18u + 4u * i, i == 0 ? overlap : (i == 2 ? 0u : objects + 0x400u * i));
            Image expect(kSize);
            // the model: strictly in order on the image, each pointer read when its turn comes
            for (uint32_t i = 0; i < 16u; ++i)
            {
                const uint32_t object = expect.word(self + 0x18u + 4u * i);
                if (object == 0u)
                    continue;
                expect.put(object + 0x12Cu, 0xFFFFFFFFu);
                expect.put(object + 0x124u, 0u);
            }
            Game_ClearSlotObjects_C03924(gptr<void>(self));
            GA2T_CHECK(snap(0, kSize) == expect.bytes);
            GA2T_CHECK(R32(self + 0x18u + 4u * 14u) == 0u && R32(self + 0x58u) == 0xFFFFFFFFu);
        }
        // C04197: +4, +8, +0xc cleared, -1 at +0x30 and +0x10, nothing else
        {
            installArena();
            fillRandom(self, 0x100u, 0x95u);
            auto expect = snap(self, 0x100u);
            const auto store = [&](uint32_t offset, uint32_t value) { std::memcpy(&expect[offset], &value, 4); };
            store(4, 0u);
            store(8, 0u);
            store(0xC, 0u);
            store(0x30, 0xFFFFFFFFu);
            store(0x10, 0xFFFFFFFFu);
            Game_ResetSlotHeader_C04197(gptr<void>(self));
            GA2T_CHECK(snap(self, 0x100u) == expect);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW91SlotObjects);

    // ------------------------------------------------------------------------------------------------ C01736
    int runW91PushFreeNodeChain()
    {
        std::fprintf(stderr, "[t91] runW91PushFreeNodeChain %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        constexpr uint32_t headOffsets[]{0x814u, 0xCCCu, 0x814u, 0xEB8u, 0xCCCu}; // zettai, mugen-1, mugen-2, eigou-1, eigou-2
        const uint32_t head = headOffsets[GA2_DISC];
        constexpr uint32_t pool = 0x00b00000u, kBase = 0x00b00000u;
        const auto node = [](uint32_t i) { return 0x00b02000u + 0x100u * i; };
        for (const uint32_t oldLength : {0u, 1u, 3u})
            for (const uint32_t length : {1u, 2u, 3u, 5u})
                for (const uint64_t upper : {0ull, 0x1234567800000000ull, 0xFFFFFFFF00000000ull})
                {
                    installArena();
                    fillRandom(kBase, 0x3000u, 0xB1u + length);
                    // the pushed chain: node(0..length-1), the old free list: node(8..)
                    for (uint32_t i = 0; i < length; ++i)
                        W32(node(i) + 0x74u, i + 1 < length ? node(i + 1) : 0u);
                    for (uint32_t i = 0; i < oldLength; ++i)
                        W32(node(8 + i) + 0x74u, i + 1 < oldLength ? node(9 + i) : 0u);
                    W32(pool + head, oldLength ? node(8) : 0u);
                    auto expect = snap(kBase, 0x3000u);
                    const auto store = [&](uint32_t address, uint32_t value) { std::memcpy(&expect[address - kBase], &value, 4); };
                    store(node(length - 1) + 0x74u, oldLength ? node(8) : 0u);
                    store(pool + head, node(0));
                    Game_PushFreeNodeChain_C01736(gptr<void>(pool), upper | node(0));
                    GA2T_CHECK(snap(kBase, 0x3000u) == expect);
                }
        // a chain of one node whose link is 0 (the first test of the link) and a node of 0: nothing happens
        {
            installArena();
            fillRandom(kBase, 0x3000u, 0xB9u);
            const auto still = snap(kBase, 0x3000u);
            Game_PushFreeNodeChain_C01736(gptr<void>(pool), 0u);
            GA2T_CHECK(snap(kBase, 0x3000u) == still);
        }
        // a whole register whose low word is 0 is not 0: the node is address 0 (its link word at 0x74 is read and written)
        {
            installArena();
            fillRandom(kBase, 0x3000u, 0xBAu);
            W32(0x74u, 0u);
            W32(pool + head, node(8));
            Game_PushFreeNodeChain_C01736(gptr<void>(pool), 0x500000000ull);
            GA2T_CHECK(R32(0x74u) == node(8));
            GA2T_CHECK(R32(pool + head) == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW91PushFreeNodeChain);

    // ------------------------------------------------------------------------------------------------ C02224
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    int runW91FilterInState()
    {
        std::fprintf(stderr, "[t91] runW91FilterInState %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        Ctx91 guard;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kState = 0x14u, kObject = 0x790u;
#else
        constexpr uint32_t kState = 0xAu, kObject = 0x6B0u;
#endif
        // the callee's distance filter (Game_FilterProjectedItems_C02338): the camera is the word +8 of the owner (the word +0x14 of
        // the object the filter works on) plus 0xc0; camera (0, 0, 0), point (4, 0, 0): distance 4; a point farther than the radius
        // clears the first `count` item words
        constexpr uint32_t kSelf = 0x00920000u, kOwner = 0x00910000u, kGame = 0x00900000u, kItems = 0x00a00000u, kBounds = 0x00a02000u,
                           kPoint = 0x00a03000u;
        const auto base = [&](uint32_t state) {
            installArena();
            set(guard.ctx, 29u, kStack91);
            ::ga2::g_env.ctx = &guard.ctx;
            W32(kSelf + 0x16Cu, state);
            W32(kSelf + kObject + 0x14u, kOwner);
            W32(kOwner + 8u, kGame);
            for (uint32_t i = 0; i < 4u; ++i)
                W32(kItems + 4u * i, 0xAAAA0000u + i);
            const float four = 4.0f;
            std::memcpy(mem(kPoint), &four, 4);
        };
        const auto run = [&](float radius, int32_t count) {
            Game_FilterProjectedItemsInState_C02224(radius, gptr<void>(kSelf), gptr<uint32_t>(kItems), count, gptr<float>(kBounds),
                                                    gptr<float>(kPoint));
        };
        base(kState);
        run(1.0f, 2);
        GA2T_CHECK(R32(kItems) == 0u && R32(kItems + 4) == 0u && R32(kItems + 8) == 0xAAAA0002u && R32(kItems + 12) == 0xAAAA0003u);
        base(kState);
        run(3.9f, 3);
        GA2T_CHECK(R32(kItems) == 0u && R32(kItems + 4) == 0u && R32(kItems + 8) == 0u && R32(kItems + 12) == 0xAAAA0003u);
        // any other state word (including the other family's number and a value that only differs above bit 3): not called
        for (const uint32_t state : {0u, 1u, 9u, 0xBu, 0x13u, 0x15u, 0xAu ^ 0x14u, 0x80000000u + kState, 0xFFFFFFFFu, 0x100u + kState})
        {
            if (state == kState)
                continue;
            base(state);
            run(1.0f, 2);
            GA2T_CHECK(R32(kItems) == 0xAAAA0000u && R32(kItems + 4) == 0xAAAA0001u && R32(kItems + 8) == 0xAAAA0002u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW91FilterInState);
#endif

    // ------------------------------------------------------------------------------------------------ C01870
    int runW91ReleaseSingleton()
    {
        std::fprintf(stderr, "[t91] runW91ReleaseSingleton %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        // the listing's global (lui + addiu): zettai 0x2d0000 - 0x3054, mugen-1 0x2f0000 - 0x6ad4, mugen-2 0x2d0000 - 0x1534,
        // eigou-1 0x2f0000 + 0x75dc, eigou-2 0x2f0000 - 0x5a24
        constexpr uint32_t globals[]{0x2ccfacu, 0x2e952cu, 0x2ceaccu, 0x2f75dcu, 0x2ea5dcu};
        static_assert(sizeof(globals) / sizeof(globals[0]) == 5u);
        GA2T_CHECK(kData_TwoVectorObjectPtr_2ccfac_t91 == globals[GA2_DISC]);
        const uint32_t global = globals[GA2_DISC];
        const auto heapOf = []() { return heapImage57(); };
        const auto restoreHeap = [](const std::vector<uint8_t> &image) {
            std::memcpy(mem(kData_Heap_Default - 0x100u), image.data(), 0x300);
            std::memcpy(mem(kBlock57), image.data() + 0x300, kBlockSize57 + 0x40u);
        };
        // an empty pointer word: nothing happens
        {
            Env57 env;
            W32(global, 0u);
            const auto start = heapOf();
            Game_ReleaseTwoVectorSingleton_C01870();
            GA2T_CHECK(R32(global) == 0u);
            GA2T_CHECK(heapOf() == start);
        }
        // an object owning two blocks (and itself on the heap, flags 3 delete it): the destructor runs, then the word is cleared
        for (const bool withBlocks : {false, true})
        {
            Env57 env;
            const uint32_t self = allocate57(0x100).addr;
            const uint32_t first = withBlocks ? allocate57(0x80).addr : 0u;
            const uint32_t second = withBlocks ? allocate57(0x100).addr : 0u;
            std::memset(mem(self), 0, 0x100);
            W32(self + 0x94u, first);
            W32(self + 0x98u, first);
            W32(self + 0x84u, second);
            W32(self + 0x88u, second);
            W32(global, self);
            const auto start = heapOf();
            Game_ReleaseTwoVectorSingleton_C01870();
            const auto mine = heapOf();
            GA2T_CHECK(R32(global) == 0u);
            restoreHeap(start);
            (void)Common_DestroyTwoVectorObject_C00926(gptr<void>(self), 3u);
            GA2T_CHECK(mine == heapOf());
            GA2T_CHECK(mine != start);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW91ReleaseSingleton);

    // ------------------------------------------------------------------------------------------------ C03463
    int runW91LookupSlotValue()
    {
        std::fprintf(stderr, "[t91] runW91LookupSlotValue %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        constexpr int limits[]{3, 4, 3, 6, 4}; // zettai, mugen-1, mugen-2, eigou-1, eigou-2: the slti of each listing
        const int limit = limits[GA2_DISC];
        constexpr uint32_t self = 0x00b00000u, objects = 0x00b01000u;
        // entry kinds per pointer: 0 null, 1 an object whose word +8 is the key, 2 an object whose word +8 is something else
        const struct { int64_t key; uint32_t word8; } keys[]{
            {5, 5u}, {-2, 0xFFFFFFFEu}, {0x7FFFFFFF, 0x7FFFFFFFu}, {0x100000005ll, 5u}, {0xFFFFFFFEll, 0xFFFFFFFEu}, {0, 0u},
        };
        for (const auto &k : keys)
        {
            installArena();
            for (uint32_t pattern = 0; pattern < 729u; ++pattern)
            {
                fillRandom(self, 0x200u, 0xC1u);
                uint32_t kinds[6];
                for (uint32_t i = 0, p = pattern; i < 6u; ++i, p /= 3u)
                    kinds[i] = p % 3u;
                for (uint32_t i = 0; i < 6u; ++i)
                {
                    const uint32_t object = objects + 0x40u * i;
                    W32(self + 0x50u + 8u * i, kinds[i] ? object : 0u);
                    W32(self + 0x50u + 8u * i + 4u, 0x5A5A0000u + i); // the odd words of the table are not read
                    W32(object + 8u, kinds[i] == 1u ? k.word8 : k.word8 + 0x11u);
                    W32(object + 0xCu, 0xAB000000u + 0x100u * i + 7u);
                }
                // the model: the first `limit` pointers are looked at, a null one or an object that does not match costs nothing
                // more than its place; the first matching object gives its word +0xc
                int32_t want = -1;
                for (int i = 0; i < limit; ++i)
                    if (kinds[i] == 1u)
                    {
                        want = static_cast<int32_t>(0xAB000000u + 0x100u * static_cast<uint32_t>(i) + 7u);
                        break;
                    }
                // the key is a whole register compared with the sign-extended word: 0x100000005 matches nothing
                if (k.key != static_cast<int64_t>(static_cast<int32_t>(k.word8)))
                    want = -1;
                GA2T_CHECK(Game_LookupSlotValueByKey_C03463(gptr<void>(self), k.key) == want);
            }
        }
        // a non-matching object followed by the match in the last looked-at slot is found; one slot further is not looked at
        for (int matchAt = 0; matchAt < 6; ++matchAt)
        {
            installArena();
            for (int i = 0; i < 6; ++i)
            {
                const uint32_t object = objects + 0x40u * static_cast<uint32_t>(i);
                W32(self + 0x50u + 8u * static_cast<uint32_t>(i), object);
                W32(object + 8u, i == matchAt ? 0x1234u : 0x4321u);
                W32(object + 0xCu, 0x600u + static_cast<uint32_t>(i));
            }
            GA2T_CHECK(Game_LookupSlotValueByKey_C03463(gptr<void>(self), 0x1234) == (matchAt < limit ? 0x600 + matchAt : -1));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW91LookupSlotValue);

    // ------------------------------------------------------------------------------------------------ C03882
    int runW91FindIntMapPayload()
    {
        std::fprintf(stderr, "[t91] runW91FindIntMapPayload %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        Ctx91 guard;
        constexpr uint32_t tree = 0x00b00000u, header = 0x00b00100u, nodes = 0x00b01000u;
        const int32_t keyList[]{0x00030002, 0x00010001, 0x00020002, 0x0000FFFF, 0x7FFFFFFF, -5, 0x00010000, 0x00040000, 0};
        installArena();
        set(guard.ctx, 29u, kStack91);
        ::ga2::g_env.ctx = &guard.ctx;
        // a binary search tree built by insertion: header + 4 is the root, a node has left +8, right +0xc and key +0x10; the header
        // is the "not found" node
        W32(tree + 4u, header);
        std::map<int32_t, uint32_t> where;
        uint32_t root = 0u, next = 0u;
        for (const int32_t key : keyList)
        {
            const uint32_t node = nodes + 0x40u * next++;
            W32(node + 0x10u, static_cast<uint32_t>(key));
            where[key] = node;
            if (root == 0u)
            {
                root = node;
                continue;
            }
            uint32_t at = root;
            for (;;)
            {
                const uint32_t link = static_cast<int32_t>(R32(at + 0x10u)) < key ? at + 0xCu : at + 8u;
                if (R32(link) == 0u)
                {
                    W32(link, node);
                    break;
                }
                at = R32(link);
            }
        }
        W32(header + 4u, root);
        const auto start = snap(0, 0x400000u);
        struct Query
        {
            uint32_t low, high;
        };
        const Query queries[]{
            {2u, 3u}, {1u, 1u}, {2u, 2u}, {0xFFFFu, 0u}, {0xFFFFFFFFu, 0x7FFFu}, {0xFFFFFFFBu, 0xFFFFu}, {0u, 1u}, {0x40000u, 0u},
            {0u, 0u}, {7u, 7u}, {0x30002u, 0u}, {0u, 0x30002u}, {2u, 0xFFFF0003u}, {0xFFFF0002u, 3u}, {0x8000u, 0x8000u},
        };
        for (const Query &q : queries)
        {
            const int32_t key = static_cast<int32_t>(q.low | (q.high << 16));
            const auto found = where.find(key);
            const uint32_t want = found == where.end() ? 0u : found->second + 0x14u;
            const gptr<void> got = Game_FindIntMapPayload_C03882(gptr<void>(tree), q.low, q.high);
            GA2T_CHECK(got.addr == want);
            GA2T_CHECK(get(guard.ctx, 29u) == kStack91); // the frame is given back
            // nothing below the entry sp but the dead frame changed
            const auto now = snap(0, 0x400000u);
            GA2T_CHECK(now == start);
        }
        GA2T_CHECK(where.size() == sizeof(keyList) / sizeof(keyList[0]));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW91FindIntMapPayload);

    // ------------------------------------------------------------------------------------------------ C04160
    int runW91NextSlotPage()
    {
        std::fprintf(stderr, "[t91] runW91NextSlotPage %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        Ctx91 guard;
        constexpr uint32_t self = 0x00b00100u, object = 0x00b02000u;
        const int32_t pages[]{0, 1, 3, 8, 9, 10, 12, -1, -7, static_cast<int32_t>(0x80000000), 0x7FFFFFFF};
        const int32_t counts[]{0, 1, 3, 4, 9, 10, 13, 11, -1, -8, static_cast<int32_t>(0x80000000), 0x7FFFFFFF};
        for (const int32_t count : counts)
            for (const int32_t page : pages)
                for (const uint32_t record : {0u, 1u})
                    for (const uint32_t triggerBits : {0u, 0x3F800000u}) // the float word +0xcc: 0.0f or 1.0f
                    {
                        installArena();
                        set(guard.ctx, 29u, kStack91);
                        ::ga2::g_env.ctx = &guard.ctx;
                        W32(self + 0xB4u, static_cast<uint32_t>(count));
                        W32(self + 0xB8u, static_cast<uint32_t>(page));
                        W32(self + 0xBCu, record);
                        W32(self + 0xC4u, 0x77u);
                        W32(self + 0xC8u, 0x88u);
                        W32(self + 0xCCu, triggerBits);
                        W32(self + 4u + 28u * record + 0x68u, object); // the object Game_UpdateSlotReferences_C04153 flags
                        W32(object + 0x10u, 0x40000000u);              // flag set: cleared when the flag turns out 0
                        const auto image = snap(self, 0x100u);
                        Game_NextSlotPage_C04160(gptr<void>(self));
                        if (page < count)
                        {
                            // +0xb8 + 1, +0xc8 = 0, +0xc4 = 1; then the references update: the trigger float is above +0xc8 (0.0) when
                            // it is 1.0: flag = (+0xc4 != 0 and the new page - 1 >= 10), else the flag is (the new page >= 10)
                            const int32_t newPage = static_cast<int32_t>(static_cast<uint32_t>(page) + 1u);
                            GA2T_CHECK(R32(self + 0xB8u) == static_cast<uint32_t>(newPage));
                            GA2T_CHECK(R32(self + 0xC8u) == 0u && R32(self + 0xC4u) == 1u);
                            GA2T_CHECK(R32(self + 0xB4u) == static_cast<uint32_t>(count) && R32(self + 0xBCu) == record);
                            const bool flag = triggerBits != 0u ? (static_cast<int64_t>(newPage) - 1 >= 10) : (newPage >= 10);
                            GA2T_CHECK(R32(object + 0x10u) == (flag ? 0x40000000u : 0u));
                        }
                        else
                        {
                            GA2T_CHECK(snap(self, 0x100u) == image);
                            GA2T_CHECK(R32(object + 0x10u) == 0x40000000u); // the references were not updated
                        }
                    }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW91NextSlotPage);

    // ------------------------------------------------------------------------------------------------ C00670
    int runW91AnyEntryActive()
    {
        std::fprintf(stderr, "[t91] runW91AnyEntryActive %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        constexpr uint32_t self = 0x00b00000u;
        const uint32_t first = GA2_DISC_IS(EIGOU_1) ? 0xD0u : 0xA8u; // the first entry of the listing
        for (uint32_t pattern = 0; pattern < 16u; ++pattern)
            for (const uint32_t upper : {0u, 0xFFFFFFFEu, 0xAAAAAAA0u})
            {
                installArena();
                fillRandom(self, 0x400u, 0xD1u + pattern);
                for (uint32_t i = 0; i < 4u; ++i)
                    W32(self + first + 0x48u * i, upper | ((pattern >> i) & 1u));
                // the words that are not tested: the 0x48 stride neighbours, +4 of each entry and the fifth entry (bit 0 set)
                for (uint32_t i = 0; i < 4u; ++i)
                    W32(self + first + 0x48u * i + 4u, 0xFFFFFFFFu);
                W32(self + first + 0x48u * 4u, 0xFFFFFFFFu);
                W32(self + first - 0x48u, 0xFFFFFFFFu);
                GA2T_CHECK(Common_AnyEntryActive_C00670(gptr<void>(self)) == (pattern != 0u ? 1 : 0));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW91AnyEntryActive);

    // ------------------------------------------------------------------------------------------------ C05871
    int runW91SearchSvdata()
    {
        std::fprintf(stderr, "[t91] runW91SearchSvdata %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        constexpr uint32_t owner = 0x00b00000u, elements = 0x00b01000u, nodes = 0x00b04000u;
        // elements E0..E2 (link +0x14, chain head +8), chains of nodes (link +0x38, key word +0): E0 has 2 nodes, E1 none, E2 3 nodes
        const struct { uint32_t count; int32_t keys[3]; } shape[3]{{2, {0x11, 0x22, 0}}, {0, {0, 0, 0}}, {3, {0x33, -4, 0x22}}};
        for (const int64_t key : {int64_t{0x11}, int64_t{0x22}, int64_t{0x33}, int64_t{-4}, int64_t{0x44}, int64_t{0}, int64_t{0x100000011ll},
                                  static_cast<int64_t>(0xFFFFFFFCll), static_cast<int64_t>(0xFFFFFFFFFFFFFFFCull)})
            for (const uint32_t listLength : {0u, 1u, 2u, 3u})
            {
                installArena();
                fillRandom(owner, 0x100u, 0xE1u);
                fillRandom(elements, 0x400u, 0xE2u);
                fillRandom(nodes, 0x800u, 0xE3u);
                uint32_t nextNode = nodes;
                uint32_t want = 0u;
                bool done = false;
                for (uint32_t e = 0; e < 3u; ++e)
                {
                    const uint32_t element = elements + 0x100u * e;
                    uint32_t chain = 0u, previous = 0u;
                    for (uint32_t n = 0; n < shape[e].count; ++n)
                    {
                        const uint32_t node = nextNode;
                        nextNode += 0x80u;
                        W32(node, static_cast<uint32_t>(shape[e].keys[n]));
                        W32(node + 0x38u, 0u);
                        if (previous != 0u)
                            W32(previous + 0x38u, node);
                        else
                            chain = node;
                        previous = node;
                        if (e < listLength && !done && static_cast<int64_t>(shape[e].keys[n]) == key)
                        {
                            want = node;
                            done = true;
                        }
                    }
                    W32(element + 8u, chain);
                    W32(element + 0x14u, e + 1u < listLength ? elements + 0x100u * (e + 1u) : 0u);
                }
                W32(owner + 0x28u, listLength ? elements : 0u);
                GA2T_CHECK(_search_svdata(key, gptr<void>(owner)).addr == want);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW91SearchSvdata);
}
GA2_END_DISC_NS
