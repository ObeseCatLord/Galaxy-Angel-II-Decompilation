// t234: the model effect releases, a constructor, two sprite draws and a CG node release. Each case runs the native as a
// guest entry and compares the memory image with the one the listing's sequence of callees and stores leaves
// (w_t213_support.h); the arguments of the indirect calls are checked from the stubs.
#include "ga2gen.h"

#include "w_t234_support.h"

#include <functional>
#include <initializer_list>
#include <vector>

GA2_BEGIN_DISC_NS
namespace t234test
{
    // --------------------------------------------------------------------------------------------------- releases
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kClumps = 0x5c0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kClumps = 0x734u;
#else
    constexpr uint32_t kClumps = 0x670u;
#endif

    struct Release
    {
        bool object = true;
        int16_t adjust = 0x10;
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
    inline void checkDestructor(const Release &r, size_t at)
    {
        GA2T_CHECK(stubs().seen.size() > at || !r.object);
        if (!r.object || stubs().seen.size() <= at)
            return;
        const Seen &s = stubs().seen[at];
        GA2T_CHECK(s.stub == 1u);
        GA2T_CHECK(static_cast<uint32_t>(s.a0) == kObject + static_cast<uint32_t>(static_cast<int32_t>(r.adjust)));
        GA2T_CHECK(s.a1 == 3u && s.a2 == sx(kObject));
        GA2T_CHECK(s.peek != 0u && get32(s.peek + 8u) == 0x12345678u);
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    template <auto Fn>
    void pairCases(uint32_t entry)
    {
        for (const Release r : {Release{true, 0x10}, Release{true, -8}, Release{false, 0x10}})
            same([&] { seedRelease(r); },
                 [&](Env &env) {
                     (void)invoke<Fn>(env, true, entry, gptr<void>(kSelf));
                     GA2T_CHECK(stubs().seen.size() == (r.object ? 1u : 0u));
                     checkDestructor(r, 0u);
                 },
                 [&] {
                     modelDrop(r);
                     modelClump(kClumpA);
                     modelClump(kClumpB);
                 });
    }

    inline void releaseCases()
    {
        pairCases<&Game_ReleasePairModelEffect_C07045>(kAddr_Game_ReleasePairModelEffect_C07045);
        pairCases<&Game_ReleasePairModelEffect_C07069>(kAddr_Game_ReleasePairModelEffect_C07069);
        pairCases<&Game_ReleasePairModelEffect_C07081>(kAddr_Game_ReleasePairModelEffect_C07081);

        // C06989: the record's +0x364 is cleared only when its +0x168 equals the game's +0x544 (0x198260..0x198270)
        for (const bool object : {true, false})
            for (const uint32_t slot : {3u, 4u, 0x80000003u})
            {
                const Release r{object, 0x10};
                same(
                    [&] {
                        seedRelease(r);
                        put32(kSelf + 0x68u, kRecord);
                        put32(kRecord + 0x168u, slot);
                        put32(kRecord + 0x364u, 0x5555aaaau);
                        put32(kGame + 0x544u, 3u);
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_ReleaseModelEffect_C06989>(env, true, kAddr_Game_ReleaseModelEffect_C06989,
                                                                      gptr<void>(kSelf));
                        checkDestructor(r, 0u);
                        GA2T_CHECK(get32(kRecord + 0x364u) == (slot == 3u ? 0u : 0x5555aaaau));
                    },
                    [&] {
                        modelDrop(r);
                        if (slot == 3u)
                            put32(kRecord + 0x364u, 0u);
                        modelClump(kClumpA);
                    });
            }

        // C07009: the count word goes down by one and is returned
        for (const bool object : {true, false})
            for (const uint32_t count : {5u, 0u})
            {
                const Release r{object, 0x10};
                same(
                    [&] {
                        seedRelease(r);
                        put32(kData_Word_ModelCount_t234, count);
                    },
                    [&](Env &env) {
                        const uint64_t got = invoke<&Game_ReleaseCountedModelEffect_C07009>(
                            env, true, kAddr_Game_ReleaseCountedModelEffect_C07009, gptr<void>(kSelf));
                        checkDestructor(r, 0u);
                        GA2T_CHECK(got == sx(count - 1u));
                        GA2T_CHECK(get32(kData_Word_ModelCount_t234) == count - 1u);
                    },
                    [&] {
                        modelDrop(r);
                        modelClump(kClumpA);
                        put32(kData_Word_ModelCount_t234, count - 1u);
                    });
            }
    }
#else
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

    inline void releaseCases()
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCountAt = 0xb94u, kKeptKind = 0x14u, kClearedAt = 0x3ecu;
#else
        constexpr uint32_t kCountAt = 0xa94u, kKeptKind = 0xau, kClearedAt = 0x3bcu;
#endif
        // C02246
        for (const bool object : {true, false})
            for (const uint32_t count : {7u, 0u})
            {
                const Release r{object, -8};
                same(
                    [&] {
                        seedRelease(r);
                        seedTree();
                        put32(kSelf + 0x114u, kTreeSelf);
                        put32(kSelf + 0x70u, kRecord);
                        put32(kRecord + kCountAt, count);
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_ReleaseModelEffectAndTree_C02246>(
                            env, true, kAddr_Game_ReleaseModelEffectAndTree_C02246, gptr<void>(kSelf));
                        checkDestructor(r, 0u);
                        const size_t queued = r.object ? 1u : 0u;
                        GA2T_CHECK(stubs().seen.size() == queued + 1u);
                        if (stubs().seen.size() == queued + 1u)
                            GA2T_CHECK(stubs().seen[queued].stub == 0u &&
                                       static_cast<uint32_t>(stubs().seen[queued].a0) == kTreeObject + 0x20u);
                        GA2T_CHECK(get32(kRecord + kCountAt) == count - 1u);
                    },
                    [&] {
                        modelDrop(r);
                        Common_QueueTreeOfWord30_C00090(gptr<void>(kTreeSelf));
                        put32(kRecord + kCountAt, count - 1u);
                        modelClump(kClumpA);
                    });
            }

        // C02414: the word is cleared unless the kind is 0xa (eigou-1 0x14: 0x1ab868 xori)
        for (const bool object : {true, false})
            for (const uint32_t kind : {0xau, 0x14u, 0u, 0xbu, 0x1000au})
            {
                const Release r{object, 0x10};
                same(
                    [&] {
                        seedRelease(r);
                        put32(kSelf + 0x68u, kRecord);
                        put32(kRecord + 0x16cu, kind);
                        put32(kRecord + 0x3bcu, 0x5555aaaau);
                        put32(kRecord + 0x3ecu, 0x6666bbbbu);
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_ReleaseModelEffectAndRecord_C02414>(
                            env, true, kAddr_Game_ReleaseModelEffectAndRecord_C02414, gptr<void>(kSelf));
                        checkDestructor(r, 0u);
                        const uint32_t before = kClearedAt == 0x3bcu ? 0x5555aaaau : 0x6666bbbbu;
                        GA2T_CHECK(get32(kRecord + kClearedAt) == (kind == kKeptKind ? before : 0u));
                    },
                    [&] {
                        modelDrop(r);
                        if (kind != kKeptKind)
                            put32(kRecord + kClearedAt, 0u);
                        modelClump(kClumpA);
                    });
            }

        // C02458
        for (const bool object : {true, false})
            for (const uint32_t count : {5u, 0u})
            {
                const Release r{object, 0x10};
                same(
                    [&] {
                        seedRelease(r);
                        put32(kData_Word_ModelCount_t234, count);
                    },
                    [&](Env &env) {
                        const uint64_t got = invoke<&Game_ReleaseCountedModelEffect_C02458>(
                            env, true, kAddr_Game_ReleaseCountedModelEffect_C02458, gptr<void>(kSelf));
                        checkDestructor(r, 0u);
                        GA2T_CHECK(got == sx(count - 1u));
                        GA2T_CHECK(get32(kData_Word_ModelCount_t234) == count - 1u);
                    },
                    [&] {
                        modelDrop(r);
                        modelClump(kClumpA);
                        put32(kData_Word_ModelCount_t234, count - 1u);
                    });
            }

        // C03101: the word +0x118 (C01910's two words) when set, the clump, then the heap block of +0x140
        for (const bool object : {true, false})
            for (const bool flagged : {true, false})
                for (const bool owned : {true, false})
                {
                    const Release r{object, 0x10};
                    // v0 is what C00060 leaves (the T0 count, or nothing for a null block): not compared
                    same(
                        [&] {
                            seedRelease(r);
                            put32(kSelf + 0x118u, flagged ? kFlagged : 0u);
                            put32(kSelf + 0x140u, owned ? t181test::heapTake(0x40u) : 0u);
                        },
                        [&](Env &env) {
                            (void)invoke<&Game_ReleaseModelEffectAndBlock_C03101>(
                                env, true, kAddr_Game_ReleaseModelEffectAndBlock_C03101, gptr<void>(kSelf));
                            checkDestructor(r, 0u);
                        },
                        [&] {
                            modelDrop(r);
                            if (flagged)
                                (void)Game_SetTwoWordsOne_C01910(gptr<void>(kFlagged));
                            modelClump(kClumpA);
                            (void)C00060(gptr<void>(get32(kSelf + 0x140u)));
                        });
                }
    }
#endif

