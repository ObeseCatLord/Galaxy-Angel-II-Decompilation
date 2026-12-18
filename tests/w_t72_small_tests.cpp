// Art-free tests of the wave t72 small natives (compiled once per disc): the entry queries C04146, the key search C07207, the
// list walk with the -1.0 default C01636, the cg list reset C06910, the stream seeks C07143 / C02793, the reference replacements
// C01167, the pool node release with delete C01188, the entry record builder C03403, the name copy with commit C01190 and the
// counted Cg release C01668 (src/game/w_t72_small.cpp). Expected values are worked out from the instruction listings (dossiers),
// not from the sources under test. The callees run for real: Common_ReplaceReference_C00617 (+0x28 of the object takes the value,
// the value's word +0x18 is incremented), Cg_SetFloats60 (kind 0, 1 or 2 objects take a at +0x60 and b at +0x64), the node pool push
// of C00195 (the node at the free head gets +4 the owner tag, +8 the released node, +0xc 2, +0x10 the old used head), the heap
// release C00060, Libc_strcpy, Game_SetCgListVisibleW458 / Cg_SetVisible (bit 0x20000000 of the flags +0x10 of a kind 0 object),
// Game_StoreReturnValue_C01897 / Game_ClearWord_C01898 (+0x188 := 1 / 0) and Game_C02540 / C02541 (+0x98 := 1 / 0 of every node of
// the list at +0x10).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/data_addr_wave_t72.h"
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
        struct CtxGuard72
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard72()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        [[maybe_unused]] uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        [[maybe_unused]] void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        [[maybe_unused]] void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        [[maybe_unused]] uint16_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        [[maybe_unused]] void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        [[maybe_unused]] void beginCtx()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }
        [[maybe_unused]] std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        constexpr uint32_t kSelf = 0x00800000u, kOut = 0x00810000u, kHolder = 0x00900000u;
    }

    // ------------------------------------------------------------------------------------------------ C04146
    int runW72QueryEntry()
    {
        CtxGuard72 guard;
        const int before = counters().failures;
        // entry i: the word at +0x50 + 0x10 i, the flags at +0x4c + 0x10 i
        struct Entry { uint32_t word, flags; };
        auto fill = [&](const Entry (&e)[8]) {
            installArena();
            std::memset(mem(kSelf), 0xCD, 0x100);
            for (uint32_t i = 0; i < 8; ++i)
            {
                W32(kSelf + 0x50 + 0x10 * i, e[i].word);
                W32(kSelf + 0x4C + 0x10 * i, e[i].flags);
                W32(kSelf + 0x58 + 0x10 * i, 0x1000u + i);
            }
        };
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // the model: some entry with a non-negative word, bit 2 clear and bits 0 and 1 set
        auto model = [](const Entry (&e)[8]) {
            for (const Entry &x : e)
                if (!(x.word & 0x80000000u) && !(x.flags & 4u) && (x.flags & 3u) == 3u)
                    return 1u;
            return 0u;
        };
        auto run = [&](const Entry (&e)[8], uint64_t index) {
            fill(e);
            const auto selfBefore = snap(kSelf, 0x100);
            const uint32_t r = Game_QueryEntry_C04146(gptr<void>(kSelf), index);
            GA2T_CHECK(snap(kSelf, 0x100) == selfBefore);
            GA2T_CHECK(r == model(e));
            return r;
        };
        const Entry none[8] = {};
        GA2T_CHECK(run(none, 0) == 0u);
        // each entry alone qualifies (flags 3, also 0xb: other bits ignored); the index argument is not read
        for (uint32_t i = 0; i < 8; ++i)
            for (uint32_t flags : {3u, 0xBu, 0xFFFFFFFBu})
            {
                Entry e[8] = {};
                for (auto &x : e)
                    x = {0x10u, 1u}; // decoys: bit 1 missing
                e[i] = {0x7FFFFFFFu, flags};
                GA2T_CHECK(run(e, 0) == 1u);
                GA2T_CHECK(run(e, 0xFFFFFFFFFFFFFFFFull) == 1u);
            }
        // each reason to skip an entry: negative word, bit 2 set, bit 0 clear, bit 1 clear
        const Entry skips[] = {{0x80000000u, 3u}, {0xFFFFFFFFu, 3u}, {0x10u, 7u}, {0x10u, 2u}, {0x10u, 1u}, {0x10u, 0u}, {0x10u, 6u}, {0x10u, 4u}};
        for (const Entry &s : skips)
            for (uint32_t i = 0; i < 8; ++i)
            {
                Entry e[8] = {};
                e[i] = s;
                GA2T_CHECK(run(e, 5) == 0u);
            }
        // a later entry qualifies after skipped ones
        {
            Entry e[8] = {{0x80000000u, 3u}, {0x10u, 7u}, {0x10u, 1u}, {0x10u, 2u}, {0x10u, 0u}, {0x10u, 0u}, {0x10u, 0u}, {0x0u, 3u}};
            GA2T_CHECK(run(e, 1) == 1u);
        }
        Rng rng(72);
        for (int round = 0; round < 200; ++round)
        {
            Entry e[8];
            for (auto &x : e)
                x = {rng.next() ^ (rng.next() << 16), rng.below(3) ? rng.below(8) : rng.next()};
            run(e, rng.next());
        }
#else
        // the entry named by the index (a whole register): its word +0x58 unless its word +0x50 is negative; entries 8 and up give 0
        auto run = [&](const Entry (&e)[8], uint64_t index) {
            fill(e);
            const auto selfBefore = snap(kSelf, 0x100);
            const uint32_t r = Game_QueryEntry_C04146(gptr<void>(kSelf), index);
            GA2T_CHECK(snap(kSelf, 0x100) == selfBefore);
            return r;
        };
        Entry e[8];
        for (uint32_t i = 0; i < 8; ++i)
            e[i] = {0x100u + i, 0u};
        for (uint32_t i = 0; i < 8; ++i)
            GA2T_CHECK(run(e, i) == 0x1000u + i);
        for (uint32_t i = 0; i < 8; ++i)
        {
            Entry f[8];
            for (uint32_t k = 0; k < 8; ++k)
                f[k] = {0x100u + k, 0xFFFFFFFFu};
            f[i].word = 0x80000000u; // negative: 0 for this entry only
            for (uint32_t k = 0; k < 8; ++k)
                GA2T_CHECK(run(f, k) == (k == i ? 0u : 0x1000u + k));
            f[i].word = 0xFFFFFFFFu;
            GA2T_CHECK(run(f, i) == 0u);
            f[i].word = 0x7FFFFFFFu;
            GA2T_CHECK(run(f, i) == 0x1000u + i);
        }
        // the index is unsigned and a whole register: 8, 9, 0xffffffff, bit 32 set, all ones give 0
        for (uint64_t index : {8ull, 9ull, 0x7FFFFFFFull, 0x80000000ull, 0xFFFFFFFFull, 0x100000000ull, 0x100000003ull, 0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFF8ull})
            GA2T_CHECK(run(e, index) == 0u);
        // the word at +0x58 comes back as it is (a negative word too)
        W32(kSelf + 0x58 + 0x10 * 3, 0x80000001u);
        GA2T_CHECK(Game_QueryEntry_C04146(gptr<void>(kSelf), 3) == 0x80000001u);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW72QueryEntry);

