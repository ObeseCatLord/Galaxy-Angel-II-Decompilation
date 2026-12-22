// t167: art-free tests of the small routines: the circular list release (C04520 / C07249), the plug-in entry table
// (C04728, C04722), the frame lookup by user id (C02040), the handler release (C04581), the split SIF DMA write (C05071)
// and InitExecPS2 (C05975). Expected values follow the listings.
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t167.h"
#include "w_t115_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <map>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        uint32_t word(uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, mem(at), 4);
            return v;
        }
        void setWord(uint32_t at, uint32_t v) { std::memcpy(mem(at), &v, 4); }
        uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        struct Restore
        {
            R5900Context *old = ::ga2::g_env.ctx;
            ~Restore() { ::ga2::g_env.ctx = old; }
        };

        // ---- list release ----------------------------------------------------------------------------------------
        constexpr uint32_t kList = 0x00c70000u, kHeadAt = kList + 0x34u;

        // Builds head -> n[0] -> ... -> head; a node is {next, previous, block}.
        void buildList(const std::vector<uint32_t> &nodes, const std::vector<uint32_t> &blocks)
        {
            std::memset(mem(kList), 0x5a, 0x80u);
            const size_t n = nodes.size();
            setWord(kHeadAt, n ? nodes[0] : kHeadAt);
            setWord(kHeadAt + 4u, n ? nodes[n - 1] : kHeadAt);
            for (size_t i = 0; i < n; ++i)
            {
                setWord(nodes[i], i + 1 < n ? nodes[i + 1] : kHeadAt);
                setWord(nodes[i] + 4u, i ? nodes[i - 1] : kHeadAt);
                setWord(nodes[i] + 8u, blocks[i]);
            }
        }

        template <auto Fn>
        void listCases(uint32_t entry, uint32_t frameBytes, bool fourSaves)
        {
            using namespace t57env;
            for (const uint32_t count : {0u, 1u, 3u})
                for (const bool guest : {false, true})
                {
                    Env57 env;
                    std::vector<uint32_t> nodes, blocks;
                    for (uint32_t i = 0; i < count; ++i)
                    {
                        nodes.push_back(allocate57(0x20u).addr);
                        // the middle node of three owns no block: releasing null does nothing
                        blocks.push_back(count == 3u && i == 1u ? 0u : allocate57(0x40u).addr);
                        GA2T_CHECK(nodes.back() != 0u);
                    }
                    buildList(nodes, blocks);
                    const std::vector<uint8_t> heapStart = heapImage57();
                    const std::vector<uint8_t> listStart = snapshot57(kList, 0x80u);
                    // reference, from the listing: unlink the successor, release its block then the node, re-read the head
                    for (uint32_t node = word(kHeadAt); node != kHeadAt; node = word(kHeadAt))
                    {
                        setWord(word(node + 4u), word(node));
                        setWord(word(node) + 4u, word(node + 4u));
                        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(word(node + 8u)), 0u, 0x3du);
                        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(node), 0u, 0x3du);
                    }
                    const std::vector<uint8_t> heapWant = heapImage57();
                    const std::vector<uint8_t> listWant = snapshot57(kList, 0x80u);
                    GA2T_CHECK(count == 0u || heapWant != heapStart);
                    std::memcpy(mem(kData_Heap_Default - 0x100u), heapStart.data(), 0x300u);
                    std::memcpy(mem(kBlock57), heapStart.data() + 0x300u, kBlockSize57 + 0x40u);
                    std::memcpy(mem(kList), listStart.data(), listStart.size());
                    setWord(kData_Word_AsnFreeCount_t157, 100u);

                    for (unsigned reg = 16u; reg <= 19u; ++reg)
                        ::t36test::set(env.ctx, reg, pattern(reg));
                    ::t36test::set(env.ctx, 31u, kReturn);
                    if (guest)
                    {
                        ::t36test::set(env.ctx, 4u, kList);
                        env.ctx.pc = entry;
                        ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
                        GA2T_CHECK(env.ctx.pc == kReturn);
                    }
                    else
                    {
                        env.ctx.pc = 0x00400100u;
                        Fn(gptr<void>(kList));
                    }
                    GA2T_CHECK(::t36test::get(env.ctx, 29u) == kStack57);
                    GA2T_CHECK(heapImage57() == heapWant);
                    GA2T_CHECK(snapshot57(kList, 0x80u) == listWant);
                    GA2T_CHECK(word(kHeadAt) == kHeadAt && word(kHeadAt + 4u) == kHeadAt);
                    // one counting release for every block word and every node
                    GA2T_CHECK(word(kData_Word_AsnFreeCount_t157) == 100u + 2u * count);
                    if (count == 0u) // nothing ran below the frame, so the saved words are still there
                    {
                        const uint32_t frame = kStack57 - frameBytes;
                        GA2T_CHECK(::ga2::load<uint64_t>(frame) == pattern(16u));
                        GA2T_CHECK(::ga2::load<uint64_t>(frame + 8u) == pattern(17u));
                        GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x10u) == pattern(18u));
                        if (fourSaves)
                        {
                            GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x18u) == pattern(19u));
                            GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x20u) == kReturn);
                        }
                        else
                            GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x18u) == kReturn);
                    }
                }
        }

        // ---- entry table -----------------------------------------------------------------------------------------
        constexpr uint32_t kEntries = 0x00900000u, kCursorA = 0x00a00000u, kCursorB = 0x00b00000u;
        constexpr uint32_t entryAt(unsigned i) { return kEntries + 0x200u * i; }

        void seedEntry(uint32_t at, uint32_t key, uint32_t flag)
        {
            std::memset(mem(at), 0, 0x100u);
            setWord(at, key);
            setWord(at + 0x14u, stubAddress(0u));
            setWord(at + 0x18u, stubAddress(1u));
            setWord(at + 0x48u, flag);
        }
        void seedCursors()
        {
            setWord(kData_Ptr_ClumpOptionA_t157, kCursorA);
            setWord(kData_Ptr_ClumpOptionB_t157, kCursorB);
        }
    }

    int runW167ListRelease()
    {
        const int before = counters().failures;
        Restore restore;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        listCases<&Asn_ReleaseAllNodes_C04520>(kAddr_Asn_ReleaseAllNodes_C04520, 0x30u, true);
#else
        listCases<&Asn_ReleaseAllNodes_C07249>(kAddr_Asn_ReleaseAllNodes_C07249, 0x20u, false);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW167ListRelease);

    int runW167RegisterEntry()
    {
        const int before = counters().failures;
        Restore restore;
        struct Case
        {
            int32_t count;
            bool duplicate; // the table's first entry has the new entry's key
            uint32_t flag;
            bool appended;
        };
        const Case cases[]{{0, false, 1u, true},       {0, false, 0u, true},   {3, false, 1u, true},
                           {3, true, 1u, false},       {15, false, 1u, true},  {16, false, 1u, false},
                           {17, false, 1u, false},     {0x7fffffff, false, 1u, false},
                           {INT32_MIN, false, 1u, true}};
        for (const Case &c : cases)
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                env.prepare();
                const uint32_t table = kData_EntryTable_7fb780, self = entryAt(0u);
                std::memset(mem(table), 0, 0x100u);
                seedEntry(self, 0x1234u, c.flag);
                seedCursors();
                for (unsigned i = 0; i < 16u; ++i)
                {
                    seedEntry(entryAt(1u + i), c.duplicate && i == 0u ? 0x1234u : 0x2000u + i, 0u);
                    setWord(table + 8u + 4u * i, entryAt(1u + i));
                }
                setWord(table + 4u, static_cast<uint32_t>(c.count));
                // the entry register is passed on whole; only its low word addresses the entry
                const uint64_t argument = 0x1234567800000000ull | self;
                invoke<&Axl_RegisterEntry_C04728>(env, guest, kAddr_Axl_RegisterEntry_C04728, argument);
                const uint32_t slot = table + 8u + (static_cast<uint32_t>(c.count) << 2);
                if (c.appended)
                {
                    GA2T_CHECK(word(table + 4u) == static_cast<uint32_t>(c.count) + 1u);
                    GA2T_CHECK(word(slot) == self);
                    GA2T_CHECK(word(self + 0x4cu) == (c.flag ? kCursorA : 0u));
                    GA2T_CHECK(word(self + 0x50u) == (c.flag ? kCursorB : 0u));
                    GA2T_CHECK(word(kData_Ptr_ClumpOptionA_t157) == kCursorA + (c.flag ? 8u : 0u));
                    GA2T_CHECK(stubs().seen.size() == 1u);
                    if (stubs().seen.size() == 1u)
                    {
                        const Seen &s = stubs().seen[0];
                        GA2T_CHECK(s.stub == 0u && s.sp == kStack - 0x20u - kCalloutGap);
                        if (guest)
                        {
                            GA2T_CHECK(s.frame[0] == pattern(16u) && s.frame[1] == pattern(17u));
                            GA2T_CHECK(s.frame[2] == kReturn);
                        }
                    }
                }
                else
                {
                    GA2T_CHECK(word(table + 4u) == static_cast<uint32_t>(c.count));
                    GA2T_CHECK(stubs().seen.empty() && word(self + 0x4cu) == 0u);
                    GA2T_CHECK(word(table + 8u) == entryAt(1u));
                }
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                if (guest)
                    GA2T_CHECK(env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW167RegisterEntry);

    namespace
    {
        uint32_t g_effectCurrent = 0;
        void leaveUnselected(unsigned stub, R5900Context *)
        {
            if (stub == 0u)
            {
                setWord(kData_EntryTable_7fb780 + 0x4cu, 0u);
                setWord(kData_EntryTable_7fb780, g_effectCurrent);
            }
        }
    }

    int runW167ResetEntryTable()
    {
        const int before = counters().failures;
        Restore restore;
        // mode 0: the table still says "nothing selected"; 1: the init callback selected another entry;
        // 2: the init callback selected an entry with the built-in key
        for (const int mode : {0, 1, 2})
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                env.prepare();
                const uint32_t table = kData_EntryTable_7fb780, builtin = kData_ClumpDesc_t167;
                seedEntry(builtin, 0x77u, 1u);
                seedCursors();
                std::memset(mem(table), 0xcc, 0x380u);
                g_effectCurrent = entryAt(1u);
                seedEntry(g_effectCurrent, mode == 2 ? 0x77u : 0x78u, 0u);
                if (mode != 0)
                    stubs().effect = &leaveUnselected;
                invoke<&Axl_ResetEntryTable_C04722>(env, guest, kAddr_Axl_ResetEntryTable_C04722);

                std::map<uint32_t, uint32_t> want; // offset from the table -> word
                want[0x0u] = mode == 2 ? g_effectCurrent : builtin;
                want[0x4u] = 1u;
                want[0x8u] = builtin;
                want[0x48u] = 0u;
                want[0x4cu] = 0u;
                // {first, +4, +8} of each block and its fourth word, from the listing's stores
                const struct
                {
                    uint32_t at, first, fourth;
                } blocks[]{{0x50u, 0x10000004u, 0x6c04000cu},  {0xb0u, 0x1000000cu, 0x6c0c0000u},
                           {0x190u, 0x10000004u, 0x6c040010u}, {0x1f0u, 0x10000004u, 0x6c040014u},
                           {0x250u, 0x10000001u, 0x6c010018u}, {0x280u, 0x10000001u, 0x6c010019u},
                           {0x2e0u, 0x10000004u, 0x6c04001cu}, {0x2b0u, 0x10000001u, 0x6c01001au},
                           {0x340u, 0x10000001u, 0x6c0103ffu}};
                for (const auto &b : blocks)
                {
                    want[b.at] = b.first;
                    want[b.at + 4u] = 0u;
                    want[b.at + 8u] = 0x10000000u;
                    want[b.at + 0xcu] = b.fourth;
                }
                uint32_t wrong = 0u;
                for (uint32_t off = 0u; off < 0x380u; off += 4u)
                {
                    const auto it = want.find(off);
                    if (word(table + off) != (it == want.end() ? 0xccccccccu : it->second))
                        ++wrong;
                }
                GA2T_CHECK(wrong == 0u);
                GA2T_CHECK(word(builtin + 0x4cu) == kCursorA && word(builtin + 0x50u) == kCursorB);
                GA2T_CHECK(stubs().seen.size() == (mode == 2 ? 1u : 2u));
                for (size_t i = 0; i < stubs().seen.size(); ++i)
                {
                    const Seen &s = stubs().seen[i];
                    GA2T_CHECK(s.stub == i && s.sp == kStack - 0x50u - kCalloutGap);
                    if (guest)
                    {
                        for (unsigned r = 0; r < 8u; ++r)
                            GA2T_CHECK(s.frame[r] == pattern(16u + r));
                        GA2T_CHECK(s.frame[8] == kReturn);
                    }
                }
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                if (guest)
                    GA2T_CHECK(env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW167ResetEntryTable);

    int runW167UserIdFramePart()
    {
        const int before = counters().failures;
        Restore restore;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kModel = 0x764u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kModel = 0x684u;
#else
        constexpr uint32_t kModel = 0x624u;
#endif
        constexpr uint32_t kSelf = 0x00900000u, kHolder = 0x00901000u, kModelObject = 0x00903000u, kVtable = 0x00904000u,
                           kClump = 0x00905000u, kFrames = 0x00906000u;
        for (const int16_t adjust : {int16_t{0}, int16_t{-4}, int16_t{0x20}})
            for (const uint32_t id : {9u, 0xfffffff0u, 1234u}) // the last is in no frame
                for (const bool guest : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        break;
                    env.prepare();
                    setWord(kSelf + 0x54u, kHolder);
                    setWord(kHolder + kModel, kModelObject);
                    vtableSlot(kModelObject, kVtable, 0xa8u, adjust, stubAddress(0u));
                    setWord(kClump + 4u, kFrames);
                    setWord(kClump + 8u, 3u);
                    setWord(kFrames + 4u, 5u);
                    setWord(kFrames + 0xc4u, 0xfffffff0u);
                    setWord(kFrames + 0x184u, 9u);
                    setWord(kData_UserFrameId_t167, id);
                    stubs().results[0] = {kClump};
                    const uint64_t got = invoke<&Game_GetUserIdFramePart_C02040>(env, guest, kAddr_Game_GetUserIdFramePart_C02040,
                                                                                 gptr<void>(kSelf));
                    const uint32_t frame = id == 9u ? kFrames + 0x180u : id == 0xfffffff0u ? kFrames + 0xc0u : 0u;
                    GA2T_CHECK(got == sx(frame + 0x70u));
                    GA2T_CHECK(stubs().seen.size() == 1u);
                    if (stubs().seen.size() == 1u)
                    {
                        const Seen &s = stubs().seen[0];
                        GA2T_CHECK(s.a0 == sx(kModelObject + static_cast<uint32_t>(static_cast<int32_t>(adjust))));
                        GA2T_CHECK(s.sp == kStack - 0x10u - kCalloutGap);
                        if (guest)
                            GA2T_CHECK(s.frame[0] == kReturn);
                    }
                    GA2T_CHECK(get(env.ctx, 29u) == kStack);
                    if (guest)
                        GA2T_CHECK(env.preserved());
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW167UserIdFramePart);

    int runW167ReleaseTimerState()
    {
        const int before = counters().failures;
        Restore restore;
        constexpr uint32_t kMode = 0x00950000u;
        for (const uint32_t state : {0u, 3u, 0x7fffffffu, 0xffffffffu, 0x80000000u})
            for (const int32_t handler : {-1, 5})
                for (const bool guest : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        break;
                    env.prepare();
                    const uint32_t object = kData_TimerReleaseState_t167, releaser = object + 0x98u;
                    setWord(object + 0x94u, state);
                    setWord(releaser, kMode);
                    setWord(releaser + 0x18u, static_cast<uint32_t>(handler));
                    setWord(kMode, 0x10000010u);
                    invoke<&Common_ReleaseTimerState_C04581>(env, guest, kAddr_Common_ReleaseTimerState_C04581);
                    const bool release = static_cast<int32_t>(state) >= 0;
                    GA2T_CHECK(word(object + 0x94u) == (release ? 0xffffffffu : state));
                    GA2T_CHECK(word(kMode) == (release ? 0u : 0x10000010u));
                    GA2T_CHECK(word(releaser + 0x18u) == (release ? 0xffffffffu : static_cast<uint32_t>(handler)));
                    GA2T_CHECK(get(env.ctx, 29u) == kStack);
                    if (guest)
                        GA2T_CHECK(env.preserved());
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW167ReleaseTimerState);

    int runW167SifSendSplit()
    {
        const int before = counters().failures;
        Restore restore;
        constexpr uint32_t kSrc1 = 0x00900000u, kSrc2 = 0x00910000u, kDest1 = 0x00040000u, kDest2 = 0x00050000u;
        constexpr uint32_t kRegion = 0x400u;
        struct Case
        {
            int64_t size1;
            int32_t size2;
            int64_t len1, len2;
        };
        const Case cases[]{
            {0x100, 0x80, 0x40, 0x40},   // fits in the first destination
            {0x100, 0x80, 0xc0, 0x80},   // the second source crosses the boundary
            {0x100, 0x80, 0x100, 0x40},  // the first source fills the first destination exactly
            {0x100, 0x80, 0x140, 0x30},  // the first source crosses the boundary
            {0x100, 0x80, 0x80, 0x80},   // the second source ends at the boundary
            {0x100, 0x80, 0x100, 0x80},  // exactly the capacity
            {0x100, 0x80, 0x100, 0x100}, // excess smaller than the second length
            {0x100, 0x80, 0x140, 0x40},  // excess equal to the second length
            {0x100, 0x80, 0x1c0, 0x40},  // excess larger than the second length
            {0x100, 0x80, 0, 0x60},      //
            {0, 0x80, 0x20, 0x20},       // no first destination
            {0x100, 0x80, 0x60, 0},      //
        };
        for (const Case &c : cases)
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                env.prepare();
                for (uint32_t i = 0; i < kRegion; ++i)
                {
                    mem(kSrc1)[i] = static_cast<uint8_t>(i * 7u + 1u);
                    mem(kSrc2)[i] = static_cast<uint8_t>(i * 5u + 3u);
                }
                std::vector<uint8_t> blank(kRegion, 0u);
                GA2T_CHECK(env.scope.runtime.writeIopMemory(kDest1, blank.data(), kRegion));
                GA2T_CHECK(env.scope.runtime.writeIopMemory(kDest2, blank.data(), kRegion));
                const uint64_t got = invoke<&Common_SifSendSplit_C05071>(env, guest, kAddr_Common_SifSendSplit_C05071, kDest1,
                                                                        c.size1, kDest2, c.size2, kSrc1, c.len1, kSrc2,
                                                                        c.len2);
                // the model: the two sources as one stream, cut at the capacity, laid over the two destinations
                std::vector<uint8_t> stream(mem(kSrc1), mem(kSrc1) + c.len1);
                stream.insert(stream.end(), mem(kSrc2), mem(kSrc2) + c.len2);
                const size_t total = std::min(stream.size(), static_cast<size_t>(c.size1 + c.size2));
                std::vector<uint8_t> want1(kRegion, 0u), want2(kRegion, 0u);
                for (size_t i = 0; i < total; ++i)
                {
                    if (i < static_cast<size_t>(c.size1))
                        want1[i] = stream[i];
                    else
                        want2[i - static_cast<size_t>(c.size1)] = stream[i];
                }
                GA2T_CHECK(got == total);
                std::vector<uint8_t> sent1(kRegion), sent2(kRegion);
                GA2T_CHECK(env.scope.runtime.readIopMemory(kDest1, sent1.data(), kRegion));
                GA2T_CHECK(env.scope.runtime.readIopMemory(kDest2, sent2.data(), kRegion));
                GA2T_CHECK(sent1 == want1);
                GA2T_CHECK(sent2 == want2);
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                if (guest)
                    GA2T_CHECK(env.preserved());
            }
        // The lengths are compared as whole registers. A second length whose low word is 0x20 but which is negative as a
        // register is not above the excess (0x40): it is dropped and the first length loses 0x40 - 0x20.
        {
            Env env;
            env.prepare();
            std::vector<uint8_t> blank(kRegion, 0u);
            GA2T_CHECK(env.scope.runtime.writeIopMemory(kDest1, blank.data(), kRegion));
            GA2T_CHECK(env.scope.runtime.writeIopMemory(kDest2, blank.data(), kRegion));
            const uint64_t got = invoke<&Common_SifSendSplit_C05071>(env, true, kAddr_Common_SifSendSplit_C05071, kDest1,
                                                                     int64_t{0x100}, kDest2, int32_t{0x80}, kSrc1,
                                                                     int64_t{0x1a0}, kSrc2,
                                                                     static_cast<int64_t>(0xffffffff00000020ull));
            GA2T_CHECK(got == 0x180u);
            std::vector<uint8_t> sent1(kRegion), sent2(kRegion);
            GA2T_CHECK(env.scope.runtime.readIopMemory(kDest1, sent1.data(), kRegion));
            GA2T_CHECK(env.scope.runtime.readIopMemory(kDest2, sent2.data(), kRegion));
            GA2T_CHECK(std::memcmp(sent1.data(), mem(kSrc1), 0x100u) == 0);
            GA2T_CHECK(std::memcmp(sent2.data(), mem(kSrc1 + 0x100u), 0x80u) == 0 && sent2[0x80] == 0u);
        }
        // A first destination size above 32 bits is above every first length: the "len1 < size1" arm, where the second
        // length is below the (negative) room never, so the three sends of that arm run and the negative size sends nothing.
        {
            Env env;
            env.prepare();
            std::vector<uint8_t> blank(kRegion, 0u);
            GA2T_CHECK(env.scope.runtime.writeIopMemory(kDest1, blank.data(), kRegion));
            GA2T_CHECK(env.scope.runtime.writeIopMemory(kDest2, blank.data(), kRegion));
            const uint64_t got = invoke<&Common_SifSendSplit_C05071>(env, true, kAddr_Common_SifSendSplit_C05071, kDest1,
                                                                     int64_t{0x100000040}, kDest2, int32_t{0x200}, kSrc1,
                                                                     int64_t{0x80}, kSrc2, int64_t{0x20});
            GA2T_CHECK(got == 0xa0u);
            std::vector<uint8_t> sent1(kRegion), sent2(kRegion);
            GA2T_CHECK(env.scope.runtime.readIopMemory(kDest1, sent1.data(), kRegion));
            GA2T_CHECK(env.scope.runtime.readIopMemory(kDest2, sent2.data(), kRegion));
            // send 1: 0x80 bytes of source 1 to destination 1; send 2: the room (-0x40) sends nothing;
            // send 3: source 2 + (0x40 - 0x80), length 0x20 + 0x40, to destination 2
            GA2T_CHECK(std::memcmp(sent1.data(), mem(kSrc1), 0x80u) == 0 && sent1[0x80] == 0u);
            GA2T_CHECK(std::memcmp(sent2.data(), mem(kSrc2 - 0x40u), 0x60u) == 0 && sent2[0x60] == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW167SifSendSplit);

    int runW167InitExecPS2()
    {
        const int before = counters().failures;
        Restore restore;
        constexpr uint32_t kOld = 0x00900000u;
        for (const bool patch : {false, true})
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                env.prepare();
                // a stored configuration with version 0; "patch needed" is a kernel that drops the version written
                setWord(kOld, 0x00050012u);
                (void)SetOsdConfigParam(kOld);
                env.prepare();
                if (patch)
                    env.scope.runtime.setEeSyscallOverride(::ga2::g_arena, 74u, 0x00180000u);
                const uint32_t table = kData_ExecPatchTable_t167, code = kData_ExecPatchCode_t167;
                const uint32_t pairs[]{0x80u, 0x00190000u, 0x81u, 0x001a0000u, 0x82u, 0x0bad0000u};
                std::memcpy(mem(table), pairs, sizeof pairs);
                for (uint32_t i = 0; i < 0x7a8u; ++i) // the table starts right behind the code
                    mem(code)[i] = static_cast<uint8_t>(i % 251u + 1u);
                std::memset(mem(0x00074000u), 0, 0x800u);
                // the third pair's handler is read back from the kernel's table, not from the data
                setWord(0x00011f80u + 4u * 0x82u, 0x001b0000u);
                setWord(0x00011f80u + 4u * 0x80u, 0u);
                setWord(0x00011f80u + 4u * 0x81u, 0u);
                invoke<&InitExecPS2>(env, guest, kAddr_InitExecPS2);
                uint32_t handler = 0u;
                if (patch)
                {
                    GA2T_CHECK(env.scope.runtime.findEeSyscallOverride(0x80u, handler) && handler == 0x00190000u);
                    GA2T_CHECK(env.scope.runtime.findEeSyscallOverride(0x81u, handler) && handler == 0x001a0000u);
                    GA2T_CHECK(env.scope.runtime.findEeSyscallOverride(0x82u, handler) && handler == 0x001b0000u);
                    GA2T_CHECK(std::memcmp(mem(0x00074000u), mem(code), 0x7a8u) == 0 && mem(0x000747a8u)[0] == 0u);
                }
                else
                {
                    GA2T_CHECK(!env.scope.runtime.findEeSyscallOverride(0x80u, handler));
                    GA2T_CHECK(!env.scope.runtime.findEeSyscallOverride(0x82u, handler));
                    GA2T_CHECK(mem(0x00074000u)[0] == 0u);
                }
                for (const uint32_t number : {74u, 0x80u, 0x81u, 0x82u})
                    env.scope.runtime.setEeSyscallOverride(::ga2::g_arena, number, 0u);
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                if (guest)
                    GA2T_CHECK(env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW167InitExecPS2);
}
GA2_END_DISC_NS
