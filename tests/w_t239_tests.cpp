// t239: the deleting destructors, the model effect releases, two sprite callbacks, a sprite on a CG rectangle and the SLG
// scene's draw slot. Each case runs the native as a guest entry and compares the memory image with the one the listing's
// sequence of callees and stores leaves (w_t213_support.h); offsets and addresses are the listing's, written out per disc.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t192.h"
#include "w_t212_support.h"
#include "w_t234_support.h"

#include <initializer_list>
#include <vector>

GA2_BEGIN_DISC_NS
namespace t239test
{
    using namespace t234test;

    constexpr uint32_t kList = t234test::kList, kOther = t234test::kOther; // t213test has the same names

    constexpr uint32_t kBig = 0x00640000u, kBigSize = 0x4000u; // the large objects of the callbacks

    // The vtable words the destructors store, from each disc's lui/addiu pairs.
    struct Words
    {
        uint32_t win0, win1, win2, win3, winBase, top, bgm, score, pageBase, angel, scene;
    };
#if GA2_DISC_IS(ZETTAI)
    constexpr Words kWords{0x2d44d8u, 0x2d4488u, 0x2d4438u, 0u,        0x2d4570u, 0x2d46f0u,
                           0x2d4660u, 0x2d4618u, 0x2d4780u, 0x2d4978u, 0x2d3c68u};
#elif GA2_DISC_IS(MUGEN_1)
    constexpr Words kWords{0x2f0b28u, 0x2f0ad8u, 0x2f0a88u, 0x2f0a38u, 0x2f0bc0u, 0x2f0d40u,
                           0x2f0cb0u, 0x2f0c68u, 0x2f0dd0u, 0x2f0fc8u, 0x2f0268u};
#elif GA2_DISC_IS(MUGEN_2)
    constexpr Words kWords{0x2d5fd8u, 0x2d5f88u, 0x2d5f38u, 0u,        0x2d6070u, 0x2d61f0u,
                           0x2d6160u, 0x2d6118u, 0x2d6280u, 0x2d6478u, 0x2d5768u};
#elif GA2_DISC_IS(EIGOU_1)
    constexpr Words kWords{0x2fec28u, 0x2febd8u, 0x2feb88u, 0x2feb38u, 0x2fecc0u, 0x2feed0u,
                           0x2fee40u, 0x2fed68u, 0x2fef60u, 0x2ff158u, 0x2fe368u};
#else
    constexpr Words kWords{0x2f1be8u, 0x2f1b98u, 0x2f1b48u, 0x2f1af8u, 0x2f1c80u, 0x2f1e00u,
                           0x2f1d70u, 0x2f1d28u, 0x2f1e90u, 0x2f2088u, 0x2f1328u};
#endif

    // ------------------------------------------------------------------------------------------------ destructors
    // The class word is overwritten by the base word, so it is read by the first stub the release calls.
    struct Watch
    {
        uint32_t at = 0u, word = 0u;
        bool taken = false;
    };
    inline Watch &watched()
    {
        static Watch w;
        return w;
    }
    inline void watchWord(unsigned, R5900Context *)
    {
        Watch &w = watched();
        if (w.taken)
            return;
        w.taken = true;
        w.word = get32(w.at);
    }

    constexpr uint32_t kNodeOwner239 = kW + 0xf800u, kHeld239 = 0x00a12340u;
    // A CG node of type 1 at self + `at`, owner word at self + `owner`: releasing it calls the allocator's free (stub 3).
    inline void cgHeld(uint32_t self, uint32_t at, uint32_t owner)
    {
        put32(self + at, t181test::cgNode(0u));
        put32(self + owner, kNodeOwner239);
        put32(t181test::kCgNodes + 8u, 1u);
        put32(t181test::kCgNodes + 0x28u, kHeld239);
        put32(kData_Word_CgAllocator_t173, kOther + 0x400u);
        put32(kOther + 0x400u, 0x00a13000u);
        put32(kOther + 0x408u, stubAddress(3));
    }

