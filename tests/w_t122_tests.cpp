// t122: art-free tests of the wrappers C01709/C01711/C01712 (fixed-flag set/clear) and C03690 (mode-object tree entry removal).
// Each case runs as a guest entry through the call-in thunk and as a C++ call; the wrapped native is run directly on an identical
// machine state as the reference, with the flag the listing loads into a1 (8, 4, 4).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t103.h"
#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t122.h"
#include "ga2/data_addr_wave_t84.h"
#include "w_t115_support.h"

#include <array>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kGuard = 0xba8u, kCurrent = 0xba4u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kGuard = 0xd94u, kCurrent = 0xd90u;
#else
        constexpr uint32_t kGuard = 0x704u, kCurrent = 0x700u;
#endif
        constexpr uint32_t kSelf = 0x00900000u;
        std::vector<uint8_t> bytes(uint32_t at, uint32_t size) { return std::vector<uint8_t>(mem(at), mem(at) + size); }
        std::vector<uint8_t> image()
        {
            std::vector<uint8_t> all = bytes(kSelf, 0x1000u);
            const auto page = bytes(0u, 0x1000u);
            all.insert(all.end(), page.begin(), page.end());
            return all;
        }
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
    }

    int runW122FlagWrappers()
    {
        const int before = counters().failures;
        // direct invocations of the wrappers: template-wise through invoke<&Fn>, so each is listed by name
        const auto run = [](int which, Env &env, bool guest) -> uint64_t {
            switch (which)
            {
            case 0: return invoke<&Game_SetFlag8AndRunHandlers_C01709>(env, guest, kAddr_Game_SetFlag8AndRunHandlers_C01709, gptr<void>(kSelf));
            case 1: return invoke<&Game_SetFlag4AndRunHandlers_C01711>(env, guest, kAddr_Game_SetFlag4AndRunHandlers_C01711, gptr<void>(kSelf));
            default: return invoke<&Game_ClearFlag4AndRunHandlers_C01712>(env, guest, kAddr_Game_ClearFlag4AndRunHandlers_C01712, gptr<void>(kSelf));
            }
        };
        const uint64_t flags[] = {8u, 4u, 4u};
        for (int which = 0; which < 3; ++which)
            for (bool guest : {true, false})
                for (int variant = 0; variant < 3; ++variant)
                {
                    const bool set = which < 2;
                    const uint64_t flag = flags[which];
                    // 0: the guard word allows the flag (and the current word permits the change); 1: the guard word lacks it (result 0,
                    // nothing written); 2: the current word blocks the change (set: flag already present; clear: flag absent)
                    uint32_t guard = static_cast<uint32_t>(flag) | 0x10000u;
                    uint32_t current = set ? 0x40000u : (static_cast<uint32_t>(flag) | 0x40000u);
                    if (variant == 1)
                        guard = 0x10000u;
                    if (variant == 2)
                        current = set ? (static_cast<uint32_t>(flag) | 0x40000u) : 0x40000u;
                    const bool pass = variant == 0;
                    std::vector<uint8_t> viaWrapper, viaReference;
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        env.prepare();
                        put32(kSelf + kGuard, guard);
                        put32(kSelf + kCurrent, current);
                        const auto start = image();
                        const uint64_t got = run(which, env, guest);
                        viaWrapper = image();
                        GA2T_CHECK(got == (pass ? 1u : 0u));
                        GA2T_CHECK(env.preserved() && entered(env, guest));
                        GA2T_CHECK(get64(kStack - 0x10u) == kReturn); // sd ra, 0($sp) of the wrapper's own 0x10 frame
                        if (!pass)
                            GA2T_CHECK(viaWrapper == start);
                        else
                            GA2T_CHECK(viaWrapper != start);
                    }
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        env.prepare();
                        put32(kSelf + kGuard, guard);
                        put32(kSelf + kCurrent, current);
                        const uint32_t res = set ? Game_SetFlagAndRunHandlers_C01664(gptr<void>(kSelf), flag)
                                                 : Game_ClearFlagAndRunHandlers_C01665(gptr<void>(kSelf), flag);
                        GA2T_CHECK(res == (pass ? 1u : 0u));
                        viaReference = image();
                    }
                    GA2T_CHECK(viaWrapper == viaReference);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW122FlagWrappers);

    int runW122TreeEntryOfModeObject()
    {
        const int before = counters().failures;
        constexpr uint32_t kHolder = 0x00901000u, kOwner = 0x00900400u, kTree = kOwner + 4u, kHeader = 0x00910000u,
                           kBlock = 0x00a00000u, kBlockSize = 0x10000u, kObject = 0x00920000u, kVtable = 0x00921000u;
        constexpr uint32_t kHeap = kData_RepallocHeap_2b6420;
        // the global pointer word names the holder; holder + 4 is the owner (tree at owner + 4); self + 0x10 the object
        const auto layout = [&](Env &, bool found) {
            seedHeap(kHeap, kBlock, kBlockSize);
            put32(0x00930300u, 0u);
            const uint32_t node = C00022(gptr<void>(kHeap), 0x60u, 0x10u, gptr<const char>(0x00930300u),
                                         gptr<const char>(kData_RepallocFile_2d9ed0), 0x7Bu).addr;
            for (uint32_t o = 0; o < 0x60u; o += 4u)
                put32(node + o, 0u);
            put32(node, 1u);
            put32(node + 4u, kHeader);
            put32(node + 0x58u, found ? kObject : 0x00921f00u);
            put32(kHeader + 4u, node);
            put32(kHeader + 8u, node);
            put32(kHeader + 0xcu, node);
            put32(kTree + 4u, kHeader);
            put32(kTree + 8u, 1u);
            put32(kData_Ptr_2b6640_t122, kHolder);
            put32(kHolder + 4u, kOwner);
            put32(kSelf + 0x10u, kObject);
            put32(kObject + 8u, kVtable); // vtable word at +8; its entry +8: halfword adjustment, function at +0xC
            put16(kVtable + 8u, 0x10u);
            put32(kVtable + 0xCu, stubAddress(0u));
            return node;
        };
        const auto snapshot = [&]() {
            std::vector<uint8_t> all = bytes(kSelf, 0x1100u);
            for (auto part : {bytes(kHeader, 0x20u), bytes(kHeap - 0xa0u, 0x100u), bytes(kBlock, 0x400u), bytes(kObject, 0x20u)})
                all.insert(all.end(), part.begin(), part.end());
            return all;
        };
        for (bool found : {true, false})
            for (bool guest : {true, false})
            {
                std::vector<uint8_t> viaWrapper, direct;
                std::vector<Seen> seenWrapper, seenDirect;
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    (void)layout(env, found);
                    (void)invoke<&Game_RemoveTreeEntryOfModeObject_C03690>(env, guest, kAddr_Game_RemoveTreeEntryOfModeObject_C03690,
                                                                          gptr<void>(kSelf));
                    viaWrapper = snapshot();
                    seenWrapper = stubs().seen;
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                    GA2T_CHECK(get64(kStack - 0x10u) == kReturn); // sd ra, 0($sp)
                    GA2T_CHECK(get32(kTree + 8u) == (found ? 0u : 1u));
                    GA2T_CHECK(seenWrapper.size() == (found ? 1u : 0u));
                    if (found)
                        GA2T_CHECK(seenWrapper[0].a0 == kObject + 0x10u && seenWrapper[0].a1 == 3u && seenWrapper[0].a2 == kObject);
                }
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    (void)layout(env, found);
                    Common_RemoveTreeEntryByObject_C06162(gptr<void>(kOwner), kObject);
                    direct = snapshot();
                    seenDirect = stubs().seen;
                }
                GA2T_CHECK(viaWrapper == direct);
                GA2T_CHECK(seenWrapper.size() == seenDirect.size());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW122TreeEntryOfModeObject);

    // ------------------------------------------------------------------------------------------------ C01004
    int runW122ReleaseTreeEntries()
    {
        const int before = counters().failures;
        constexpr uint32_t kHolder = 0x00901000u, kOwner = 0x00900400u, kTree = kOwner + 4u, kHeader = 0x00910000u,
                           kBlock = 0x00a00000u, kBlockSize = 0x10000u, kObjA = 0x00920000u, kObjB = 0x00922000u,
                           kVtable = 0x00921000u, kSlots = 0x00903000u;
        constexpr uint32_t kHeap = kData_RepallocHeap_2b6420;
        constexpr uint32_t kWordA = kSelf + 0x24u, kWordB = kSelf + 0x28u;
        struct Case
        {
            uint32_t a, b;       // the two words at self + 0x24 / + 0x28
            bool treeHoldsA;     // the tree's only node maps the object kObjA
        };
        const Case cases[] = {{0u, 0u, true}, {kObjA, 0u, true}, {0u, kObjB, true}, {kObjA, kObjB, true}, {kObjB, kObjA, true}, {kObjA, 0u, false},
                              {0x80000123u, 0u, true}};
        const auto layout = [&](const Case &c) {
            seedHeap(kHeap, kBlock, kBlockSize);
            put32(0x00930300u, 0u);
            const uint32_t node = C00022(gptr<void>(kHeap), 0x60u, 0x10u, gptr<const char>(0x00930300u),
                                         gptr<const char>(kData_RepallocFile_2d9ed0), 0x7Bu).addr;
            for (uint32_t o = 0; o < 0x60u; o += 4u)
                put32(node + o, 0u);
            put32(node, 1u);
            put32(node + 4u, kHeader);
            put32(node + 0x58u, c.treeHoldsA ? kObjA : kObjB + 0x100u);
            put32(kHeader + 4u, node);
            put32(kHeader + 8u, node);
            put32(kHeader + 0xcu, node);
            put32(kTree + 4u, kHeader);
            put32(kTree + 8u, 1u);
            put32(kData_Ptr_2b6640_t122, kHolder);
            put32(kHolder + 4u, kOwner);
            put32(kHolder + 0xCu, kSlots);
            put32(kSlots, 0u); // the slot to replace is empty
            put32(kSelf + 0x24u, c.a);
            put32(kSelf + 0x28u, c.b);
            put32(kObjA + 8u, kVtable); // the released object's vtable word at +8; entry +8: halfword adjustment, function at +0xC
            put16(kVtable + 8u, 0x10u);
            put32(kVtable + 0xCu, stubAddress(0u));
        };
        const auto snapshot = [&]() {
            std::vector<uint8_t> all = bytes(kSelf, 0x100u);
            for (auto part : {bytes(kHeader, 0x20u), bytes(kHeap - 0xa0u, 0x100u), bytes(kBlock, 0x400u), bytes(kObjA, 0x20u),
                              bytes(kSlots, 0x40u), bytes(kOwner, 0x20u)})
                all.insert(all.end(), part.begin(), part.end());
            return all;
        };
        for (const Case &c : cases)
            for (bool guest : {true, false})
            {
                std::vector<uint8_t> viaFunction, direct;
                const bool found = c.treeHoldsA && (c.a == kObjA || c.b == kObjA);
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    layout(c);
                    stubs().peekAddress = c.a == kObjA ? kWordA : kWordB;
                    (void)invoke<&Game_ReleaseTreeEntriesAndSlot_C01004>(env, guest, kAddr_Game_ReleaseTreeEntriesAndSlot_C01004,
                                                                         gptr<void>(kSelf));
                    viaFunction = snapshot();
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                    GA2T_CHECK(get32(kWordA) == 0u && get32(kWordB) == 0u);
                    GA2T_CHECK(get32(kSlots + 0x18u) == 0xffffffffu && get32(kSlots) == 0u); // C00464(slots, 0, 0)
                    // the frame: s0..s4 then ra at +0x28 of the 0x30 byte frame
                    for (unsigned i = 0; i < 5u; ++i)
                        GA2T_CHECK(get64(kStack - 0x30u + 8u * i) == pattern(16u + i));
                    GA2T_CHECK(get64(kStack - 0x30u + 0x28u) == kReturn);
                    GA2T_CHECK(stubs().seen.size() == (found ? 1u : 0u));
                    if (found)
                    {
                        GA2T_CHECK(stubs().seen[0].a0 == kObjA + 0x10u && stubs().seen[0].a1 == 3u);
                        GA2T_CHECK(stubs().seen[0].peek == kObjA); // the word is cleared only after the call
                    }
                    GA2T_CHECK(get32(kTree + 8u) == (found ? 0u : 1u));
                }
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    layout(c);
                    // the model: word A then word B, each non-zero one removed from the owner's tree and cleared; then the slot object
                    for (uint32_t word : {kWordA, kWordB})
                        if (get32(word) != 0u)
                        {
                            Common_RemoveTreeEntryByObject_C06162(gptr<void>(kOwner), static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(get32(word)))));
                            put32(word, 0u);
                        }
                    Common_ReplaceSlotObject_C00464(gptr<void>(kSlots), 0, gptr<void>(0u));
                    direct = snapshot();
                }
                GA2T_CHECK(viaFunction == direct);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW122ReleaseTreeEntries);

    // ------------------------------------------------------------------------------------------------ C03900
    int runW122FindHitRecord()
    {
        const int before = counters().failures;
        // 0x58 byte records from self + index * 0x580 + 0x10: count word 1 at +0x18 (rectangles), one rectangle (x, y, w, h) at +0x1c,
        // sector count 0 at +0x3c, the answer word at +4
        const auto clear = [&]() {
            for (uint32_t o = 0; o < 0x2000u; o += 4u)
                put32(kSelf + o, 0u);
        };
        const auto record = [&](uint32_t index, uint32_t n, float x, float y, uint32_t answer) {
            const uint32_t at = kSelf + index * 0x580u + 0x10u + 0x58u * n;
            put32(at + 4u, answer);
            put32(at + 0x18u, 1u);
            put32(at + 0x1cu, floatBitsOf(x));
            put32(at + 0x20u, floatBitsOf(y));
            put32(at + 0x24u, floatBitsOf(2.0f));
            put32(at + 0x28u, floatBitsOf(2.0f));
            put32(at + 0x3cu, 0u);
        };
        struct Case
        {
            uint32_t index;
            int32_t count;
            float px, py;
            int32_t expect;
        };
        // records n at (n * 10, n * 10) 2 x 2; the answers are 100 + n, record 1's negative to see the sign extension
        const Case cases[] = {{0u, 0, 0.5f, 0.5f, -1}, {0u, -3, 0.5f, 0.5f, -1}, {0u, 3, 99.0f, 99.0f, -1}, {0u, 3, 0.5f, 0.5f, 100},
                              {0u, 3, 11.0f, 11.0f, static_cast<int32_t>(0x80000065u)}, {0u, 3, 21.5f, 20.5f, 102},
                              {0u, 2, 21.5f, 20.5f, -1}, {1u, 3, 21.5f, 20.5f, 102}, {1u, 3, 10.5f, 11.5f, static_cast<int32_t>(0x80000065u)},
                              {1u, 1, 10.5f, 11.5f, -1}};
        for (const Case &c : cases)
            for (bool guest : {true, false})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                clear();
                put32(kSelf + c.index * 4u, static_cast<uint32_t>(c.count));
                // records only where the count is positive and no other index shares the words
                for (uint32_t n = 0; n < 3u; ++n)
                    record(c.index, n, 10.0f * n, 10.0f * n, n == 1u ? 0x80000065u : 100u + n);
                const uint64_t got = invoke<&Game_FindHitRecordIndex_C03900>(env, guest, kAddr_Game_FindHitRecordIndex_C03900, gptr<void>(kSelf),
                                                                              static_cast<int32_t>(c.index), c.px, c.py);
                GA2T_CHECK(static_cast<int64_t>(got) == static_cast<int64_t>(c.expect));
                GA2T_CHECK(env.preserved() && entered(env, guest));
                GA2T_CHECK(get64(kStack - 0x30u) == pattern(16) && get64(kStack - 0x28u) == pattern(17) &&
                           get64(kStack - 0x20u) == pattern(18) && get64(kStack - 0x18u) == kReturn);
                GA2T_CHECK(get32(kStack - 0x30u + 0x20u) == 0x3f000000u + 20u && get32(kStack - 0x30u + 0x28u) == 0x3f000000u + 21u);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW122FindHitRecord);

    // ------------------------------------------------------------------------------------------------ C05612
    int runW122RunThreeThunks()
    {
        const int before = counters().failures;
        constexpr uint32_t kObj = 0x00900000u, kVt = 0x00901000u;
        struct Capture
        {
            uint64_t a[8]{};
            unsigned stage = 0;
            std::array<uint64_t, 3> ordered{};
        };
        static Capture cap;
        for (bool guest : {true, false})
            for (int variant = 0; variant < 2; ++variant)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                cap = Capture{};
                const uint64_t r1 = kObj, r2 = 0x1111222233334444ull, r3 = 0x00000000deadbeefull;
                put32(kObj + 4u, kVt);
                put16(kVt + 0x18u, variant == 0 ? 0 : 0x20u);
                put32(kVt + 0x1cu, stubAddress(3u));
                stubs().results[0] = {r1};
                stubs().results[1] = {r2};
                stubs().results[2] = {r3};
                stubs().effect = [](unsigned stub, R5900Context *ctx) {
                    if (stub != 3u)
                        return;
                    // the record the query routine zeroes first is at t3: result word w0 = 0x1234, status word w3 = 7
                    const uint32_t base = static_cast<uint32_t>(get(*ctx, 11u));
                    for (unsigned i = 0; i < 8u; ++i)
                        cap.a[i] = get(*ctx, i < 4u ? 4u + i : 8u + (i - 4u));
                    put32(base, 0x1234u);
                    put32(base + 0xcu, 7u);
                };
                const uint64_t fn0 = stubAddress(0u), fn1 = stubAddress(1u), fn2 = stubAddress(2u);
                const uint64_t a2 = 0x5555666677778888ull, a3 = 0x00000000aabbccddull, t1 = 0x0123456789abcdefull;
                const uint64_t got = invoke<&Common_RunThreeThunksAndQuery_C05612>(env, guest, kAddr_Common_RunThreeThunksAndQuery_C05612, fn0, fn1,
                                                                                  a2, a3, fn2, t1);
                GA2T_CHECK(static_cast<int32_t>(got) == 0x1234);
                GA2T_CHECK(env.preserved() && entered(env, guest));
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == 4u);
                if (seen.size() == 4u)
                {
                    // the three callbacks in order a0, a1, t0; the query routine's slot function last
                    GA2T_CHECK(seen[0].stub == 0u && seen[1].stub == 1u && seen[2].stub == 2u && seen[3].stub == 3u);
                    for (unsigned i = 0; i < 3u; ++i)
                    {
                        // the 0x40 byte frame the callbacks run below: s0..s6 and ra at +0x38
                        for (unsigned r = 0; r < 7u; ++r)
                            GA2T_CHECK(seen[i].frame[r] == pattern(16u + r));
                        GA2T_CHECK(seen[i].frame[7] == kReturn);
                        GA2T_CHECK(static_cast<uint32_t>(seen[i].sp) == kStack - 0x40u - kCalloutGap);
                    }
                    // slot function: (object + adjustment, a2, 6, r2, a3, r3, t1, record)
                    const uint64_t adjustedObject = kObj + (variant == 0 ? 0u : 0x20u);
                    GA2T_CHECK(cap.a[0] == adjustedObject);
                    GA2T_CHECK(cap.a[1] == a2 && cap.a[2] == 6u && cap.a[3] == r2);
                    GA2T_CHECK(cap.a[4] == a3 && cap.a[5] == r3 && cap.a[6] == t1);
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW122RunThreeThunks);

    // ------------------------------------------------------------------------------------------------ C03815
    namespace
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kEventSize = 0x100u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEventSize = 0x138u;
#else
        constexpr uint32_t kEventSize = 0xF8u;
