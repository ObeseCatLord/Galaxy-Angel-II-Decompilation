// t139: art-free tests of the queue wrappers C00099, C02364, C02041, C03054, C01845, C01878, C01909 and of C04019
// (src/common/w_t139_common.cpp, src/game/w_t139_game.cpp). Each case runs as a guest entry (through the call-in thunk) and as a C++ call.
// The callees are the real natives on synthetic guest memory; queued nodes are observed through the object notification stub (stub 0),
// as in tests/w_t131_common_tests.cpp. Expected words come from the listings; the heap releases of C04019 are compared with the same
// calls made directly on an identical heap.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t139.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t128_support.h"

#include <cstdio>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;

    namespace
    {
        std::vector<uint8_t> bytes(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        // The object world of C06101 / C06102 / C00089: four objects whose handles (generation 0x40 + i, index i) are the first four slots of
        // the global RA handle table kTab; queueing a node notifies its object once (stub 0, argument object + 0x20) and flags it +0x3c = 2.
        // The table has eight slots: 4 .. 7 hold nodes for the handle lookups of C00090 (slot 4: node 0, slot 5: node 2, slot 6: empty,
        // slot 7: node 3; generations 0x51 + k).
        constexpr uint32_t kTab = 0x00900000u, kFirst = 0x00910000u, kGen = 0x00911000u, kVt = 0x00922000u;
        constexpr uint32_t kObjects = 0x00920000u, kNodes = 0x00930000u;
        constexpr uint32_t objectOf(uint32_t i) { return kObjects + 0x100u * i; }
        constexpr uint32_t nodeOf(uint32_t i) { return kNodes + 0x100u * i; }
        static_assert(kData_Word_C00090_HandleTable_t131 == kData_Ptr_C03487_Handles, "the same RA handle table pointer");

        void world()
        {
            put32(kData_Ptr_C03487_Handles, kTab);
            put32(kTab + 4u, kFirst);
            put32(kTab + 8u, kFirst + 32u);
            put32(kTab + 0x14u, kGen);
            for (uint32_t o = 0x1430u; o < 0x143cu; o += 4u)
                put32(kTab + o, 0u);
            put16(kVt + 0x18u, 0x20u);
            put32(kVt + 0x1cu, stubAddress(0));
            for (uint32_t i = 0; i < 4u; ++i)
            {
                put32(kFirst + 4u * i, objectOf(i));
                put32(kGen + 4u * i, 0x40u + i);
                put32(objectOf(i) + 0x3cu, 0u);
                put32(objectOf(i) + 8u, kVt);
                put32(nodeOf(i) + 0x3cu, 0u);
                put32(nodeOf(i) + 0x30u, ((0x40u + i) << 16) | i);
                put32(nodeOf(i), 0u);
                put32(nodeOf(i) + 0x10u, 0u);
                put32(nodeOf(i) + 0x1cu, 0u);
            }
            const uint32_t slotNode[4] = {nodeOf(0), nodeOf(2), 0u, nodeOf(3)};
            for (uint32_t i = 0; i < 4u; ++i)
            {
                put32(kFirst + 4u * (4u + i), slotNode[i]);
                put32(kGen + 4u * (4u + i), 0x51u + i);
            }
            // tree: node 0 (root) -> children n1, n2 (chain by +0); n1 -> child n3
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
        std::vector<uint32_t> visitsOf(std::initializer_list<uint32_t> nodes)
        {
            std::vector<uint32_t> out;
            for (uint32_t n : nodes)
                out.push_back(objectOf(n) + 0x20u);
            return out;
        }
        void links(uint32_t entryAddress, std::initializer_list<uint32_t> nodes)
        {
            uint32_t slot = entryAddress;
            for (uint32_t n : nodes)
            {
                put32(slot, nodeOf(n) + 0x1cu);
                slot = nodeOf(n) + 0x1cu;
            }
            put32(slot, 0u);
        }
        constexpr uint32_t handleOf(uint32_t gen, uint32_t index) { return (gen << 16) | index; }
        // handles of C00090's table (slots 4 .. 7) and the objects they queue (tree of node 0: {3, 1, 2, 0}; node 2: {2}; node 3: {3})
        constexpr uint32_t kHandleRoot = handleOf(0x51u, 4u), kHandleLeaf = handleOf(0x52u, 5u), kHandleLast = handleOf(0x54u, 7u);
        constexpr uint32_t kHandleEmpty = handleOf(0x53u, 6u);

        // a node object (the argument of C00090: handle word +0x30)
        constexpr uint32_t kSelf = 0x00880000u, kNodeObj = 0x00950000u, kHolder = 0x00960000u;
        void nodeObject(uint32_t addr, uint32_t handle)
        {
            for (uint32_t o = 0; o < 0x60u; o += 4u)
                put32(addr + o, 0x31310000u + o);
            put32(addr + 0x30u, handle);
        }

        struct HandleCase
        {
            const char *name;
            uint32_t handle;
            std::vector<uint32_t> expect;
        };
        const std::vector<HandleCase> kHandleCases = {
            {"slot with the root of the tree", kHandleRoot, {3u, 1u, 2u, 0u}},
            {"slot with a leaf", kHandleLeaf, {2u}},
            {"slot with the last node", kHandleLast, {3u}},
            {"empty slot", kHandleEmpty, {}},
            {"generation mismatch", handleOf(0x77u, 4u), {}},
            {"handle 0", 0u, {}},
        };
        void checkVisits(const char *what, const char *name, const std::vector<uint32_t> &expect)
        {
            std::vector<uint32_t> want;
            for (uint32_t n : expect)
                want.push_back(objectOf(n) + 0x20u);
            if (visited() != want)
                std::printf("t139 %s case '%s' visited %zu\n", what, name, visited().size());
            GA2T_CHECK(visited() == want);
        }
    }

    // ---------------------------------------------------------------------------------------------- C00099
    int runW139QueueAllNodeLists()
    {
        EnvGuard guard;
        struct StubReset139
        {
            ~StubReset139() { stubs().reset(); }
        } stubReset139;
        const int before = counters().failures;
        for (bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return counters().failures - before;
            env.prepare();
            world();
            // 0x100 entries of 12 bytes from +0x30: 0 -> [n0], 1 -> [n1, n2], 0xff -> [n3], the others empty
            for (uint32_t o = 0; o < 0x30u + 0x100u * 12u + 0x20u; o += 4u)
                put32(kSelf + o, 0u);
            links(kSelf + 0x30u, {0u});
            links(kSelf + 0x3cu, {1u, 2u});
            links(kSelf + 0x30u + 0xffu * 12u, {3u});
            invoke<&Common_QueueAllNodeLists_C00099>(env, guest, kAddr_Common_QueueAllNodeLists_C00099, gptr<void>(kSelf));
            GA2T_CHECK(visited() == visitsOf({0u, 1u, 2u, 3u}));
            GA2T_CHECK(get32(kSelf + 0x30u) == nodeOf(0) + 0x1cu);
            // the wrapper's frame (0x10): ra at +0; C06101's frame (0x20, below C00100's 0x20) holds s0 .. s2 and the caller's ra
            GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
            GA2T_CHECK(get64(kStack - 0x20u) == kReturn); // C00100's frame (0x20): ra at +0x10
            GA2T_CHECK(get64(kStack - 0x50u) == pattern(16) && get64(kStack - 0x48u) == pattern(17) && get64(kStack - 0x40u) == pattern(18) &&
                       get64(kStack - 0x38u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW139QueueAllNodeLists);

    // ---------------------------------------------------------------------------------------------- C02364
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2) // the cluster does not exist on these discs
    int runW139QueueTreeWrapper()
    {
        EnvGuard guard;
        struct StubReset139
        {
            ~StubReset139() { stubs().reset(); }
        } stubReset139;
        const int before = counters().failures;
        for (bool guest : {true, false})
            for (const HandleCase &c : kHandleCases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                world();
                nodeObject(kNodeObj, c.handle);
                const std::vector<uint8_t> objBefore = bytes(kNodeObj, 0x60u);
                invoke<&Game_QueueTreeOfWord30Wrapper_C02364>(env, guest, kAddr_Game_QueueTreeOfWord30Wrapper_C02364, gptr<void>(kNodeObj));
                checkVisits("C02364", c.name, c.expect);
                GA2T_CHECK(bytes(kNodeObj, 0x60u) == objBefore);
                // the wrapper's frame (0x10): ra at +0; C00090's frame (0x30 below): handle words +0 / +4, s0 +0x10, s1 +0x18, s2 +0x20, ra +0x28
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(get32(kStack - 0x40u) == c.handle && get32(kStack - 0x3cu) == c.handle);
                GA2T_CHECK(get64(kStack - 0x30u) == pattern(16) && get64(kStack - 0x28u) == pattern(17) && get64(kStack - 0x20u) == pattern(18) &&
                           get64(kStack - 0x18u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW139QueueTreeWrapper);
#endif

    // ---------------------------------------------------------------------------------------------- C02041, C03054
    namespace
    {
        // C02041 (word +0x5c) and C03054 (word +0x58): the word holds the node object; set it is queued and cleared, zero does nothing.
        template <auto Fn>
        int holderCases(uint32_t entry, uint32_t offset, const char *what)
        {
            EnvGuard guard;
        struct StubReset139
        {
            ~StubReset139() { stubs().reset(); }
        } stubReset139;
            const int before = counters().failures;
            for (bool guest : {true, false})
            {
                for (const HandleCase &c : kHandleCases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    world();
                    nodeObject(kNodeObj, c.handle);
                    for (uint32_t o = 0; o < 0x80u; o += 4u)
                        put32(kHolder + o, 0x7a7a0000u + o);
                    put32(kHolder + offset, kNodeObj);
                    const std::vector<uint8_t> objBefore = bytes(kNodeObj, 0x60u);
                    std::vector<uint8_t> holder = bytes(kHolder, 0x80u);
                    std::memset(&holder[offset], 0, 4); // the only change: the word is cleared
                    invoke<Fn>(env, guest, entry, gptr<void>(kHolder));
                    checkVisits(what, c.name, c.expect);
                    GA2T_CHECK(bytes(kNodeObj, 0x60u) == objBefore);
                    GA2T_CHECK(bytes(kHolder, 0x80u) == holder);
                    // frame (0x10): s0 +0, ra +8; C00090's frame below it
                    GA2T_CHECK(get64(kStack - 0x10u) == pattern(16) && get64(kStack - 8u) == kReturn);
                    GA2T_CHECK(get32(kStack - 0x40u) == c.handle && get32(kStack - 0x3cu) == c.handle);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
                // word zero: nothing happens
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                world();
                nodeObject(kNodeObj, kHandleRoot);
                for (uint32_t o = 0; o < 0x80u; o += 4u)
                    put32(kHolder + o, 0x7a7a0000u + o);
                put32(kHolder + offset, 0u);
                const std::vector<uint8_t> holder = bytes(kHolder, 0x80u);
                invoke<Fn>(env, guest, entry, gptr<void>(kHolder));
                GA2T_CHECK(visited().empty());
                GA2T_CHECK(bytes(kHolder, 0x80u) == holder);
                GA2T_CHECK(get64(kStack - 0x10u) == pattern(16) && get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
            return counters().failures - before;
        }
    }

    int runW139QueueTreeAt5C()
    {
        return holderCases<&Game_QueueTreeAt5CAndClear_C02041>(kAddr_Game_QueueTreeAt5CAndClear_C02041, 0x5Cu, "C02041");
    }
    GA2T_REGISTER(runW139QueueTreeAt5C);

    int runW139QueueTreeAt58()
    {
        return holderCases<&Game_QueueTreeAt58AndClear_C03054>(kAddr_Game_QueueTreeAt58AndClear_C03054, 0x58u, "C03054");
    }
    GA2T_REGISTER(runW139QueueTreeAt58);

    // ---------------------------------------------------------------------------------------------- C01845
    int runW139QueueTreeIfGlobalWord()
    {
        EnvGuard guard;
        struct StubReset139
        {
            ~StubReset139() { stubs().reset(); }
        } stubReset139;
        const int before = counters().failures;
        constexpr uint32_t kOther = 0x00951000u;
        struct Case
        {
            const char *name;
            uint32_t first, second;
            uint64_t a1;
            std::vector<uint32_t> expect;
            uint32_t wantFirst, wantSecond;
        };
        const std::vector<Case> cases = {
            {"first matches", kNodeObj, kOther, kNodeObj, {3u, 1u, 2u, 0u}, 0u, kOther},
            {"second matches", kOther, kNodeObj, kNodeObj, {3u, 1u, 2u, 0u}, kOther, 0u},
            {"both match: only the first is cleared", kNodeObj, kNodeObj, kNodeObj, {3u, 1u, 2u, 0u}, 0u, kNodeObj},
            {"neither matches", kOther, 0x00952000u, kNodeObj, {}, kOther, 0x00952000u},
            {"upper bits of a1 set: no match", kNodeObj, kNodeObj, 0x0000000100000000ull | kNodeObj, {}, kNodeObj, kNodeObj},
            {"zero-extended high word against the sign-extended word", 0x80000010u, 0x80000010u, 0x0000000080000010ull, {}, 0x80000010u, 0x80000010u},
            {"zero a1 and zero words", 0u, 0u, 0u, {}, 0u, 0u},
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
                nodeObject(kNodeObj, kHandleRoot);
                put32(0x30u, 0u); // the node object at address 0 (zero a1): handle 0
                put32(kData_Word_C01845_First_t139, c.first);
                put32(kData_Word_C01845_Second_t139, c.second);
                const std::vector<uint8_t> objBefore = bytes(kNodeObj, 0x60u);
                invoke<&Game_QueueTreeIfGlobalWord_C01845>(env, guest, kAddr_Game_QueueTreeIfGlobalWord_C01845, int64_t{0x1234567800000000ll},
                                                           static_cast<int64_t>(c.a1));
                checkVisits("C01845", c.name, c.expect);
                GA2T_CHECK(get32(kData_Word_C01845_First_t139) == c.wantFirst);
                GA2T_CHECK(get32(kData_Word_C01845_Second_t139) == c.wantSecond);
                GA2T_CHECK(bytes(kNodeObj, 0x60u) == objBefore);
                GA2T_CHECK(get64(kStack - 0x10u) == pattern(16) && get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW139QueueTreeIfGlobalWord);

    // ---------------------------------------------------------------------------------------------- C01878
    int runW139QueueTreesOfKind9D()
    {
        EnvGuard guard;
        struct StubReset139
        {
            ~StubReset139() { stubs().reset(); }
        } stubReset139;
        const int before = counters().failures;
        constexpr uint32_t kNodeA = 0x00970000u, kNodeB = 0x00971000u, kNodeC = 0x00972000u;
        struct Case
        {
            const char *name;
            uint64_t self;
            uint32_t head, kindA, kindB, kindC;
            std::vector<uint32_t> expect;
        };
        const std::vector<Case> cases = {
            {"two of three nodes match", kHolder, kNodeA, 0x9Du, 0x12u, 0x9Du, {2u, 3u}},
            {"none matches", kHolder, kNodeA, 0x8000009Du, 0x9Cu, 0x9Eu, {}},
            {"only the last matches", kHolder, kNodeA, 0u, 0u, 0x9Du, {3u}},
            {"empty list", kHolder, 0u, 0x9Du, 0x9Du, 0x9Du, {}},
            {"self zero", 0u, kNodeA, 0x9Du, 0x9Du, 0x9Du, {}},
            {"upper bits of self set", 0x0000000300000000ull | kHolder, kNodeA, 0x9Du, 0x12u, 0x9Du, {2u, 3u}},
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
                for (uint32_t o = 0; o < 0x40u; o += 4u)
                    put32(kHolder + o, 0x6b6b0000u + o);
                put32(kHolder + 0x10u, c.head);
                nodeObject(kNodeA, kHandleLeaf);
                nodeObject(kNodeB, kHandleRoot);
                nodeObject(kNodeC, kHandleLast);
                put32(kNodeA, kNodeB);
                put32(kNodeB, kNodeC);
                put32(kNodeC, 0u);
                put32(kNodeA + 0x34u, c.kindA);
                put32(kNodeB + 0x34u, c.kindB);
                put32(kNodeC + 0x34u, c.kindC);
                const std::vector<uint8_t> memBefore = bytes(kHolder, 0x40u);
                const std::vector<uint8_t> aBefore = bytes(kNodeA, 0x60u), bBefore = bytes(kNodeB, 0x60u), cBefore = bytes(kNodeC, 0x60u);
                invoke<&Game_QueueTreesOfKind9D_C01878>(env, guest, kAddr_Game_QueueTreesOfKind9D_C01878, c.self);
                checkVisits("C01878", c.name, c.expect);
                GA2T_CHECK(bytes(kHolder, 0x40u) == memBefore);
                GA2T_CHECK(bytes(kNodeA, 0x60u) == aBefore && bytes(kNodeB, 0x60u) == bBefore && bytes(kNodeC, 0x60u) == cBefore);
                // frame (0x20): s0 +0, s1 +8, ra +0x10
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW139QueueTreesOfKind9D);

    // ---------------------------------------------------------------------------------------------- C01909
    namespace
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kFlag = 0x1FCu, kClear = 0x234u, kDst = 0x1F0u, kSrcWord = 0x19Cu, kFloats = 0x1F4u, kDone = 0x208u, kQueue = 0x238u;
#else
        constexpr uint32_t kFlag = 0x20Cu, kClear = 0x244u, kDst = 0x200u, kSrcWord = 0x1A0u, kFloats = 0x204u, kDone = 0x218u, kQueue = 0x264u;
#endif
        constexpr uint32_t kCountAt = 0x17Cu;
        constexpr uint32_t kMatObj = 0x00980000u, kMatSrc = 0x00981000u, kMatDst = 0x00982000u, kMatFloats = 0x00983000u, kMatSize = 0x300u;
    }

    int runW139ResetMatrixListAndQueue()
    {
        EnvGuard guard;
        struct StubReset139
        {
            ~StubReset139() { stubs().reset(); }
        } stubReset139;
        const int before = counters().failures;
        struct Case
        {
            const char *name;
            uint32_t flag;
            int32_t count;
            uint32_t srcOffset, dstOffset; // added to the (aligned) buffers: lq / sq ignore the low four bits
            uint32_t queue;
            bool alias; // the float table starts at the count word: its first store zeroes the count after the compare read it
            std::vector<uint32_t> expect;
        };
        const std::vector<Case> cases = {
            {"three matrices", 1u, 3, 0u, 0u, 0u, false, {}},
            {"unaligned buffers", 0xffu, 2, 4u, 8u, 0u, false, {}},
            {"count 1", 1u, 1, 0u, 0u, 0u, false, {}},
            {"count 0", 1u, 0, 0u, 0u, 0u, false, {}},
            {"negative count", 1u, -5, 0u, 0u, 0u, false, {}},
            {"flag clear", 0u, 3, 0u, 0u, 0u, false, {}},
            {"queued after the loop", 1u, 2, 0u, 0u, 0x40u, false, {3u, 1u, 2u, 0u}},
            {"flag clear, still queued", 0u, 2, 0u, 0u, 1u, false, {3u, 1u, 2u, 0u}},
            {"count re-read before the delay slot store", 1u, 3, 0u, 0u, 0u, true, {}},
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
                for (uint32_t o = 0; o < kMatSize; o += 4u)
                    put32(kMatObj + o, 0x5a5a0000u + o);
                for (uint32_t o = 0; o < 0x40u * 4u; o += 4u)
                    put32(kMatSrc + o, 0xc0de0000u + o); // the matrix and what follows it
                for (uint32_t o = 0; o < 0x200u; o += 4u)
                {
                    put32(kMatDst + o, 0xd5d50000u + o);
                    put32(kMatFloats + o, 0xf1f10000u + o);
                }
                put32(kMatObj + 0x30u, kHandleRoot); // the handle word C00090 reads when self is queued
                put32(kMatObj + kCountAt, static_cast<uint32_t>(c.count));
                put32(kMatObj + kFlag, c.flag);
                put32(kMatObj + kDst, kMatDst + c.dstOffset);
                put32(kMatObj + kSrcWord, kMatSrc + c.srcOffset);
                const uint32_t floats = c.alias ? kMatObj + kCountAt : kMatFloats;
                put32(kMatObj + kFloats, floats);
                put32(kMatObj + kQueue, c.queue);
                const std::vector<uint8_t> objBefore = bytes(kMatObj, kMatSize);
                const std::vector<uint8_t> dstBefore = bytes(kMatDst, 0x200u), floatsBefore = bytes(kMatFloats, 0x200u);
                invoke<&Game_ResetMatrixListAndQueue_C01909>(env, guest, kAddr_Game_ResetMatrixListAndQueue_C01909, gptr<void>(kMatObj));

                // expected images from the listing
                std::vector<uint8_t> wantObj = objBefore, wantDst = dstBefore, wantFloats = floatsBefore;
                const auto setWord = [](std::vector<uint8_t> &image, uint32_t at, uint32_t value) { std::memcpy(&image[at], &value, 4); };
                if (c.flag != 0u)
                {
                    setWord(wantObj, kFlag, 0u);
                    setWord(wantObj, kClear, 0u);
                    uint32_t passes = c.count > 0 ? static_cast<uint32_t>(c.count) : 0u;
                    if (c.alias && passes > 1u)
                        passes = 2u; // pass 0 zeroes the count word; pass 1 compares against it: 2 < 0 is false
                    for (uint32_t i = 0; i < passes; ++i)
                    {
                        const uint32_t srcBase = (kMatSrc + c.srcOffset) & ~15u;
                        const uint32_t dstBase = (kMatDst + c.dstOffset + 0x40u * i) & ~15u;
                        std::memcpy(&wantDst[dstBase - kMatDst], mem(srcBase), 0x40u);
                        if (c.alias)
                            setWord(wantObj, kCountAt + 4u * i, 0u);
                        else
                            setWord(wantFloats, 4u * i, 0u);
                    }
                    setWord(wantObj, kDone, 0u);
                }
                if (c.alias)
                    GA2T_CHECK(c.flag != 0u && c.count >= 2);
                GA2T_CHECK(bytes(kMatObj, kMatSize) == wantObj);
                GA2T_CHECK(bytes(kMatDst, 0x200u) == wantDst);
                GA2T_CHECK(bytes(kMatFloats, 0x200u) == wantFloats);
                checkVisits("C01909", c.name, c.expect);
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn); // frame (0x10): ra at +0
                if (c.flag != 0u && c.count > 0 && c.queue == 0u)
                {
                    // t0 .. t3 hold the last copied quadword of the matrix (the original leaves lq's registers)
                    const uint32_t srcBase = (kMatSrc + c.srcOffset) & ~15u;
                    for (unsigned q = 0; q < 4u; ++q)
                    {
                        uint64_t lo = 0;
                        std::memcpy(&lo, mem(srcBase + 0x10u * q), 8);
                        GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[8 + q])) == lo);
                    }
                }
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW139ResetMatrixListAndQueue);

    // ---------------------------------------------------------------------------------------------- C04019
    int runW139ReleaseTwoHeapBlocksAfterRing()
    {
        EnvGuard guard;
        struct StubReset139
        {
            ~StubReset139() { stubs().reset(); }
        } stubReset139;
        const int before = counters().failures;
        constexpr uint32_t kPool = 0x00a00000u, kPoolSize = 0x10000u, kSelfObj = 0x00b10000u;
        const auto heapImage = [&]() {
            std::vector<uint8_t> image = bytes(kData_Heap_Default - 0x100u, 0x300u);
            const std::vector<uint8_t> pool = bytes(kPool, kPoolSize + 0x40u);
            image.insert(image.end(), pool.begin(), pool.end());
            return image;
        };
        struct Blocks
        {
            uint32_t first, second;
        };
        // self (0x40 bytes): the word +4 is the ring object of C04021 (its words +0x24 .. +0x38 are zero: nothing used, no change) and the
        // block of C00060; the word +8 is the block of C00062. bit 0 of the mask nulls +4, bit 1 nulls +8.
        const auto layout = [&](uint32_t nullMask) {
            seedHeap(kData_Heap_Default, kPool, kPoolSize);
            const auto allocate = [](uint32_t size) {
                return C00022(gptr<void>(kData_Heap_Default), size, 16u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
            };
            Blocks b{allocate(0x80u), allocate(0x60u)};
            for (uint32_t o = 0; o < 0x80u; o += 4u)
                put32(b.first + o, 0u); // the ring: used (+0x38) = 0
            for (uint32_t o = 0; o < 0x40u; o += 4u)
                put32(kSelfObj + o, 0x55aa0000u + o);
            put32(kSelfObj + 4u, (nullMask & 1u) != 0u ? 0u : b.first);
            put32(kSelfObj + 8u, (nullMask & 2u) != 0u ? 0u : b.second);
            if ((nullMask & 1u) != 0u)
                for (uint32_t o = 0x20u; o < 0x40u; o += 4u)
                    put32(o, 0u); // the ring object at address 0 for a null word: nothing used
            return b;
        };
        for (bool guest : {true, false})
            for (uint32_t mask = 0; mask < 4u; ++mask)
            {
                std::vector<uint8_t> nativeHeap, oracleHeap;
                Blocks b{};
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    b = layout(mask);
                    std::vector<uint8_t> self = bytes(kSelfObj, 0x40u);
                    const uint32_t zero = 0u;
                    std::memcpy(&self[0x10], &zero, 4); // C04021 clears +0x10
                    if ((mask & 1u) == 0u)
                        std::memcpy(&self[4], &zero, 4);
                    if ((mask & 2u) == 0u)
                        std::memcpy(&self[8], &zero, 4);
                    invoke<&Game_ReleaseTwoHeapBlocksAfterRing_C04019>(env, guest, kAddr_Game_ReleaseTwoHeapBlocksAfterRing_C04019,
                                                                       gptr<void>(kSelfObj));
                    nativeHeap = heapImage();
                    GA2T_CHECK(bytes(kSelfObj, 0x40u) == self);
                    // frame (0x20): s0 +0, s1 +8, ra +0x10
                    GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == kReturn);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
                {
                    // the listing's releases in order on an identical heap: C00060 of the word +4, then C00062 of the word +8
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    const Blocks g = layout(mask);
                    GA2T_CHECK(g.first == b.first && g.second == b.second);
                    if ((mask & 1u) == 0u)
                        (void)C00060(gptr<void>(g.first));
                    if ((mask & 2u) == 0u)
                        (void)C00062(gptr<void>(g.second));
                    oracleHeap = heapImage();
                }
                GA2T_CHECK(nativeHeap == oracleHeap);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW139ReleaseTwoHeapBlocksAfterRing);
}
GA2_END_DISC_NS