    // ------------------------------------------------------------------------------------- constructor, draws, C03292
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kDefaultHandler = 0x001562a8u; // C01461's default handler per disc
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kDefaultHandler = 0x0015bf38u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kDefaultHandler = 0x00157d40u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kDefaultHandler = 0x0015dfa0u;
#else
    constexpr uint32_t kDefaultHandler = 0x0015c968u;
#endif

    inline void constructorCases()
    {
        for (const uint64_t handler : {uint64_t{0u}, uint64_t{0x00402000u}, uint64_t{0x100000000ull}})
            for (const uint32_t group : {0u, 3u})
            {
                uint64_t got = 0u;
                uint32_t self = 0u;
                same(
                    [&] {
                        begin();
                        seedHandles();
                        for (uint32_t i = 0; i < 4u; ++i)
                            put32(kTables + 0x1200u + 4u * i, i); // free handle indices
                        self = kW + 0xe000u;
                        std::memset(mem(self), 0xc3, 0x200u);
                    },
                    [&](Env &env) {
                        got = invoke<&Common_ConstructObj3dBase_C01467>(env, true, kAddr_Common_ConstructObj3dBase_C01467,
                                                                        gptr<void>(self), group, handler);
                        GA2T_CHECK(get32(self + 8u) == kData_Vtbl_Obj3dBaseA_t234);
                        GA2T_CHECK(get32(self + 0x24u) == kData_Vtbl_Obj3dBaseB_t234);
                        GA2T_CHECK(get32(self + 0x2cu) == kData_Vtbl_Obj3dBaseC_t234);
                        // a handler with only upper bits set is kept (the whole register is tested); its low word is 0
                        GA2T_CHECK(get32(self + 0x4cu) ==
                                   (handler == 0u ? kDefaultHandler : static_cast<uint32_t>(handler)));
                        GA2T_CHECK(get32(self + 0x34u) == group && get32(self + 0x48u) == 2u && get32(self + 0x50u) == 0u);
                        for (uint32_t at = 0x160u; at <= 0x18cu; at += 4u)
                            // +0x16c is the one word of the range the constructor leaves
                            GA2T_CHECK(get32(self + at) == (at == 0x16cu ? 0xc3c3c3c3u : 0u));
                        GA2T_CHECK(get32(self + 0x190u) == 0xc3c3c3c3u);
                    },
                    [&] {
                        (void)Common_ConstructObjBase_C01461(gptr<void>(self), group, handler, 0u);
                        put32(self + 8u, kData_Vtbl_Obj3dBaseA_t234);
                        put32(self + 0x24u, kData_Vtbl_Obj3dBaseB_t234);
                        put32(self + 0x2cu, kData_Vtbl_Obj3dBaseC_t234);
                        put32(self + 0x48u, 2u);
                        for (const uint32_t at : {0x160u, 0x164u, 0x168u, 0x170u, 0x174u, 0x178u, 0x17cu, 0x180u, 0x184u,
                                                  0x188u, 0x18cu})
                            put32(self + at, 0u);
                    });
                GA2T_CHECK(got == kData_Vtbl_Obj3dBaseB_t234);
            }
    }