#if !GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C07207
    int runW72FindSlotFloatPair()
    {
        CtxGuard72 guard;
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kSlots = 3;
#else
        constexpr uint32_t kSlots = 4;
#endif
        constexpr uint32_t kObj = 0x00820000u, kA = 0x00830000u, kB = 0x00830010u;
        auto obj = [](uint32_t i) { return kObj + 0x100u * i; };
        // slot i (word +0x50 + 8 i) points at object i + 1 whose word +8 is key[i]; floats 0x3f000000 + i / 0x40000000 + i
        auto setup = [&](const uint32_t (&key)[6], uint32_t present) {
            installArena();
            std::memset(mem(kSelf), 0, 0x100);
            for (uint32_t i = 0; i < 6; ++i)
            {
                W32(kSelf + 0x50 + 8 * i, (present >> i) & 1u ? obj(i + 1) : 0u);
                W32(kSelf + 0x54 + 8 * i, 0xEEEEEEEEu); // the odd words are not slots
                W32(obj(i + 1) + 8, key[i]);
                W32(obj(i + 1) + 0x1C, 0x3F000000u + i);
                W32(obj(i + 1) + 0x20, 0x40000000u + i);
            }
            W32(kA, 0x11111111u);
            W32(kB, 0x22222222u);
        };
        auto run = [&](uint64_t k) { return Game_FindSlotFloatPair_C07207(gptr<void>(kSelf), k, gptr<void>(kA), gptr<void>(kB)); };
        const uint32_t keys[6] = {5u, 6u, 7u, 8u, 9u, 10u};
        // every slot is found (only the first kSlots exist), the floats come back as words
        for (uint32_t i = 0; i < 6; ++i)
        {
            setup(keys, 0x3Fu);
            const uint32_t r = run(keys[i]);
            if (i < kSlots)
                GA2T_CHECK(r == 1u && R32(kA) == 0x3F000000u + i && R32(kB) == 0x40000000u + i);
            else
                GA2T_CHECK(r == 0u && R32(kA) == 0x11111111u && R32(kB) == 0x22222222u);
        }
        // no match: nothing is written
        setup(keys, 0x3Fu);
        GA2T_CHECK(run(4u) == 0u && R32(kA) == 0x11111111u && R32(kB) == 0x22222222u);
        // null slots are skipped (also for the key 0 that the object word of a null slot would never be read for)
        setup(keys, 0x3Fu & ~1u);
        GA2T_CHECK(run(5u) == 0u && R32(kA) == 0x11111111u);
        setup(keys, 0x3Fu & ~2u);
        GA2T_CHECK(run(6u) == 0u && run(7u) == 1u && R32(kA) == 0x3F000002u);
        setup(keys, 0u);
        GA2T_CHECK(run(0u) == 0u && R32(kA) == 0x11111111u);
        // the first match wins
        {
            const uint32_t dup[6] = {7u, 7u, 7u, 7u, 7u, 7u};
            setup(dup, 0x3Fu & ~1u);
            GA2T_CHECK(run(7u) == 1u && R32(kA) == 0x3F000001u && R32(kB) == 0x40000001u);
        }
        // the key is a whole register compared with the sign-extended word
        {
            const uint32_t neg[6] = {0xFFFFFFF0u, 0x7FFFFFFFu, 0x80000000u, 1u, 0u, 0u};
            setup(neg, 0x3Fu);
            GA2T_CHECK(run(0xFFFFFFFFFFFFFFF0ull) == 1u && R32(kA) == 0x3F000000u);
            setup(neg, 0x3Fu);
            GA2T_CHECK(run(0x00000000FFFFFFF0ull) == 0u);
            GA2T_CHECK(run(0x1FFFFFFFFull) == 0u && run(0x100000001ull) == 0u);
            GA2T_CHECK(run(0x7FFFFFFFull) == 1u && R32(kA) == 0x3F000001u);
            GA2T_CHECK(run(0xFFFFFFFF80000000ull) == 1u && R32(kA) == 0x3F000002u);
            GA2T_CHECK(run(0x80000000ull) == 0u);
        }
        // an equal key in the first slot after the last slot read is not seen
        {
            const uint32_t last[6] = {1u, 2u, 3u, 4u, 5u, 6u};
            setup(last, 0x3Fu);
            GA2T_CHECK(run(kSlots == 3 ? 4u : 5u) == 0u);
            GA2T_CHECK(run(kSlots == 3 ? 3u : 4u) == 1u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW72FindSlotFloatPair);
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C01636
    int runW72SetFloats60OfList()
    {
        CtxGuard72 guard;
        const int before = counters().failures;
        constexpr uint32_t kList = 0x00820000u, kVec = 0x00821000u, kObjs = 0x00830000u;
        auto obj = [](uint32_t i) { return kObjs + 0x100u * i; };
        // the vector of n object pointers; object i has kind kinds[i] and the floats start as 0xAAAAAAAA
        auto setup = [&](const std::vector<uint32_t> &kinds, const std::vector<bool> &nulls) {
            installArena();
            W32(kData_Holder_t72, kHolder);
            W32(kList + 4, kVec);
            W32(kList + 8, kVec + 4u * static_cast<uint32_t>(kinds.size()));
            for (uint32_t i = 0; i < kinds.size(); ++i)
            {
                W32(kVec + 4 * i, nulls[i] ? 0u : obj(i));
                W32(obj(i) + 8, kinds[i]);
                W32(obj(i) + 0x60, 0xAAAAAAAAu);
                W32(obj(i) + 0x64, 0xAAAAAAAAu);
            }
        };
        auto F = [](uint32_t bits) { return ::ga2::floatFromBits(bits); };
        auto run = [&](uint32_t aBits, uint32_t bBits, const std::vector<uint32_t> &kinds, const std::vector<bool> &nulls) {
            setup(kinds, nulls);
            Game_SetFloats60OfList_C01636(F(aBits), F(bBits), gptr<void>(kList));
            // b is replaced by a when its bits are exactly -1.0
            const uint32_t expectB = bBits == 0xBF800000u ? aBits : bBits;
            for (uint32_t i = 0; i < kinds.size(); ++i)
            {
                const bool stored = !nulls[i] && kinds[i] <= 2u;
                GA2T_CHECK(R32(obj(i) + 0x60) == (stored ? aBits : 0xAAAAAAAAu));
                GA2T_CHECK(R32(obj(i) + 0x64) == (stored ? expectB : 0xAAAAAAAAu));
            }
        };
        // the three kinds that store, a kind that does not, a null element, the order is kept
        run(0x3F800000u, 0x40000000u, {0, 1, 2, 3, 0, 4, 7}, {false, false, false, false, true, false, false});
        run(0x41200000u, 0xBF800000u, {0, 2, 1}, {false, false, false}); // b is -1.0: replaced by a
        run(0xBF800000u, 0xBF800000u, {1, 1}, {false, false});
        // near misses of -1.0 keep b
        for (uint32_t b : {0xBF800001u, 0xBF7FFFFFu, 0x3F800000u, 0x80000000u, 0x00000000u, 0xFF800000u, 0x7FC00000u, 0xFFFFFFFFu, 0xBF000000u})
            run(0x12345678u, b, {0, 2}, {false, false});
        // an empty list calls nothing (the first test of begin against end)
        run(0x3F800000u, 0x3F800000u, {}, {});
        // a single element
        run(0x40490FDBu, 0xC0000000u, {2}, {false});
        return counters().failures - before;
    }
    GA2T_REGISTER(runW72SetFloats60OfList);
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C06910
    int runW72HideTenCgLists()
    {
        CtxGuard72 guard;
        const int before = counters().failures;
        const uint32_t offsets[10] = {0x7F4, 0x818, 0x83C, 0x860, 0x884, 0x8F0, 0x914, 0x8CC, 0x8A8, 0x940};
        constexpr uint32_t kVecs = 0x00840000u, kObjs = 0x00850000u;
        beginCtx();
        W32(kData_Holder_t72, kHolder);
        std::memset(mem(kSelf), 0x5A, 0xA00);
        // each of the ten sub objects: flag word +0x1c (bit 0 set, other bits), one list entry (a kind 0 object, visible), index 0
        for (uint32_t i = 0; i < 10; ++i)
        {
            const uint32_t sub = kSelf + offsets[i];
            W32(sub + 4, kVecs + 0x10u * i);
            W32(sub + 8, kVecs + 0x10u * i + 4);
            W32(sub + 0x10, 0u);
            W32(sub + 0x1C, 0xFFFFFFFFu);
            W32(kVecs + 0x10u * i, kObjs + 0x100u * i);
            W32(kObjs + 0x100u * i + 8, 0u);
            W32(kObjs + 0x100u * i + 0x10, 0xFFFFFFFFu);
        }
        const uint32_t rest = R32(kSelf + 0x100);
        Game_HideTenCgLists_C06910(gptr<void>(kSelf));
        for (uint32_t i = 0; i < 10; ++i)
        {
            const uint32_t sub = kSelf + offsets[i];
            GA2T_CHECK(R32(sub + 0x1C) == 0xFFFFFFFEu);              // bit 0 cleared, the rest kept
            GA2T_CHECK(R32(kObjs + 0x100u * i + 0x10) == 0xDFFFFFFFu); // the entry is hidden through Cg_SetVisible
            GA2T_CHECK(R32(sub + 4) == kVecs + 0x10u * i);
        }
        GA2T_CHECK(R32(kSelf + 0x100) == rest);
        // an empty list is left alone but the flag bit still goes
        W32(kSelf + 0x7F4 + 8, R32(kSelf + 0x7F4 + 4));
        W32(kSelf + 0x7F4 + 0x1C, 0x13u);
        W32(kObjs + 0x10, 0xFFFFFFFFu);
        Game_HideTenCgLists_C06910(gptr<void>(kSelf));
        GA2T_CHECK(R32(kSelf + 0x7F4 + 0x1C) == 0x12u && R32(kObjs + 0x10) == 0xFFFFFFFFu);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW72HideTenCgLists);
#endif

    // ------------------------------------------------------------------------------------------------ C07143 / C02793
    namespace
    {
        constexpr uint32_t kInner = 0x00801000u, kBlock = 0x00802000u, kBase = 0x00700000u, kTable0 = 0x1234u;
        constexpr uint32_t kSlotA = 0x00910000u, kSlotB = 0x00911000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTab = 0x174, kIdxWord = 0x544; // Game_GetTableWord174; the holder word of a negative byte
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTab = 0x178, kIdxWord = 0x5FC;
#else
        constexpr uint32_t kTab = 0x178, kIdxWord = 0x554;
#endif
        uint32_t tabAddr(int32_t idx) { return kHolder + kTab + 4u * static_cast<uint32_t>(idx); }

        // self -> inner -> block: the byte 0 is at block + 2, the table word 0 at block + 4
        void seedStream(int8_t b0)
        {
            beginCtx();
            W32(kSelf, kInner);
            W32(kInner + 4, kBase);
            W32(kInner + 8, kBlock);
            W32(kInner + 0x10, 0x55u);
            W8(kBlock + 2, static_cast<uint8_t>(b0));
            W32(kBlock + 4, kTable0);
            W32(kData_Holder_t72, kHolder);
        }
        bool seeked() { return R32(kInner + 8) == kBase + kTable0 && R32(kInner + 0x10) == 0u; }
        bool notSeeked() { return R32(kInner + 8) == kBlock && R32(kInner + 0x10) == 0x55u; }
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    int runW72SeekIfSlotMatchesHolderWord544()
    {
        CtxGuard72 guard;
        const int before = counters().failures;
        auto run = [&]() { return Game_SeekStreamIfSlotMatchesHolderWord544_C07143(gptr<void>(kSelf)); };
        // slot A sits at the table index of the byte (the holder word +0x544 for a negative byte); its word +0x168 is `tag`
        auto setup = [&](int8_t b0, uint32_t word544, uint32_t tag) {
            seedStream(b0);
            const int32_t idx = b0 >= 0 ? b0 : static_cast<int32_t>(word544);
            W32(kHolder + 0x544, word544);
            W32(tabAddr(0), kSlotB);
            W32(tabAddr(idx + 1), kSlotB);
            W32(tabAddr(idx - 1), kSlotB);
            W32(tabAddr(idx), kSlotA);
            W32(kSlotA + 0x168, tag);
            W32(kSlotB + 0x168, 0x77777u); // decoy slot
        };
        for (int8_t b : {int8_t(0), int8_t(2), int8_t(127)})
        {
            setup(b, 7u, 7u); // the word +0x168 equals the holder word +0x544
            GA2T_CHECK(run() == 0u && seeked());
            setup(b, 7u, 8u);
            GA2T_CHECK(run() == 0u && notSeeked());
            setup(b, 0u, 0u);
            GA2T_CHECK(run() == 0u && seeked());
        }
        // a negative byte: the holder word is the index (no test that it is positive) and is compared with the slot word
        for (uint32_t w : {5u, 0u, 0xFFFFFFFEu, 0x7Fu})
        {
            setup(-1, w, w);
            GA2T_CHECK(run() == 0u && seeked());
            setup(-1, w, w + 1u);
            GA2T_CHECK(run() == 0u && notSeeked());
        }
        setup(-128, 3u, 3u);
        GA2T_CHECK(run() == 0u && seeked());
        // no slot
        setup(2, 4u, 4u);
        W32(tabAddr(2), 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        // the comparison is of the whole word (high bits count)
        setup(2, 0x80000001u, 1u);
        GA2T_CHECK(run() == 0u && notSeeked());
        setup(2, 0x80000001u, 0x80000001u);
        GA2T_CHECK(run() == 0u && seeked());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW72SeekIfSlotMatchesHolderWord544);
#else
    int runW72SeekIfSlotMatchesHolderIndex()
    {
        CtxGuard72 guard;
        const int before = counters().failures;
        auto run = [&]() { return Game_SeekStreamIfSlotMatchesHolderIndex_C02793(gptr<void>(kSelf)); };
        auto setup = [&](int8_t b0, uint32_t word, uint32_t tag) {
            seedStream(b0);
            const int32_t idx = b0 >= 0 ? b0 : static_cast<int32_t>(word);
            W32(kHolder + kIdxWord, word);
            W32(tabAddr(0), kSlotB);
            W32(tabAddr(idx + 1), kSlotB);
            W32(tabAddr(idx - 1), kSlotB);
            W32(tabAddr(idx), kSlotA);
            W32(kSlotA + 0x168, tag);
            W32(kSlotB + 0x168, 0x77777u);
        };
        for (int8_t b : {int8_t(0), int8_t(2), int8_t(127)})
        {
            setup(b, 9u, 9u);
            GA2T_CHECK(run() == 0u && seeked());
            setup(b, 9u, 10u);
            GA2T_CHECK(run() == 0u && notSeeked());
        }
        // a negative byte takes the holder word as the index; it must be positive
        for (uint32_t w : {1u, 5u, 0x7Fu})
        {
            setup(-1, w, w);
            GA2T_CHECK(run() == 0u && seeked());
            setup(-1, w, w ^ 1u);
            GA2T_CHECK(run() == 0u && notSeeked());
        }
        for (uint32_t w : {0u, 0xFFFFFFFFu, 0x80000000u, 0xFFFFFFFEu})
        {
            setup(-1, w, w);
            // the table word the original does not read would qualify: index 0 and the word itself
            W32(tabAddr(0), kSlotA);
            GA2T_CHECK(run() == 0u && notSeeked());
        }
        setup(-128, 3u, 3u);
        GA2T_CHECK(run() == 0u && seeked());
        // no slot
        setup(2, 4u, 4u);
        W32(tabAddr(2), 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        setup(2, 0x80000001u, 0x80000001u);
        GA2T_CHECK(run() == 0u && seeked());
        setup(2, 0x80000001u, 1u);
        GA2T_CHECK(run() == 0u && notSeeked());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW72SeekIfSlotMatchesHolderIndex);
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_1)
    // ------------------------------------------------------------------------------------------------ C01167
    int runW72ReplaceReferencesBySelector()
    {
        CtxGuard72 guard;
        const int before = counters().failures;
        // the listings: the entry count, the reference words, the plain value words, the selected value words, the selector word
#if GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCount = 2, kRefs = 0x18, kRefStep = 4, kPlain = 0x20, kPlainStep = 8, kSel = 0x24, kSelStep = 8, kSelector = 0x30;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCount = 5, kRefs = 0x1C, kRefStep = 4, kPlain = 0x34, kPlainStep = 4, kSel = 0x70, kSelStep = 0, kSelector = 0x74;
#else // eigou-2
        constexpr uint32_t kCount = 3, kRefs = 0x18, kRefStep = 4, kPlain = 0x24, kPlainStep = 8, kSel = 0x28, kSelStep = 8, kSelector = 0x3C;
#endif
        constexpr uint32_t kRef = 0x00810000u, kVal = 0x00820000u;
        auto ref = [](uint32_t i) { return kRef + 0x1000u * i; };
        auto plain = [](uint32_t i) { return kVal + 0x100u * i; };         // the plain value object of entry i
        // the selected value object of entry i (eigou-1 has the one word +0x70 for every entry)
        auto selected = [](uint32_t i) { return kVal + 0x800u + 0x100u * (kSelStep != 0 ? i : 0u); };
        auto setup = [&](uint32_t word8, uint32_t selector) {
            beginCtx();
            std::memset(mem(kSelf), 0x5A, 0x100);
            W32(kSelf + 4, 0x4321u);
            W32(kSelf + 8, word8);
            W32(kSelf + kSelector, selector);
            for (uint32_t i = 0; i < kCount; ++i)
            {
                W32(kSelf + kRefs + kRefStep * i, ref(i));
                W32(ref(i) + 8, 0u);
                W32(ref(i) + 0x28, 0u);
                W32(kSelf + kPlain + kPlainStep * i, plain(i));
                W32(kSelf + kSel + kSelStep * i, selected(i));
                W32(plain(i) + 0x18, 10u);
                W32(selected(i) + 0x18, 100u);
            }
        };
        auto check = [&](uint32_t word8, uint32_t selector) {
            setup(word8, selector);
            GA2T_CHECK(Game_ReplaceReferencesBySelector_C01167(gptr<void>(kSelf)) == 0u);
            uint32_t selectedUses = 0;
            for (uint32_t i = 0; i < kCount; ++i)
            {
                // the selected value only for the entry the selector names, and only with the word +8 non-zero
                const bool useSelected = word8 != 0u && selector == i;
                const uint32_t value = useSelected ? selected(i) : plain(i);
                selectedUses += useSelected ? 1u : 0u;
                GA2T_CHECK(R32(ref(i) + 0x28) == value);
                GA2T_CHECK(R32(plain(i) + 0x18) == (useSelected ? 10u : 11u));
            }
            for (uint32_t i = 0; i < (kSelStep != 0 ? kCount : 1u); ++i)
                GA2T_CHECK(R32(selected(i) + 0x18) == 100u + (kSelStep != 0 ? (word8 != 0u && selector == i ? 1u : 0u) : selectedUses));
        };
        for (uint32_t word8 : {0u, 1u, 0x80000000u, 0xFFFFFFFFu})
            for (uint32_t selector : {0u, 1u, 2u, 3u, 4u, 5u, 0xFFFFFFFFu, 0x80000001u, 0x100u})
                check(word8, selector);
        // the reference objects that are busy (word +8) keep their word +0x28
        setup(1u, 0u);
        W32(ref(kCount - 1) + 8, 1u);
        GA2T_CHECK(Game_ReplaceReferencesBySelector_C01167(gptr<void>(kSelf)) == 0u);
        GA2T_CHECK(R32(ref(kCount - 1) + 0x28) == 0u && R32(ref(0) + 0x28) == selected(0));
        // a zero reference word is passed on (the replacement then does nothing: a null object)
        setup(0u, 0u);
        W32(kSelf + kRefs, 0u);
        GA2T_CHECK(Game_ReplaceReferencesBySelector_C01167(gptr<void>(kSelf)) == 0u && R32(plain(0) + 0x18) == 10u);
        // the selected value of the entry may be zero: the reference word +0x28 then takes zero without a count
        setup(1u, 0u);
        W32(kSelf + kSel, 0u);
        GA2T_CHECK(Game_ReplaceReferencesBySelector_C01167(gptr<void>(kSelf)) == 0u && R32(ref(0) + 0x28) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW72ReplaceReferencesBySelector);
#endif

    // ------------------------------------------------------------------------------------------------ pool and heap helpers
    namespace
    {
        // The owner tag of the pool push of C00195 (the address 0x20 before the function on that disc).
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kTag = 0x10b888u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTag = 0x10b908u;
#else
        constexpr uint32_t kTag = 0x10b8f0u; // mugen-1, eigou-1, eigou-2
#endif
        constexpr uint32_t kPool = kData_Obj_NodePool_C00038;
        constexpr uint32_t kNodes = 0x00c02000u; // free pool entries, 0x100 apart
        uint32_t entry(uint32_t i) { return kNodes + 0x100u * i; }
        // Free list of 4 entries, empty used list, count 1 with high-water mark 1.
        void seedPool()
        {
            for (uint32_t i = 0; i < 4; ++i)
                W32(entry(i) + 0x10, i < 3 ? entry(i + 1) : 0u);
            W32(kPool + 8, entry(0));
            W32(kPool + 0xC, 0x5555u);
            W32(kPool + 0x10, 1u);
            W32(kPool + 0x14, 1u);
        }
        // `nodes` have been pushed in order (node i = entry i).
        bool poolAfter(const std::vector<uint32_t> &nodes)
        {
            const uint32_t k = static_cast<uint32_t>(nodes.size());
            bool ok = R32(kPool + 8) == entry(k) && R32(kPool + 0x10) == 1u + k && R32(kPool + 0x14) == 1u + k;
            ok = ok && R32(kPool + 0xC) == (k ? entry(k - 1) : 0x5555u);
            for (uint32_t i = 0; i < k; ++i)
                ok = ok && R32(entry(i)) == 0u && R32(entry(i) + 4) == kTag && R32(entry(i) + 8) == nodes[i] &&
                     R32(entry(i) + 0xC) == 2u && R32(entry(i) + 0x10) == (i ? entry(i - 1) : 0x5555u);
            return ok;
        }
    }

    // ------------------------------------------------------------------------------------------------ C01188
    int runW72ReleaseTwoPoolNodesAndDelete()
    {
        CtxGuard72 guard;
        const int before = counters().failures;
        using namespace t57env;
        constexpr uint32_t kNodeA = 0x00c10000u, kNodeB = 0x00c10010u;
        struct Case { uint32_t w44, w48; std::vector<uint32_t> pushed; };
        const Case cases[] = {{kNodeA, kNodeB, {kNodeA, kNodeB}}, {0u, kNodeB, {kNodeB}}, {kNodeA, 0u, {kNodeA}}, {0u, 0u, {}},
                              {0x80001000u, 0xFFFFFFF0u, {0x80001000u, 0xFFFFFFF0u}}};
        // the pool nodes, without and with bit 0 of flags; for bit 0 the object itself goes to C00060 (its result is returned)
        for (const Case &c : cases)
            for (uint32_t flags : {0u, 2u, 0xFFFFFFFEu, 1u, 3u, 0xFFFFFFFFu})
            {
                Env57 env;
                seedPool();
                const uint32_t self = allocate57(0x80u).addr;
                std::memset(mem(self), 0x77, 0x80);
                W32(self + 0x44, c.w44);
                W32(self + 0x48, c.w48);
                const auto selfBefore = snap(self, 0x80);
                const auto start = heapImage57(); // the heap object, its statistics, the block and the node pool object
                auto reset = [&]() {
                    std::memcpy(mem(kData_Heap_Default - 0x100u), start.data(), 0x300u);
                    std::memcpy(mem(kBlock57), start.data() + 0x300u, start.size() - 0x300u);
                    std::memset(mem(kNodes), 0, 0x400);
                    seedPool();
                };
                // the model: the pool pushes of the listing's order (+0x44 then +0x48), then C00060(self) with bit 0 of flags
                uint64_t expected = 0;
                for (uint32_t w : {c.w44, c.w48})
                    if (w != 0u)
                        Common_ReleasePoolNode_C00195(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))));
                if (flags & 1u)
                    expected = C00060(gptr<void>(self));
                const auto expectedHeap = heapImage57();
                reset();
                const uint64_t r = Game_ReleaseTwoPoolNodesAndDelete_C01188(gptr<void>(self), flags);
                GA2T_CHECK(r == expected);
                GA2T_CHECK(poolAfter(c.pushed));
                GA2T_CHECK(heapImage57() == expectedHeap);
                if (!(flags & 1u))
                    GA2T_CHECK(snap(self, 0x80) == selfBefore); // nothing is cleared
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW72ReleaseTwoPoolNodesAndDelete);

    // ------------------------------------------------------------------------------------------------ C03403
    int runW72BuildTwoEntryRecords()
    {
        CtxGuard72 guard;
        const int before = counters().failures;
        constexpr uint32_t kO = 0x00830000u, kM1 = 0x00840000u, kM2 = 0x00841000u;
        // object o has the words +0x54 (low half kept), +0x64 and +0x68 (Cg_GetWord0C: the word +0xc of the object at +0x68, 0 for none)
        auto build = [&](uint32_t present, uint32_t w54a, uint32_t w54b, uint32_t m68a, uint32_t m68b) {
            installArena();
            std::memset(mem(kSelf), 0, 0x100);
            std::memset(mem(kOut), 0xEE, 0x40);
            const uint32_t obj[2] = {kO, kO + 0x1000u};
            const uint32_t w54[2] = {w54a, w54b};
            const uint32_t m68[2] = {m68a, m68b};
            for (uint32_t i = 0; i < 2; ++i)
            {
                W32(kSelf + 0x94 + 4 * i, (present >> i) & 1u ? obj[i] : 0u);
                W32(obj[i] + 0x54, w54[i]);
                W32(obj[i] + 0x64, kM1);
                W32(obj[i] + 0x68, m68[i]);
            }
            W32(kM1 + 0xC, 0x99999999u);
            W32(kM2 + 0xC, 0xAAAA0001u);
            W32(kM2 + 0x1000 + 0xC, 0xBBBB0002u);
        };
        auto expectWord = [&](uint32_t m68) { return m68 == kM2 ? 0xAAAA0001u : m68 == kM2 + 0x1000 ? 0xBBBB0002u : 0u; };
        for (uint32_t present = 0; present < 4; ++present)
            for (uint32_t m : {kM2, kM2 + 0x1000u, 0u})
            {
                build(present, 0x12345678u, 0xFEDCBA98u, m, kM2 + 0x1000u);
                const auto selfBefore = snap(kSelf, 0x100);
                GA2T_CHECK(Game_BuildTwoEntryRecords_C03403(gptr<void>(kSelf), gptr<void>(kOut)) == 0u);
                GA2T_CHECK(snap(kSelf, 0x100) == selfBefore);
                uint32_t count = 0;
                uint32_t offset = 4;
                const uint32_t w54[2] = {0x12345678u, 0xFEDCBA98u};
                const uint32_t m68[2] = {m, kM2 + 0x1000u};
                for (uint32_t i = 0; i < 2; ++i)
                {
                    if (!((present >> i) & 1u))
                        continue;
                    ++count;
                    GA2T_CHECK(R16(kOut + offset) == i);
                    GA2T_CHECK(R16(kOut + offset + 2) == (w54[i] & 0xFFFFu));
                    GA2T_CHECK(R32(kOut + offset + 4) == expectWord(m68[i]));
                    offset += 8;
                }
                GA2T_CHECK(R32(kOut) == count);
                for (uint32_t o = offset; o < 0x40; ++o)
                    GA2T_CHECK(*mem(kOut + o) == 0xEE); // nothing beyond the records
            }
        // a record is written at the next 8 bytes only for a non-zero object: entry 1 alone is the first record
        build(2u, 7u, 0x00018001u, kM2, kM2);
        GA2T_CHECK(Game_BuildTwoEntryRecords_C03403(gptr<void>(kSelf), gptr<void>(kOut)) == 0u);
        GA2T_CHECK(R32(kOut) == 1u && R16(kOut + 4) == 1u && R16(kOut + 6) == 0x8001u && R32(kOut + 8) == 0xAAAA0001u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW72BuildTwoEntryRecords);

    // ------------------------------------------------------------------------------------------------ C01190
    int runW72SetNamesAndCommitPending()
    {
        CtxGuard72 guard;
        const int before = counters().failures;
        constexpr uint32_t kS1 = 0x00830000u, kS2 = 0x00830100u, kOldNode = 0x00c10000u, kNewNode = 0x00c10020u;
        auto setup = [&](uint32_t state, uint32_t pending, uint32_t current) {
            beginCtx();
            seedPool();
            std::memset(mem(kSelf), 0x5A, 0x100);
            std::memcpy(mem(kS1), "first-name", 11);
            std::memcpy(mem(kS2), "second", 7);
            W32(kSelf, state);
            W32(kSelf + 0x44, pending);
            W32(kSelf + 0x48, current);
            W32(kSelf + 0x54, 0x3F800000u);
            W32(kSelf + 0x58, 0xC0490FDBu);
            W32(kSelf + 0x5C, 0x11111111u);
            W32(kSelf + 0x60, 0x22222222u);
        };
        auto run = [&]() { return Game_SetNamesAndCommitPending_C01190(gptr<void>(kSelf), gptr<const char>(kS1), gptr<const char>(kS2)); };
        auto nameOk = [&]() {
            return std::memcmp(mem(kSelf + 0x24), "first-name", 11) == 0 && std::memcmp(mem(kSelf + 4), "second", 7) == 0;
        };
        // state 2 with a pending node and a current node: the current one is released, the pending one takes its place
        setup(2u, kNewNode, kOldNode);
        GA2T_CHECK(run() == 1u && nameOk());
        GA2T_CHECK(R32(kSelf) == 1u && R32(kSelf + 0x48) == kNewNode && R32(kSelf + 0x44) == 0u);
        GA2T_CHECK(R32(kSelf + 0x5C) == 0x3F800000u && R32(kSelf + 0x60) == 0xC0490FDBu);
        GA2T_CHECK(poolAfter({kOldNode}));
        // no current node: nothing is released
        setup(2u, kNewNode, 0u);
        GA2T_CHECK(run() == 1u && nameOk());
        GA2T_CHECK(R32(kSelf) == 1u && R32(kSelf + 0x48) == kNewNode && R32(kSelf + 0x44) == 0u);
        GA2T_CHECK(R32(kSelf + 0x5C) == 0x3F800000u && R32(kSelf + 0x60) == 0xC0490FDBu);
        GA2T_CHECK(poolAfter({}));
        // no pending node: the state still becomes 1, nothing else changes
        setup(2u, 0u, kOldNode);
        GA2T_CHECK(run() == 1u && nameOk());
        GA2T_CHECK(R32(kSelf) == 1u && R32(kSelf + 0x48) == kOldNode && R32(kSelf + 0x44) == 0u);
        GA2T_CHECK(R32(kSelf + 0x5C) == 0x11111111u && R32(kSelf + 0x60) == 0x22222222u && poolAfter({}));
        // another state: the commit is skipped, the state becomes 1
        for (uint32_t state : {0u, 1u, 3u, 0x80000002u, 0xFFFFFFFFu, 4u})
        {
            setup(state, kNewNode, kOldNode);
            GA2T_CHECK(run() == 1u && nameOk());
            GA2T_CHECK(R32(kSelf) == 1u && R32(kSelf + 0x44) == kNewNode && R32(kSelf + 0x48) == kOldNode);
            GA2T_CHECK(R32(kSelf + 0x5C) == 0x11111111u && poolAfter({}));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW72SetNamesAndCommitPending);

    // ------------------------------------------------------------------------------------------------ C01668
    int runW72AdjustCounterAndToggleCgList()
    {
        CtxGuard72 guard;
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCounter = 0xDA4, kHolderWord = 0xECC, kObjectWord = 0xC6C;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kCounter = 0xBB8, kHolderWord = 0xCE0, kObjectWord = 0xB00;
#else
        constexpr uint32_t kCounter = 0x714, kHolderWord = 0x828, kObjectWord = 0x660;
#endif
        constexpr uint32_t kHolderObj = 0x00920000u, kListObj = 0x00921000u, kNode1 = 0x00922000u, kNode2 = 0x00922100u;
        auto setup = [&](uint32_t counter) {
            beginCtx();
            W32(kData_Holder_t72, kHolder);
            std::memset(mem(kSelf), 0x5A, 0x1000);
            W32(kSelf + kCounter, counter);
            W32(kSelf + kObjectWord, kListObj);
            W32(kHolder + kHolderWord, kHolderObj);
            W32(kHolderObj + 0x188, 0x7777u);
            W32(kListObj + 0x10, kNode1); // the list: node 1 -> node 2 -> end
            W32(kNode1, kNode2);
            W32(kNode2, 0u);
            W32(kNode1 + 0x98, 0x5555u);
            W32(kNode2 + 0x98, 0x6666u);
        };
        auto run = [&](uint64_t flag) { Game_AdjustCounterAndStoreFlags_C01668(gptr<void>(kSelf), flag); };
        // flag 0: counter - 1; at zero the word +0x188 of the holder word is cleared and the list nodes get 0
        setup(1u);
        run(0u);
        GA2T_CHECK(R32(kSelf + kCounter) == 0u && R32(kHolderObj + 0x188) == 0u && R32(kNode1 + 0x98) == 0u && R32(kNode2 + 0x98) == 0u);
        // flag 0 with the counter staying non-zero: nothing is passed on
        for (uint32_t c : {2u, 0x7FFFFFFFu, 0xFFFFFFFFu, 0x80000000u})
        {
            setup(c);
            run(0u);
            GA2T_CHECK(R32(kSelf + kCounter) == c - 1u && R32(kHolderObj + 0x188) == 0x7777u && R32(kNode1 + 0x98) == 0x5555u);
        }
        // flag 0 from zero wraps to 0xffffffff: not zero, nothing is passed on
        setup(0u);
        run(0u);
        GA2T_CHECK(R32(kSelf + kCounter) == 0xFFFFFFFFu && R32(kHolderObj + 0x188) == 0x7777u && R32(kNode1 + 0x98) == 0x5555u);
        // a non-zero flag leaves the counter alone before the test; at zero the holder word gets 1, the nodes 1; then counter + 1
        setup(0u);
        run(1u);
        GA2T_CHECK(R32(kSelf + kCounter) == 1u && R32(kHolderObj + 0x188) == 1u && R32(kNode1 + 0x98) == 1u && R32(kNode2 + 0x98) == 1u);
        setup(5u);
        run(1u);
        GA2T_CHECK(R32(kSelf + kCounter) == 6u && R32(kHolderObj + 0x188) == 0x7777u && R32(kNode1 + 0x98) == 0x5555u);
        setup(0xFFFFFFFFu);
        run(7u);
        GA2T_CHECK(R32(kSelf + kCounter) == 0u && R32(kHolderObj + 0x188) == 0x7777u);
        // the flag is a whole register: bits above 32 alone count as set (and one with the low word zero is not a zero flag)
        for (uint64_t flag : {0x100000000ull, 0x100000001ull, 0x8000000000000000ull, 0xFFFFFFFFFFFFFFFFull, 0x80000000ull})
        {
            setup(0u);
            run(flag);
            GA2T_CHECK(R32(kSelf + kCounter) == 1u && R32(kHolderObj + 0x188) == 1u && R32(kNode1 + 0x98) == 1u);
        }
        // the empty list and a nothing else touched: the rest of the object is kept
        setup(1u);
        W32(kListObj + 0x10, 0u);
        const auto rest = snap(kSelf + 0x100, 0x500);
        run(0u);
        GA2T_CHECK(R32(kHolderObj + 0x188) == 0u && R32(kNode1 + 0x98) == 0x5555u && snap(kSelf + 0x100, 0x500) == rest);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW72AdjustCounterAndToggleCgList);
}
GA2_END_DISC_NS