#endif
        constexpr uint32_t kNode = 0x00900000u, kArgs = 0x00905000u, kTableObj = 0x00910000u, kSlotArr = 0x00911000u, kGens = 0x00912000u,
                           kWords = 0x00920000u, kEvent = 0x00930000u, kPoolBase = 0x00b00000u, kPoolBytes = 0x10000u;
        constexpr uint32_t kEntries[3] = {0x00960000u, 0x00960040u, 0x00960080u};
        uint32_t handleOf(uint32_t index) { return ((0x10u + index) << 16) | index; }

        // the handle table (slots 0..3; slot 1 is kNode), the event mode object whose table word 2 (+0x1c) is slot 1's handle, the node's
        // word vector (three entries) and the heap pool
        void seedWorld(bool singletons)
        {
            seedHeap(kData_Heap_Default, kPoolBase, kPoolBytes);
            put32(kNode + 0x190u, kWords);
            put32(kNode + 0x194u, kWords + 12u);
            for (unsigned i = 0; i < 3u; ++i)
                put32(kWords + 4u * i, kEntries[i]);
            if (!singletons)
                return;
            put32(kTableObj + 4u, kSlotArr);
            put32(kTableObj + 8u, kSlotArr + 16u);
            put32(kTableObj + 0x14u, kGens);
            const uint32_t nodes[4] = {0x00940000u, kNode, 0x00950000u, 0x00951000u};
            for (uint32_t k = 0; k < 4u; ++k)
            {
                put32(kSlotArr + 4u * k, nodes[k]);
                put32(kGens + 4u * k, 0x10u + k);
            }
            put32(kData_Word_2b64c0_t103, kTableObj);
            put32(kData_Ptr_2d4814_t103, kEvent);
            put32(kEvent + 0x1cu, handleOf(1));
        }
        std::vector<uint8_t> worldImage()
        {
            std::vector<uint8_t> all = bytes(kNode, 0x1000u);
            for (auto range : {std::pair<uint32_t, uint32_t>{0u, 0x200u}, {kTableObj, 0x20u}, {kSlotArr, 0x20u}, {kEvent, 0x140u}, {kWords, 0x20u},
                               {kPoolBase, 0x1800u}, {kData_Heap_Default - 0x100u, 0x300u}, {kData_Word_2b64c0_t103, 4u}, {kData_Ptr_2d4814_t103, 4u},
                               {0x00940000u, 0x400u}})
                all.insert(all.end(), mem(range.first), mem(range.first) + range.second);
            return all;
        }
    }

    int runW122CreateSlotEffectCommand()
    {
        const int before = counters().failures;
        struct Case
        {
            int64_t count;
            uint32_t index, kind, xInt, yInt, key;
            bool singletons;
        };
        const Case cases[] = {
            {5, 1, 0, 7, static_cast<uint32_t>(-9), 0x80001234u, true},   // builds the kind 0 object of slot 1 on node 1
            {6, 4, 2, static_cast<uint32_t>(-0x1000001), 0x7fffffffu, 5u, true},
            {0x100000005ll, 15, 1, 3, 4, 9u, true},                         // upper bits set, still >= 5
            {5, 0xFFFFFFFFu, 0, 1, 2, 3u, true},                            // index sign-extended: huge, nothing created
            {5, 1, 0xFFFFFFFFu, 1, 2, 3u, true},                            // kind -1: nothing created
            {4, 1, 0, 7, 9, 3u, true},                                      // below 5: 4, nothing else
            {-5, 1, 0, 7, 9, 3u, true},
            {static_cast<int64_t>(0xFFFFFFFF00000005ull), 1, 0, 7, 9, 3u, true}, // negative as a whole register
            {static_cast<int64_t>(0x8000000000000000ull), 1, 0, 7, 9, 3u, true},
            {5, 1, 0, 7, 9, 3u, false},                                     // table and event mode objects created first
            {8, 2, 1, 11, 12, 3u, false},
            {4, 1, 0, 7, 9, 3u, false},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                std::vector<uint8_t> viaFunction, viaReference;
                uint32_t tableAfter = 0, eventAfter = 0;
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    seedWorld(c.singletons);
                    put32(kArgs, c.index);
                    put32(kArgs + 4u, c.kind);
                    put32(kArgs + 8u, c.xInt);
                    put32(kArgs + 0xCu, c.yInt);
                    put32(kArgs + 0x10u, c.key);
                    const auto start = worldImage();
                    const uint64_t got = invoke<&Game_EventModeCreateSlotEffectCommand_C03815>(
                        env, guest, kAddr_Game_EventModeCreateSlotEffectCommand_C03815, 0x1111111111111111ull, 0x2222222222222222ull,
                        0x3333333333333333ull, c.count, gptr<uint32_t>(kArgs));
                    viaFunction = worldImage();
                    tableAfter = get32(kData_Word_2b64c0_t103);
                    eventAfter = get32(kData_Ptr_2d4814_t103);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                    // the 0x50 frame: s0..s7 at +0..+0x38 and ra at +0x40, stored before the count test
                    for (unsigned i = 0; i < 8u; ++i)
                        GA2T_CHECK(get64(kStack - 0x50u + 8u * i) == pattern(16u + i));
                    GA2T_CHECK(get64(kStack - 0x50u + 0x40u) == kReturn);
                    if (c.count < 5)
                    {
                        GA2T_CHECK(static_cast<int64_t>(got) == 4);
                        // nothing but the frame (below the entry sp, outside the image) changes
                        GA2T_CHECK(viaFunction == start);
                    }
                    else
                    {
                        GA2T_CHECK(got == 0u);
                        const bool effect = !c.singletons || (c.index < 16u && c.kind < 3u);
                        if (effect)
                            GA2T_CHECK(viaFunction != start);
                        else
                            GA2T_CHECK(viaFunction == start); // index sign-extended (huge) or kind -1: nothing is created
                        if (c.singletons && c.index < 16u && c.kind < 3u)
                        {
                            // the record of the slot on node 1 carries the converted arguments
                            const uint32_t record = kNode + 0x80u + 0x10u * c.index;
                            GA2T_CHECK(get32(record + 0x10u) == floatBitsOf(static_cast<float>(static_cast<int32_t>(c.xInt))));
                            GA2T_CHECK(get32(record + 0x14u) == floatBitsOf(static_cast<float>(static_cast<int32_t>(c.yInt))));
                            GA2T_CHECK(get32(record + 0x18u) == c.key && get16(record + 0xeu) == c.kind && *mem(record + 0xdu) == 1u);
                            GA2T_CHECK(get32(kNode + 0x4cu + 4u * c.index) != 0u);
                        }
                        if (!c.singletons)
                            GA2T_CHECK(tableAfter != 0u && eventAfter != 0u);
                    }
                }
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    seedWorld(c.singletons);
                    // the listing's straight-line sequence on an identical state
                    if (c.count >= 5)
                    {
                        const int32_t xInt = static_cast<int32_t>(c.xInt), yInt = static_cast<int32_t>(c.yInt);
                        uint32_t table = get32(kData_Word_2b64c0_t103);
                        if (table == 0u)
                        {
                            const gptr<void> block = C00059(0x144Cu);
                            Common_InitRaHandleTables_C00077(block);
                            table = block.addr;
                            put32(kData_Word_2b64c0_t103, table);
                        }
                        uint32_t event = get32(kData_Ptr_2d4814_t103);
                        if (event == 0u)
                        {
                            const gptr<void> block = C00059(kEventSize);
                            AdvMode_CEventMode_CEventMode(block);
                            event = block.addr;
                            put32(kData_Ptr_2d4814_t103, event);
                        }
                        const uint32_t node = HandleTable_GetValue(gptr<void>(table), Game_GetTableWord14(gptr<void>(event), 2u));
                        Game_CreateSlotEffect_C03488(gptr<void>(node), static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(c.index))),
                                                     static_cast<int64_t>(static_cast<int32_t>(c.kind)), c.key, static_cast<float>(xInt),
                                                     static_cast<float>(yInt));
                    }
                    viaReference = worldImage();
                    GA2T_CHECK(get32(kData_Word_2b64c0_t103) == tableAfter && get32(kData_Ptr_2d4814_t103) == eventAfter);
                }
                GA2T_CHECK(viaFunction == viaReference);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW122CreateSlotEffectCommand);

    // ------------------------------------------------------------------------------------------------ C03223
    namespace
    {
        constexpr uint32_t kTSelf = 0x00900000u, kTHeader = 0x00901000u, kTObj150 = 0x00902000u, kTVt = 0x00903000u, kTVt2 = 0x00903100u,
                           kTDb = 0x00904000u, kTPool = 0x00b00000u, kTPoolBytes = 0x20000u, kTName = 0x00930300u;
        constexpr uint32_t kTHeap = kData_Heap_Default;

        struct Shape
        {
            std::vector<int> left, right, parent; // indices of the nodes in key order, -1 = none
            int root = -1;
            std::vector<bool> hasValue;
        };
        int balance(Shape &s, int lo, int hi, int parent) // [lo, hi)
        {
            if (lo >= hi)
                return -1;
            const int mid = (lo + hi) / 2;
            s.parent[mid] = parent;
            s.left[mid] = balance(s, lo, mid, mid);
            s.right[mid] = balance(s, mid + 1, hi, mid);
            return mid;
        }
        Shape makeShape(int kind, int n)
        {
            Shape s;
            s.left.assign(n, -1);
            s.right.assign(n, -1);
            s.parent.assign(n, -1);
            s.hasValue.assign(n, true);
            for (int i = 0; i < n; i += 3)
                s.hasValue[i] = kind == 3 ? false : s.hasValue[i]; // kind 3: every third node has no value
            if (kind == 0 || kind == 3)
                s.root = balance(s, 0, n, -1);
            else if (kind == 1) // right chain
            {
                for (int i = 0; i + 1 < n; ++i)
                {
                    s.right[i] = i + 1;
                    s.parent[i + 1] = i;
                }
                s.root = n ? 0 : -1;
            }
            else // left chain
            {
                for (int i = 1; i < n; ++i)
                {
                    s.left[i] = i - 1;
                    s.parent[i - 1] = i;
                }
                s.root = n ? n - 1 : -1;
            }
            return s;
        }

        // Builds the world; returns the value object addresses per node (0 = none).
        std::vector<uint32_t> seedTreeWorld(const Shape &shape, bool withObject150, bool withDb)
        {
            const int n = static_cast<int>(shape.left.size());
            seedHeap(kTHeap, kTPool, kTPoolBytes);
            put32(kTName, 0u);
            const auto alloc = [&](uint32_t size) {
                const uint32_t block = C00022(gptr<void>(kTHeap), size, 0x10u, gptr<const char>(kTName),
                                              gptr<const char>(kData_RepallocFile_2d9ed0), 0x7Bu).addr;
                for (uint32_t o = 0; o < size; o += 4u)
                    put32(block + o, 0u);
                return block;
            };
            std::vector<uint32_t> node(n), value(n, 0u);
            for (int i = 0; i < n; ++i)
                node[i] = alloc(0x20u);
            for (int i = 0; i < n; ++i)
                if (shape.hasValue[i])
                {
                    value[i] = alloc(0x160u);
                    for (uint32_t k = 1; k <= 8u; ++k)
                        put32(value[i] + 0x140u - 0x28u * k + 0x24u, kTVt);
                }
            put32(kTVt + 8u, 0u); // the entry at vtable + 8: halfword adjustment 0, function at +0xC
            put32(kTVt + 0xCu, stubAddress(1u));
            const uint32_t header = kTHeader;
            put32(kTSelf + 8u, header);
            put32(kTSelf + 0xCu, static_cast<uint32_t>(n));
            put32(header + 4u, n ? node[shape.root] : 0u);
            put32(header + 8u, n ? node[0] : header);
            put32(header + 0xCu, n ? node[n - 1] : header);
            for (int i = 0; i < n; ++i)
            {
                put32(node[i] + 4u, shape.parent[i] >= 0 ? node[shape.parent[i]] : header);
                put32(node[i] + 8u, shape.left[i] >= 0 ? node[shape.left[i]] : 0u);
                put32(node[i] + 0xCu, shape.right[i] >= 0 ? node[shape.right[i]] : 0u);
                put32(node[i] + 0x14u, value[i]);
            }
            if (withObject150)
            {
                put32(kTSelf + 0x150u, kTObj150);
                put32(kTObj150 + 0x10u, kTVt2);
                put16(kTVt2 + 8u, 0x30u);
                put32(kTVt2 + 0xCu, stubAddress(2u));
            }
            if (withDb)
            {
                const uint32_t db = alloc(0x20u);
                put32(kTSelf + 0x14Cu, db);
            }
            return node.empty() ? value : value;
        }
        std::vector<uint8_t> treeImage()
        {
            std::vector<uint8_t> all = bytes(kTSelf, 0x200u);
            for (auto part : {bytes(kTHeader, 0x20u), bytes(kTObj150, 0x20u), bytes(kTHeap - 0x100u, 0x300u), bytes(kTPool, 0x8000u)})
                all.insert(all.end(), part.begin(), part.end());
            return all;
        }
    }

    int runW122ReleaseTree()
    {
        const int before = counters().failures;
        struct Case
        {
            int kind, n;
            bool object150, db;
        };
        const Case cases[] = {{0, 0, false, false}, {0, 0, true, true}, {0, 1, false, false}, {1, 1, true, false}, {0, 2, false, true}, {0, 3, true, true},
                              {0, 7, true, true}, {0, 10, false, false}, {1, 4, true, true}, {2, 4, true, true}, {3, 7, true, true}, {1, 3, false, false},
                              {2, 3, false, true}, {3, 1, false, false}};
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                const Shape shape = makeShape(c.kind, c.n);
                std::vector<uint8_t> viaFunction, viaReference;
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    const std::vector<uint32_t> value = seedTreeWorld(shape, c.object150, c.db);
                    stubs().seen.clear();
                    const uint32_t header = get32(kTSelf + 8u);
                    (void)invoke<&Game_ReleaseTreeValuesAndObjects_C03223>(env, guest, kAddr_Game_ReleaseTreeValuesAndObjects_C03223,
                                                                           gptr<void>(kTSelf));
                    viaFunction = treeImage();
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                    GA2T_CHECK(get64(kStack - 0x40u + 0x20u) == pattern(16) && get64(kStack - 0x40u + 0x28u) == pattern(17) &&
                               get64(kStack - 0x40u + 0x30u) == pattern(18) && get64(kStack - 0x40u + 0x38u) == kReturn);
                    // the destructor calls of the value objects arrive in key order: eight element calls (last element first) per value
                    std::vector<std::pair<uint64_t, uint64_t>> elements, expected;
                    unsigned objectCalls = 0;
                    for (const Seen &seen : stubs().seen)
                    {
                        if (seen.stub == 1u)
                            elements.push_back({seen.a0, seen.a1});
                        else if (seen.stub == 2u)
                        {
                            ++objectCalls;
                            GA2T_CHECK(seen.a0 == kTObj150 + 0x30u && seen.a1 == 3u);
                        }
                    }
                    for (uint32_t v : value)
                        if (v != 0u)
                            for (uint32_t k = 1; k <= 8u; ++k)
                                expected.push_back({v + 0x140u - 0x28u * k, 2u});
                    GA2T_CHECK(elements == expected);
                    GA2T_CHECK(objectCalls == (c.object150 ? 1u : 0u));
                    GA2T_CHECK(get32(kTSelf + 0x150u) == 0u && get32(kTSelf + 0x14Cu) == 0u);
                    // an emptied tree: count 0, header words as an empty tree
                    GA2T_CHECK(get32(kTHeader + 4u) == (c.n ? 0u : 0u) && get32(kTHeader + 8u) == (c.n ? header : header) &&
                               get32(kTHeader + 0xCu) == header && get32(kTSelf + 0xCu) == 0u);
                }
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    const std::vector<uint32_t> value = seedTreeWorld(shape, c.object150, c.db);
                    // the listing's order: the value objects in key order, then the tree is emptied, then the two objects
                    for (uint32_t v : value)
                        if (v != 0u)
                            (void)Game_DestroyTwoRecordVectorsObject_C03216(v, 3u);
                    if (c.n != 0)
                    {
                        const uint32_t header = get32(kTSelf + 8u);
                        C06530(gptr<void>(kTSelf + 4u), gptr<void>(get32(header + 4u)));
                        put32(kTSelf + 0xCu, 0u);
                        put32(header + 8u, header);
                        put32(header + 4u, 0u);
                        put32(header + 0xCu, header);
                    }
                    if (c.object150)
                        put32(kTSelf + 0x150u, 0u);
                    if (c.db)
                    {
                        (void)Game_DestroyChapFlowDB_C03258(gptr<void>(get32(kTSelf + 0x14Cu)), 3u);
                        put32(kTSelf + 0x14Cu, 0u);
                    }
                    viaReference = treeImage();
                }
                GA2T_CHECK(viaFunction == viaReference);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW122ReleaseTree);

    // ------------------------------------------------------------------------------------------------ C05294
    namespace
    {
        constexpr uint32_t kM = 0x00900000u, kOwner = 0x00903000u, kOwnerTable = 0x00904000u, kSrcX = 0x00920000u, kSrcY = 0x00922000u,
                           kDst = 0x00930000u;
        // the addresses of the mask / limit quadwords the two copy routines read from their own code
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kLimitQuad = (0x25u << 16) + 0x6280u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kLimitQuad = (0x27u << 16) - 0x180u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kLimitQuad = (0x25u << 16) + 0x7D30u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kLimitQuad = (0x28u << 16) - 0x3400u;
#else
        constexpr uint32_t kLimitQuad = (0x27u << 16) + 0xEF0u;
#endif
        void seedMpeg(int32_t count, uint32_t w6d8, uint32_t w6d0, uint32_t w6dc)
        {
            installArena();
            uint32_t lcg = 0x5294u;
            for (uint32_t base : {kSrcX, kSrcX + 0x1000u, kSrcY})
                for (uint32_t o = 0; o < 0x400u; o += 2u)
                {
                    lcg = lcg * 1664525u + 1013904223u;
                    put16(base + o, static_cast<uint16_t>(lcg >> 12));
                }
            for (uint32_t lane = 0; lane < 8u; ++lane)
            {
                put16(kAddr_Sce_copyRefImage_C05310 + 0xA8u + 2u * lane, 0x00FFu);
                put16(kLimitQuad + 2u * lane, 0x00FFu);
            }
            put32(kM + 0x868u, kOwner);
            put32(kM + 0xCu, 1u);
            put32(kOwner + 0x40u, kOwnerTable);
            put32(kOwnerTable + 0xCu, stubAddress(2u));
            put32(kM + 0x830u, kSrcY);
            for (uint32_t k = 0; k < 2u; ++k)
            {
                const uint32_t rec = kM + 0x140u * k;
                put32(rec + 0x6D8u, w6d8);
                put32(rec + 0x6CCu, static_cast<uint32_t>(count));
                put32(rec + 0x6D0u, w6d0);
                put32(rec + 0x6DCu, w6dc);
                put32(rec + 0x6C8u, kDst + 0x1000u * k);
                put32(rec + 0x5A4u, kSrcX + 0x1000u * k);
                for (uint32_t j = 0; j < 4u; ++j)
                {
                    put32(rec + 0x5C8u + 4u * j, stubAddress(0u));
                    put32(rec + 0x5D8u + 4u * j, stubAddress(1u));
                }
            }
        }
        std::vector<uint8_t> mpegImage()
        {
            std::vector<uint8_t> all = bytes(kM, 0x900u);
            for (auto part : {bytes(kDst, 0x400u), bytes(kDst + 0x1000u, 0x400u), bytes(kOwner, 0x80u)})
                all.insert(all.end(), part.begin(), part.end());
            return all;
        }
    }

    int runW122FinishMpegBuffer()
    {
        const int before = counters().failures;
        static uint32_t eventWord0, eventWord1, eventA0;
        for (bool guest : {true, false})
            for (int32_t index : {0, 1})
                for (int32_t count : {-1, 0, 1, 3})
                    for (uint32_t w6d8 : {0u, 5u})
                        for (uint32_t w6d0 : {0u, 7u})
                            for (uint32_t w6dc : {0u, 9u})
                            {
                                std::vector<uint8_t> viaFunction, viaReference;
                                const uint32_t offset = 0x140u * static_cast<uint32_t>(index);
                                const bool error = w6d0 != 0u && w6dc != 0u;
                                const int32_t rounds = (w6d8 != 0u && count > 0) ? count : 0;
                                {
                                    Env env;
                                    GA2T_CHECK(env.ok);
                                    if (!env.ok)
                                        return counters().failures - before;
                                    env.prepare();
                                    seedMpeg(count, w6d8, w6d0, w6dc);
                                    eventWord0 = eventWord1 = eventA0 = 0xdeadbeefu;
                                    stubs().effect = [](unsigned stub, R5900Context *ctx) {
                                        if (stub != 2u)
                                            return;
                                        const uint32_t event = static_cast<uint32_t>(get(*ctx, 5u));
                                        eventWord0 = get32(event);
                                        eventWord1 = get32(event + 4u);
                                        eventA0 = static_cast<uint32_t>(get(*ctx, 4u));
                                    };
                                    (void)invoke<&Sce_FinishMpegBuffer_C05294>(env, guest, kAddr_Sce_FinishMpegBuffer_C05294, 0x1234500000000000ull + kM,
                                                                                index);
                                    viaFunction = mpegImage();
                                    GA2T_CHECK(env.preserved() && entered(env, guest));
                                    for (unsigned i = 0; i < 8u; ++i)
                                        GA2T_CHECK(get64(kStack - 0xB0u + 0x10u + 0x10u * i) == pattern(16u + i));
                                    GA2T_CHECK(get64(kStack - 0xB0u + 0x90u) == pattern(30) && get64(kStack - 0xB0u + 0xA0u) == kReturn);
                                    // the callbacks: stub 0 then stub 1 per round with the record's 0x1C byte sub-records, then the error report
                                    const auto &seen = stubs().seen;
                                    GA2T_CHECK(seen.size() == static_cast<size_t>(2 * rounds) + (error ? 1u : 0u));
                                    for (int32_t j = 0; j < rounds && seen.size() >= static_cast<size_t>(2 * j + 2); ++j)
                                    {
                                        const uint32_t sub = kM + offset + 0x5A0u + 0x1Cu * static_cast<uint32_t>(j);
                                        GA2T_CHECK(seen[2 * j].stub == 0u && seen[2 * j].a0 == sub + 0x48u);
                                        GA2T_CHECK(seen[2 * j + 1].stub == 1u && seen[2 * j + 1].a0 == sub + 0xB8u);
                                    }
                                    if (error)
                                        GA2T_CHECK(eventWord0 == 0u && eventWord1 == kData_Str_2ee778_t122 && eventA0 == kOwner);
                                    else
                                        GA2T_CHECK(eventWord1 == 0xdeadbeefu);
                                }
                                {
                                    Env env;
                                    GA2T_CHECK(env.ok);
                                    if (!env.ok)
                                        return counters().failures - before;
                                    env.prepare();
                                    seedMpeg(count, w6d8, w6d0, w6dc);
                                    // the tail call the listing selects: 0x6D0 set: C05310(dst, x); else 0x6DC set: C05310(dst, y); else add-copy(dst, y, x)
                                    const uint32_t dst = kDst + 0x1000u * static_cast<uint32_t>(index);
                                    const uint32_t x = kSrcX + 0x1000u * static_cast<uint32_t>(index);
                                    if (w6d0 != 0u)
                                        (void)Sce_copyRefImage_C05310(gptr<void>(dst), gptr<const void>(x));
                                    else if (w6dc != 0u)
                                        (void)Sce_copyRefImage_C05310(gptr<void>(dst), gptr<const void>(kSrcY));
                                    else
                                        _copyAddRefImage(gptr<void>(dst), gptr<void>(kSrcY), gptr<void>(x));
                                    viaReference = mpegImage();
                                }
                                GA2T_CHECK(viaFunction == viaReference);
                            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW122FinishMpegBuffer);
}
GA2_END_DISC_NS