    inline void nodeCases()
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kNodes = 6u, kPoolAt = 0x68u, kPoolWords = 30u; // 0x1f27dc sltiu 6, 0x1f27e8 0x1d
#else
        constexpr uint32_t kNodes = 4u, kPoolAt = 0x60u, kPoolWords = 26u; // 0x1d0d0c sltiu 4, 0x1d0d1c 0x19
#endif
        same(
            [&] {
                begin();
                put32(kSelf + 0x48u, kNodeOwner);
                for (uint32_t i = 0; i <= kNodes; ++i)
                    put32(kSelf + 0x4cu + 4u * i, i == 2u ? 0u : t181test::cgNode(i));
                for (uint32_t i = 0; i <= kPoolWords; ++i)
                    put32(kSelf + kPoolAt + 4u * i, i == 1u ? 0u : i == 2u ? 0x80001230u : 0x00a12000u + 0x10u * i);
            },
            [&](Env &env) {
                (void)invoke<&Game_ReleaseCgAndPoolNodes_C03292>(env, true, kAddr_Game_ReleaseCgAndPoolNodes_C03292,
                                                                 gptr<void>(kSelf));
                const auto freed = t181test::freedCg();
                GA2T_CHECK(freed.size() == kNodes);
                size_t n = 0;
                for (uint32_t i = 0; i <= kNodes && n < freed.size(); ++i)
                    if (i != 2u)
                        GA2T_CHECK(freed[n++] == t181test::kCgNodes + 0x40u * i);
                const auto values = t181test::released();
                GA2T_CHECK(values.size() == kPoolWords - 1u);
                if (values.size() == kPoolWords - 1u)
                    GA2T_CHECK(values[0] == 0x00a12000u && values[1] == 0x80001230u && values[2] == 0x00a12030u);
                for (uint32_t i = 0; i < kPoolWords; ++i)
                    GA2T_CHECK(get32(kSelf + kPoolAt + 4u * i) == 0u);
                for (uint32_t i = 0; i <= kNodes; ++i)
                    GA2T_CHECK(get32(kSelf + 0x4cu + 4u * i) == 0u);
                // the word past the last pool word stays
                GA2T_CHECK(get32(kSelf + kPoolAt + 4u * kPoolWords) == 0x00a12000u + 0x10u * kPoolWords);
            },
            [&] {
                for (uint32_t i = 0; i <= kNodes; ++i)
                {
                    Common_ReleaseCgNode_C00549(gptr<void>(kNodeOwner), gptr<void>(get32(kSelf + 0x4cu + 4u * i)));
                    put32(kSelf + 0x4cu + 4u * i, 0u);
                }
                for (uint32_t i = 0; i < kPoolWords; ++i)
                {
                    Common_ReleasePoolNode_C00195(sx(get32(kSelf + kPoolAt + 4u * i)));
                    put32(kSelf + kPoolAt + 4u * i, 0u);
                }
            });
    }

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
    // Calls `call` and tells whether any memory below the stacks, other than [skip, skip + 0x40), changed.
    inline bool wrote(const std::function<void()> &call, uint32_t skip)
    {
        const std::vector<uint8_t> before(mem(0u), mem(0u) + 0x01f00000u);
        call();
        const uint8_t *now = mem(0u);
        return std::memcmp(before.data(), now, skip) != 0 ||
               std::memcmp(before.data() + skip + 0x40u, now + skip + 0x40u, 0x01f00000u - skip - 0x40u) != 0;
    }

