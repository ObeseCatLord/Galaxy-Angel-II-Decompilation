// t127 (part A): art-free tests of C01730, C03689, C03969 and C04067 (src/game/w_t127_game.cpp). Each case runs as a guest entry
// (call-in thunk, registers set) and as a C++ call. Callees that are native run for real on synthetic guest memory; the expected
// values are written from the listings (what the callee leaves is taken from separate runs of the callees where it is a whole heap).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t103.h"
#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t122.h"
#include "ga2/data_addr_wave_t127.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t84.h"
#include "w_t127_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t127test;

    namespace
    {
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
        void checkAddresses()
        {
            // the listings' lui / addiu (lw) pairs, per disc
#if GA2_DISC_IS(ZETTAI)
            GA2T_CHECK(kData_Ptr_C01730_Table_t127 == 0x2d0000u - 0x3590u && kData_Word_2b64c0_t127 == 0x2b0000u + 0x64c0u &&
                       kData_Word_C04067_Handle_t127 == 0x7f0000u - 0x4660u);
#elif GA2_DISC_IS(MUGEN_1)
            GA2T_CHECK(kData_Ptr_C01730_Table_t127 == 0x2f0000u - 0x7040u && kData_Word_2b64c0_t127 == 0x2d0000u + 0x29c0u &&
                       kData_Word_C04067_Handle_t127 == 0x510000u - 0x6b40u);
#elif GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(kData_Ptr_C01730_Table_t127 == 0x2d0000u - 0x1a70u && kData_Word_2b64c0_t127 == 0x2b0000u + 0x7fc0u &&
                       kData_Word_C04067_Handle_t127 == 0x7f0000u - 0x29d0u);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(kData_Ptr_C01730_Table_t127 == 0x2f0000u + 0x7074u && kData_Word_2b64c0_t127 == 0x2e0000u + 0xa40u &&
                       kData_Word_C04067_Handle_t127 == 0x510000u + 0x7d50u);
#else
            GA2T_CHECK(kData_Ptr_C01730_Table_t127 == 0x2f0000u - 0x5f90u && kData_Word_2b64c0_t127 == 0x2d0000u + 0x3a40u &&
                       kData_Word_C04067_Handle_t127 == 0x510000u - 0x56c0u);
#endif
        }
    }

    // ------------------------------------------------------------------------------------------------ C01730
    int runW127ReleaseGlobalTable()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        checkAddresses();
        constexpr uint32_t kSelf = 0x00900000u, kRecord = 0x00940000u;
        for (bool guest : {true, false})
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return report(__func__, before, checks0);
            env.prepare();
            put32(kData_Ptr_C01730_Table_t127, kSelf);
            put32(kSelf + 0x144u, stubAddress(0));
            put32(kSelf + 0x148u, 0xcafe0148u);
            // four entries (0..3), all with a record and a nonzero first word, no slot id: only 0..2 are released
            for (uint32_t n = 0; n < 4u; ++n)
            {
                const uint32_t e = kSelf + 0x38u * n;
                put32(e + 0x10u, kRecord + 0x40u * n);
                put32(e + 0x14u, 1u);
                put32(e + 0x18u, 0x18181818u);
                put32(e + 0x1cu, 0x00000a00u + n);
                put32(e + 0x2cu, 0u);
                put32(e + 0x20u, 0x80000030u + n);
            }
            stubs().results[0] = {1u, 2u, 3u};
            const uint64_t got = invoke<&Game_ReleaseFirstThreeEntriesOfGlobal_C01730>(env, guest, kAddr_Game_ReleaseFirstThreeEntriesOfGlobal_C01730);
            const auto &seen = stubs().seen;
            GA2T_CHECK(got == 0u && seen.size() == 3u);
            for (uint32_t n = 0; n < 3u && n < seen.size(); ++n)
            {
                GA2T_CHECK(seen[n].a1 == 3u && seen[n].a2 == sx(0x00000a00u + n) && seen[n].a3 == sx(0x80000030u + n));
                const uint32_t e = kSelf + 0x38u * n;
                GA2T_CHECK(get32(e + 0x10u) == 0u && get32(e + 0x14u) == 0u && get32(e + 0x18u) == 0u);
                GA2T_CHECK(get32(e + 0x1cu) == 0x00000b00u + n);
            }
            GA2T_CHECK(get32(kSelf + 0x38u * 3u + 0x10u) == kRecord + 0xc0u && get32(kSelf + 0x38u * 3u + 0x14u) == 1u);
            // C01730's frame: ra at +0; C01823's frame (0x20) below it: s0, s1, ra
            GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
            GA2T_CHECK(get64(kStack - 0x30u) == pattern(16) && get64(kStack - 0x28u) == pattern(17) && get64(kStack - 0x20u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW127ReleaseGlobalTable);

    // ------------------------------------------------------------------------------------------------ C03689
    namespace
    {
        constexpr uint32_t kHolder = 0x00901000u, kOwner = 0x00900400u, kTree = kOwner + 4u, kHeader = 0x00910000u, kBlock = 0x00a00000u,
                           kBlockSize = 0x10000u, kObject = 0x00920000u, kVtable = 0x00921000u, kDefaultBlock = 0x00b00000u;
        const std::vector<Range> &treeRanges()
        {
            static const std::vector<Range> r = {{0x00900000u, 0x2000u}, {kHeader, 0x40u}, {kBlock, 0x1800u}, {kObject, 0x40u}, {kDefaultBlock, 0x1800u},
                                                 {kData_Heap_Default - 0x100u, 0x300u}, {kData_RepallocHeap_2b6420 - 0xa0u, 0x100u},
                                                 {kData_Ptr_2b6640_t122, 4u}};
            return r;
        }
        // The mode object (a default-heap block of 0x40 bytes, word +0x10 = kObject) and the tree of the owner [[2b6640] + 4] with one
        // node mapping kObject (found) or another object (not found); the mapped object's virtual slot is stub 0.
        uint32_t buildTreeWorld(bool found)
        {
            constexpr uint32_t kHeap = kData_RepallocHeap_2b6420;
            seedHeap(kHeap, kBlock, kBlockSize);
            seedHeap(kData_Heap_Default, kDefaultBlock, kBlockSize);
            put32(0x00930300u, 0u);
            const uint32_t node = C00022(gptr<void>(kHeap), 0x60u, 0x10u, gptr<const char>(0x00930300u), gptr<const char>(kData_RepallocFile_2d9ed0), 0x7Bu).addr;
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
            const uint32_t self = C00022(gptr<void>(kData_Heap_Default), 0x40u, 0x10u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
            for (uint32_t o = 0; o < 0x40u; o += 4u)
                put32(self + o, 0x55550000u + o);
            put32(self + 0x10u, kObject);
            put32(kObject + 8u, kVtable);
            put16(kVtable + 8u, 0x10u);
            put32(kVtable + 0xCu, stubAddress(0u));
            return self;
        }
    }

    int runW127RemoveTreeEntryAndMaybeFree()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        const uint32_t flagSets[] = {0u, 1u, 2u, 3u, 0xfffffffeu, 0xffffffffu, 0xabcd0000u, 0xabcd0001u};
        for (bool found : {true, false})
            for (uint32_t flags : flagSets)
                for (bool guest : {true, false})
                {
                    CtxScope scope;
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return report(__func__, before, checks0);
                    env.prepare();
                    const uint32_t self = buildTreeWorld(found);
                    const auto start = grab(treeRanges());
                    // the listing's order on the same image: C03690(self), then C00060(self) when bit 0 of flags is set
                    const std::vector<Range> defaultRanges = {{kData_Heap_Default - 0x100u, 0x300u}, {kDefaultBlock, 0x1800u}};
                    Game_RemoveTreeEntryOfModeObject_C03690(gptr<void>(self));
                    const auto afterTree = grab(defaultRanges);
                    if ((flags & 1u) != 0u)
                        (void)C00060(gptr<void>(self));
                    const auto expected = grab(treeRanges());
                    const size_t expectedCalls = stubs().seen.size();
                    restore(treeRanges(), start);
                    stubs().seen.clear();
                    stubs().served.fill(0u);
                    (void)invoke<&Game_RemoveTreeEntryAndMaybeFree_C03689>(env, guest, kAddr_Game_RemoveTreeEntryAndMaybeFree_C03689, gptr<void>(self), flags);
                    GA2T_CHECK(grab(treeRanges()) == expected);
                    GA2T_CHECK(stubs().seen.size() == expectedCalls && expectedCalls == (found ? 1u : 0u));
                    if (found && !stubs().seen.empty())
                        GA2T_CHECK(stubs().seen[0].a0 == kObject + 0x10u && stubs().seen[0].a1 == 3u && stubs().seen[0].a2 == kObject);
                    GA2T_CHECK(get32(kTree + 8u) == (found ? 0u : 1u));
                    // the repalloc heap of the tree is the default heap: the node release changes it when found; the bit-0 release of the
                    // mode object changes it further
                    const bool onlyTree = grab(defaultRanges) == afterTree;
                    GA2T_CHECK(onlyTree == ((flags & 1u) == 0u));
                    GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == kReturn);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW127RemoveTreeEntryAndMaybeFree);

    // ------------------------------------------------------------------------------------------------ C03969
    namespace
    {
        constexpr uint32_t kSelf = 0x00800000u, kTable = 0x00810000u, kSlots = 0x00811000u, kGens = 0x00812000u, kNodes = 0x00813000u,
                           kHits = 0x00820000u, kPool = 0x00b00000u;
        uint32_t nodeOf(uint32_t k) { return kNodes + 0x400u * k; }
        uint32_t handleOf(uint32_t index) { return ((0x10u + index) << 16) | index; }
        const std::vector<Range> &handleRanges()
        {
            static const std::vector<Range> r = {{0x00800000u, 0x30000u}, {kPool, 0x1800u}, {kData_Heap_Default - 0x100u, 0x300u},
                                                 {kData_Word_2b64c0_t127, 4u}};
            return r;
        }
        // The handle table of C03966's tests: four slots (node(k), slot 3 empty), generation 0x10 + k.
        void buildHandleTable()
        {
            put32(kTable + 4u, kSlots);
            put32(kTable + 8u, kSlots + 16u);
            put32(kTable + 0x14u, kGens);
            for (uint32_t k = 0; k < 4u; ++k)
            {
                put32(kSlots + 4u * k, k == 3u ? 0u : nodeOf(k));
                put32(kGens + 4u * k, 0x10u + k);
            }
        }
        // Hit records as in C03900's tests: group `index` has 0x58 byte records from kHits + index * 0x580 + 0x10, count word at
        // kHits + index * 4, one rectangle (x, y, 2, 2) per record, the answer word at +4.
        void hitRecord(uint32_t index, uint32_t n, float x, float y, uint32_t answer)
        {
            const uint32_t at = kHits + index * 0x580u + 0x10u + 0x58u * n;
            put32(at + 4u, answer);
            put32(at + 0x18u, 1u);
            put32(at + 0x1cu, floatBitsOf(x));
            put32(at + 0x20u, floatBitsOf(y));
            put32(at + 0x24u, floatBitsOf(2.0f));
            put32(at + 0x28u, floatBitsOf(2.0f));
            put32(at + 0x3cu, 0u);
        }
        void buildHits()
        {
            put32(kHits + 0u, 1u); // group 0: one record at (0, 0), answer 0x1234
            hitRecord(0u, 0u, 0.0f, 0.0f, 0x1234u);
            put32(kHits + 4u, 3u); // group 1: records n at (10 n, 10 n); the answers 100 + n, record 1 negative
            for (uint32_t n = 0; n < 3u; ++n)
                hitRecord(1u, n, 10.0f * static_cast<float>(n), 10.0f * static_cast<float>(n), n == 1u ? 0x80000065u : 100u + n);
        }
        void buildNode(uint32_t k, float x, float y, uint32_t index)
        {
            put32(nodeOf(k) + 0x50u, floatBitsOf(x));
            put32(nodeOf(k) + 0x58u, floatBitsOf(y));
            put32(nodeOf(k) + 0x60u, index);
        }
    }

    int runW127FindHitRecordOfHandle()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        struct Case
        {
            uint32_t handle;
            int32_t expect;
        };
        // node 0: (21.5, 20.5) group 1 -> record 2; node 1: (10.5, 11.5) group 1 -> record 1 (negative); node 2: (0.5, 0.5) group 0;
        // slot 3 has no node, and an unresolved handle also gives node 0: x, y and the index are read from guest address
        // 0x50 / 0x58 / 0x60 (zero: (0, 0), group 0, no null check)
        const Case cases[] = {{handleOf(0), 102}, {handleOf(1), static_cast<int32_t>(0x80000065u)}, {handleOf(2), 0x1234}, {handleOf(3), 0x1234},
                              {0u, 0x1234}, {handleOf(1) ^ 0x10000u, 0x1234}, {(0x14u << 16) | 4u, 0x1234}};
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return report(__func__, before, checks0);
                env.prepare();
                buildHandleTable();
                buildHits();
                buildNode(0u, 21.5f, 20.5f, 1u);
                buildNode(1u, 10.5f, 11.5f, 1u);
                buildNode(2u, 0.5f, 0.5f, 0u);
                put32(kData_Word_2b64c0_t127, kTable);
                put32(kSelf + 0x24u, c.handle);
                put32(kSelf + 0x14u, kHits);
                const uint64_t got = invoke<&Game_FindHitRecordOfHandle_C03969>(env, guest, kAddr_Game_FindHitRecordOfHandle_C03969, gptr<void>(kSelf));
                GA2T_CHECK(static_cast<int32_t>(got) == c.expect);
                GA2T_CHECK(get32(kData_Word_2b64c0_t127) == kTable);
                GA2T_CHECK(env.preserved() && entered(env, guest));
                // the tail callee (C03900) saved its registers in the frame below the entry sp: s0, s1, s2, ra, f20, f21
                GA2T_CHECK(get64(kStack - 0x30u) == pattern(16) && get64(kStack - 0x28u) == pattern(17) && get64(kStack - 0x20u) == pattern(18) &&
                           get64(kStack - 0x18u) == kReturn);
            }
        // the table word is zero: C00059(0x144c) and Common_InitRaHandleTables_C00077 create it (default heap), the word is stored
        for (bool guest : {true, false})
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return report(__func__, before, checks0);
            env.prepare();
            seedHeap(kData_Heap_Default, kPool, 0x10000u);
            buildHits();
            put32(kSelf + 0x24u, handleOf(1));
            put32(kSelf + 0x14u, kHits);
            const auto start = grab(handleRanges());
            const uint64_t got = invoke<&Game_FindHitRecordOfHandle_C03969>(env, guest, kAddr_Game_FindHitRecordOfHandle_C03969, gptr<void>(kSelf));
            const uint32_t block = get32(kData_Word_2b64c0_t127);
            const auto image = grab(handleRanges());
            GA2T_CHECK(block != 0u && static_cast<int32_t>(got) == 0x1234); // the new table resolves nothing: the node is 0
            restore(handleRanges(), start);
            const gptr<void> modelBlock = C00059(0x144cu);
            Common_InitRaHandleTables_C00077(modelBlock);
            put32(kData_Word_2b64c0_t127, modelBlock.addr);
            GA2T_CHECK(modelBlock.addr == block && grab(handleRanges()) == image);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW127FindHitRecordOfHandle);

    // ------------------------------------------------------------------------------------------------ C04067
    int runW127AdvCtrlVfn3()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        constexpr uint32_t kTab = 0x00900000u, kFirst = 0x00910000u, kGen = 0x00911000u, kObj = 0x00920000u, kVt = 0x00922000u;
        constexpr uint32_t kSelfObj = 0x00930000u;
        constexpr uint32_t kHandle = (0x35u << 16) | 2u;
        constexpr uint64_t kResult = 0x1122334455667788ull;
        struct Case
        {
            uint32_t word;   // self + 0x9c
            uint32_t global; // the global word
            uint32_t flags;  // the object's word +0x3c
            int kind;        // 0 equal, 1 no slot, 2 queue skipped (bit 1), 3 queued and notified
        };
        const Case cases[] = {
            {kHandle, kHandle, 0u, 0},     {0u, 0u, 0u, 0},
            {kHandle, 0x80000001u, 0u, 3}, {kHandle, 0x00001234u, 4u, 3},
            {kHandle, 0x00001234u, 2u, 2}, {0x00012345u, 0x80000002u, 0u, 1},
            {0u, kHandle, 0u, 1},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return report(__func__, before, checks0);
                env.prepare();
                put32(kTab + 4u, kFirst);
                put32(kTab + 8u, kFirst + 16u);
                put32(kTab + 0x14u, kGen);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    put32(kFirst + 4u * i, i == 2u ? kObj : 0x70000000u + i);
                    put32(kGen + 4u * i, 0x30u + i + (i == 2u ? 3u : 0u));
                }
                put32(kObj + 0x3cu, c.flags);
                put32(kObj + 8u, kVt);
                put16(kVt + 0x18u, 0x20u);
                put32(kVt + 0x1cu, stubAddress(0));
                stubs().results[0] = {kResult};
                put32(kData_Word_2b64c0_t127, kTab);
                put32(kData_Word_C04067_Handle_t127, c.global);
                put32(kSelfObj + 0x9cu, c.word);
                const uint64_t got = invoke<&AdvMode_CAdvCtrl_vfn_3>(env, guest, kAddr_AdvMode_CAdvCtrl_vfn_3, gptr<void>(kSelfObj));
                const auto &seen = stubs().seen;
                GA2T_CHECK(static_cast<uint32_t>(got) == c.global);
                GA2T_CHECK(get32(kSelfObj + 0x9cu) == (c.kind == 0 ? c.word : c.global));
                GA2T_CHECK(get32(kData_Word_C04067_Handle_t127) == c.global && get32(kData_Word_2b64c0_t127) == kTab);
                if (c.kind == 3)
                {
                    GA2T_CHECK(seen.size() == 1u && get32(kTab + 0x1438u) == (c.flags == 0u ? 1u : 0u) && get32(kObj + 0x3cu) == (c.flags | 2u));
                    if (!seen.empty())
                        GA2T_CHECK(seen[0].a0 == sx(kObj + 0x20u));
                }
                else
                    GA2T_CHECK(seen.empty() && get32(kTab + 0x1438u) == 0u && get32(kObj + 0x3cu) == c.flags);
                GA2T_CHECK(get64(kStack - 0x30u) == pattern(16) && get64(kStack - 0x28u) == pattern(17) && get64(kStack - 0x20u) == pattern(18) &&
                           get64(kStack - 0x18u) == pattern(19) && get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        // the table word is zero: the table is created first, and the word +0x9c is read again afterwards (a handle that resolves nothing)
        for (bool guest : {true, false})
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return report(__func__, before, checks0);
            env.prepare();
            seedHeap(kData_Heap_Default, kPool, 0x10000u);
            put32(kData_Word_C04067_Handle_t127, 0xfeed0001u);
            put32(kSelfObj + 0x9cu, 0x00012345u);
            const auto start = grab(handleRanges());
            const uint64_t got = invoke<&AdvMode_CAdvCtrl_vfn_3>(env, guest, kAddr_AdvMode_CAdvCtrl_vfn_3, gptr<void>(kSelfObj));
            const uint32_t block = get32(kData_Word_2b64c0_t127);
            const auto image = grab(handleRanges());
            GA2T_CHECK(block != 0u && static_cast<uint32_t>(got) == 0xfeed0001u && get32(kSelfObj + 0x9cu) == 0xfeed0001u);
            restore(handleRanges(), start);
            const gptr<void> modelBlock = C00059(0x144cu);
            Common_InitRaHandleTables_C00077(modelBlock);
            put32(kData_Word_2b64c0_t127, modelBlock.addr);
            GA2T_CHECK(modelBlock.addr == block);
            put32(kSelfObj + 0x9cu, 0xfeed0001u);
            GA2T_CHECK(grab(handleRanges()) == image);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW127AdvCtrlVfn3);
}
GA2_END_DISC_NS
