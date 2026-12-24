// t240: the model effect releases, a part overlay swap, a keyed slot flag, AdvMode::CMatEffect's destructor and a
// Shift-JIS line length. The releases compare the memory image with the one the listing's sequence of callees leaves
// (w_t213_support.h).
#include "ga2gen.h"

#include "ga2/data_addr_n4_b.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t199.h"
#include "ga2/data_addr_wave_t233.h"
#include "ga2/data_addr_wave_t240.h"
#include "w_t234_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace t240test
{
    using namespace t234test;

    constexpr uint32_t pick240(uint32_t z, uint32_t m1, uint32_t m2, uint32_t e1, uint32_t e2)
    {
        const uint32_t values[5] = {z, m1, m2, e1, e2};
        return values[GA2_DISC];
    }

    // the frame words the original stores below the entry stack pointer
    inline bool saved(uint32_t offsetBelow, uint64_t value) { return ::ga2::load<uint64_t>(kStack - offsetBelow) == value; }

    // --------------------------------------------------------------------------------------------------- releases
    // the word added to the game pointer (listing: addiu a0, a0, N before the second call)
    constexpr uint32_t kClumps = pick240(0x5c0u, 0x670u, 0x5c0u, 0x734u, 0x670u);

    struct Release
    {
        bool object = true;
        int16_t adjust = 0x10;
        bool swapClump = false; // the destructor replaces the word +0x64: the clump is read after it
        bool guest = true;
    };

    inline void swapClumpEffect(unsigned, R5900Context *) { put32(kSelf + 0x64u, kClumpB); }

    // Two list nodes (the first holds the key), an object with a destructor slot, two clumps with one record each.
    inline void seedRelease(const Release &r)
    {
        begin();
        put32(kData_Ptr_Game_t234, kGame);
        put32(kData_Ptr_ModelSystem_t234, kSystem);
        put32(kSystem + 4u, t234test::kList);
        const uint32_t first = t181test::heapTake(0x10u), second = t181test::heapTake(0x10u);
        put32(t234test::kList + 0x2cu, kSentinel);
        put32(kSentinel, first);
        put32(kSentinel + 4u, second);
        put32(first, second);
        put32(first + 4u, kSentinel);
        put32(first + 8u, r.object ? kObject : 0u);
        put32(second, kSentinel);
        put32(second + 4u, first);
        put32(second + 8u, 0x12345678u);
        put32(kSelf + 0x60u, r.object ? kObject : 0u);
        put32(kObject + 0x1cu, kVt);
        put16(kVt + 8u, static_cast<uint16_t>(r.adjust));
        put32(kVt + 0xcu, stubAddress(1));
        put32(kSelf + 0x64u, kClumpA);
        put32(kClumpA, kHeadA);
        put32(kClumpA + 8u, kRecA);
        put32(kClumpB, kHeadA);
        put32(kClumpB + 8u, kRecB);
        AxlFixedMemPool_Init(gptr<void>(kGame + kClumps), kPoolA, 0x400, 0x100);
        AxlFixedMemPool_Init(gptr<void>(kGame + kClumps + 0x18u), kPoolB, 0x400, 0x100);
        stubs().peekAddress = kSentinel; // the list's head when the destructor runs
        stubs().effect = r.swapClump ? &swapClumpEffect : nullptr;
    }

    template <auto Fn>
    void releaseCases(uint32_t entry)
    {
        for (const Release r : {Release{true, 0x10}, Release{true, -8}, Release{false, 0x10},
                                Release{true, 0x10, true}, Release{true, 0x18, false, false}})
            same([&] { seedRelease(r); },
                 [&](Env &env) {
                     (void)invoke<Fn>(env, r.guest, entry, gptr<void>(kSelf));
                     GA2T_CHECK(saved(0x10u, pattern(16)) && saved(8u, kReturn));
                     GA2T_CHECK(stubs().seen.size() == (r.object ? 1u : 0u));
                     if (!r.object || stubs().seen.size() != 1u)
                         return;
                     const Seen &s = stubs().seen[0];
                     GA2T_CHECK(s.stub == 1u);
                     GA2T_CHECK(static_cast<uint32_t>(s.a0) == kObject + static_cast<uint32_t>(static_cast<int32_t>(r.adjust)));
                     GA2T_CHECK(s.a1 == 3u && s.a2 == sx(kObject));
                     GA2T_CHECK(s.peek != 0u && get32(s.peek + 8u) == 0x12345678u); // the key has left the list
                 },
                 [&] {
                     Common_RemoveWordFromList28_C00429(gptr<void>(t234test::kList), r.object ? kObject : 0u);
                     if (r.object)
                         ::ga2::call<void(uint32_t, uint64_t, uint64_t)>(
                             stubAddress(1), kObject + static_cast<uint32_t>(static_cast<int32_t>(r.adjust)), 3u,
                             sx(kObject));
                     Common_ReleaseClumpParts_C00646(gptr<void>(kGame + kClumps),
                                                     gptr<void>(r.swapClump ? kClumpB : kClumpA));
                 });
    }

    inline void allReleases()
    {
        releaseCases<&Game_ReleaseModelEffect_C02497>(kAddr_Game_ReleaseModelEffect_C02497);
        releaseCases<&Game_ReleaseModelEffect_C02502>(kAddr_Game_ReleaseModelEffect_C02502);
        releaseCases<&Game_ReleaseModelEffect_C02508>(kAddr_Game_ReleaseModelEffect_C02508);
        releaseCases<&Game_ReleaseModelEffect_C02514>(kAddr_Game_ReleaseModelEffect_C02514);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        releaseCases<&Game_ReleaseModelEffect_C06936>(kAddr_Game_ReleaseModelEffect_C06936);
        releaseCases<&Game_ReleaseModelEffect_C06969>(kAddr_Game_ReleaseModelEffect_C06969);
        releaseCases<&Game_ReleaseModelEffect_C06974>(kAddr_Game_ReleaseModelEffect_C06974);
        releaseCases<&Game_ReleaseModelEffect_C06999>(kAddr_Game_ReleaseModelEffect_C06999);
        releaseCases<&Game_ReleaseModelEffect_C07005>(kAddr_Game_ReleaseModelEffect_C07005);
        releaseCases<&Game_ReleaseModelEffect_C07038>(kAddr_Game_ReleaseModelEffect_C07038);
        releaseCases<&Game_ReleaseModelEffect_C07050>(kAddr_Game_ReleaseModelEffect_C07050);
        releaseCases<&Game_ReleaseModelEffect_C07075>(kAddr_Game_ReleaseModelEffect_C07075);
        releaseCases<&Game_ReleaseModelEffect_C07087>(kAddr_Game_ReleaseModelEffect_C07087);
        releaseCases<&Game_ReleaseModelEffect_C07110>(kAddr_Game_ReleaseModelEffect_C07110);
        releaseCases<&Game_ReleaseModelEffect_C07116>(kAddr_Game_ReleaseModelEffect_C07116);
        releaseCases<&Game_ReleaseModelEffect_C07122>(kAddr_Game_ReleaseModelEffect_C07122);
        releaseCases<&Game_ReleaseModelEffect_C07129>(kAddr_Game_ReleaseModelEffect_C07129);
#else
        releaseCases<&Game_ReleaseModelEffect_C03059>(kAddr_Game_ReleaseModelEffect_C03059);
        releaseCases<&Game_ReleaseModelEffect_C03107>(kAddr_Game_ReleaseModelEffect_C03107);
        releaseCases<&Game_ReleaseModelEffect_C03112>(kAddr_Game_ReleaseModelEffect_C03112);
        releaseCases<&Game_ReleaseModelEffect_C03152>(kAddr_Game_ReleaseModelEffect_C03152);
        releaseCases<&Game_ReleaseModelEffect_C03204>(kAddr_Game_ReleaseModelEffect_C03204);
#endif
    }

    // --------------------------------------------------------------------------------------------------- C02964
    constexpr uint32_t kBase = 0x00d00000u, kWords = kBase + 0x100u, kOwners = kBase + 0x1000u, kMgr = kBase + 0x4000u,
                       kHold = kBase + 0x6000u, kDraw = kBase + 0x6100u, kRing = kBase + 0x6200u,
                       kEntries = kBase + 0x6300u, kTreeAt = kBase + 0x6400u, kBankAt = kBase + 0x6500u,
                       kSourceAt = kBase + 0x6600u, kCgManager = kBase + 0x7000u, kHandlesAt = kBase + 0x10000u;
    // the flag words of the manager (C01664 / C01665) and its CG manager word (C02950)
    constexpr uint32_t kGuardAt = pick240(0x704u, 0xba8u, 0x704u, 0xd94u, 0xba8u);
    constexpr uint32_t kCurrentAt = kGuardAt - 4u;
    constexpr uint32_t kCgManagerAt = pick240(0x458u, 0x460u, 0x458u, 0x500u, 0x460u);
    constexpr uint32_t kIndexAt = pick240(0x448u, 0x450u, 0x448u, 0x4f0u, 0x450u);

    inline uint32_t owner(int32_t index) { return kOwners + 0x100u * static_cast<uint32_t>(index + 4); }

    inline void seedOverlay(bool tree)
    {
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        std::memset(mem(kBase), 0, 0x20000u);
        std::memset(mem(0u), 0, 0x1000u); // the flag handlers reach null pointers
        put32(kData_Ptr_HandleTables_t105, 0u);
        put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
        put32(kData_ObjCounter_t199, 5u);
        put32(kData_ListOwner_t199, kHold);
        put32(kData_Ptr_SceneHolder_t195, kHold);
        put32(kHold + 4u, kDraw);
        put32(kHold + 0xcu, kEntries);
        put32(kDraw + 0x2cu, kRing);
        put32(kRing, kRing);
        put32(kRing + 4u, kRing);
        put32(kData_GamePtr_t199, kMgr);
        put32(kData_Ptr_ObjMgr_t195, kMgr);
        put32(kData_Ptr_Game_t234, kMgr);
        put32(kMgr + kCgManagerAt, kCgManager);
        put32(kMgr + kIndexAt, 3u);
        put32(kMgr + kGuardAt, 0x20u);
        put32(kData_Word_C00090_HandleTable_t131, kHandlesAt);
        put32(kData_Ptr_2badf0_t119, kBankAt);
        put32(kData_KeyedEntryTablePtr, kBankAt);
        put32(kBankAt + 4u, kSourceAt);
        put32(kTreeAt + 0x30u, 0x1234u);
        for (const int32_t index : {-1, 0, 2, 3})
            put32(kWords + 4u * static_cast<uint32_t>(index), owner(index));
        put32(kWords + 4u, tree ? kTreeAt : 0u);
    }

    inline void overlayCases()
    {
        for (const bool guest : {true, false})
            for (const bool tree : {false, true})
                for (const int32_t index : {0, 1, 2, 3, -1})
                {
                    // index 1 reads the word +4 itself, which is 0 after the drop
                    const uint32_t expected = index == 1 ? 0u : owner(index);
                    same(
                        [&] {
                            seedOverlay(tree);
                            if (tree)
                                put32(kMgr + kCurrentAt, 0x20u);
                        },
                        [&](Env &env) {
                            const uint32_t got = static_cast<uint32_t>(invoke<&Game_ReplacePartOverlay_C02964>(
                                env, guest, kAddr_Game_ReplacePartOverlay_C02964, gptr<void>(kWords), index));
                            GA2T_CHECK(saved(0x20u, pattern(16)) && saved(0x18u, pattern(17)) && saved(0x10u, kReturn));
                            GA2T_CHECK(got != 0u && got == get32(kWords + 4u));
                            GA2T_CHECK(get32(got + 0x60u) == expected && get32(got + 0x6cu) == 0u);
                            GA2T_CHECK(get32(kMgr + kCurrentAt) == 0x20u);
                        },
                        [&] {
                            if (tree)
                                Game_DropQueueAndSetBankSource_C02959(gptr<void>(kWords));
                            const uint32_t at = get32(kWords + 4u * static_cast<uint32_t>(index));
                            put32(kWords + 4u, Game_CreatePartOverlay_C02950(gptr<void>(at), 0u).addr);
                            (void)Game_SetFlagAndRunHandlers_C01664(gptr<void>(kMgr), 0x20u);
                        });
                }
    }

    // --------------------------------------------------------------------------------------------------- C03472
    // slots scanned (listing: slti v0, a3, N)
    constexpr uint32_t kSlots = pick240(3u, 4u, 3u, 6u, 4u);
    // the word C03313 clears
    constexpr uint32_t kCleared = pick240(0xa0u, 0xacu, 0xa0u, 0xacu, 0xacu);
    constexpr uint32_t kSlotSelf = kBase + 0x100u, kEntryAt = kBase + 0x1000u, kObjectAt = kBase + 0x2000u;

    inline void seedSlots(const std::vector<uint32_t> &keys)
    {
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        std::memset(mem(kBase), 0, 0x8000u);
        std::memset(mem(0u), 0, 0x100u);
        for (uint32_t i = 0; i < 8u; ++i)
        {
            const uint32_t entry = kEntryAt + 0x40u * i, object = kObjectAt + 0x100u * i;
            put32(kSlotSelf + 0x50u + 8u * i, entry);
            put32(entry + 8u, i < keys.size() ? keys[i] : 0x5000u + i);
            put32(entry + 0x10u, object);
            put32(object, 6u);
            put32(object + 0xa0u, 0x1111u);
            put32(object + 0xacu, 0x2222u);
        }
    }

    // objects other than `hit` are as seeded; `hit` (or none, -1) has `word` at +0 and its cleared word 0
    inline void checkObjects(int32_t hit, uint32_t word = 7u)
    {
        for (uint32_t i = 0; i < 8u; ++i)
        {
            const uint32_t object = kObjectAt + 0x100u * i;
            const bool is = static_cast<int32_t>(i) == hit;
            GA2T_CHECK(get32(object) == (is ? word : 6u));
            GA2T_CHECK(get32(object + kCleared) == (is ? 0u : (kCleared == 0xa0u ? 0x1111u : 0x2222u)));
        }
    }

    inline void slotCases()
    {
        t181test::Fixture f;
        GA2T_CHECK(f.env.ok);
        if (!f.env.ok)
            return;
        for (const bool guest : {true, false})
        {
            const auto run = [&](int64_t key, int64_t set) {
                f.env.prepare();
                (void)invoke<&Game_SetSlotObjectBit0ByKey_C03472>(f.env, guest, kAddr_Game_SetSlotObjectBit0ByKey_C03472,
                                                                  gptr<void>(kSlotSelf), key, set);
                GA2T_CHECK(saved(0x10u, kReturn));
                GA2T_CHECK(f.env.preserved());
            };
            // every slot the disc scans, and the first one past it
            for (uint32_t k = 0; k <= kSlots; ++k)
            {
                seedSlots({});
                run(0x5000 + static_cast<int64_t>(k), 1);
                checkObjects(k < kSlots ? static_cast<int32_t>(k) : -1);
            }
            // an empty slot is passed over, and only the first match is taken
            seedSlots({9u, 9u, 9u});
            put32(kSlotSelf + 0x50u, 0u);
            run(9, 1);
            checkObjects(1);
            // set is a whole register; 0 clears the bit
            seedSlots({9u});
            run(9, 0x100000000ll);
            checkObjects(0);
            seedSlots({9u});
            put32(kObjectAt, 3u);
            run(9, 0);
            checkObjects(0, 2u);
            // the key is compared as a whole register with the sign-extended word
            seedSlots({0xffffffffu});
            run(-1, 1);
            checkObjects(0);
            seedSlots({0x80000000u});
            run(0x80000000ll, 1);
            checkObjects(-1);
            seedSlots({9u});
            run(0x100000009ll, 1);
            checkObjects(-1);
            // a null object: zettai and mugen-2 pass it on (the word at address 0 changes), the others return
            seedSlots({9u, 9u});
            put32(kEntryAt + 0x10u, 0u);
            put32(0u, 6u);
            put32(kCleared, 0x3333u);
            run(9, 1);
            const bool passes = pick240(1u, 0u, 1u, 0u, 0u) != 0u;
            GA2T_CHECK(get32(0u) == (passes ? 7u : 6u) && get32(kCleared) == (passes ? 0u : 0x3333u));
            checkObjects(-1);
        }
        std::memset(mem(0u), 0, 0x100u);
    }

    // --------------------------------------------------------------------------------------------------- C03504
    inline void matEffectCases()
    {
        // from each disc's listing: the lui / addiu pairs stored at +0x18
        const uint32_t derived = pick240(0x2d5e40u, 0x2f2658u, 0x2d7988u, 0x300898u, 0x2f3718u);
        const uint32_t base = pick240(0x2d5e78u, 0x2f2690u, 0x2d79c0u, 0x3008d0u, 0x2f3750u);
        for (const bool guest : {true, false})
            for (const uint32_t flags : {0u, 1u, 2u, 3u})
            {
                uint64_t want = 0;
                uint32_t heapWant = 0;
                {
                    t181test::Fixture f;
                    GA2T_CHECK(f.env.ok);
                    if (!f.env.ok)
                        return;
                    const uint32_t before = t181test::heapUsed();
                    const uint32_t self = t181test::heapTake(0x40u);
                    want = (flags & 1u) != 0u ? C00060(gptr<void>(self)) : sx(base);
                    heapWant = (flags & 1u) != 0u ? before : t181test::heapUsed();
                }
                t181test::Fixture f;
                const uint32_t self = t181test::heapTake(0x40u);
                // the CG node lies over self + 0x18, so its forward link is the word the class vtable was just stored
                // in: unlinking writes that word through the back link
                constexpr uint32_t kBackLink = kBase + 0x200u;
                put32(self, kBase);
                put32(kBase + 0x48u, kBase + 0x300u);
                put32(self + 4u, 0x44u);
                put32(self + 0x1cu, kBackLink);
                put32(self + 0x20u, 3u);
                put32(self + 0x24u, self + 0x18u);
                put32(kBackLink, 0u);
                const uint64_t got = invoke<&AdvMode_CMatEffect_vfn_1>(f.env, guest, kAddr_AdvMode_CMatEffect_vfn_1,
                                                                       gptr<void>(self), flags);
                GA2T_CHECK(got == want);
                GA2T_CHECK(t181test::heapUsed() == heapWant);
                GA2T_CHECK(get32(kBackLink) == derived);
                if ((flags & 1u) == 0u)
                {
                    GA2T_CHECK(get32(self + 0x18u) == base);
                    GA2T_CHECK(get32(self + 4u) == 0u && get32(self + 0x1cu) == 0u && get32(self + 0x20u) == 0xffffffffu &&
                               get32(self + 0x24u) == 0u);
                    GA2T_CHECK(saved(0x20u, pattern(16)) && saved(0x18u, pattern(17)) && saved(0x10u, kReturn));
                }
                GA2T_CHECK(f.env.preserved());
            }
    }

    // --------------------------------------------------------------------------------------------------- C03600
    inline void lineCases()
    {
        struct Line
        {
            const char *bytes;
            int32_t length;
        };
        // lead bytes are 0x81..0x9f and 0xe0..0xfc
        const Line lines[] = {{"", 0},
                              {"\n", 0},
                              {"abc", 3},
                              {"ab\ncd", 2},
                              {"\x81\nx\ny", 3},
                              {"a\x9f\nz", 4},
                              {"\xe0\n\xfc\nq\n", 5},
                              {"\x80\nx", 1},
                              {"\xa0\nx", 1},
                              {"\xdf\nx", 1},
                              {"\xfd\nx", 1},
                              {"\x0b\x0d\n", 2}};
        t181test::Fixture f;
        GA2T_CHECK(f.env.ok);
        if (!f.env.ok)
            return;
        constexpr uint32_t kText = kBase + 0x800u;
        for (const bool guest : {true, false})
        {
            const auto run = [&]() {
                f.env.prepare();
                const uint64_t got = invoke<&Game_SjisLineLength_C03600>(f.env, guest, kAddr_Game_SjisLineLength_C03600,
                                                                         gptr<uint8_t>(kText));
                GA2T_CHECK(saved(0x20u, pattern(16)) && saved(0x18u, pattern(17)) && saved(0x10u, pattern(18)) &&
                           saved(8u, kReturn));
                GA2T_CHECK(f.env.preserved());
                return static_cast<int32_t>(got);
            };
            for (const Line &line : lines)
            {
                std::memset(mem(kText), 0, 0x40u);
                std::memcpy(mem(kText), line.bytes, std::strlen(line.bytes));
                const int32_t got = run();
                GA2T_CHECK(got == line.length);
                if (got != line.length)
                    std::fprintf(stderr, "t240 line %td: got %d want %d\n", &line - lines, got, line.length);
            }
            // a lead byte takes a following NUL with it
            std::memset(mem(kText), 0, 0x40u);
            std::memcpy(mem(kText), "\x88\0ab\n", 5u);
            GA2T_CHECK(run() == 4);
        }
    }
}

namespace tests
{
    int runW240Releases()
    {
        const int before = ::ga2test::counters().failures;
        t240test::allReleases();
        return ::ga2test::counters().failures - before;
    }
    int runW240Others()
    {
        ::ga2test::installArena();
        const int before = ::ga2test::counters().failures;
        t240test::overlayCases();
        t240test::slotCases();
        t240test::matEffectCases();
        t240test::lineCases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW240Releases);
    GA2T_REGISTER(runW240Others);
}
GA2_END_DISC_NS