    // A queued handle object for C01286: notify stub 0, destroy stub 1.
    constexpr uint32_t kHandles = kW + 0x9000u, kHandleObject = kW + 0xb000u, kHandleVt = kW + 0xb200u,
                       kNone = 0x12345678u;
    inline void handleAt(uint32_t self, bool busy)
    {
        put32(kHandles + 4u, kHandles + 0x1000u);
        put32(kHandles + 8u, kHandles + 0x1010u);
        put32(kHandles + 0x14u, kHandles + 0x1100u);
        for (uint32_t i = 0; i < 4u; ++i)
        {
            put32(kHandles + 0x1000u + 4u * i, i == 2u ? kHandleObject : 0u);
            put32(kHandles + 0x1100u + 4u * i, i == 2u ? 0x35u : 0x30u + i);
        }
        put32(kHandleObject + 8u, kHandleVt);
        put16(kHandleVt + 0x18u, 0x20u);
        put32(kHandleVt + 0x1cu, stubAddress(0));
        put32(kHandleObject + 0x2cu, kHandleVt + 0x40u);
        put16(kHandleVt + 0x48u, 0u);
        put32(kHandleVt + 0x4cu, stubAddress(1));
        put32(kData_Ptr_RaHandleTables_t186, kHandles);
        put32(kData_Word_HandleSentinel_t192, kNone);
        put32(kData_Word_FontRefs_t173, 5u);
        put32(self + 0xcu, busy ? (0x35u << 16) | 2u : kNone);
        put32(self + 0x10u, kNone);
    }

    // `release` is the class's own release; `seed` prepares it and, when busy, gives it a call through which the class
    // word can be read.
    template <auto Fn, class Release, class Seed>
    void destroy(uint32_t entry, uint32_t offset, uint32_t own, uint32_t base, Release release, Seed seed)
    {
        for (const uint64_t flags : {0ull, 1ull, 2ull, 3ull, 0x100000000ull})
            for (const bool busy : {false, true})
                for (const bool guest : {false, true})
                {
                    uint64_t got = 0u, want = 0u;
                    uint32_t self = 0u;
                    same(
                        [&] {
                            begin();
                            self = t181test::heapTake(0x2000u);
                            std::memset(mem(self), 0, 0x2000u);
                            seed(self, busy);
                            watched() = Watch{};
                            watched().at = self + offset;
                            stubs().effect = &watchWord;
                        },
                        [&](Env &env) {
                            got = invoke<Fn>(env, guest, entry, gptr<void>(self), flags);
                            GA2T_CHECK(watched().taken == busy);
                            if (busy && watched().taken)
                                GA2T_CHECK(watched().word == own);
                            if ((flags & 1u) == 0u)
                                GA2T_CHECK(get32(self + offset) == base);
                        },
                        [&] {
                            put32(self + offset, own);
                            release(gptr<void>(self));
                            put32(self + offset, base);
                            want = (flags & 1u) != 0u ? C00060(gptr<void>(self)) : sx(base);
                        });
                    GA2T_CHECK(got == want);
                }
    }

