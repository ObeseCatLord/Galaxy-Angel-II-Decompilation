// t147, part B: art-free tests of the game natives of src/game/w_t147_game.cpp: the two-slot object list walks C01095 / C01097, the unit
// vfunc C02010 (and C02120 on eigou-1), the unit timer C02091 and the holder teardown C03065 (mugen-1, eigou-1, eigou-2). Each case runs
// as a guest entry (through the call-in thunk) and as a C++ call. Indirect calls go to stubs (tests/w_t115_support.h); the real callees
// (Cg_UpdateAll, Game_RandomizeFloatPair, Common_QueueTreeOfWord30_C00090, the list removal and heap release) run on synthetic guest
// memory. Expected values come from the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t12.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t147.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t128_support.h"

#include <bit>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;

    namespace
    {
        struct StubGuard147b
        {
            ~StubGuard147b() { stubs().reset(); }
        };
        std::vector<uint8_t> bytesAt(uint32_t address, uint32_t count) { return std::vector<uint8_t>(mem(address), mem(address) + count); }
        void putFloat(uint32_t address, float value) { put32(address, std::bit_cast<uint32_t>(value)); }
        uint32_t bitsOf(float value) { return std::bit_cast<uint32_t>(value); }
        float floatFrom(uint32_t bits) { return std::bit_cast<float>(bits); }

        // An object whose vtable pointer is at +0x18 (the list objects of C01095 / C01097): the table at `table`, `slot` holds the
        // halfword adjust and the function word.
        void listObject(uint32_t object, uint32_t table, uint32_t slot, int16_t adjust, unsigned stub)
        {
            put32(object + 0x18u, table);
            put16(table + slot, static_cast<uint16_t>(adjust));
            put32(table + slot + 4u, stubAddress(stub));
        }

        // The state a stub's effect acts on.
        struct ListProbe
        {
            uint32_t switchTo = 0; // when nonzero, the first call of stub 0 stores it in the global list pointer word
        };
        ListProbe g_listProbe;
        void listEffect(unsigned stub, R5900Context *)
        {
            if (stub == 0u && g_listProbe.switchTo != 0u)
            {
                put32(kData_Ptr_C01095_List_t147, g_listProbe.switchTo);
                g_listProbe.switchTo = 0u;
            }
        }
        struct ListProbeGuard
        {
            ListProbeGuard() { g_listProbe = ListProbe{}; }
            ~ListProbeGuard()
            {
                g_listProbe = ListProbe{};
                stubs().reset();
            }
        };

        constexpr uint32_t kList = 0x00900000u, kList2 = 0x00900400u;
        constexpr uint32_t kObjA = 0x00910000u, kObjB = 0x00911000u, kObjC = 0x00912000u, kObjD = 0x00913000u;
        constexpr uint32_t kTableA = 0x00920000u, kTableB = 0x00920100u, kTableC = 0x00920200u, kTableD = 0x00920300u;
        constexpr uint32_t kHead = 0x00930000u, kNode = 0x00931000u, kHead2 = 0x00932000u, kNode2 = 0x00933000u;

        // The Cg probe: a circular list with one kind 0 fade object (the time at +0x70 advances by dt, the alpha byte of +0x38 becomes
        // time / length * 255), as tests/w_t7_tests.cpp uses for Cg_UpdateAll.
        void cgList(uint32_t head, uint32_t node)
        {
            put32(head, node);
            put32(head + 4u, node);
            put32(node, head);
            put32(node + 4u, head);
            put32(node + 8u, 0u);
            put32(node + 0x10u, 0x20000001u);
            putFloat(node + 0x70u, 0.5f);
            putFloat(node + 0x74u, 2.0f);
            put32(node + 0x38u, 0x00a1b2c3u);
        }
        bool cgAdvanced(uint32_t node, float dt)
        {
            const float time = 0.5f + dt;
            const uint32_t alpha = static_cast<uint32_t>((time / 2.0f) * 255.0f);
            return get32(node + 0x70u) == bitsOf(time) && get32(node + 0x38u) == ((alpha << 24) | 0x00a1b2c3u);
        }
        bool cgUntouched(uint32_t node) { return get32(node + 0x70u) == bitsOf(0.5f) && get32(node + 0x38u) == 0x00a1b2c3u; }
    }

    // ------------------------------------------------------------------------------------------------------ C01095
    int runW147UpdateListedObjects()
    {
        EnvGuard guard;
        ListProbeGuard probeGuard;
        const int before = counters().failures;
        for (bool guest : {true, false})
            for (float dt : {0.5f, 1.0f})
                for (unsigned mask = 0; mask < 5u; ++mask) // 0..3: which objects are set; 4: the list pointer changes after the first call
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    stubs().effect = &listEffect;
                    const bool switched = mask == 4u;
                    const bool first = mask == 4u || (mask & 1u) != 0u, second = mask == 4u || (mask & 2u) != 0u;
                    put32(kData_Ptr_C01095_List_t147, kList);
                    put32(kList, kHead);
                    cgList(kHead, kNode);
                    put32(kList2, kHead2);
                    cgList(kHead2, kNode2);
                    if (first)
                        put32(kList + 8u, kObjA), listObject(kObjA, kTableA, 0x38u, 0x20, 0);
                    if (second)
                        put32(kList + 0xcu, kObjB), listObject(kObjB, kTableB, 0x38u, -0x40, 1);
                    if (switched)
                    {
                        // after the first call the pointer word points to another list, whose second object is the one called next
                        put32(kList2 + 8u, kObjC);
                        listObject(kObjC, kTableC, 0x38u, 0x10, 2);
                        put32(kList2 + 0xcu, kObjD);
                        listObject(kObjD, kTableD, 0x38u, -8, 3);
                        g_listProbe.switchTo = kList2;
                    }
                    invoke<&Game_UpdateListedObjects_C01095>(env, guest, kAddr_Game_UpdateListedObjects_C01095, dt);
                    const auto &seen = stubs().seen;
                    const unsigned expectCalls = switched ? 2u : (first ? 1u : 0u) + (second ? 1u : 0u);
                    GA2T_CHECK(seen.size() == expectCalls);
                    if (seen.size() == expectCalls)
                    {
                        // the objects in order: the first slot's object from the first list, then the second slot's from the list the
                        // pointer word has then (the pointer is read again for every slot)
                        std::vector<uint32_t> objects, adjusts;
                        std::vector<unsigned> stubsExpected;
                        if (first)
                            objects.push_back(kObjA), adjusts.push_back(0x20u), stubsExpected.push_back(0u);
                        if (switched)
                            objects.push_back(kObjD), adjusts.push_back(static_cast<uint32_t>(-8)), stubsExpected.push_back(3u);
                        else if (second)
                            objects.push_back(kObjB), adjusts.push_back(static_cast<uint32_t>(-0x40)), stubsExpected.push_back(1u);
                        for (size_t i = 0; i < seen.size(); ++i)
                        {
                            const Seen &s = seen[i];
                            GA2T_CHECK(s.stub == stubsExpected[i]);
                            GA2T_CHECK(s.a0 == sx(objects[i] + adjusts[i]) && s.a1 == objects[i]);
                            GA2T_CHECK(s.f12 == bitsOf(dt) && s.f20 == bitsOf(dt));
                            GA2T_CHECK(s.sp == kStack - 0x20u - kCalloutGap);
                            GA2T_CHECK(s.frame[0] == pattern(16) && s.frame[1] == pattern(17) && s.frame[2] == kReturn);
                            GA2T_CHECK(static_cast<uint32_t>(s.frame[3]) == bitsOf(floatFrom(0x3f000000u + 20u))); // swc1 f20
                        }
                    }
                    // Cg_UpdateAll(dt, the head word) of the list the pointer word has at the end
                    GA2T_CHECK(switched ? (cgAdvanced(kNode2, dt) && cgUntouched(kNode)) : (cgAdvanced(kNode, dt) && cgUntouched(kNode2)));
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW147UpdateListedObjects);

    // ------------------------------------------------------------------------------------------------------ C01097
    int runW147CallListedObjects()
    {
        EnvGuard guard;
        ListProbeGuard probeGuard;
        const int before = counters().failures;
        const uint64_t args[][2] = {{0x123456789abcdef0ull, 0x0fedcba987654321ull}, {0xffffffffffffffffull, 0ull}, {0ull, 0x8000000000000000ull}};
        for (bool guest : {true, false})
            for (const auto &arg : args)
                for (unsigned mask = 0; mask < 5u; ++mask)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    stubs().effect = &listEffect;
                    const bool switched = mask == 4u;
                    const bool first = mask == 4u || (mask & 1u) != 0u, second = mask == 4u || (mask & 2u) != 0u;
                    put32(kData_Ptr_C01095_List_t147, kList);
                    if (first)
                        put32(kList + 8u, kObjA), listObject(kObjA, kTableA, 0x40u, 0x20, 0);
                    if (second)
                        put32(kList + 0xcu, kObjB), listObject(kObjB, kTableB, 0x40u, -0x40, 1);
                    if (switched)
                    {
                        put32(kList2 + 8u, kObjC);
                        listObject(kObjC, kTableC, 0x40u, 0x10, 2);
                        put32(kList2 + 0xcu, kObjD);
                        listObject(kObjD, kTableD, 0x40u, -8, 3);
                        g_listProbe.switchTo = kList2;
                    }
                    invoke<&Game_CallListedObjects_C01097>(env, guest, kAddr_Game_CallListedObjects_C01097, arg[0], arg[1]);
                    const auto &seen = stubs().seen;
                    const unsigned expectCalls = switched ? 2u : (first ? 1u : 0u) + (second ? 1u : 0u);
                    GA2T_CHECK(seen.size() == expectCalls);
                    if (seen.size() == expectCalls)
                    {
                        std::vector<uint32_t> objects, adjusts;
                        std::vector<unsigned> stubsExpected;
                        if (first)
                            objects.push_back(kObjA), adjusts.push_back(0x20u), stubsExpected.push_back(0u);
                        if (switched)
                            objects.push_back(kObjD), adjusts.push_back(static_cast<uint32_t>(-8)), stubsExpected.push_back(3u);
                        else if (second)
                            objects.push_back(kObjB), adjusts.push_back(static_cast<uint32_t>(-0x40)), stubsExpected.push_back(1u);
                        for (size_t i = 0; i < seen.size(); ++i)
                        {
                            const Seen &s = seen[i];
                            GA2T_CHECK(s.stub == stubsExpected[i]);
                            GA2T_CHECK(s.a0 == sx(objects[i] + adjusts[i]) && s.a1 == arg[0] && s.a2 == arg[1] && s.a3 == objects[i]);
                            GA2T_CHECK(s.sp == kStack - 0x30u - kCalloutGap);
                            GA2T_CHECK(s.frame[0] == pattern(16) && s.frame[1] == pattern(17) && s.frame[2] == pattern(18) &&
                                       s.frame[3] == pattern(19) && s.frame[4] == kReturn);
                        }
                    }
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW147CallListedObjects);

    // ------------------------------------------------------------------------------------------------------ C02010, C02120
    namespace
    {
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kLink = 0x300, kAlias = 0x2fc, kTail = 0x304, kClearA = 0x2f4, kClearB = 0x2f8, kClearC = 0x5ec, kFlag = 0x1f4,
                           kClearD = 0x1fc, kCheck1 = 0x364, kCheck2 = 0, kCount = 0x1d0, kSlot = 0x40, kFirst = 0x36c;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kLink = 0x344, kAlias = 0x340, kTail = 0x348, kClearA = 0x334, kClearB = 0x33c, kClearC = 0x648, kFlag = 0x22c,
                           kClearD = 0x234, kCheck1 = 0x3bc, kCheck2 = 0, kCount = 0x204, kSlot = 0x40, kFirst = 0x3c8;
#else
        constexpr uint32_t kLink = 0x364, kAlias = 0x360, kTail = 0x36c, kClearA = 0x354, kClearB = 0x35c, kClearC = 0x720, kFlag = 0x238,
                           kClearD = 0x240, kCheck1 = 0x184, kCheck2 = 0x3ec, kCount = 0x208, kSlot = 0x48, kFirst = 0x3f8;
#endif
        constexpr uint32_t kUnitSelf = 0x00900000u, kUnitOther = 0x00902000u, kUnitTable = 0x00904000u, kUnitSize = 0x800u;

        template <auto Fn>
        int unitCases(uint32_t entry)
        {
            EnvGuard guard;
            StubGuard147b stubGuard;
            const int before = counters().failures;
            struct Case
            {
                const char *name;
                bool link;
                uint32_t check1, check2;
                uint32_t count;
                uint32_t flag;
            };
            const Case cases[] = {
                {"no link", false, 1, 1, 5u, 0u},
                {"no link, flag set", false, 1, 1, 5u, 0x80000000u},
                {"link, first check zero", true, 0, 1, 5u, 3u},
                {"link, second check zero", true, 1, 0, 5u, 0u},
                {"link, count zero", true, 1, 1, 0u, 1u},
                {"link, count -1", true, 1, 1, 0xffffffffu, 0u},
                {"link, count most negative", true, 1, 1, 0x80000000u, 2u},
                {"link, count 1", true, 1, 1, 1u, 1u},
                {"link, count max", true, 1, 1, 0x7fffffffu, 0u},
                {"link, large check words", true, 0x80000000u, 0xffffffffu, 2u, 7u},
            };
            const uint32_t st = kData_RngState_7fd890;
            for (bool guest : {true, false})
                for (const Case &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    for (uint32_t o = 0; o < kUnitSize; o += 4u)
                    {
                        put32(kUnitSelf + o, 0x5a5a0000u + o);
                        put32(kUnitOther + o, 0x11110000u + o);
                    }
                    for (uint32_t i = 0; i < 0x210u; ++i)
                        put32(st + 4u * i, 0x01000000u * (i + 1u) + 0x35u * i);
                    put32(st, 5u);
                    const uint32_t draw = get32(st + 4u * 7u) >> 1;
                    put32(kUnitSelf + kLink, c.link ? kUnitOther : 0u);
                    put32(kUnitSelf + kFlag, c.flag);
                    put32(kUnitSelf + 8u, kUnitTable);
                    put16(kUnitTable + kSlot, static_cast<uint16_t>(-0x28));
                    put32(kUnitTable + kSlot + 4u, stubAddress(0));
                    put32(kUnitOther + kCheck1, c.check1);
                    if (kCheck2 != 0u)
                        put32(kUnitOther + kCheck2, c.check2);
                    put32(kUnitOther + kCount, c.count);
                    putFloat(kUnitSelf + kFirst, 1.0f);
                    putFloat(kUnitSelf + kFirst + 4u, 0.0f);
                    const std::vector<uint8_t> selfBefore = bytesAt(kUnitSelf, kUnitSize), otherBefore = bytesAt(kUnitOther, kUnitSize);
                    invoke<Fn>(env, guest, entry, gptr<void>(kUnitSelf));
                    const bool qualifies = c.link && c.check1 != 0u && (kCheck2 == 0u || c.check2 != 0u) && static_cast<int32_t>(c.count) > 0;
                    const auto &seen = stubs().seen;
                    GA2T_CHECK(seen.size() == (qualifies ? 1u : 0u));
                    std::vector<uint8_t> want = selfBefore;
                    const auto setWord = [&](uint32_t offset, uint32_t value) { std::memcpy(&want[offset], &value, 4); };
                    if (qualifies)
                    {
                        if (seen.size() == 1u)
                        {
                            GA2T_CHECK(seen[0].a0 == sx(kUnitSelf - 0x28u) && seen[0].a1 == kUnitSelf);
                            GA2T_CHECK(seen[0].sp == kStack - 0x10u - kCalloutGap && seen[0].frame[0] == kReturn);
                        }
                    }
                    else
                    {
                        setWord(kClearA, 0u);
                        setWord(kClearB, 0u);
                        setWord(kClearC, 0u);
                        setWord(kLink, kUnitSelf);
                        setWord(kAlias, kUnitSelf);
                        setWord(kClearD, 0u);
                        setWord(kTail, 0u);
                        if (c.flag != 0u)
                        {
                            // Game_RandomizeFloatPair: +1e-6 to the first float, (draw & 15) * 0.1 + 1.5 to the second; the generator advances
                            const float second = static_cast<float>(draw & 0xfu) * floatFrom(0x3dccccccu) + floatFrom(0x3fc00000u);
                            setWord(kFirst, bitsOf(1.0f + floatFrom(0x358637bdu)));
                            setWord(kFirst + 4u, bitsOf(second));
                            GA2T_CHECK(get32(st) == 6u);
                        }
                        else
                            GA2T_CHECK(get32(st) == 5u);
                    }
                    GA2T_CHECK(bytesAt(kUnitSelf, kUnitSize) == want);
                    GA2T_CHECK(bytesAt(kUnitOther, kUnitSize) == otherBefore);
                    GA2T_CHECK(get64(kStack - 0x10u) == kReturn); // frame (0x10): ra at +0
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
            return counters().failures - before;
        }
    }

    int runW147UnitVfunc10()
    {
        return unitCases<&CUnitOldCrest_vfn_10>(kAddr_CUnitOldCrest_vfn_10);
    }
    GA2T_REGISTER(runW147UnitVfunc10);

#if GA2_DISC_IS(EIGOU_1)
    int runW147UnitVfunc11()
    {
        return unitCases<&CUnitFriend_vfn_11>(kAddr_CUnitFriend_vfn_11);
    }
    GA2T_REGISTER(runW147UnitVfunc11);
#endif

    // ------------------------------------------------------------------------------------------------------ C02091
    namespace
    {
        // The handle world of C00090 (tests/w_t139_tests.cpp): the global handle table pointer, a table with the slots 4..7 holding nodes
        // 0, 2, empty and 3; queueing a node notifies its object once through stub 0 (argument object + 0x20).
        constexpr uint32_t kTab = 0x00a00000u, kFirstSlot = 0x00a10000u, kGen = 0x00a11000u, kVt = 0x00a22000u;
        constexpr uint32_t kObjects = 0x00a20000u, kNodes = 0x00a30000u;
        constexpr uint32_t objectOf(uint32_t i) { return kObjects + 0x100u * i; }
        constexpr uint32_t nodeOf(uint32_t i) { return kNodes + 0x100u * i; }
        constexpr uint32_t handleOf(uint32_t gen, uint32_t index) { return (gen << 16) | index; }
        constexpr uint32_t kHandleLeaf = handleOf(0x52u, 5u), kHandleLast = handleOf(0x54u, 7u);
        static_assert(kData_Word_C00090_HandleTable_t131 == kData_Ptr_C03487_Handles, "the same RA handle table pointer");

        void world()
        {
            put32(kData_Ptr_C03487_Handles, kTab);
            put32(kTab + 4u, kFirstSlot);
            put32(kTab + 8u, kFirstSlot + 32u);
            put32(kTab + 0x14u, kGen);
            put16(kVt + 0x18u, 0x20u);
            put32(kVt + 0x1cu, stubAddress(0));
            for (uint32_t i = 0; i < 4u; ++i)
            {
                put32(kFirstSlot + 4u * i, objectOf(i));
                put32(kGen + 4u * i, 0x40u + i);
                put32(objectOf(i) + 8u, kVt);
                put32(nodeOf(i) + 0x30u, ((0x40u + i) << 16) | i);
            }
            const uint32_t slotNode[4] = {nodeOf(0), nodeOf(2), 0u, nodeOf(3)};
            for (uint32_t i = 0; i < 4u; ++i)
            {
                put32(kFirstSlot + 4u * (4u + i), slotNode[i]);
                put32(kGen + 4u * (4u + i), 0x51u + i);
            }
            put32(nodeOf(0) + 0x10u, nodeOf(1));
            put32(nodeOf(1), nodeOf(2));
            put32(nodeOf(1) + 0x10u, nodeOf(3));
            stubs().results[0] = {0x55u};
        }
        std::vector<uint32_t> visited()
        {
            std::vector<uint32_t> order;
            for (const auto &s : stubs().seen)
                order.push_back(static_cast<uint32_t>(s.a0));
            return order;
        }
        void nodeObject(uint32_t address, uint32_t handle)
        {
            for (uint32_t o = 0; o < 0x60u; o += 4u)
                put32(address + o, 0x31310000u + o);
            put32(address + 0x30u, handle);
        }

#if GA2_FAMILY_IS(A)
        constexpr uint32_t kTreeA = 0x9f0, kTreeB = 0x9f4, kTimer = 0x9b4, kClear1 = 0x338, kClear2 = 0x9e8, kClear3 = 0x9b0, kClear4 = 0x5ec;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kTreeA = 0xae0, kTreeB = 0xae4, kTimer = 0xaa4, kClear1 = 0x378, kClear2 = 0xad8, kClear3 = 0xaa0, kClear4 = 0x648;
#else
        constexpr uint32_t kTreeA = 0xbe0, kTreeB = 0xbe4, kTimer = 0xba4, kClear1 = 0x398, kClear2 = 0xbd8, kClear3 = 0xba0, kClear4 = 0x720;
#endif
        constexpr uint32_t kTimerSelf = 0x00a50000u, kNodeObjA = 0x00a60000u, kNodeObjB = 0x00a61000u, kTimerSize = 0xc00u;
    }

    int runW147AdvanceUnitTimer()
    {
        EnvGuard guard;
        StubGuard147b stubGuard;
        const int before = counters().failures;
        struct Case
        {
            const char *name;
            uint32_t treeA, treeB; // handles of the node objects (0: the word is zero)
            float timer, dt;
        };
        const Case cases[] = {
            {"nothing queued, below the limit", 0u, 0u, 0.25f, 0.125f},
            {"first tree", kHandleLeaf, 0u, 0.0f, 0.0f},
            {"second tree", 0u, kHandleLast, 0.0f, 0.0f},
            {"both trees in order", kHandleLeaf, kHandleLast, 0.1f, 0.1f},
            {"sum exactly 0.5", 0u, 0u, 0.5f, 0.0f},
            {"sum one ulp above 0.5", 0u, 0u, 0.5f, floatFrom(0x33800000u)},
            {"large timer", kHandleLast, 0u, 10.0f, 0.0f},
            {"negative step", 0u, 0u, 0.75f, -0.5f},
            {"negative timer", 0u, 0u, -3.0f, 1.0f},
            {"above the limit after the step", kHandleLeaf, kHandleLast, 0.25f, 0.5f},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                world();
                nodeObject(kNodeObjA, c.treeA);
                nodeObject(kNodeObjB, c.treeB);
                for (uint32_t o = 0; o < kTimerSize; o += 4u)
                    put32(kTimerSelf + o, 0x7a7a0000u + o);
                put32(kTimerSelf + kTreeA, c.treeA != 0u ? kNodeObjA : 0u);
                put32(kTimerSelf + kTreeB, c.treeB != 0u ? kNodeObjB : 0u);
                putFloat(kTimerSelf + kTimer, c.timer);
                const std::vector<uint8_t> selfBefore = bytesAt(kTimerSelf, kTimerSize);
                invoke<&Game_AdvanceUnitTimer_C02091>(env, guest, kAddr_Game_AdvanceUnitTimer_C02091, gptr<void>(kTimerSelf), c.dt);
                std::vector<uint32_t> want;
                if (c.treeA == kHandleLeaf)
                    want.push_back(objectOf(2u) + 0x20u);
                if (c.treeA == kHandleLast)
                    want.push_back(objectOf(3u) + 0x20u);
                if (c.treeB == kHandleLeaf)
                    want.push_back(objectOf(2u) + 0x20u);
                if (c.treeB == kHandleLast)
                    want.push_back(objectOf(3u) + 0x20u);
                GA2T_CHECK(visited() == want);
                std::vector<uint8_t> image = selfBefore;
                const auto setWord = [&](uint32_t offset, uint32_t value) { std::memcpy(&image[offset], &value, 4); };
                if (c.treeA != 0u)
                    setWord(kTreeA, 0u);
                if (c.treeB != 0u)
                    setWord(kTreeB, 0u);
                const float timer = c.timer + c.dt;
                setWord(kTimer, bitsOf(timer));
                if (timer > 0.5f)
                {
                    setWord(kClear1, 0u);
                    setWord(kClear2, 0u);
                    setWord(kClear3, 0u);
                    setWord(kClear4, 0u);
                    setWord(kTimer, 0u);
                }
                GA2T_CHECK(bytesAt(kTimerSelf, kTimerSize) == image);
                // frame (0x20): s0 +0, ra +8, f20 (swc1) +0x10; C00090's frame lies below it
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == kReturn);
                GA2T_CHECK(get32(kStack - 0x10u) == bitsOf(floatFrom(0x3f000000u + 20u)));
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW147AdvanceUnitTimer);

    // ------------------------------------------------------------------------------------------------------ C03065
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    int runW147ReleaseHolderObjects()
    {
        EnvGuard guard;
        StubGuard147b stubGuard;
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFlagWord = 0x358u;
#else
        constexpr uint32_t kFlagWord = 0x338u;
#endif
        constexpr uint32_t kPool = 0x00b00000u, kPoolSize = 0x10000u;
        constexpr uint32_t kSelfObj = 0x00b20000u, kHolder = 0x00b21000u, kOwner = 0x00b22000u, kSentinel = 0x00b23000u,
                           kKeyObject = 0x00b24000u, kVtable = 0x00b25000u, kTarget = 0x00b26000u;
        struct Layout
        {
            uint32_t nodes[2], block1, block2;
        };
        // mask bit 0: the object word at +0x60 is set (its list node then matches); bit 1: the block word +0x8c is set; bit 2: +0x90.
        const auto layout = [&](unsigned mask) {
            seedHeap(kData_Heap_Default, kPool, kPoolSize);
            const auto allocate = [](uint32_t size) {
                return C00022(gptr<void>(kData_Heap_Default), size, 16u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
            };
            Layout l{{allocate(0x20u), allocate(0x30u)}, allocate(0x80u), allocate(0x60u)};
            for (uint32_t o = 0; o < 0x100u; o += 4u)
            {
                put32(kSelfObj + o, 0x6b6b0000u + o);
                put32(kOwner + o, 0x44440000u + o);
                put32(kTarget + o, 0x22220000u + o);
            }
            put32(kData_Ptr_C03065_Holder_t147, kHolder);
            put32(kHolder + 4u, kOwner);
            // the circular list embedded at +0x28 of the owner: node 0 holds the key object's address, node 1 another value
            put32(kOwner + 0x2cu, kSentinel);
            put32(kSentinel, l.nodes[0]);
            put32(kSentinel + 4u, l.nodes[1]);
            put32(l.nodes[0] + 0u, l.nodes[1]);
            put32(l.nodes[0] + 4u, kSentinel);
            put32(l.nodes[0] + 8u, kKeyObject);
            put32(l.nodes[1] + 0u, kSentinel);
            put32(l.nodes[1] + 4u, l.nodes[0]);
            put32(l.nodes[1] + 8u, 0x1234u);
            put32(kKeyObject + 0x1cu, kVtable);
            put16(kVtable + 8u, static_cast<uint16_t>(-0x10));
            put32(kVtable + 0xcu, stubAddress(0));
            put32(kSelfObj + 0x60u, (mask & 1u) != 0u ? kKeyObject : 0u);
            put32(kSelfObj + 0x8cu, (mask & 2u) != 0u ? l.block1 : 0u);
            put32(kSelfObj + 0x90u, (mask & 4u) != 0u ? l.block2 : 0u);
            put32(kSelfObj + 0x80u, kTarget);
            return l;
        };
        const auto heapImage = [&]() {
            std::vector<uint8_t> image = bytesAt(kData_Heap_Default - 0x100u, 0x300u);
            const std::vector<uint8_t> pool = bytesAt(kPool, kPoolSize + 0x40u);
            image.insert(image.end(), pool.begin(), pool.end());
            return image;
        };
        for (bool guest : {true, false})
            for (unsigned mask = 0; mask < 8u; ++mask)
            {
                std::vector<uint8_t> nativeHeap, oracleHeap, nativeOwner, oracleOwner;
                Layout l{};
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    l = layout(mask);
                    const std::vector<uint8_t> selfBefore = bytesAt(kSelfObj, 0x100u);
                    const uint64_t result = invoke<&Game_ReleaseHolderObjects_C03065>(env, guest, kAddr_Game_ReleaseHolderObjects_C03065,
                                                                                     gptr<void>(kSelfObj));
                    GA2T_CHECK(static_cast<int32_t>(result) == 1);
                    GA2T_CHECK(bytesAt(kSelfObj, 0x100u) == selfBefore); // the object itself is not written
                    GA2T_CHECK(get32(kTarget + kFlagWord) == 1u);
                    nativeHeap = heapImage();
                    nativeOwner = bytesAt(kOwner, 0x100u);
                    const auto &seen = stubs().seen;
                    GA2T_CHECK(seen.size() == ((mask & 1u) != 0u ? 1u : 0u));
                    if ((mask & 1u) != 0u && seen.size() == 1u)
                    {
                        GA2T_CHECK(seen[0].a0 == sx(kKeyObject - 0x10u) && seen[0].a1 == 3u);
                        GA2T_CHECK(seen[0].sp == kStack - 0x10u - kCalloutGap);
                        GA2T_CHECK(seen[0].frame[0] == pattern(16) && seen[0].frame[1] == kReturn);
                    }
                    // the list: node 0 (the key) is unlinked when the object word is set, node 1 stays
                    if ((mask & 1u) != 0u)
                        GA2T_CHECK(get32(kSentinel) == l.nodes[1] && get32(l.nodes[1] + 4u) == kSentinel);
                    else
                        GA2T_CHECK(get32(kSentinel) == l.nodes[0] && get32(l.nodes[1] + 4u) == l.nodes[0]);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
                {
                    // the listing's calls by hand in order on an identical layout: the unlink and release of the matching node, then the
                    // releases of the two blocks
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    const Layout g = layout(mask);
                    GA2T_CHECK(g.nodes[0] == l.nodes[0] && g.nodes[1] == l.nodes[1] && g.block1 == l.block1 && g.block2 == l.block2);
                    if ((mask & 1u) != 0u)
                    {
                        put32(kSentinel, get32(g.nodes[0]));
                        put32(g.nodes[1] + 4u, kSentinel);
                        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(g.nodes[0]), kData_File_Repalloc_2d9ed0, 0x86u);
                    }
                    if ((mask & 2u) != 0u)
                        (void)C00062(gptr<void>(g.block1));
                    if ((mask & 4u) != 0u)
                        (void)C00062(gptr<void>(g.block2));
                    oracleHeap = heapImage();
                    oracleOwner = bytesAt(kOwner, 0x100u);
                }
                GA2T_CHECK(nativeHeap == oracleHeap);
                GA2T_CHECK(nativeOwner == oracleOwner);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW147ReleaseHolderObjects);
#endif
}
GA2_END_DISC_NS
