// t127 (part B): art-free tests of C00423, C05610 (src/common/w_t127_common.cpp), C02333 (src/game/w_t127_game_b.cpp), C01818 and
// C06828 (src/game/w_t127_game.cpp). Each case runs as a guest entry and as a C++ call; indirect calls go to stubs in the test
// function table (tests/w_t115_support.h). Callees that are native run for real on synthetic guest memory.
#include "ga2gen.h"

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
        uint32_t pc32(uint64_t v) { return static_cast<uint32_t>(v); }
        uint32_t g_node0 = 0u, g_node2 = 0u;
        // variant 1 of C00423: the first callback unlinks the middle node (node 0's next word becomes node 2)
        void unlinkMiddle(unsigned stub, R5900Context *)
        {
            if (stub == 0u)
                put32(g_node0, g_node2);
        }
    }

    // ------------------------------------------------------------------------------------------------ C00423
    int runW127DestroyOwnedObjectRing()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        constexpr uint32_t kSelf = 0x00900000u, kRing = kSelf + 0x28u, kSentinel = 0x00901000u, kNodes = 0x00902000u, kBlock = 0x00a00000u,
                           kBlockSize = 0x10000u, kObjA = 0x00920000u, kObjB = 0x00921000u, kObjC = 0x00924000u, kVtC = 0x00925000u, kVtA = 0x00922000u, kVtB = 0x00923000u,
                           kHeader = 0x00910000u, kHeader2 = 0x00911000u, kDefaultBlock = 0x00b00000u;
        constexpr uint32_t kHeap = kData_RepallocHeap_2b6420;
        const std::vector<Range> ranges = {{0x00900000u, 0x4000u}, {kHeader, 0x40u}, {kHeader2, 0x40u}, {kBlock, 0x1800u},
                                           {kHeap - 0xa0u, 0x100u}};
        (void)kDefaultBlock;
        // variant 0: three nodes (object A, no object, object B); variant 1: the first call unlinks the middle node (the cursor is
        // taken from the node's next word after the call); variant 2: the ring is empty
        for (int variant = 0; variant < 3; ++variant)
            for (bool guest : {true, false})
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return report(__func__, before, checks0);
                env.prepare();
                seedHeap(kHeap, kBlock, kBlockSize);
                put32(0x00930300u, 0u);
                uint32_t node[3] = {0u, 0u, 0u};
                if (variant != 2)
                    for (unsigned i = 0; i < 3u; ++i)
                    {
                        node[i] = C00022(gptr<void>(kHeap), 0x20u, 0x10u, gptr<const char>(0x00930300u), gptr<const char>(kData_RepallocFile_2d9ed0), 0x7Bu).addr;
                        for (uint32_t o = 0; o < 0x20u; o += 4u)
                            put32(node[i] + o, 0u);
                    }
                // the ring: sentinel +0 = first node, +4 = last node; node +0 = next
                put32(kRing + 4u, kSentinel);
                if (variant == 2)
                    put32(kSentinel, kSentinel);
                else
                {
                    put32(kSentinel, node[0]);
                    put32(kSentinel + 4u, node[2]);
                    put32(node[0], node[1]);
                    put32(node[1], node[2]);
                    put32(node[2], kSentinel);
                    put32(node[0] + 4u, kSentinel);
                    put32(node[1] + 4u, node[0]);
                    put32(node[2] + 4u, node[1]);
                    put32(node[0] + 8u, kObjA);
                    put32(node[1] + 8u, variant == 1 ? kObjC : 0u);
                    put32(kObjC + 0x1cu, kVtC);
                    put16(kVtC + 8u, 0x30u);
                    put32(kVtC + 0xcu, stubAddress(2));
                    put32(node[2] + 8u, kObjB);
                    put32(kObjA + 0x1cu, kVtA);
                    put32(kObjB + 0x1cu, kVtB);
                    put16(kVtA + 8u, 0x10u);
                    put32(kVtA + 0xcu, stubAddress(0));
                    put16(kVtB + 8u, 0xffe0u); // -0x20: the halfword is signed
                    put32(kVtB + 0xcu, stubAddress(1));
                }
                // C06147 / C06148: empty trees (header nodes whose left and right links point at themselves)
                put32(kSelf + 4u, kHeader);
                put32(kHeader + 8u, kHeader);
                put32(kHeader + 0xcu, kHeader);
                put32(kSelf + 0x14u + 4u, kHeader2);
                put32(kHeader2 + 8u, kHeader2);
                put32(kHeader2 + 0xcu, kHeader2);
                if (variant == 1)
                {
                    g_node0 = node[0];
                    g_node2 = node[2];
                    stubs().effect = &unlinkMiddle;
                }
                const auto start = grab(ranges);
                // the model for the non-mutating variants: the three callees in the listing's order (the trees are empty)
                std::vector<uint8_t> expected;
                if (variant != 1)
                {
                    Common_ReleaseRingNodes_C06155(gptr<void>(kRing));
                    Common_DestroyTreePayloads_C06147(gptr<void>(kSelf));
                    Common_ClearTreeOfObjects_C06148(gptr<void>(kSelf + 0x14u));
                    expected = grab(ranges);
                    restore(ranges, start);
                }
                (void)invoke<&Common_DestroyOwnedObjectRing_C00423>(env, guest, kAddr_Common_DestroyOwnedObjectRing_C00423, gptr<void>(kSelf));
                const auto &seen = stubs().seen;
                if (variant != 1)
                    GA2T_CHECK(grab(ranges) == expected);
                GA2T_CHECK(get32(kSentinel) == kSentinel && get32(kSentinel + 4u) == kSentinel);
                if (variant == 2)
                    GA2T_CHECK(seen.empty());
                else
                {
                    GA2T_CHECK(seen.size() == 2u);
                    if (seen.size() == 2u)
                    {
                        // a0 = object + the signed halfword adjustment, a1 = 3; the callee runs below the 0x40 byte frame
                        GA2T_CHECK(seen[0].stub == 0u && seen[0].a0 == kObjA + 0x10u && seen[0].a1 == 3u);
                        GA2T_CHECK(seen[1].stub == 1u && seen[1].a0 == sx(kObjB - 0x20u) && seen[1].a1 == 3u);
                        for (const Seen &s : seen)
                        {
                            GA2T_CHECK(pc32(s.sp) == kStack - 0x40u - kCalloutGap);
                            // frame: cursor +0, sentinel +0x10, s0 +0x20, s1 +0x28, s2 +0x30, ra +0x38
                            GA2T_CHECK(s.frame[4] == pattern(16) && s.frame[5] == pattern(17) && s.frame[6] == pattern(18) && s.frame[7] == kReturn);
                            GA2T_CHECK(pc32(s.frame[2]) == kSentinel);
                        }
                        GA2T_CHECK(pc32(seen[0].frame[0]) == node[0]);
                        GA2T_CHECK(pc32(seen[1].frame[0]) == node[2]);
                    }
                }
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW127DestroyOwnedObjectRing);

    // ------------------------------------------------------------------------------------------------ C05610
    namespace
    {
        uint64_t g_cap[8];
        uint32_t g_w0 = 0u;
        // stub 3 is the query's slot function: it records its arguments and fills the result record at t3 (w0 result, w3 status 7)
        void fillRecord(unsigned stub, R5900Context *ctx)
        {
            if (stub != 3u)
                return;
            const uint32_t base = static_cast<uint32_t>(get(*ctx, 11u));
            for (unsigned i = 0; i < 8u; ++i)
                g_cap[i] = get(*ctx, i < 4u ? 4u + i : 8u + (i - 4u));
            put32(base, g_w0);
            put32(base + 0xcu, 7u);
        }
    }

    int runW127QueryThroughTable()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        constexpr uint32_t kSelf = 0x00900000u, kTable = 0x00901000u, kObj = 0x00902000u, kVt = 0x00903000u;
        // the code addresses the listing loads into a1 and t0 (lui / addiu pairs), per disc
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kSecond = 0x2a0000u - 0x7638u, kThird = 0x2a0000u - 0x7ca0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kSecond = 0x2b0000u + 0x4e80u, kThird = 0x2b0000u + 0x4818u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kSecond = 0x2a0000u - 0x5b28u, kThird = 0x2a0000u - 0x6190u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSecond = 0x2c0000u + 0x2ef0u, kThird = 0x2c0000u + 0x2888u;
#else
        constexpr uint32_t kSecond = 0x2b0000u + 0x5f00u, kThird = 0x2b0000u + 0x5898u;