    inline void dtorCases()
    {
        const auto window = [](uint32_t self, bool busy) {
            if (busy)
                cgHeld(self, 0x24u, 0x20u);
        };
        const auto page = [](uint32_t self, bool busy) {
            if (busy)
                cgHeld(self, 0x14u, 4u);
        };

        destroy<&CConfigWin0_vfn_1>(
            kAddr_CConfigWin0_vfn_1, 0x18u, kWords.win0, kWords.winBase,
            [](gptr<void> s) { Game_ReleaseSlotObject_C01052(s); }, window);
        destroy<&CConfigWin1_vfn_1>(
            kAddr_CConfigWin1_vfn_1, 0x18u, kWords.win1, kWords.winBase,
            [](gptr<void> s) { Game_ReleaseSceneNodes_C01062(s); }, window);
        destroy<&CConfigWin2_vfn_1>(
            kAddr_CConfigWin2_vfn_1, 0x18u, kWords.win2, kWords.winBase,
            [](gptr<void> s) {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                Game_ReleaseNode24_C06732(s);
#else
                Game_ReleaseSlotObject_C01074(s);
#endif
            },
            window);
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        destroy<&CConfigWin3_vfn_1>(
            kAddr_CConfigWin3_vfn_1, 0x18u, kWords.win3, kWords.winBase,
            [](gptr<void> s) { Game_ReleaseSlotObject_C01084(s); }, window);
#endif
        destroy<&COmakeTopPage_vfn_1>(
            kAddr_COmakeTopPage_vfn_1, 0x10u, kWords.top, kWords.pageBase,
            [](gptr<void> s) { Game_ReleaseOmakePage_C01163(s); }, page);
        destroy<&COmakeBgmPlayer_vfn_1>(
            kAddr_COmakeBgmPlayer_vfn_1, 0x10u, kWords.bgm, kWords.pageBase,
            [](gptr<void> s) {
#if GA2_DISC_IS(EIGOU_1)
                Game_ReleaseBgmPlayer_C01180(s);
#else
                Game_ReleaseSceneNodes_C06740(s);
#endif
            },
            page);
        destroy<&COmakeScoreAttackPage_vfn_1>(
            kAddr_COmakeScoreAttackPage_vfn_1, 0x10u, kWords.score, kWords.pageBase,
            [](gptr<void> s) { Game_ReleaseScorePage_C01141(s); },
            [](uint32_t self, bool busy) {
                if (!busy)
                    return;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                cgHeld(self, 0x18u, 4u);
#else
                cgHeld(self, 0x1cu, 4u);
#endif
            });
        destroy<&CScene_AngelSelect_vfn_7>(
            kAddr_CScene_AngelSelect_vfn_7, 4u, kWords.angel, kWords.scene,
            [](gptr<void> s) { (void)Game_ReleaseHandleObjects_C01286(s); }, handleAt);
    }

    // --------------------------------------------------------------------------------------------------- releases
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kClumps = 0x5c0u; // addiu a0, a0, 0x5C0
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kClumps = 0x734u;
#else
    constexpr uint32_t kClumps = 0x670u;
#endif

    struct Release
    {
        bool object;
        int16_t adjust;
    };

    // Two list nodes (the first holds the key), an object with a destructor slot, two clumps with one record each.
    inline void seedRelease(const Release &r)
    {
        begin();
        put32(kData_Ptr_Game_t234, kGame);
        put32(kData_Ptr_ModelSystem_t234, kSystem);
        put32(kSystem + 4u, kList);
        const uint32_t first = t181test::heapTake(0x10u), second = t181test::heapTake(0x10u);
        put32(kList + 0x2cu, kSentinel);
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
        put32(kSelf + 0x68u, kClumpB);
        put32(kClumpA, kHeadA);
        put32(kClumpA + 8u, kRecA);
        put32(kClumpB, kHeadA);
        put32(kClumpB + 8u, kRecB);
        AxlFixedMemPool_Init(gptr<void>(kGame + kClumps), kPoolA, 0x400, 0x100);
        AxlFixedMemPool_Init(gptr<void>(kGame + kClumps + 0x18u), kPoolB, 0x400, 0x100);
        stubs().peekAddress = kSentinel; // the list's head when the destructor runs
    }

    inline void modelDrop(const Release &r)
    {
        Common_RemoveWordFromList28_C00429(gptr<void>(kList), r.object ? kObject : 0u);
        if (r.object)
            ::ga2::call<void(uint32_t, uint64_t, uint64_t)>(
                stubAddress(1), kObject + static_cast<uint32_t>(static_cast<int32_t>(r.adjust)), 3u, sx(kObject));
    }
    inline void modelClump(uint32_t clump)
    {
        Common_ReleaseClumpParts_C00646(gptr<void>(kGame + kClumps), gptr<void>(clump));
    }

    // The destructor's arguments: the adjusted object, 3 and the object; the key has left the list by then.
    inline void checkDestructor(const Release &r)
    {
        GA2T_CHECK(!r.object || !stubs().seen.empty());
        if (!r.object || stubs().seen.empty())
            return;
        const Seen &s = stubs().seen[0];
        GA2T_CHECK(s.stub == 1u);
        GA2T_CHECK(static_cast<uint32_t>(s.a0) == kObject + static_cast<uint32_t>(static_cast<int32_t>(r.adjust)));
        GA2T_CHECK(s.a1 == 3u && s.a2 == sx(kObject));
        GA2T_CHECK(s.peek != 0u && get32(s.peek + 8u) == 0x12345678u);
    }