    inline void numberCases()
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kPhaseAt = 0x144u, kNumberAt = 0x124u;
#else
        constexpr uint32_t kPhaseAt = 0x10cu, kNumberAt = 0xf0u;
#endif
        constexpr uint32_t kSprite = kW + 0x100u, kTextures = kW + 0x1000u;
        for (const uint32_t number : {0xffffffffu, 0u, 7u, 1234u})
            for (const float phase : {0.3f, 0.85f})
                same(
                    [&] {
                        begin();
                        const float sine[4] = {1.0f / 362880.0f, -1.0f / 5040.0f, 1.0f / 120.0f, -1.0f / 6.0f};
                        for (uint32_t i = 0; i < 4u; ++i)
                            putF(kData_AxlSinCoefs + 4u * i, sine[i]);
                        put32(kSelf + kNumberAt, number);
                        putF(kSelf + kPhaseAt, phase);
                        for (uint32_t i = 0; i < 12u; ++i)
                        {
                            texture(kTextures + 0x80u * i, 8u + 4u * i, 12u + 2u * i);
                            put32(kSelf + 0x14u + 4u * i, kTextures + 0x80u * i);
                        }
                        putF(kSprite + 0x18u, 70.5f);
                        putF(kSprite + 0x1cu, 300.25f);
                    },
                    [&](Env &env) {
                        const bool drawn = wrote(
                            [&] {
                                (void)invoke<&Game_DrawFadingNumberOnSprite_C01332>(
                                    env, true, kAddr_Game_DrawFadingNumberOnSprite_C01332, gptr<void>(kSelf), 1u, 2u, 3u,
                                    gptr<void>(kSprite));
                            },
                            kSprite);
                        GA2T_CHECK(drawn == (number != 0xffffffffu));
                    },
                    [&] {
                        const float scale = Axl_Sin(phase * ::ga2::floatFromBits(0x3fc90fdau));
                        if (number != 0xffffffffu)
                            Game_DrawNumber_C01315(gptr<void>(kSelf + 0x14u), 1, static_cast<int64_t>(number), 1, 0,
                                                   300.25f, 70.5f, 15.0f, scale, phase);
                    });
    }

    inline void gaugeCases()
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kValueAt = 0x208u;
#else
        constexpr uint32_t kValueAt = 0x204u;
