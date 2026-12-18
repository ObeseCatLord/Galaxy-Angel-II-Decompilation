// Art-free tests of the wave t108 natives (compiled once per disc), first group: C03733, C03877, C03796, C04014, C03802, C03803 and
// C03807 (src/game/w_t108_events.cpp). Expected values come from the instruction listings (dossiers): field effects are written out
// by hand; the callees that are native (Game_SetRaHandleNodePairs_C03712 on a hand built handle table, the flag and bit setters) run
// for real. The lazy singleton paths run the allocator on a freshly seeded heap and are compared byte for byte with the listing's
// calls in the listing's order. The per-disc numbers below are the listings' lui / addiu constants, not the sources under test.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t108.h"
#include "ga2/bits.h"
#include "test_support.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t L108(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Ptr_RmbInfoWinMgr_t108 == L108(0x2D, 0x4810));
        constexpr uint32_t kMgrSize = 0x84u;
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Ptr_RmbInfoWinMgr_t108 == L108(0x2F, 0xE64));
        constexpr uint32_t kMgrSize = 0x88u;
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Ptr_RmbInfoWinMgr_t108 == L108(0x2D, 0x6310));
        constexpr uint32_t kMgrSize = 0x84u;
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Ptr_RmbInfoWinMgr_t108 == L108(0x30, -0x100C));
        constexpr uint32_t kMgrSize = 0x88u;
#else
        static_assert(kData_Ptr_RmbInfoWinMgr_t108 == L108(0x2F, 0x1F24));
        constexpr uint32_t kMgrSize = 0x88u;
#endif
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        uint32_t fb(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }

        constexpr uint32_t kSelf = 0x00800000u, kTable = 0x00810000u, kSlots = 0x00811000u, kGens = 0x00812000u, kNodes = 0x00813000u;
        constexpr uint32_t kSrc = 0x00830000u, kList = 0x00840000u, kMgr = 0x00850000u;
        constexpr uint32_t kSlotCount = 4u;
        uint32_t node(uint32_t k) { return kNodes + 0x400u * k; }
        uint32_t handleOf(uint32_t index) { return ((0x10u + index) << 16) | index; }
        // the RA handle table (the word of C03712 is kData_Word_2b64c0 of wave t103: its address is the handle table pointer)
        uint32_t tablePointerWord()
        {
#if GA2_DISC_IS(ZETTAI)
            return 0x2B64C0u;
#elif GA2_DISC_IS(MUGEN_1)
            return L108(0x2D, 0x29C0);
#elif GA2_DISC_IS(MUGEN_2)
            return L108(0x2B, 0x7FC0);
#elif GA2_DISC_IS(EIGOU_1)
            return L108(0x2E, 0xA40);
#else
            return L108(0x2D, 0x3A40);
#endif
        }
        void buildTable()
        {
            W32(kTable + 4, kSlots);
            W32(kTable + 8, kSlots + 4u * kSlotCount);
            W32(kTable + 0x14, kGens);
            for (uint32_t k = 0; k < kSlotCount; ++k)
            {
                W32(kSlots + 4u * k, node(k));
                W32(kGens + 4u * k, 0x10u + k);
            }
            W32(tablePointerWord(), kTable);
        }
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBase = 0x48u, kFlag = 0x48u, kTime = 0x54u, kZero = 0x58u, kOutA = 0x68u, kOutB = 0x64u;
#else
        constexpr uint32_t kBase = 0x44u, kFlag = 0x44u, kTime = 0x50u, kZero = 0x54u, kOutA = 0x64u, kOutB = 0x60u;