    constexpr Release kReleases[] = {{true, 0x10}, {true, -8}, {false, 0x10}};

    template <auto Fn>
    void clumpCases(uint32_t entry)
    {
        for (const Release r : kReleases)
            for (const bool guest : {false, true})
                same([&] { seedRelease(r); },
                     [&](Env &env) {
                         if (guest)
                             (void)invoke<Fn>(env, true, entry, gptr<void>(kSelf));
                         else
                             Fn(gptr<void>(kSelf));
                         GA2T_CHECK(stubs().seen.size() == (r.object ? 1u : 0u));
                         checkDestructor(r);
                     },
                     [&] {
                         modelDrop(r);
                         modelClump(kClumpA);
                     });
    }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // One queueable tree node (handle table slot 1) whose object is notified through stub 0.
    inline void seedTree()
    {
        put32(kData_Word_C00090_HandleTable_t131, kTab);
        put32(kTab + 4u, kFirst);
        put32(kTab + 8u, kFirst + 8u);
        put32(kTab + 0x14u, kGens);
        put32(kFirst, kTreeObject);
        put32(kGens, 0x40u);
        put32(kFirst + 4u, kTreeNode);
        put32(kGens + 4u, 0x51u);
        put32(kTreeObject + 8u, kTreeVt);
        put16(kTreeVt + 0x18u, 0x20u);
        put32(kTreeVt + 0x1cu, stubAddress(0));
        put32(kTreeNode + 0x30u, 0x40u << 16);
        put32(kTreeSelf + 0x30u, (0x51u << 16) | 1u);
    }

    inline void treeCases()
    {
        for (const Release r : kReleases)
            for (const bool tree : {false, true})
                same(
                    [&] {
                        seedRelease(r);
                        seedTree();
                        put32(kSelf + 0x110u, tree ? kTreeSelf : 0u); // lw a0, 0xB0(s0), s0 = self + 0x60
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_ReleaseTreeEffect_C02381>(env, true, kAddr_Game_ReleaseTreeEffect_C02381,
                                                                     gptr<void>(kSelf));
                        checkDestructor(r);
                        const size_t drops = r.object ? 1u : 0u;
                        GA2T_CHECK(stubs().seen.size() == drops + (tree ? 1u : 0u));
                        if (tree && stubs().seen.size() == drops + 1u)
                            GA2T_CHECK(stubs().seen[drops].stub == 0u);
                    },
                    [&] {
                        modelDrop(r);
                        if (tree)
                            Common_QueueTreeOfWord30_C00090(gptr<void>(kTreeSelf));
                    });
    }
#endif

    inline void releaseCases()
    {
        clumpCases<&Game_ReleaseClumpEffect_C02431>(kAddr_Game_ReleaseClumpEffect_C02431);
        clumpCases<&Game_ReleaseClumpEffect_C02444>(kAddr_Game_ReleaseClumpEffect_C02444);
        clumpCases<&Game_ReleaseClumpEffect_C02452>(kAddr_Game_ReleaseClumpEffect_C02452);
        clumpCases<&Game_ReleaseClumpEffect_C02467>(kAddr_Game_ReleaseClumpEffect_C02467);
        clumpCases<&Game_ReleaseClumpEffect_C02473>(kAddr_Game_ReleaseClumpEffect_C02473);
        clumpCases<&Game_ReleaseClumpEffect_C02479>(kAddr_Game_ReleaseClumpEffect_C02479);
        clumpCases<&Game_ReleaseClumpEffect_C02485>(kAddr_Game_ReleaseClumpEffect_C02485);
        clumpCases<&Game_ReleaseClumpEffect_C02491>(kAddr_Game_ReleaseClumpEffect_C02491);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        clumpCases<&Game_ReleaseClumpEffect_C02393>(kAddr_Game_ReleaseClumpEffect_C02393);
        clumpCases<&Game_ReleaseClumpEffect_C02400>(kAddr_Game_ReleaseClumpEffect_C02400);
        clumpCases<&Game_ReleaseClumpEffect_C02437>(kAddr_Game_ReleaseClumpEffect_C02437);
        treeCases();
#endif

        // C03027: the clump only when word +0x64 is set
        for (const Release r : kReleases)
            for (const bool clump : {false, true})
                same(
                    [&] {
                        seedRelease(r);
                        put32(kSelf + 0x64u, clump ? kClumpA : 0u);
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_ReleaseOptionalClumpEffect_C03027>(
                            env, true, kAddr_Game_ReleaseOptionalClumpEffect_C03027, gptr<void>(kSelf));
                        checkDestructor(r);
                    },
                    [&] {
                        modelDrop(r);
                        if (clump)
                            modelClump(kClumpA);
                    });

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // C07057: C01910 on the object of +0xe4 (lw a0, 0x84(s0))
        for (const Release r : kReleases)
            same(
                [&] {
                    seedRelease(r);
                    std::memset(mem(kBig), 0, kBigSize);
                    put32(kSelf + 0xe4u, kBig);
                },
                [&](Env &env) {
                    (void)invoke<&Game_ReleaseClumpEffect_C07057>(env, true, kAddr_Game_ReleaseClumpEffect_C07057,
                                                                  gptr<void>(kSelf));
                    checkDestructor(r);
                },
                [&] {
                    modelDrop(r);
                    (void)Game_SetTwoWordsOne_C01910(gptr<void>(kBig));
                    modelClump(kClumpA);
                });
#endif
    }

