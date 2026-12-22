// Art-free tests of the wave t90 natives (compiled once per disc): the slot lookups C03467 / C03478 (eigou-1 only), the file cache pair
// singleton C03241, the list value check C04006 (src/game/w_t90_game.cpp), the pending stream entry C04454 (src/axl/w_t90_axl.cpp),
// the CReferManager destructor slot C06320 and the vector range loop C06646
// (src/common/w_t90_refer.cpp). Expected values come from models written from the dossier listings, not from the sources; callees
// that are native and tested elsewhere run for real.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/data_addr_wave_t85.h"
#include "ga2/data_addr_wave_t90.h"
#include "ga2/ee.h"
#include "test_support.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <map>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        uint32_t fbits(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float fromBits(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
        struct CtxGuard90
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard90()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
    }

#if GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C03467 / C03478
    int runW90SlotTables()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00800000u, kObj = 0x00810000u, kOut = 0x00820000u;
        Rng rng(0x3467u);
        for (unsigned round = 0; round < 300; ++round)
        {
            installArena();
            std::memset(mem(kSelf), 0x6b, 0x200);
            uint32_t key[6];
            bool present[6];
            for (unsigned i = 0; i < 6; ++i)
            {
                static const uint32_t kinds[] = {5u, 0xFFFFFFFFu, 7u, 0x7FFFFFFFu, 0x80000000u, 0u, 5u};
                key[i] = (rng.below(3) == 0) ? kinds[rng.below(7)] : rng.next();
                present[i] = rng.below(4) != 0;
                const uint32_t object = kObj + i * 0x100u;
                std::memset(mem(object), 0x44, 0x100);
                W32(object + 8, key[i]);
                W32(object + 0x70, 0xAAAA0000u + i);
                W32(object + 0x1C, 0x3F800000u + i * 0x11111u);
                W32(object + 0x20, 0xFF800001u + i);
                W32(kSelf + 0x50 + i * 8u, present[i] ? object : 0u);
                W32(kSelf + 0x54 + i * 8u, 0x12345678u);
            }
            // the probe key: a slot's own key (zero, sign extended or not), one with high bits set, or a random one
            uint64_t probe;
            switch (rng.below(5))
            {
            case 0: probe = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(key[rng.below(6)]))); break;
            case 1: probe = key[rng.below(6)]; break;                               // zero extended: only equal for non-negative words
            case 2: probe = (1ull << 32) | key[rng.below(6)]; break;                // upper bits set: never equal to a sign-extended word
            case 3: probe = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(rng.next()))); break;
            default: probe = (static_cast<uint64_t>(rng.next()) << 32) | rng.next(); break;
            }
            int found = -1;
            for (unsigned i = 0; i < 6 && found < 0; ++i)
                if (present[i] && static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(key[i]))) == probe)
                    found = static_cast<int>(i);
            std::memset(mem(kOut), 0x5a, 0x10);
            const auto image = snap(kSelf, 0x1000);
            const auto out = snap(kOut, 0x10);
            auto objects = snap(kObj, 0x600); // the six objects are 0x10000 behind kSelf, outside its image

            // C03467: only word +0x70 of the object found changes (to 1)
            Game_MarkSlotByKey_C03467(gptr<void>(kSelf), static_cast<int64_t>(probe));
            if (found >= 0)
                std::memcpy(objects.data() + (found * 0x100u + 0x70u), "\x01\x00\x00\x00", 4);
            GA2T_CHECK(snap(kObj, 0x600) == objects);
            GA2T_CHECK(snap(kSelf, 0x1000) == image);
            GA2T_CHECK(snap(kOut, 0x10) == out);

            // C03478: the same lookup, the two words +0x1c / +0x20 copied out, 1 / 0 returned, nothing else written
            std::memcpy(mem(kSelf), image.data(), image.size());
            const int32_t result = Game_GetSlotPairByKey_C03478(gptr<void>(kSelf), static_cast<int64_t>(probe), gptr<float>(kOut), gptr<float>(kOut + 4));
            GA2T_CHECK(result == (found >= 0 ? 1 : 0));
            GA2T_CHECK(snap(kSelf, 0x1000) == image);
            GA2T_CHECK(snap(kObj, 0x600) == objects);
            auto expectedOut = out;
            if (found >= 0)
            {
                std::memcpy(expectedOut.data(), mem(kObj + found * 0x100u + 0x1C), 4);
                std::memcpy(expectedOut.data() + 4, mem(kObj + found * 0x100u + 0x20), 4);
            }
            GA2T_CHECK(snap(kOut, 0x10) == expectedOut);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW90SlotTables);
