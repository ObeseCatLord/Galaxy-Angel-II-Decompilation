// t141: art-free tests of C01856, C03050 and C04017 (src/game/w_t141_game.cpp). Each case runs as a guest entry (through the call-in
// thunk) and as a C++ call on synthetic guest memory; the callees are the real natives. Expected values come from the listings.
// g_env.ctx is restored on every path (EnvGuard / CtxScope).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t139.h"
#include "ga2/data_addr_wave_t141.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t127_support.h"
#include "w_t128_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;
    using ::t127test::CtxScope;
    using ::t127test::Range;
    using ::t127test::grab;
    using ::t127test::restore;

    namespace
    {
        std::vector<uint8_t> bytes141(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        // The handle table the queueing callee (C00090) looks nodes up in: a table whose slots are all empty, so nothing is queued and
        // the only effects of the callee are the words it clears itself.
        constexpr uint32_t kTab = 0x00900000u, kFirst = 0x00910000u, kGen = 0x00911000u;
        void emptyHandleTable()
        {
            for (uint32_t o = 0; o < 0x1450u; o += 4u)
                put32(kTab + o, 0u);
            for (uint32_t o = 0; o < 0x40u; o += 4u)
            {
                put32(kFirst + o, 0u);
                put32(kGen + o, 0u);
            }
            put32(kTab + 4u, kFirst);
            put32(kTab + 8u, kFirst + 32u);
            put32(kTab + 0x14u, kGen);
            put32(kData_Word_C00090_HandleTable_t131, kTab);
        }
    }

    // ---------------------------------------------------------------------------------------------- C01856
    int runW141QueueTableEntry()
    {
        EnvGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kGame = 0x00a20000u, kRecord = 0x00a21000u, kEntries = 0x00a22000u, kNode = 0x00a23000u, kOther = 0x00a24000u;
        // the state word of the game object: +0x448 (zettai, mugen-2), +0x4f0 (eigou-1), +0x450 (mugen-1, eigou-2)
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kState = 0x448u;
        constexpr bool kFrame20 = true;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kState = 0x4F0u;
        constexpr bool kFrame20 = false;
#else
        constexpr uint32_t kState = 0x450u;
        constexpr bool kFrame20 = false;
#endif
        struct Case
        {
            const char *name;
            uint32_t state;
            uint32_t first, second;
            uint64_t target;
            uint32_t wantFirst, wantSecond;
        };
        const std::vector<Case> cases = {
            {"first word matches the target", 2u, kNode, kOther, kNode, 0u, kOther},
            {"second word matches the target", 0u, kOther, kNode, kNode, kOther, 0u},
            {"no word matches", 3u, kOther, 0x00a25000u, kNode, kOther, 0x00a25000u},
            {"upper bits of the target set", 1u, kNode, kNode, 0x0000000100000000ull | kNode, kNode, kNode},
            {"zero-extended target against a high word", 2u, 0x80a23000u, 0x80a23000u, 0x0000000080a23000ull, 0x80a23000u, 0x80a23000u},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                emptyHandleTable();
                for (uint32_t o = 0; o < 0x600u; o += 4u)
                    put32(kGame + o, 0x13570000u + o);
                put32(kGame + kState, c.state);
                for (uint32_t o : {0x448u, 0x450u, 0x4F0u})
                    if (o != kState)
                        put32(kGame + o, (c.state + 1u) & 3u);
                put32(kData_Ptr_C01856_Game_t141, kGame);
                put32(kData_Ptr_C01856_Table_t141, kRecord);
                put32(kRecord + 0xCu, kEntries);
                for (uint32_t k = 0; k < 4u; ++k)
                    put32(kEntries + 4u * k, 0x00a30000u + 0x1000u * k);
                for (uint32_t o = 0; o < 0x40u; o += 4u)
                    put32(kNode + o, 0u);
                put32(kData_Word_C01845_First_t139, c.first);
                put32(kData_Word_C01845_Second_t139, c.second);
                const std::vector<uint8_t> gameBefore = bytes141(kGame, 0x600u), recordBefore = bytes141(kRecord, 0x10u),
                                           entriesBefore = bytes141(kEntries, 0x10u);
                invoke<&Game_QueueTableEntryIfGlobalWord_C01856>(env, guest, kAddr_Game_QueueTableEntryIfGlobalWord_C01856,
                                                                 static_cast<int64_t>(c.target));
                if (get32(kData_Word_C01845_First_t139) != c.wantFirst || get32(kData_Word_C01845_Second_t139) != c.wantSecond)
                    std::printf("t141 C01856 case '%s' words %08x %08x\n", c.name, get32(kData_Word_C01845_First_t139),
                                get32(kData_Word_C01845_Second_t139));
                GA2T_CHECK(get32(kData_Word_C01845_First_t139) == c.wantFirst);
                GA2T_CHECK(get32(kData_Word_C01845_Second_t139) == c.wantSecond);
                GA2T_CHECK(bytes141(kGame, 0x600u) == gameBefore && bytes141(kRecord, 0x10u) == recordBefore &&
                           bytes141(kEntries, 0x10u) == entriesBefore);
                if (kFrame20) // frame 0x20: s0 +0, s1 +8, ra +0x10
                    GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == kReturn);
                else // frame 0x10: ra +0
                    GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW141QueueTableEntry);

    // ---------------------------------------------------------------------------------------------- C03050
    int runW141QueueTreeAt58ThenState5()
    {
        EnvGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00a40000u, kRecord = 0x00a41000u, kTarget = 0x00a42000u, kTree = 0x00a43000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFlag = 0x3ECu, kCount = 0x208u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kFlag = 0x3BCu, kCount = 0x204u;
#else
        constexpr uint32_t kFlag = 0x364u, kCount = 0x1D0u;
#endif
        struct Case
        {
            const char *name;
            uint32_t state;
            bool hasRecord;
            uint32_t flag, count;
            bool proceeds;
        };
        const std::vector<Case> cases = {
            {"state already 5", 5u, true, 0u, 0u, false},
            {"state 5 with a busy record", 5u, true, 1u, 3u, false},
            {"no record", 0u, false, 7u, 7u, true},
            {"record without the flag", 1u, true, 0u, 5u, true},
            {"flag and positive count", 2u, true, 1u, 1u, false},
            {"flag and large positive count", 4u, true, 0x80000000u, 0x7fffffffu, false},
            {"flag and zero count", 3u, true, 2u, 0u, true},
            {"flag and negative count", 6u, true, 2u, 0xffffffffu, true},
            {"flag and most negative count", 0x80000005u, true, 2u, 0x80000000u, true},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                emptyHandleTable();
                for (uint32_t o = 0; o < 0x100u; o += 4u)
                    put32(kSelf + o, 0x2468ac00u + o);
                for (uint32_t o = 0; o < 0x400u; o += 4u)
                    put32(kRecord + o, 0x35790000u + o);
                for (uint32_t o = 0; o < 0x100u; o += 4u)
                    put32(kTarget + o, 0x46800000u + o);
                for (uint32_t o = 0; o < 0x40u; o += 4u)
                    put32(kTree + o, 0u);
                put32(kSelf + 0xA0u, c.state);
                put32(kSelf + 0x48u, c.hasRecord ? kRecord : 0u);
                put32(kSelf + 0x54u, kTarget);
                put32(kSelf + 0x58u, kTree);
                put32(kRecord + kFlag, c.flag);
                put32(kRecord + kCount, c.count);
                std::vector<uint8_t> self = bytes141(kSelf, 0x100u), target = bytes141(kTarget, 0x100u);
                const std::vector<uint8_t> recordBefore = bytes141(kRecord, 0x400u), treeBefore = bytes141(kTree, 0x40u);
                if (c.proceeds)
                {
                    const uint32_t five = 5u, zero = 0u;
                    std::memcpy(&self[0xA0], &five, 4);
                    std::memcpy(&self[0x58], &zero, 4); // C03054 clears the word it queued
                    std::memcpy(&target[0xD0], &zero, 4);
                }
                invoke<&Game_QueueTreeAt58ThenState5_C03050>(env, guest, kAddr_Game_QueueTreeAt58ThenState5_C03050, gptr<void>(kSelf));
                if (bytes141(kSelf, 0x100u) != self)
                    std::printf("t141 C03050 case '%s' self differs\n", c.name);
                GA2T_CHECK(bytes141(kSelf, 0x100u) == self);
                GA2T_CHECK(bytes141(kTarget, 0x100u) == target);
                GA2T_CHECK(bytes141(kRecord, 0x400u) == recordBefore && bytes141(kTree, 0x40u) == treeBefore);
                // frame (0x10): s0 +0, ra +8
                GA2T_CHECK(get64(kStack - 0x10u) == pattern(16) && get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW141QueueTreeAt58ThenState5);

    // ---------------------------------------------------------------------------------------------- C04017
    int runW141AdvHistoryMgrDtor()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Vtbl_CAdvHistoryMgr_t141 == 0x2d0000u + 0x6320u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Vtbl_CAdvHistoryMgr_t141 == 0x2f0000u + 0x2b38u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Vtbl_CAdvHistoryMgr_t141 == 0x2d0000u + 0x7e68u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Vtbl_CAdvHistoryMgr_t141 == 0x300000u + 0xd78u);
#else
        GA2T_CHECK(kData_Vtbl_CAdvHistoryMgr_t141 == 0x2f0000u + 0x3bf8u);
#endif
        constexpr uint32_t kBlock = 0x00a00000u, kBlockSize = 0x10000u, kSentinel = 0x1234abcdu;
        const std::vector<Range> ranges = {{kData_Heap_Default - 0x100u, 0x300u}, {kBlock, 0x1800u}, {0u, 0x80u}};
        const uint32_t flagSets[] = {0u, 1u, 2u, 3u, 0xfffffffeu, 0xffffffffu, 0xabcd0000u, 0xabcd0001u};
        for (uint32_t flags : flagSets)
            for (bool guest : {true, false})
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                seedHeap(kData_Heap_Default, kBlock, kBlockSize);
                const uint32_t self = C00022(gptr<void>(kData_Heap_Default), 0x50u, 0x10u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
                for (uint32_t i = 0; i < 17u; ++i)
                    put32(self + 4u * i, kSentinel);
                put32(self + 4u, 0u); // no heap blocks: the ring object of C04019 is the zero page
                put32(self + 8u, 0u);
                for (uint32_t o = 0; o < 0x80u; o += 4u)
                    put32(o, 0u);
                const auto start = grab(ranges);
                // the listing's order on the same image: vtable store, C04019(self), C00060(self) when bit 0 of flags is set
                put32(self, kData_Vtbl_CAdvHistoryMgr_t141);
                Game_ReleaseTwoHeapBlocksAfterRing_C04019(gptr<void>(self));
                if ((flags & 1u) != 0u)
                    (void)C00060(gptr<void>(self));
                const auto expected = grab(ranges);
                restore(ranges, start);
                invoke<&AdvMode_CAdvHistoryMgr_vfn_1>(env, guest, kAddr_AdvMode_CAdvHistoryMgr_vfn_1, gptr<void>(self), flags);
                GA2T_CHECK(grab(ranges) == expected);
                if ((flags & 1u) == 0u)
                {
                    GA2T_CHECK(get32(self) == kData_Vtbl_CAdvHistoryMgr_t141);
                    // frame (0x20): s0 +0, s1 +8, ra +0x10 (the heap release below may reuse the stack, so only without it)
                    GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == kReturn);
                }
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW141AdvHistoryMgrDtor);
}
GA2_END_DISC_NS