    // ----------------------------------------------------------------------------------------------------- draws
    constexpr uint32_t kSprite = t212test::kSprite, kOwnerObject = t212test::kObject;

    // The kind 0 sprite of t212: rectangle (10, 20)..(110, 220).
    inline void seedSprite239()
    {
        begin();
        t212test::seedTextures212();
        t212test::seedSprite212(t212test::kTexA);
        std::memset(mem(kOwnerObject), 0, 0x200u);
        std::memset(mem(kBig), 0, kBigSize);
    }

#if GA2_DISC_IS(EIGOU_1)
    inline void shiftedCases()
    {
        for (const uint32_t index : {0u, 2u, 0x20000001u}) // the last: index * 8 wraps to 8
            for (const bool guest : {false, true})
            {
                const uint32_t n = index == 0x20000001u ? 1u : index;
                const float dx = 3.25f, dy = -7.5f;
                same(
                    [&] {
                        seedSprite239();
                        for (uint32_t i = 0; i < 4u; ++i)
                        {
                            putF(kBig + 8u + 8u * i + 0x40u, i == n ? dx : 100.0f + i);
                            putF(kBig + 8u + 8u * i + 0x44u, i == n ? dy : 200.0f + i);
                        }
                        put32(kBig + 0x74u, index);
                        putF(kSprite + 0x2cu, 1.5f);
                    },
                    [&](Env &env) {
                        if (guest)
                            (void)invoke<&Game_DrawShiftedSprite_C01169>(env, true, kAddr_Game_DrawShiftedSprite_C01169,
                                                                         gptr<void>(kBig), 1u, 2u, 3u, gptr<void>(kSprite));
                        else
                            Game_DrawShiftedSprite_C01169(gptr<void>(kBig), 1u, 2u, 3u, gptr<void>(kSprite));
                        GA2T_CHECK(getF(kSprite + 0x14u) == 13.25f && getF(kSprite + 0x18u) == 12.5f);
                        GA2T_CHECK(getF(kSprite + 0x1cu) == 113.25f && getF(kSprite + 0x20u) == 212.5f);
                        GA2T_CHECK(get32(kSprite + 0x2cu) == 0u);
                        GA2T_CHECK(t197test::packetUsed());
                    },
                    [&] {
                        putF(kSprite + 0x14u, 13.25f);
                        putF(kSprite + 0x18u, 12.5f);
                        putF(kSprite + 0x1cu, 113.25f);
                        putF(kSprite + 0x20u, 212.5f);
                        put32(kSprite + 0x2cu, 0u);
                        Common_DrawSpriteObject_C00527(gptr<void>(kSprite));
                    });
            }
    }
#endif