#endif

    // ------------------------------------------------------------------------------------------------ C03241
    int runW90FileCachePair()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        // the generated address against the listing's lui / addiu pair
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Word_2cd9a8_t90 == 0x2D0000u - 0x2658u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Word_2cd9a8_t90 == 0x2F0000u - 0x6030u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Word_2cd9a8_t90 == 0x2D0000u - 0xB38u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Word_2cd9a8_t90 == 0x300000u - 0x7F40u);
#else
        GA2T_CHECK(kData_Word_2cd9a8_t90 == 0x2F0000u - 0x4F80u);
#endif
        // empty word: an 8 byte block of the default heap is filled by C03243 and stored
        env.reseed();
        Game_EnsureFileCachePair_C03241();
        const uint32_t block = R32(kData_Word_2cd9a8_t90);
        const auto nativeHeap = t57env::heapImage57();
        const auto nativeBlock = snap(block, 8);
        GA2T_CHECK(block != 0u);
        env.reseed();
        const gptr<void> modelBlock = C00059(8u);
        Game_AllocFileCachePair_C03243(modelBlock);
        W32(kData_Word_2cd9a8_t90, modelBlock.addr);
        GA2T_CHECK(modelBlock.addr == block);
        GA2T_CHECK(t57env::heapImage57() == nativeHeap);
        GA2T_CHECK(snap(block, 8) == nativeBlock);
        // a set word (any non-zero value) is left alone and nothing is allocated
        for (const uint32_t word : {1u, 0x00123450u, 0x80000000u, 0xFFFFFFFFu})
        {
            env.reseed();
            W32(kData_Word_2cd9a8_t90, word);
            const auto heap = t57env::heapImage57();
            Game_EnsureFileCachePair_C03241();
            GA2T_CHECK(R32(kData_Word_2cd9a8_t90) == word);
            GA2T_CHECK(t57env::heapImage57() == heap);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW90FileCachePair);

    // ------------------------------------------------------------------------------------------------ C04006
    // C04538 (the call on a sum mismatch) has no effect of its own, so the call is judged by what it must not do: a list whose node
    // has the flag bit and a child of its own would make the walk spin (Game_WalkChildList_C04541 at depth 2) when it is called.
    int runW90ListValueSum()
    {
        const int before = counters().failures;
        installArena();
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kValue = 0x9Eu;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kValue = 0x6Au;
#else
        constexpr uint32_t kValue = 0x5Eu;
#endif
        constexpr uint32_t kSelf = 0x00800000u, kList = 0x00801000u, kNodes = 0x00802000u, kGrand = 0x00806000u;
        Rng rng(0x4006u);
        for (unsigned round = 0; round < 400; ++round)
        {
            installArena();
            const unsigned nodes = rng.below(8);                 // 0 .. 7 nodes in the ring
            const unsigned countKinds = rng.below(4) == 0 ? 2u : (rng.below(5) == 0 ? 3u : 0u); // the count word: exact (the walk ends at the last node), zero or negative
            const int32_t count = countKinds == 0 ? static_cast<int32_t>(nodes) : countKinds == 1 ? static_cast<int32_t>(nodes) - 1
                                  : countKinds == 2 ? 0 : static_cast<int32_t>(0x80000000u);
            std::memset(mem(kList), 0, 0x40);
            // the ring: sentinel at kList + 0x10 (next +0, prev +4), count at kList + 0x18
            std::vector<uint32_t> node(nodes);
            for (unsigned i = 0; i < nodes; ++i)
                node[i] = kNodes + i * 0x400u;
            const uint32_t sentinel = kList + 0x10u;
            W32(sentinel, nodes ? node[0] : sentinel);
            W32(sentinel + 4, nodes ? node[nodes - 1] : sentinel);
            W32(kList + 0x18, static_cast<uint32_t>(count));
            static const uint16_t kinds[] = {0, 1, 2, 3, 4, 5, 0xFFFF, 1, 1, 3};
            std::vector<uint16_t> kind(nodes);
            std::vector<int16_t> value(nodes);
            for (unsigned i = 0; i < nodes; ++i)
            {
                std::memset(mem(node[i]), 0x33, 0x400);
                W32(node[i], i + 1 < nodes ? node[i + 1] : sentinel);
                W32(node[i] + 4, i ? node[i - 1] : sentinel);
                kind[i] = kinds[rng.below(10)];
                value[i] = static_cast<int16_t>(rng.below(5) == 0 ? -static_cast<int>(rng.below(40000) % 32768) : static_cast<int>(rng.below(300)));
                W16(node[i] + 0xA, kind[i]);
                W16(node[i] + kValue, static_cast<uint16_t>(value[i]));
                W16(node[i] + 8, 0);
            }
            // the model: nodes 0 .. count - 1 for a positive count (the walk stops at the last of them)
            int32_t sum = 0;
            for (int32_t i = 0; i < count && i < static_cast<int32_t>(nodes); ++i)
            {
                if (kind[i] == 1)
                    sum += value[i];
                else if (kind[i] == 2 || kind[i] == 3)
                    sum += 1;
            }
            const unsigned expectedKind = rng.below(3);          // the stored word: the sum, one off, random
            const int32_t stored = expectedKind == 0 ? sum : expectedKind == 1 ? sum + 1 : static_cast<int32_t>(rng.next());
            std::memset(mem(kSelf), 0x6b, 0x40);
            W32(kSelf + 4, kList);
            W32(kSelf + 0x10, static_cast<uint32_t>(stored));
            if (stored == sum && nodes != 0)
            {
                // the trap: C04538 would walk the first node's own children (spinning); it must not be called
                W16(kList + 8, 2);
                W16(node[0] + 8, 2);
                W32(node[0] + 0x10, kGrand);
                W32(kGrand, node[0] + 0x10);
                W16(kGrand + 8, 2);
                W32(kGrand + 0x10, kGrand);                       // the grandchild's own list is empty
            }
            const auto image = snap(0x00800000u, 0x8000);
            Game_CheckListValueSum_C04006(gptr<void>(kSelf));
            GA2T_CHECK(snap(0x00800000u, 0x8000) == image);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW90ListValueSum);

    // ------------------------------------------------------------------------------------------------ C04454
    int runW90PendingStreamEntry()
    {
        const int before = counters().failures;
        CtxGuard90 guard;
        constexpr uint32_t kBase = kData_State_7f6400_t90, kState = kData_StateBlock_7f8d20;
        constexpr uint32_t kArray = 0x00900000u, kModeWord = 0x00910000u, kCountWord = 0x00910010u, kStack = 0x01FC0000u;
        // the generated address against the listing's lui / addiu pair
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kBase == 0x7F0000u + 0x6400u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kBase == 0x510000u + 0x3F40u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kBase == 0x800000u - 0x7F80u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kBase == 0x520000u + 0x27C0u);
#else
        GA2T_CHECK(kBase == 0x510000u + 0x53C0u);
#endif
        struct Case
        {
            int32_t pending;
            int32_t stream;
            uint8_t stateByte;   // the stream's state in C04258's table: 0 and 3 give +0x11 = 0, 2 and 5 give 6, others 1
            bool timer;          // the state block's +0x94 not negative
            int32_t timerSign;   // the timer object's +0x18
            uint32_t modeWord;
            uint32_t count;
            uint64_t high;
            uint64_t start;
            uint64_t ticks;      // what Timer_ReadTicks returns
        };
        const Case cases[] = {
            {-1, 2, 0, true, -1, 0, 0x50000, 0, 0x10000, 0x50000},              // nothing pending
            {-2, 2, 0, true, -1, 0, 0x50000, 0, 0x10000, 0x50000},
            {1, 2, 1, true, -1, 0, 0x50000, 0, 0x10000, 0x50000},               // stream state 1: byte +0x11 is 1
            {1, 2, 2, true, -1, 0, 0x50000, 0, 0x10000, 0x50000},               // state 2: byte +0x11 is 6
            {1, 2, 4, true, -1, 0, 0x50000, 0, 0x10000, 0x50000},
            {1, 2, 5, true, -1, 0, 0x50000, 0, 0x10000, 0x50000},
            {1, 2, 0, true, -1, 0, 0x50000, 0, 0x10000, 0x50000},               // state 0, clock 0, free running: 0x40000 ticks
            {2, 3, 3, true, -1, 1, 0x2000, 0, 0, 0x2000},                       // state 3, clock 1
            {0, 0, 0, true, -1, 2, 0x8000, 0, 0, 0x8000},                       // clock 2
            {3, 1, 0, true, -1, 3, 0x4000, 0, 0x1000, 0x4000},                  // clock 3 (scale word 4)
            {3, 1, 0, true, -1, 0xFFFFFFF6u, 0x4000, 0, 0x2000, 0x4000},        // mode bits above the clock are ignored (low bits 2)
            {1, 2, 0, true, 0, 1, 0, 0x20000, 0x100000000ull, 0x200000000ull},  // a running timer: 64 bit ticks and start
            {1, 2, 0, true, 0, 0, 0, 0x4, 0, 0x40000},
            {1, 2, 0, false, -1, 0, 0x50000, 0, 0x10000, 0x50000},              // no timer: only the entry state changes
            {2, 2, 3, false, -1, 0, 0x50000, 0, 0x10000, 0x50000},
        };
        for (const Case &c : cases)
        {
            installArena();
            R5900Context &ctx = installContext();
            t36test::set(ctx, 29u, kStack);
            ctx.cop0_status = 0x00010001u;
            ::ga2::store<int32_t>(kData_TickScaleInt, 4);
            Rng rng(0x4454u + static_cast<uint32_t>(c.pending));
            for (uint32_t off = 0; off < 0x200; off += 4)
                W32(kBase + off, rng.next());
            W32(kData_Word_2ce0f4_t85, 8u);                 // the stream count of C04258
            mem(kData_Bytes_7ed708_t85)[c.stream] = c.stateByte;
            W32(kBase + 0x1B4, static_cast<uint32_t>(c.stream));
            W32(kBase + 0x1D0, static_cast<uint32_t>(c.pending));
            W32(kBase + 0x1A8, kArray);
            std::memcpy(mem(kBase + 0x1E8), &c.start, 8);
            for (uint32_t off = 0; off < 6 * 0xB8u; off += 4)
                W32(kArray + off, rng.next());
            // the state block's timer object (state + 0x98): mode register pointer +0, count register pointer +4, high part +0x10, sign +0x18
            W32(kState + 0x94, c.timer ? 0u : 0xFFFFFFFFu);
            W32(kState + 0x98, kModeWord);
            W32(kState + 0x9C, kCountWord);
            std::memcpy(mem(kState + 0xA8), &c.high, 8);
            W32(kState + 0xB0, static_cast<uint32_t>(c.timerSign));
            W32(kModeWord, c.modeWord);
            W32(kCountWord, c.count);
            const uint32_t entry = kArray + static_cast<uint32_t>(c.pending) * 0xB8u;
            const auto stateImage = snap(kBase, 0x200);
            const auto arrayImage = snap(kArray, 6 * 0xB8u);
            const auto timerImage = snap(kState, 0xC0);
            Axl_CompletePendingStreamEntry_C04454();
            auto expectedState = stateImage;
            auto expectedArray = arrayImage;
            const bool proceeds = c.pending >= 0 && (c.stateByte == 0 || c.stateByte == 3);
            if (proceeds)
            {
                const uint32_t clock = c.modeWord & 3u;
                const float f = static_cast<float>(c.ticks - c.start); // a power of two: exact
                const float k0 = fromBits(0x31e90452u), k1 = fromBits(0x33e90452u), k2 = fromBits(0x35e90452u);
                const float seconds = clock == 0 ? f * k0 : clock == 1 ? f * k1 : clock == 2 ? f * k2 : f * 0.25f;
                if (c.timer)
                {
                    const uint32_t bits = fbits(seconds);
                    std::memcpy(expectedArray.data() + (entry - kArray) + 0xB4, &bits, 4);
                }
                const uint32_t three = 3u;
                std::memcpy(expectedArray.data() + (entry - kArray) + 0x80, &three, 4);
                const uint32_t minusOne = 0xFFFFFFFFu;
                std::memcpy(expectedState.data() + 0x1D0, &minusOne, 4);
            }
            GA2T_CHECK(snap(kBase, 0x200) == expectedState);
            GA2T_CHECK(snap(kArray, 6 * 0xB8u) == expectedArray);
            GA2T_CHECK(snap(kState, 0xC0) == timerImage);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW90PendingStreamEntry);

    // ------------------------------------------------------------------------------------------------ C06320
    // The shapes of the C06321 test (an ordered map of owned objects); the oracle replays the listing's calls in order on a second
    // identical state and the heap image, the object and the result must agree.
    int runW90ReferManagerDelete()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        // the generated addresses against the listings' lui / addiu pairs
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Heap_2b6420_t90 == 0x2B0000u + 0x6420u && kData_File_2dee68_t90 == 0x2E0000u - 0x1198u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Heap_2b6420_t90 == 0x2D0000u + 0x2920u && kData_File_2dee68_t90 == 0x300000u - 0x4428u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Heap_2b6420_t90 == 0x2B0000u + 0x7F20u && kData_File_2dee68_t90 == 0x2E0000u + 0xB08u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Heap_2b6420_t90 == 0x2E0000u + 0x9A0u && kData_File_2dee68_t90 == 0x310000u - 0x6020u);
#else
        GA2T_CHECK(kData_Heap_2b6420_t90 == 0x2D0000u + 0x39A0u && kData_File_2dee68_t90 == 0x300000u - 0x3018u);
