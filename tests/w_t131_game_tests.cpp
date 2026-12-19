// t131: art-free tests of C01819 (Game_ClaimPickedRecordNoExtras_C01819), C01724 (Game_ClaimKeyedItemAndStoreIndex_C01724) and C04021
// (Game_MakeRoomForWholeRingAndClear_C04021), src/game/w_t131_game.cpp. Each case runs as a guest entry (through the call-in thunk) and as a
// C++ call. The callees are the real natives on synthetic guest memory (their listings give the expected words).
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t100b.h"
#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t126.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t15.h"
#include "ga2/data_addr_wave_t29.h"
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

        // ---------------------------------------------------------------------------------------------- C01819
        constexpr uint32_t kPickSelf = 0x00a40000u, kElems = 0x00a50000u, kRecs = 0x00a60000u, kEntries = 0x00a70000u, kEntries1 = 0x00a71000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kStride = 0x24u, kFlagsAt = 0x20u, kCounterAt = 0x10u;
        constexpr uint64_t kSel = 1u;
#else
        constexpr uint32_t kStride = 0x20u, kFlagsAt = 0xfu, kCounterAt = 0x14u;
        constexpr uint64_t kSel = 0u;
#endif
        // The keyed table of C01811: records of 0x14 bytes ordered by key {5, 9, 12}, key 9 holds two 0x18 byte records (the first with one
        // entry, the second none), key 12 none. The weighted pick sees the ring words at self + 0xbc that match nothing and the entry's
        // counter / flag bytes; the tables it reads (random state, thresholds) are seeded for a pick that succeeds.
        void pickWorld(uint32_t priority)
        {
            for (uint32_t o = 0; o < 0x300u; o += 4u)
                put32(kPickSelf + o, 0u);
            put32(kPickSelf + 4u, kElems);
            put32(kPickSelf + 8u, kElems + 3u * 0x14u);
            for (uint32_t i = 0; i < 16u; ++i)
            {
                put32(kPickSelf + 0xbcu + i * 8u, 0xffff0000u + i);
                put32(kPickSelf + 0xbcu + i * 8u + 4u, 0u);
            }
            const uint32_t keys[3] = {5u, 9u, 12u};
            for (uint32_t j = 0; j < 3u; ++j)
            {
                for (uint32_t o = 0; o < 0x14u; o += 4u)
                    put32(kElems + 0x14u * j + o, 0u);
                put32(kElems + 0x14u * j, keys[j]);
            }
            put32(kElems + 0x14u + 8u, kRecs);
            put32(kElems + 0x14u + 0xcu, kRecs + 2u * 0x18u);
            for (uint32_t o = 0; o < 0x30u; o += 4u)
                put32(kRecs + o, 0u);
            put32(kRecs, priority);
            put32(kRecs + 0xcu, kEntries);
            put32(kRecs + 0x10u, kEntries + kStride);
            put32(kRecs + 0x18u, 0x1357u);
            put32(kRecs + 0x18u + 0xcu, kEntries1);
            put32(kRecs + 0x18u + 0x10u, kEntries1);
            for (uint32_t o = 0; o < 0x40u; o += 4u)
                put32(kEntries + o, 0u);
            put32(kEntries, 0xe0u);
            put32(kEntries + 4u, 0xe4u);
            mem(kEntries)[kFlagsAt] = 2u;
            put32(kEntries + kCounterAt, 9u);
#if GA2_DISC_IS(EIGOU_1)
            mem(kEntries)[0x1c] = 3u;
            mem(kEntries)[0x1f] = 0u;
            put32(kData_Thresholds_C01799 + 4u, 4u);
            put32(kData_RngState_7fd890, 3u);
            put32(kData_RngState_7fd890 + 20u, 5u << 1);
            put32(kData_RngState_7fd890 + 24u, 7u << 1);
#else
            mem(kEntries)[0xd] = 3u;
            mem(kEntries)[0xe] = 0u;
            mem(kEntries)[0xf] = 2u;
            const int32_t table[6] = {0, 1, 1, 1, 2, 2};
            for (uint32_t i = 0; i < 6u; ++i)
                put32(kData_Table6_2e0260 + i * 4u, static_cast<uint32_t>(table[i]));
            put32(kData_RngState_7fd890, 0u);
            put32(kData_RngState_7fd890 + 8u, 5u << 1);
            put32(kData_RngState_7fd890 + 12u, 7u << 1);
#endif
        }
        std::vector<uint8_t> pickImage()
        {
            std::vector<uint8_t> all = bytes(kPickSelf, 0x300u);
            for (auto part : {bytes(kElems, 0x100u), bytes(kRecs, 0x100u), bytes(kEntries, 0x100u), bytes(kEntries1, 0x100u)})
                all.insert(all.end(), part.begin(), part.end());
            return all;
        }
    }

    int runW131ClaimPickedNoExtras()
    {
        EnvGuard guard;
        const int before = counters().failures;
        struct Case
        {
            const char *name;
            uint64_t self, key, sel;
            uint64_t index;
            uint32_t priority;
            uint64_t result; // the 'no claim' result
            bool claims;
        };
        const uint64_t kMinusOne = 0xffffffffffffffffull;
        const Case cases[] = {
            {"key not found", kPickSelf, 7u, kSel, 0u, 0x77u, kMinusOne, false},
            {"negative index", kPickSelf, 9u, kSel, ~0ull, 0x77u, 0u, false},
            {"index equal to the count", kPickSelf, 9u, kSel, 2u, 0x77u, 0u, false},
            {"index with upper bits (whole register)", kPickSelf, 9u, kSel, 0x100000000ull, 0x77u, 0u, false},
            {"index of the empty record", kPickSelf, 9u, kSel, 1u, 0x77u, 0u, false},
            {"element without records", kPickSelf, 12u, kSel, 0u, 0x77u, 0u, false},
            {"claimed", kPickSelf, 9u, kSel, 0u, 0x77u, 0u, true},
            {"claimed, negative priority", kPickSelf, 9u, kSel, 0u, 0xffffff00u, 0u, true},
            {"claimed, upper bits in self and key", 0x1234567800000000ull | kPickSelf, 0xabcdef0000000000ull | 9u, kSel, 0u, 0x77u, 0u, true},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                pickWorld(c.priority);
                const std::vector<uint8_t> start = pickImage();
                std::vector<uint8_t> expected = start;
                const auto put = [&](uint32_t address, uint32_t base, uint32_t value) { std::memcpy(&expected[address - base], &value, 4); };
                if (c.claims)
                {
                    // the pick: counter + 1; the claim fills table entry 0 (the first free one) with the record's entry, the key, the
                    // priority and the three constants the wrapper adds: -1, 0, 0 (t0, t1, t2 of Game_ClaimPickedRecordByKey_C01811)
                    put(kEntries + kCounterAt, kEntries - 0x500u, 10u); // the image: self +0, elements +0x300, records +0x400, entries +0x500
                    const uint32_t entry = kPickSelf + 0x10u;
                    put(entry, kPickSelf, kEntries);
                    put(entry + 4u, kPickSelf, 1u);
                    put(entry + 0x10u, kPickSelf, 0xe4u);
                    put(entry + 0x14u, kPickSelf, 9u);
                    put(entry + 0x18u, kPickSelf, c.priority);
                    put(entry + 0x2cu, kPickSelf, 0xffffffffu);
                    put(entry + 0x30u, kPickSelf, 0u);
                    put(entry + 0x34u, kPickSelf, 0u);
                }
                const uint64_t expectResult = c.claims ? sx(kPickSelf + 0x30u) : c.result;
                const uint64_t got = invoke<&Game_ClaimPickedRecordNoExtras_C01819>(env, guest, kAddr_Game_ClaimPickedRecordNoExtras_C01819, c.self,
                                                                                    c.key, c.sel, c.index);
                if (got != expectResult)
                    std::printf("t131 C01819 case '%s' result %llx expected %llx\n", c.name, static_cast<unsigned long long>(got),
                                static_cast<unsigned long long>(expectResult));
                GA2T_CHECK(got == expectResult);
                GA2T_CHECK(pickImage() == expected);
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn); // the wrapper's frame (0x10): ra at +0
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW131ClaimPickedNoExtras);

    // ---------------------------------------------------------------------------------------------- C04021
    int runW131MakeRoomAndClear()
    {
        EnvGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kObj = 0x00910000u, kRing = 0x00900000u;
        struct Case
        {
            const char *name;
            uint32_t used, end, first, size, start, guard;
            uint64_t expect;
        };
        // ring fields: +0x38 span (used), +0x34 end, +0x30 first, +0x2c size, +0x28 start, +0x24 guard
        const Case cases[] = {
            {"nothing used", 0u, 0x1000u, 0x2000u, 0x1800u, 0x100u, 0x500u, 1u},
            {"size zero", 7u, 0x1000u, 0x2000u, 0u, 0x100u, 0x500u, 1u},
            {"guard in the way of the wrap", 5u, 0x1000u, 0x2000u, 0x1800u, 0x100u, 0x500u, 0u},
            {"size wraps to zero (sign-extended word)", 5u, 0x1000u, 0x2000u, 0xfffff000u, 0x100u, 0x500u, 1u},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kRing + 0x24u, c.guard);
                put32(kRing + 0x28u, c.start);
                put32(kRing + 0x2cu, c.size);
                put32(kRing + 0x30u, c.first);
                put32(kRing + 0x34u, c.end);
                put32(kRing + 0x38u, c.used);
                for (uint32_t o = 0; o < 0x40u; o += 4u)
                    put32(kObj + o, 0x55aa0000u + o);
                put32(kObj + 4u, kRing);
                const std::vector<uint8_t> ring = bytes(kRing, 0x100u);
                std::vector<uint8_t> object = bytes(kObj, 0x40u);
                std::memset(&object[0x10], 0, 4); // the only change: word +0x10 is cleared
                const uint64_t got = invoke<&Game_MakeRoomForWholeRingAndClear_C04021>(env, guest, kAddr_Game_MakeRoomForWholeRingAndClear_C04021,
                                                                                       gptr<void>(kObj));
                if (got != c.expect)
                    std::printf("t131 C04021 case '%s' result %llx\n", c.name, static_cast<unsigned long long>(got));
                GA2T_CHECK(got == c.expect);
                GA2T_CHECK(bytes(kRing, 0x100u) == ring);
                GA2T_CHECK(bytes(kObj, 0x40u) == object);
                GA2T_CHECK(get64(kStack - 0x10u) == pattern(16) && get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW131MakeRoomAndClear);

    // ---------------------------------------------------------------------------------------------- C01724
    namespace
    {
        constexpr uint32_t kKSelf = 0x00900000u, kKRecs = 0x00910000u, kKElems = 0x00920000u, kKItems = 0x00930000u, kObject = 0x00b00000u;
        constexpr uint32_t kKeys[3] = {0u, 5u, 0xFu};
        constexpr unsigned kElemCount[3] = {2u, 3u, 1u};
        constexpr unsigned kItemCount[3][3] = {{1u, 2u, 0u}, {2u, 1u, 3u}, {2u, 0u, 0u}};
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kDiscKey = 0xFu, kStoreAt = 0x6ACu;
        constexpr unsigned kDiscRec = 2u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kDiscKey = 0u, kStoreAt = 0xC70u;
        constexpr unsigned kDiscRec = 0u;
#else
        constexpr uint32_t kDiscKey = 0u, kStoreAt = 0xB04u;
        constexpr unsigned kDiscRec = 0u;
#endif
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kItemSize = 0x24u;
        constexpr bool kIsC06828 = false;
#else
        constexpr uint32_t kItemSize = 0x20u;
        constexpr bool kIsC06828 = true;
#endif
        uint32_t priorityOf(unsigned r, unsigned e) { return r == 2u ? 0xfffffff0u : 0x40u * r + e + 0x11u; }
        uint32_t itemAddr(unsigned r, unsigned e, unsigned i) { return kKItems + 0x10000u * r + 0x1000u * e + kItemSize * i; }
        // The keyed table (records of 0x14 bytes, first word the key, +8 / +0xc the vector of 0x18 byte elements); element: word 0 the
        // priority, +0xc / +0x10 the vector of items (word +4 the object's id); the claim table (three 0x38 byte entries from +0x10) is free.
        void buildKeyed()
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
                    put32(el + 0xcu, itemAddr(r, e, 0u));
                    put32(el + 0x10u, itemAddr(r, e, kItemCount[r][e]));
                    for (unsigned i = 0; i < kItemCount[r][e]; ++i)
                        put32(itemAddr(r, e, i) + 4u, 0x7000u + 0x100u * r + 0x10u * e + i);
                }
            }
        }
        struct Expect
        {
            bool claim = false;
            uint64_t v0 = 0u;
            uint32_t item = 0u, id = 0u, priority = 0u;
        };
        // From the listings of the claim callees: idx (whole register) must be below the element count (the 3 operand mult word on a
        // negative idx is the count), sub (whole register) below the item count; C06828's leftover v0 on a negative sub is idx * 24.
        Expect expectFor(int64_t idx, int64_t sub)
        {
            Expect x;
            const unsigned r = kDiscRec;
            const int64_t count = kElemCount[r];
            if (idx < 0)
            {
                x.v0 = kIsC06828 ? static_cast<uint64_t>(count) : 0u;
                return x;
            }
            if (!(idx < count))
                return x;
            if (sub < 0)
            {
                x.v0 = kIsC06828 ? sx(static_cast<uint32_t>(idx) * 24u) : 0u;
                return x;
            }
            const int64_t items = kItemCount[r][idx];
            if (!(static_cast<uint64_t>(sub) < static_cast<uint64_t>(items)))
                return x;
            x.claim = true;
            x.item = itemAddr(r, static_cast<unsigned>(idx), static_cast<unsigned>(sub));
            x.id = 0x7000u + 0x100u * r + 0x10u * static_cast<uint32_t>(idx) + static_cast<uint32_t>(sub);
            x.priority = priorityOf(r, static_cast<unsigned>(idx));
            x.v0 = sx(kKSelf + 0x10u + 0x20u);
            return x;
        }
    }

    int runW131ClaimKeyedItemAndStoreIndex()
    {
        EnvGuard guard;
        const int before = counters().failures;
        const int64_t idxs[] = {0, 1, 2, 3, -1, 0x100000000ll, 0xffffffffll, 0x7fffffffll, 0x100000001ll};
        const int64_t subs[] = {0, 1, 2, 3, -1, 0x100000000ll, 0xffffffffll};
        for (bool guest : {true, false})
            for (int64_t idx : idxs)
                for (int64_t sub : subs)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    buildKeyed();
                    put32(kData_Ptr_C01724_Table_t131, kKSelf);
                    for (uint32_t o = 0; o < 0x1000u; o += 4u)
                        put32(kObject + o, 0x6c6c0000u + o);
                    const std::vector<uint8_t> objectBefore = bytes(kObject, 0x1000u);
                    const Expect x = expectFor(idx, sub);
                    const uint64_t got = invoke<&Game_ClaimKeyedItemAndStoreIndex_C01724>(env, guest, kAddr_Game_ClaimKeyedItemAndStoreIndex_C01724,
                                                                                          gptr<void>(kObject), static_cast<uint64_t>(idx),
                                                                                          static_cast<uint64_t>(sub));
                    if (got != x.v0)
                        std::printf("t131 C01724 idx %llx sub %llx result %llx expected %llx\n", static_cast<unsigned long long>(idx),
                                    static_cast<unsigned long long>(sub), static_cast<unsigned long long>(got), static_cast<unsigned long long>(x.v0));
                    GA2T_CHECK(got == x.v0);
                    const uint32_t entry = kKSelf + 0x10u;
                    if (x.claim)
                    {
                        GA2T_CHECK(get32(entry) == x.item && get32(entry + 4u) == 1u && get32(entry + 8u) == 0u);
                        GA2T_CHECK(get32(entry + 0x10u) == x.id && get32(entry + 0x14u) == kDiscKey && get32(entry + 0x18u) == x.priority);
                        GA2T_CHECK(get32(entry + 0x2cu) == 0xffffffffu && get32(entry + 0x30u) == 0u && get32(entry + 0x34u) == 0u);
                    }
                    else
                        for (uint32_t o = 0; o < 0xa8u; o += 4u)
                            GA2T_CHECK(get32(entry + o) == 0u);
                    // the object: only the word at the disc's offset changed, to the low word of idx
                    std::vector<uint8_t> objectAfter = objectBefore;
                    const uint32_t low = static_cast<uint32_t>(idx);
                    std::memcpy(&objectAfter[kStoreAt], &low, 4);
                    GA2T_CHECK(bytes(kObject, 0x1000u) == objectAfter);
                    // the wrapper's frame (0x20): s0 +0, s1 +8, ra +0x10
                    GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == kReturn);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW131ClaimKeyedItemAndStoreIndex);
}
GA2_END_DISC_NS