#endif
        struct Case
        {
            uint64_t self;
            uint16_t adjust; // the table's signed halfword at +0
            uint32_t w0;
        };
        const Case cases[] = {
            {0u, 0u, 0x1234u},
            {kSelf, 0u, 0x1234u},
            {kSelf, 0x20u, 0u},
            {kSelf, 0xfff0u, 0x1234u},
            {0x0000000700000000ull | kSelf, 0x20u, 0x1234u},
            {0xabcd000100000000ull, 0x30u, 0x1234u}, // the low word is zero but the whole register is not: the record at address 0 is read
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
                Bind second(env.scope.runtime, kSecond, &stubHandler<1>);
                Bind third(env.scope.runtime, kThird, &stubHandler<2>);
                // eigou-1's code addresses (0x2c2ef0 / 0x2c2888) lie beyond the dense function table of the test program: no handler can be
                // bound there, so only the null register is run (the three jalr callees cannot be observed)
                const bool bound = second.registered && third.registered;
                GA2T_CHECK(bound == (kSecond < 0x2c0000u && kThird < 0x2c0000u));
                if (!bound && c.self != 0u)
                    continue;
                const uint32_t base = static_cast<uint32_t>(c.self);
                put32(base + 4u, kTable);
                put16(kTable, c.adjust);
                put32(kTable + 4u, stubAddress(0));
                put32(kObj + 4u, kVt);
                put16(kVt + 0x18u, 0x20u);
                put32(kVt + 0x1cu, stubAddress(3));
                const uint64_t r2 = 0x1111222233334444ull, r3 = 0x00000000deadbeefull;
                stubs().results[0] = {kObj};
                stubs().results[1] = {r2};
                stubs().results[2] = {r3};
                stubs().effect = &fillRecord;
                g_w0 = c.w0;
                for (uint64_t &v : g_cap)
                    v = 0u;
                const uint64_t got = invoke<&Common_QueryThroughTable_C05610>(env, guest, kAddr_Common_QueryThroughTable_C05610, c.self);
                const auto &seen = stubs().seen;
                GA2T_CHECK(env.preserved() && entered(env, guest));
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                if (c.self == 0u)
                {
                    GA2T_CHECK(static_cast<uint32_t>(got) == 0u && seen.empty());
                    continue;
                }
                GA2T_CHECK(static_cast<uint32_t>(got) == (c.w0 != 0u ? 1u : 0u));
                GA2T_CHECK(seen.size() == 4u);
                if (seen.size() == 4u)
                {
                    // the three jalr callbacks in the order first, a1, t0 (addresses: the table word, kSecond, kThird); then the slot function
                    GA2T_CHECK(seen[0].stub == 0u && seen[1].stub == 1u && seen[2].stub == 2u && seen[3].stub == 3u);
                    for (unsigned i = 0; i < 3u; ++i)
                        GA2T_CHECK(pc32(seen[i].sp) == kStack - 0x10u - 0x40u - kCalloutGap);
                    // slot function: (kObj + 0x20, a2 = 0, 6, r2, a3 = self + the signed adjustment, r3, t1 = the whole self)
                    const uint32_t adjusted = base + static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(c.adjust)));
                    GA2T_CHECK(g_cap[0] == kObj + 0x20u && g_cap[1] == 0u && g_cap[2] == 6u && g_cap[3] == r2);
                    GA2T_CHECK(g_cap[4] == sx(adjusted) && g_cap[5] == r3 && g_cap[6] == c.self);
                }
            }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW127QueryThroughTable);

    // ------------------------------------------------------------------------------------------------ C02333
    int runW127EnemyUnitModelVfn3()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        constexpr uint32_t kSelf = 0x00900000u, kVec = 0x00901000u, kPool = 0x00b00000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kOffset = 0xa4u; // the listing's addiu a0, s0, 0xa4 (0xa0 on the other discs)