#endif
        GA2T_CHECK(kData_Heap_2b6420_t90 == kData_Heap_Default);
        struct Shape
        {
            std::vector<int> keys;
            bool owned;
            bool countZero;
        };
        const Shape shapes[] = {
            {{}, false, false}, {{}, false, true}, {{5}, true, false}, {{5, 3, 8}, true, false},
            {{5, 3, 8, 1, 4, 7, 9}, true, false}, {{1, 2, 3, 4, 5, 6}, true, false}, {{50, 30, 70, 20, 40, 60, 80, 10, 25}, false, false},
            {{5, 3, 8, 1, 4}, true, true},
        };
        const uint64_t flagValues[] = {0u, 1u, 2u, 3u, 0xFFFFFFFEu, 0x100000000ull, 0x100000001ull, 0xFFFFFFFFFFFFFFFFull};
        for (const Shape &shape : shapes)
            for (const uint64_t flags : flagValues)
            {
                const auto build = [&]() {
                    env.reseed();
                    const uint32_t self = t57env::allocate57(0x40u).addr;
                    std::memset(mem(self), 0x33, 0x40);
                    const uint32_t header = t57env::allocate57(0x10u).addr;
                    std::map<int, uint32_t> node;
                    std::map<uint32_t, int> keyOf;
                    for (const int key : shape.keys)
                    {
                        const uint32_t address = t57env::allocate57(0x60u).addr;
                        std::memset(mem(address), 0x44, 0x60);
                        W32(address + 4, 0u);
                        W32(address + 8, 0u);
                        W32(address + 0xC, 0u);
                        W32(address + 0x58, 0u);
                        node[key] = address;
                        keyOf[address] = key;
                    }
                    uint32_t root = 0;
                    for (const int key : shape.keys)
                    {
                        if (root == 0u)
                        {
                            root = node[key];
                            continue;
                        }
                        uint32_t at = root;
                        for (;;)
                        {
                            const uint32_t link = at + (key < keyOf[at] ? 8u : 0xCu);
                            if (R32(link) == 0u)
                            {
                                W32(link, node[key]);
                                W32(node[key] + 4, at);
                                break;
                            }
                            at = R32(link);
                        }
                    }
                    W32(header + 4, root);
                    W32(header + 8, node.empty() ? header : node.begin()->second);
                    W32(header + 0xC, node.empty() ? header : node.rbegin()->second);
                    if (root != 0u)
                        W32(root + 4, header);
                    W32(self + 8, header);
                    W32(self + 0xC, shape.countZero ? 0u : static_cast<uint32_t>(shape.keys.size()));
                    bool give = true;
                    for (const auto &entry : node)
                    {
                        uint32_t object = 0;
                        if (shape.owned && give)
                        {
                            object = t57env::allocate57(0x20u).addr;
                            std::memset(mem(object), 0x55, 0x20);
                            W32(object, 0u);
                        }
                        give = !give;
                        W32(entry.second + 0x58, object);
                    }
                    return std::pair<uint32_t, uint32_t>(self, header);
                };
                const auto native = build();
                const uint64_t result = CReferManager_CSLGModelColData_vfn_1_C06320(gptr<void>(native.first), flags);
                const auto nativeHeap = t57env::heapImage57();
                const auto nativeSelf = snap(native.first, 0x40);
                const auto nativeHeader = snap(native.second, 0x10);

                const auto oracle = build();
                const uint32_t self = oracle.first, header = oracle.second;
                Game_ClearOwnedObjectMap_C06321(gptr<void>(self));
                if (R32(self + 0xC) != 0u)
                {
                    Common_ReleaseTreeNodes_C06334(self + 4u, R32(header + 4u));
                    W32(self + 0xC, 0u);
                    W32(header + 8, header);
                    W32(header + 4, 0u);
                    W32(header + 0xC, header);
                }
                (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(header), kData_File_2dee68_t90, 0x86u);
                const uint64_t expected = (flags & 1u) != 0u ? C00060(gptr<void>(self)) : 0u;
                GA2T_CHECK(native.first == self && native.second == header);
                GA2T_CHECK(result == expected);
                GA2T_CHECK(t57env::heapImage57() == nativeHeap);
                GA2T_CHECK(snap(self, 0x40) == nativeSelf);
                GA2T_CHECK(snap(header, 0x10) == nativeHeader);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW90ReferManagerDelete);

    // ------------------------------------------------------------------------------------------------ C06646
    // A range of 0x10 byte vector objects (vectors of 0x2a byte records, begin +4, end +8, capacity end +0xc) all assigned from one
    // vector. The model is the same loop written with the callee on a second identical state.
    int runW90AssignVectorRange()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        constexpr uint32_t kObjects = 0x00800000u, kOther = 0x00800400u;
        struct Case { unsigned objects; unsigned otherCount; unsigned counts[4]; unsigned caps[4]; };
        const Case cases[] = {
            {0, 3, {0, 0, 0, 0}, {0, 0, 0, 0}},
            {1, 3, {0, 0, 0, 0}, {0, 0, 0, 0}},
            {3, 3, {0, 2, 5, 0}, {0, 2, 6, 0}},
            {4, 2, {4, 1, 0, 2}, {4, 8, 3, 2}},
            {2, 0, {3, 0, 0, 0}, {3, 0, 0, 0}},
        };
        Rng rng(0x6646u);
        for (const Case &c : cases)
            for (const unsigned mode : {0u, 1u})
            {
                if (mode == 1u && c.objects == 0u)
                    continue; // first != last as registers would never meet: the original runs on
                std::vector<std::array<uint8_t, 42>> otherRecords(c.otherCount);
                for (auto &record : otherRecords)
                    for (auto &b : record)
                        b = static_cast<uint8_t>(rng.next());
                std::array<std::vector<std::array<uint8_t, 42>>, 4> own;
                for (unsigned i = 0; i < c.objects; ++i)
                {
                    own[i].resize(c.counts[i]);
                    for (auto &record : own[i])
                        for (auto &b : record)
                            b = static_cast<uint8_t>(rng.next());
                }
                const auto build = [&]() {
                    env.reseed();
                    std::memset(mem(kObjects), 0x77, 0x500);
                    W32(kData_Ptr_2cdbc8_t85, 0u);
                    for (unsigned i = 0; i < c.objects; ++i)
                    {
                        uint32_t block = 0;
                        if (c.caps[i] != 0)
                        {
                            block = t57env::allocate57(c.caps[i] * 42u).addr;
                            for (unsigned k = 0; k < c.counts[i]; ++k)
                                std::memcpy(mem(block + k * 42u), own[i][k].data(), 42);
                        }
                        W32(kObjects + i * 0x10u + 4, block);
                        W32(kObjects + i * 0x10u + 8, block + c.counts[i] * 42u);
                        W32(kObjects + i * 0x10u + 0xC, block + c.caps[i] * 42u);
                    }
                    uint32_t block = 0;
                    if (c.otherCount != 0)
                    {
                        block = t57env::allocate57(c.otherCount * 42u).addr;
                        for (unsigned k = 0; k < c.otherCount; ++k)
                            std::memcpy(mem(block + k * 42u), otherRecords[k].data(), 42);
                    }
                    W32(kOther + 4, block);
                    W32(kOther + 8, block + c.otherCount * 42u);
                    W32(kOther + 0xC, block + c.otherCount * 42u);
                };
                const uint64_t high = mode == 1 ? 0x5566000000000000ull : 0u;
                build();
                Common_AssignRecordVectorRange_C06646(high | kObjects, kObjects + c.objects * 0x10u, kOther | (high >> 1));
                const auto nativeHeap = t57env::heapImage57();
                const auto nativeObjects = snap(kObjects, 0x500);
                build();
                for (unsigned i = 0; i < c.objects; ++i)
                    (void)Common_AssignRecordVector42_C06642(kObjects + i * 0x10u, kOther | (high >> 1));
                GA2T_CHECK(t57env::heapImage57() == nativeHeap);
                GA2T_CHECK(snap(kObjects, 0x500) == nativeObjects);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW90AssignVectorRange);
} // namespace tests
GA2_END_DISC_NS