#endif
        // fills the object, the table, and the nodes with pseudo-random words (node(0) +0x88 / +0x8c get a marker)
        void fillSelf(Rng &rng)
        {
            for (uint32_t o = 0; o < 0x100; o += 4)
                W32(kSelf + o, rng.next());
            buildTable();
            W32(kSelf + 0x14, handleOf(0));
            W32(kSelf + 0x18, handleOf(1));
            W32(node(0) + 0x88, 0xAAAAAAAAu);
            W32(node(0) + 0x8C, 0xBBBBBBBBu);
            W32(node(1) + 0x50, 0u); // no object pairs on the second node: its callee has nothing to do
        }
        // the part of memory the group can change
        std::vector<uint8_t> world()
        {
            std::vector<uint8_t> out = snap(kSelf, 0x100);
            const auto n0 = snap(node(0), 0x100), n1 = snap(node(1), 0x100);
            out.insert(out.end(), n0.begin(), n0.end());
            out.insert(out.end(), n1.begin(), n1.end());
            return out;
        }
        void put(std::vector<uint8_t> &img, uint32_t off, uint32_t v) { std::memcpy(img.data() + off, &v, 4); }
        // the state after C03712 ran with x = y = 0.0 on a table whose first node holds the marker words
        void patchPairsWithZeros(std::vector<uint8_t> &img)
        {
            put(img, 0x100u + 0x88u, 0u);
            put(img, 0x100u + 0x8Cu, 0u);
        }
    } // namespace

    // ------------------------------------------------------------------------------------------------ C03733
    int runW108ClearFloats()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        Rng rng(0x3733u);
        for (unsigned round = 0; round < 40; ++round)
        {
            env.reseed();
            fillSelf(rng);
            auto expected = world();
            for (const uint32_t off : {0x00u, 0x18u, 0x0Cu, 0x10u, 0x08u, 0x04u, 0x1Cu, 0x20u, 0x14u})
                put(expected, kBase + off, 0u);
            patchPairsWithZeros(expected);
            Game_ClearFloatsAndSetRaHandleNodePairs_C03733(gptr<void>(kSelf));
            GA2T_CHECK(world() == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW108ClearFloats);

    // ------------------------------------------------------------------------------------------------ C03877
    int runW108FollowSnap()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        // the callee with snap = 1: the follow position +0x110 / +0x118 takes the node's x / z directly (the listing of C03866), and
        // the same call with the explicit snap is the model
        const uint32_t handleWord = 0x120u;
        auto prepare = [&] {
            env.reseed();
            buildTable();
            W32(kSelf + handleWord, handleOf(2));
            W32(node(2) + 0x50, fb(3.5f));
            W32(node(2) + 0x54, fb(-7.25f));
            W32(node(2) + 0x58, fb(11.0f));
            W32(kSelf + 0x110, fb(100.0f));
            W32(kSelf + 0x114, fb(200.0f));
            W32(kSelf + 0x118, fb(300.0f));
        };
        prepare();
        Game_FollowRaHandleNode_C03866(gptr<void>(kSelf), 1u);
        const auto model = snap(kSelf, 0x140);
        prepare();
        Game_FollowRaHandleNodeSnap_C03877(gptr<void>(kSelf));
        GA2T_CHECK(snap(kSelf, 0x140) == model);
        GA2T_CHECK(R32(kSelf + 0x110) == fb(3.5f) && R32(kSelf + 0x118) == fb(11.0f)); // the snap took effect
        return counters().failures - before;
    }
    GA2T_REGISTER(runW108FollowSnap);

    // ------------------------------------------------------------------------------------------------ C03796
    int runW108StepTimedState()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        Rng rng(0x3796u);
        const uint32_t flags[] = {0u, 0x80000000u, 0x3F800000u, 1u, 0x7F7FFFFFu, 0xBF800000u};
        const int64_t counts[] = {0, 1, -1, 0x100000000ll, -0x100000000ll, 0x80000000ll, -0x80000000ll, 0x7FFFFFFFFFFFFFFFll, INT64_MIN, 5};
        const int32_t values[] = {0, 1, -1, 999, 1000, -1000, 123456, 0x7FFFFFFF, INT32_MIN, 1000000};
        for (const uint32_t flag : flags)
            for (const int64_t count : counts)
                for (const int32_t value : values)
                {
                    env.reseed();
                    fillSelf(rng);
                    W32(kSelf + kFlag, flag);
                    W32(kSrc, static_cast<uint32_t>(value));
                    auto expected = world();
                    const bool zero = ::ga2::floatFromBits(flag) == 0.0f; // c.eq.s against 0.0
                    if (!zero)
                    {
                        const float time = count <= 0 ? 0.0f : static_cast<float>(value) / 1000.0f;
                        put(expected, kTime, fb(time));
                        put(expected, kZero, 0u);
                        put(expected, kFlag, 0u);
                        if (time <= 0.0f)
                        {
                            put(expected, kOutA, 0u);
                            put(expected, kOutB, 0u);
                            patchPairsWithZeros(expected);
                        }
                    }
                    const uint64_t result = Game_StepTimedState_C03796(gptr<void>(kSelf), 0x1111222233334444ull, 0x5555ull, count, gptr<void>(kSrc));
                    GA2T_CHECK(result == 0u);
                    GA2T_CHECK(world() == expected);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW108StepTimedState);

    // ------------------------------------------------------------------------------------------------ C04014
    int runW108FindKind4()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        Rng rng(0x4014u);
        const uint32_t flagWords[] = {0x0002u, 0x0003u, 0xFFFFu, 0xAAAAu, 0x0000u, 0x0001u, 0xFFFDu, 0x0004u};
        for (unsigned round = 0; round < 400; ++round)
        {
            env.reseed();
            const unsigned count = rng.below(7);
            const uint32_t head = kSelf + 0x10u;
            for (uint32_t o = 0; o < 0x40; o += 4)
                W32(kSelf + o, rng.next());
            const uint32_t flagWord = flagWords[rng.below(8)];
            W32(kSelf + 8, (R32(kSelf + 8) & 0xFFFF0000u) | flagWord);
            std::vector<uint32_t> nodes;
            std::vector<uint32_t> kinds;
            for (unsigned i = 0; i < count; ++i)
            {
                nodes.push_back(kList + 0x40u * i);
                const uint32_t pick = rng.below(5);
                kinds.push_back(pick == 0 ? 4u : pick == 1 ? 0x8004u : pick == 2 ? 3u : pick == 3 ? 0xFFFFu : 5u);
            }
            for (unsigned i = 0; i < count; ++i)
            {
                for (uint32_t o = 0; o < 0x20; o += 4)
                    W32(nodes[i] + o, rng.next());
                W32(nodes[i], i + 1 < count ? nodes[i + 1] : head);
                W32(nodes[i] + 8, (R32(nodes[i] + 8) & 0x0000FFFFu) | (kinds[i] << 16)); // halfword +0xA (little endian)
            }
            W32(head, count ? nodes[0] : head);
            uint32_t expected = 0u;
            if ((flagWord & 2u) != 0u)
                for (unsigned i = 0; i < count; ++i)
                    if (kinds[i] == 4u)
                    {
                        expected = nodes[i] + 0x10u;
                        break;
                    }
            const auto before = snap(kSelf, 0x40);
            const auto listBefore = snap(kList, 0x400);
            const gptr<void> result = Game_FindListEntryOfKind4_C04014(gptr<void>(kSelf));
            GA2T_CHECK(result.addr == expected);
            GA2T_CHECK(snap(kSelf, 0x40) == before && snap(kList, 0x400) == listBefore);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW108FindKind4);

    // ------------------------------------------------------------------------------------------------ C03802 / C03803 / C03807
    namespace
    {
        // everything the lazy path changes: the heap object, its pool and the pointer word
        std::vector<uint8_t> lazyImage()
        {
            std::vector<uint8_t> image = t57env::heapImage57();
            const auto pointer = snap(kData_Ptr_RmbInfoWinMgr_t108 & ~0xFu, 0x20);
            image.insert(image.end(), pointer.begin(), pointer.end());
            const auto src = snap(kSrc, 0x10);
            image.insert(image.end(), src.begin(), src.end());
            return image;
        }
        // the listing's creation: C00059 of the disc's size, Game_InitObject2D6308, then the pointer word
        uint32_t modelCreate()
        {
            const gptr<void> block = C00059(kMgrSize);
            Game_InitObject2D6308(block);
            W32(kData_Ptr_RmbInfoWinMgr_t108, block.addr);
            return block.addr;
        }
    } // namespace

    int runW108RmbInfoWinMgrSetters()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        Rng rng(0x3802u);
        const uint32_t olds[] = {0u, 0xFFFFFFFFu, 4u, 0x100u, 0x80000000u, 0x12345678u};
        for (unsigned which = 0; which < 3; ++which)
        {
#if !(GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2))
            if (which == 2)
                continue; // C03807 does not exist on zettai and mugen-2
#endif
            // an existing object: only the one word changes, the pointer variable stays
            for (const uint32_t old : olds)
            {
                env.reseed();
                for (uint32_t o = 0; o < kMgrSize; o += 4)
                    W32(kMgr + o, rng.next());
                W32(kMgr + 4, old);
                W32(kSrc, 0xCAFEF00Du);
                W32(kData_Ptr_RmbInfoWinMgr_t108, kMgr);
                auto expected = snap(kMgr, 0x100);
                if (which == 0)
                    put(expected, 4, old | 4u);
                else if (which == 1)
                    put(expected, 4, old | 0x100u);
                else
                    put(expected, 0x7C, 0xCAFEF00Du);
                const auto heapBefore = lazyImage();
                int32_t result = 0;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
                if (which == 2)
                    result = Game_SetRmbInfoWinMgrWord7C_C03807(0x1111111111111111ull, 0x2222ull, 0x3333ull, 0x4444444444444444ull, gptr<void>(kSrc));
#endif
                if (which == 0)
                    result = Game_SetRmbInfoWinMgrBit2_C03802();
                else if (which == 1)
                    result = Game_SetRmbInfoWinMgrBit8_C03803();
                GA2T_CHECK(result == 3);
                GA2T_CHECK(snap(kMgr, 0x100) == expected);
                GA2T_CHECK(R32(kData_Ptr_RmbInfoWinMgr_t108) == kMgr);
                GA2T_CHECK(lazyImage() == heapBefore);
            }
            // the pointer variable is 0: the listing's creation, then the same effect on the new object
            env.reseed();
            W32(kSrc, 0xCAFEF00Du);
            const uint32_t object = modelCreate();
            if (which == 0)
                W32(object + 4, R32(object + 4) | 4u);
            else if (which == 1)
                W32(object + 4, R32(object + 4) | 0x100u);
            else
                W32(object + 0x7C, R32(kSrc));
            const auto expected = lazyImage();
            const auto objectExpected = snap(object, 0x100);
            env.reseed();
            W32(kSrc, 0xCAFEF00Du);
            int32_t result = 0;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            if (which == 2)
                result = Game_SetRmbInfoWinMgrWord7C_C03807(0u, 0u, 0u, 0u, gptr<void>(kSrc));
#endif
            if (which == 0)
                result = Game_SetRmbInfoWinMgrBit2_C03802();
            else if (which == 1)
                result = Game_SetRmbInfoWinMgrBit8_C03803();
            GA2T_CHECK(result == 3);
            GA2T_CHECK(R32(kData_Ptr_RmbInfoWinMgr_t108) == object);
            GA2T_CHECK(lazyImage() == expected);
            GA2T_CHECK(snap(object, 0x100) == objectExpected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW108RmbInfoWinMgrSetters);
} // namespace tests
GA2_END_DISC_NS