#else
        constexpr uint32_t kOffset = 0xa0u;
#endif
        const std::vector<Range> ranges = {{0x00900000u, 0x2000u}, {kPool, 0x2000u}, {kData_Heap_Default - 0x100u, 0x300u}};
        // 0: [A, 0, B, C]; 1: empty vector; 2: only null pointers; 3: one object
        for (int variant = 0; variant < 4; ++variant)
            for (bool guest : {true, false})
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return report(__func__, before, checks0);
                env.prepare();
                seedHeap(kData_Heap_Default, kPool, 0x10000u);
                uint32_t objects[4] = {0u, 0u, 0u, 0u};
                const unsigned count = variant == 0 ? 4u : variant == 1 ? 0u : variant == 2 ? 2u : 1u;
                for (unsigned i = 0; i < count; ++i)
                {
                    const bool real = variant == 0 ? i != 1u : variant == 3;
                    if (real)
                    {
                        objects[i] = C00022(gptr<void>(kData_Heap_Default), 0x100u, 0x10u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
                        for (uint32_t o = 0; o < 0x100u; o += 4u)
                            put32(objects[i] + o, 0u);
                        put32(objects[i] + 0xcu, 0x11110000u + i);
                    }
                    put32(kVec + 4u * i, objects[i]);
                }
                put32(kSelf + 8u, kVec);
                put32(kSelf + 0xcu, kVec + 4u * count);
                const auto start = grab(ranges);
                // the listing's order on the same image: per nonzero element CLODModel::vfn_3(p + 4), C01795(p + kOffset, 2),
                // CLODModel::vfn_1(p + 4, 2), C00060(p); then memmove(begin, end, 0) and word +0xc -= end - begin
                for (unsigned i = 0; i < count; ++i)
                    if (objects[i] != 0u)
                    {
                        CLODModel_vfn_3(gptr<void>(objects[i] + 4u));
                        C01795(gptr<void>(objects[i] + kOffset), 2u);
                        (void)CLODModel_vfn_1(gptr<void>(objects[i] + 4u), 2u);
                        (void)C00060(gptr<void>(objects[i]));
                    }
                const auto expected = grab(ranges);
                restore(ranges, start);
                const uint64_t got = invoke<&CEnemyUnitModel_vfn_3>(env, guest, kAddr_CEnemyUnitModel_vfn_3, gptr<void>(kSelf));
                const std::vector<uint8_t> image = grab(ranges);
                // the listing then lowers the end word by end - begin (the vector is erased); the model image has it unchanged
                restore(ranges, expected);
                put32(kSelf + 0xcu, kVec);
                GA2T_CHECK(image == grab(ranges));
                GA2T_CHECK(got == sx(kVec));
                GA2T_CHECK(get64(kStack - 0x30u) == pattern(16) && get64(kStack - 0x28u) == pattern(17) && get64(kStack - 0x20u) == pattern(18) &&
                           get64(kStack - 0x18u) == pattern(19) && get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW127EnemyUnitModelVfn3);

    // ------------------------------------------------------------------------------------------------ C01818 / C06828
    namespace
    {
        constexpr uint32_t kKSelf = 0x00900000u, kKRecs = 0x00910000u, kKElems = 0x00920000u, kKItems = 0x00930000u;
        constexpr uint32_t kKeys[3] = {5u, 9u, 12u};
        constexpr unsigned kElemCount[3] = {2u, 3u, 1u};
        constexpr unsigned kItemCount[3][3] = {{1u, 2u, 0u}, {2u, 1u, 3u}, {2u, 0u, 0u}};
        uint32_t priorityOf(unsigned r, unsigned e) { return r == 2u ? 0xfffffff0u : 0x40u * r + e + 0x11u; }
        uint32_t itemAddr(unsigned r, unsigned e, unsigned i, uint32_t itemSize) { return kKItems + 0x10000u * r + 0x1000u * e + itemSize * i; }
        // The keyed table of C01809 (records of 0x14 bytes, first word the key, +8 / +0xc the vector of 0x18 byte elements); element: word
        // 0 the priority, +0xc / +0x10 the vector of items (itemSize bytes, word +4 the object's id); the claim table (three 0x38 byte entries
        // from self + 0x10) is all free.
        void buildKeyed(uint32_t itemSize)
        {
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kKSelf + o, 0u);
            put32(kKSelf + 4u, kKRecs);
            put32(kKSelf + 8u, kKRecs + 3u * 0x14u);
            for (unsigned r = 0; r < 3u; ++r)
            {
                const uint32_t rec = kKRecs + 0x14u * r;
                const uint32_t elems = kKElems + 0x1000u * r;
                put32(rec, kKeys[r]);
                put32(rec + 4u, 0x1000u + r);
                put32(rec + 8u, elems);
                put32(rec + 0xcu, elems + 0x18u * kElemCount[r]);
                for (unsigned e = 0; e < kElemCount[r]; ++e)
                {
                    const uint32_t el = elems + 0x18u * e;
                    put32(el, priorityOf(r, e));
                    put32(el + 0xcu, itemAddr(r, e, 0u, itemSize));
                    put32(el + 0x10u, itemAddr(r, e, kItemCount[r][e], itemSize));
                    for (unsigned i = 0; i < kItemCount[r][e]; ++i)
                        put32(itemAddr(r, e, i, itemSize) + 4u, 0x7000u + 0x100u * r + 0x10u * e + i);
                }
            }
        }
        struct Expect
        {
            bool claim = false;
            uint64_t v0 = 0u;
            uint32_t item = 0u, id = 0u, priority = 0u;
        };
        // Which keys / indices / subs claim, from the listing's tests; `c06828` selects the exits' leftover v0 values.
        Expect expectFor(uint32_t key, int64_t idx, int64_t sub, uint32_t itemSize, bool c06828)
        {
            Expect x;
            int r = -1;
            for (int i = 0; i < 3; ++i)
                if (kKeys[i] == key)
                    r = i;
            if (r < 0)
            {
                x.v0 = c06828 ? sx(0xfffffffcu) : ~0ull; // C06828: the index -1 shifted left by 2 (sll); C01818: the index itself
                return x;
            }
            const int64_t count = kElemCount[r];
            if (idx < 0)
            {
                x.v0 = c06828 ? static_cast<uint64_t>(count) : 0u; // the mult word is the element count (3 * 0xaaaaaaab = 1 mod 2^32)
                return x;
            }
            if (!(idx < count))
                return x;
            if (sub < 0)
            {
                x.v0 = c06828 ? sx(static_cast<uint32_t>(idx) * 24u) : 0u;
                return x;
            }
            const int64_t items = kItemCount[r][idx];
            if (!(static_cast<uint64_t>(sub) < static_cast<uint64_t>(items)))
                return x;
            x.claim = true;
            x.item = itemAddr(static_cast<unsigned>(r), static_cast<unsigned>(idx), static_cast<unsigned>(sub), itemSize);
            x.id = 0x7000u + 0x100u * static_cast<uint32_t>(r) + 0x10u * static_cast<uint32_t>(idx) + static_cast<uint32_t>(sub);
            x.priority = priorityOf(static_cast<unsigned>(r), static_cast<unsigned>(idx));
            x.v0 = sx(kKSelf + 0x10u + 0x20u);
            return x;
        }
        const int64_t kIdxs[] = {0, 1, 2, 3, -1, 0x100000000ll, 0xffffffffll, 0x7fffffffll};
        const int64_t kSubs[] = {0, 1, 2, 3, -1, 0x100000000ll, 0xffffffffll};
        const uint32_t kKeyArgs[] = {5u, 9u, 12u, 7u};
        template <class Fn>
        int keyedCases(Fn run, uint32_t itemSize, bool c06828)
        {
            const int before = counters().failures;
        const int checks0 = counters().checks;
            for (bool guest : {true, false})
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return report(__func__, before, checks0);
                for (uint32_t key : kKeyArgs)
                    for (int64_t idx : kIdxs)
                        for (int64_t sub : kSubs)
                        {
                            env.prepare();
                            buildKeyed(itemSize);
                            const Expect x = expectFor(key, idx, sub, itemSize, c06828);
                            const uint64_t got = run(env, guest, key, idx, sub);
                            GA2T_CHECK(got == x.v0);
                            const uint32_t entry = kKSelf + 0x10u;
                            if (x.claim)
                            {
                                GA2T_CHECK(get32(entry) == x.item && get32(entry + 4u) == 1u && get32(entry + 8u) == 0u);
                                GA2T_CHECK(get32(entry + 0x10u) == x.id && get32(entry + 0x14u) == key && get32(entry + 0x18u) == x.priority);
                                GA2T_CHECK(get32(entry + 0x2cu) == 0xffffffffu && get32(entry + 0x30u) == 0u && get32(entry + 0x34u) == 0u);
                            }
                            else
                                for (uint32_t o = 0; o < 0xa8u; o += 4u)
                                    GA2T_CHECK(get32(entry + o) == 0u);
                            GA2T_CHECK(get64(kStack - 0x30u) == pattern(16) && get64(kStack - 0x28u) == pattern(17) && get64(kStack - 0x20u) == pattern(18) &&
                                       get64(kStack - 0x18u) == pattern(19) && get64(kStack - 0x10u) == kReturn);
                            GA2T_CHECK(env.preserved() && entered(env, guest));
                        }
            }
            return report(__func__, before, checks0);
        }
    }

#if GA2_DISC_IS(EIGOU_1)
    int runW127ClaimItemOfKeyedRecord()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        (void)keyedCases(
            [](Env &env, bool guest, uint32_t key, int64_t idx, int64_t sub) {
                return invoke<&Game_ClaimItemOfKeyedRecord_C01818>(env, guest, kAddr_Game_ClaimItemOfKeyedRecord_C01818, static_cast<uint64_t>(kKSelf), key, idx, sub);
            },
            0x24u, false);
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW127ClaimItemOfKeyedRecord);
#else
    int runW127ClaimItemOfKeyedElement()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        (void)keyedCases(
            [](Env &env, bool guest, uint32_t key, int64_t idx, int64_t sub) {
                return invoke<&Game_ClaimItemOfKeyedElement_C06828>(env, guest, kAddr_Game_ClaimItemOfKeyedElement_C06828, static_cast<uint64_t>(kKSelf), key, idx, sub);
            },
            0x20u, true);
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW127ClaimItemOfKeyedElement);
#endif
}
GA2_END_DISC_NS