    inline void rectCases()
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kIndex = 0xd00u, kTable = 0x6cu;
        constexpr int32_t kCount = 0x7fffffff; // no limit in the listing
        const uint32_t indices[] = {0u, 3u, 0x30u, 0xffffffffu, 0x40000002u};
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kIndex = 0xe3cu, kTable = 0xecu;
        constexpr int32_t kCount = 0x25;
        const uint32_t indices[] = {0u, 3u, 0x24u, 0x25u, 0x26u, 0xffffffffu, 0x80000002u, 0x7fffffffu};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kIndex = 0x10a8u, kTable = 0x94u;
        constexpr int32_t kCount = 0x2d;
        const uint32_t indices[] = {0u, 3u, 0x2cu, 0x2du, 0x2eu, 0xffffffffu, 0x80000002u, 0x7fffffffu};
#else
        constexpr uint32_t kIndex = 0xe40u, kTable = 0x7cu;
        constexpr int32_t kCount = 0x25;
        const uint32_t indices[] = {0u, 3u, 0x24u, 0x25u, 0x26u, 0xffffffffu, 0x80000002u, 0x7fffffffu};
#endif
        constexpr uint32_t kCg = kBig + 0x3000u;
        for (const uint32_t index : indices)
            for (const bool plain : {true, false}) // a CG object of another kind leaves the frame words as they are
            {
                const bool drawn = static_cast<int32_t>(index) < kCount;
                same(
                    [&] {
                        seedSprite239();
                        put32(kBig, 0x00abcde0u);
                        put32(kBig + kIndex, index);
                        put32(kBig + (index << 2u) + kTable, kCg);
                        put32(kCg + 8u, plain ? 0u : 1u); // Cg_GetRect's kind word
                        putF(kCg + 0x3cu, 31.0f);
                        putF(kCg + 0x40u, 47.0f);
                        putF(kCg + 0x4cu, 64.0f);
                        putF(kCg + 0x50u, 90.0f);
                        for (uint32_t i = 0; i < 4u; ++i)
                            putF(kStack - 0x20u + 4u * i, 5.0f + 25.0f * static_cast<float>(i));
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_DrawSpriteOnCgRect_C01382>(env, true, kAddr_Game_DrawSpriteOnCgRect_C01382,
                                                                      gptr<void>(kBig), 1u, 2u, 3u, gptr<void>(kSprite));
                        GA2T_CHECK(t197test::packetUsed() == drawn);
                        if (drawn && plain)
                            GA2T_CHECK(getF(kSprite + 0x14u) == 31.0f && getF(kSprite + 0x18u) == 47.0f &&
                                       getF(kSprite + 0x1cu) == 95.0f && getF(kSprite + 0x20u) == 137.0f);
                        if (drawn && !plain)
                            GA2T_CHECK(getF(kSprite + 0x14u) == 5.0f && getF(kSprite + 0x20u) == 80.0f);
                        if (!drawn)
                            GA2T_CHECK(getF(kSprite + 0x14u) == 10.0f && getF(kSprite + 0x20u) == 220.0f);
                    },
                    [&] {
                        if (!drawn)
                            return;
                        const float values[] = {31.0f, 47.0f, 95.0f, 137.0f};
                        for (uint32_t i = 0; i < 4u; ++i)
                            putF(kSprite + 0x14u + 4u * i, plain ? values[i] : 5.0f + 25.0f * static_cast<float>(i));
                        Common_DrawSpriteObject_C00527(gptr<void>(kSprite));
                    });
            }
    }

    inline void gaugeCases()
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kRecordAt = 0x13cu, kTotal = 0x1e4u, kCurrent = 0x1e8u; // +0x60 then +0xDC
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kRecordAt = 0x10cu, kTotal = 0x224u, kCurrent = 0x228u;
#else
        constexpr uint32_t kRecordAt = 0x10cu, kTotal = 0x218u, kCurrent = 0x21cu;