#endif
        constexpr uint32_t kSprite = kW + 0x100u, kOwnerAt = kW + 0x400u, kRec = kW + 0x1000u;
        struct Case
        {
            uint32_t value, total;
            bool drawn;
        };
        const Case cases[] = {
            {9u, 99u, false},            // 891 / 99 + 1 = 10
            {10u, 99u, true},            // 11
            {10u, 100u, false},          // 990 / 100 + 1 = 10
            {0xffffffffu, 0xfffffffbu, true}, // -99 / -5 = 19
            {0xffffffffu, 5u, false},    // -19 + 1
            {0x10000000u, 1000000u, true},    // the product wraps to 0x30000000
            {0x02000000u, 1000u, false},      // the product wraps negative
            {0x80000000u, 0xffffffffu, false}, // INT_MIN / -1 stays INT_MIN
            {5u, 0u, false},             // zero total: quotient -1
            {0xfffffffbu, 0u, false},    // zero total, negative dividend: quotient 1
        };
        for (const Case &c : cases)
            same(
                [&] {
                    begin();
                    put32(kOwnerAt + 0x10cu, kRec);
                    put32(kRec + 0x200u, c.total);
                    put32(kRec + 0x204u, 0x7777u);
                    put32(kRec + 0x208u, 0x7777u);
                    put32(kRec + kValueAt, c.value);
                    for (uint32_t o = 4u; o < 0x40u; o += 4u)
                        put32(kSprite + o, 0x5a5a5a5au);
                    put32(kSprite + 8u, 0u);
                    put32(kSprite + 0x10u, 0x80ffffffu);
                    for (uint32_t o = 0x24u; o <= 0x34u; o += 4u)
                        put32(kSprite + o, 0u);
                    putF(kSprite + 0x38u, 1.0f);
                    putF(kSprite + 0x3cu, 1.0f);
                },
                [&](Env &env) {
                    env.ctx.cop0_epc = 0u;
                    const bool drawn = wrote(
                        [&] {
                            (void)invoke<&Game_DrawFullScreenGauge_C02693>(
                                env, true, kAddr_Game_DrawFullScreenGauge_C02693, 1u, 2u, 3u, gptr<void>(kSprite),
                                gptr<void>(kOwnerAt));
                        },
                        kSprite);
                    GA2T_CHECK(drawn == c.drawn);
                    GA2T_CHECK(getF(kSprite + 0x1cu) == 640.0f && getF(kSprite + 0x20u) == 480.0f);
                    GA2T_CHECK(get32(kSprite + 0xcu) == 0u && get32(kSprite + 0x14u) == 0u && get32(kSprite + 0x18u) == 0u);
                    // the break sits in the delay slot of the branch at +0x50
                    GA2T_CHECK(env.ctx.cop0_epc ==
                               (c.total == 0u ? kAddr_Game_DrawFullScreenGauge_C02693 + 0x50u : 0u));
                },
                [&] {
                    putF(kSprite + 0x1cu, 640.0f);
                    putF(kSprite + 0x20u, 480.0f);
                    put32(kSprite + 0xcu, 0u);
                    put32(kSprite + 0x14u, 0u);
                    put32(kSprite + 0x18u, 0u);
                    if (c.drawn)
                        Common_DrawSpriteObject_C00527(gptr<void>(kSprite));
                });
    }
#endif
}

namespace tests
{
    using namespace ::ga2test;

    int runW234Releases()
    {
        const int before = counters().failures;
        t234test::releaseCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW234Releases);

    int runW234Misc()
    {
        const int before = counters().failures;
        t234test::constructorCases();
        t234test::nodeCases();
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        t234test::numberCases();
        t234test::gaugeCases();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW234Misc);
}
GA2_END_DISC_NS