#endif
        struct Case
        {
            int32_t current, total;
            uint32_t right; // bits of sprite +0x1c afterwards
        };
        // left 10, right 110: right - (right - left) * (1 - 2 * current / total), single precision
        const float third = 1.0f / 3.0f;
        const float inexact = 110.0f - 100.0f * (1.0f - (third + third));
        const Case cases[] = {{1, 8, floatBitsOf(35.0f)},
                              {3, 4, floatBitsOf(160.0f)},
                              {-1, 4, floatBitsOf(-40.0f)},
                              {1, 3, floatBitsOf(inexact)},
                              {5, 0, 0x7f800000u},
                              {-5, 0, 0xff800000u}};
        for (const Case &c : cases)
            for (const uint64_t kind : {uint64_t{10}, uint64_t{9}, uint64_t{11}, uint64_t{0x10000000aull},
                                        uint64_t{0xffffffff0000000aull}})
                same(
                    [&] {
                        seedSprite239();
                        put32(kOwnerObject + kRecordAt, kBig);
                        put32(kBig + kTotal, static_cast<uint32_t>(c.total));
                        put32(kBig + kCurrent, static_cast<uint32_t>(c.current));
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_DrawGaugeSprite_C02690>(env, true, kAddr_Game_DrawGaugeSprite_C02690, 1u, 2u,
                                                                   kind, gptr<void>(kSprite), gptr<void>(kOwnerObject));
                        GA2T_CHECK(get32(kSprite + 0x1cu) == (kind == 10u ? c.right : floatBitsOf(110.0f)));
                        GA2T_CHECK(getF(kSprite + 0x14u) == 10.0f);
                        GA2T_CHECK(t197test::packetUsed() == (kind == 10u));
                    },
                    [&] {
                        if (kind != 10u)
                            return;
                        put32(kSprite + 0x1cu, c.right);
                        Common_DrawSpriteObject_C00527(gptr<void>(kSprite));
                    });
    }

    inline void sceneCases()
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kState = 0x16cu;
#else
        constexpr uint32_t kState = 0x170u;
#endif
        constexpr uint32_t kSelfAt = kBig, kHolderAt = kBig + 0x100u, kRing = kBig + 0x200u, kScene = kBig + 0x1000u;
        for (const uint32_t state : {6u, 5u, 7u, 0x10006u})
            for (const bool scene : {true, false})
                for (const bool guest : {false, true})
                {
                    // without a scene object the state is read at address +kState, which is zero
                    const bool runs = !scene || state != 6u;
                    same(
                        [&] {
                            begin();
                            std::memset(mem(kBig), 0, kBigSize);
                            put32(kState, 0u);
                            put32(kSelfAt + 8u, kHolderAt);
                            put32(kHolderAt, scene ? kScene : 0u);
                            put32(kHolderAt + 4u, kRing);
                            put32(kHolderAt + 8u, 0u);
                            put32(kHolderAt + 0xcu, 64u);
                            put32(kHolderAt + 0x10u, 32u);
                            put32(kRing, kRing);
                            put32(kRing + 4u, kRing);
                            put32(kScene + kState, state);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                            put32(kScene + 0xca0u, 0x55u);
#elif GA2_DISC_IS(EIGOU_1)
                            put32(kScene + 0xe8cu, 0x55u);
#else
                            put32(kScene + 0x7e8u, 0x55u);
#endif
                        },
                        [&](Env &env) {
                            if (guest)
                                (void)invoke<&CScene_Slg_vfn_3>(env, true, kAddr_CScene_Slg_vfn_3, gptr<void>(kSelfAt));
                            else
                                CScene_Slg_vfn_3(gptr<void>(kSelfAt));
                            GA2T_CHECK(stubs().seen.empty() != runs);
                        },
                        [&] {
                            if (!runs)
                                return;
                            AxlPlgSetPlugInID(1u);
                            Game_DrawLayeredImage_C01618(gptr<void>(kHolderAt + 8u));
                            Common_DrawSpriteList_C00557(gptr<void>(kRing));
                            if (scene)
                                (void)Game_PickFloatClearWord(gptr<void>(kScene));
                        });
                }
    }
}

namespace tests
{
    using namespace ::ga2test;

    int runW239Destructors()
    {
        const int before = counters().failures;
        t239test::dtorCases();
        return counters().failures - before;
    }
    int runW239Releases()
    {
        const int before = counters().failures;
        t239test::releaseCases();
        return counters().failures - before;
    }
    int runW239Draws()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        t239test::shiftedCases();
#endif
        t239test::rectCases();
        t239test::gaugeCases();
        t239test::sceneCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW239Destructors);
    GA2T_REGISTER(runW239Releases);
    GA2T_REGISTER(runW239Draws);
}
GA2_END_DISC_NS
