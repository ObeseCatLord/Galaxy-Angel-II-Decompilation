// t238: the model releases and the effect model update. Each runs as a guest entry and its memory image is compared with the
// one the listing's sequence of callees and stores leaves (w_t213_support.h); the destructor call's arguments come from the
// stub it reaches.
#include "ga2gen.h"

#include "w_t238_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace t238test
{
    namespace
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kClumps = 0x5c0u, kFlag0 = 0x238u, kFlag1 = 0x234u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kClumps = 0x734u, kFlag0 = 0x264u, kFlag1 = 0x244u;
#else
        constexpr uint32_t kClumps = 0x670u, kFlag0 = 0x264u, kFlag1 = 0x244u;
#endif

        struct Release
        {
            bool object;
            int16_t adjust;
        };
        constexpr Release kReleases[] = {{true, 0x10}, {true, -8}, {false, 0x10}};

        // Two list nodes (the first holds the key), an object with a destructor slot, a clump with one record.
        void seedRelease(const Release &r)
        {
            begin();
            put32(kData_Ptr_Game_t238, kGame);
            put32(kData_Ptr_ModelSystem_t238, kSystem);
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
            AxlFixedMemPool_Init(gptr<void>(kGame + kClumps), kPoolA, 0x400, 0x100);
            AxlFixedMemPool_Init(gptr<void>(kGame + kClumps + 0x18u), kPoolB, 0x400, 0x100);
            stubs().peekAddress = kSentinel; // the list's head when the destructor runs
        }
        void modelDrop(const Release &r)
        {
            Common_RemoveWordFromList28_C00429(gptr<void>(t234test::kList), r.object ? kObject : 0u);
            if (r.object)
                ::ga2::call<void(uint32_t, uint64_t, uint64_t)>(
                    stubAddress(1), kObject + static_cast<uint32_t>(static_cast<int32_t>(r.adjust)), 3u, sx(kObject));
        }
        void modelClump() { Common_ReleaseClumpParts_C00646(gptr<void>(kGame + kClumps), gptr<void>(kClumpA)); }
        void checkDestructor(const Release &r)
        {
            GA2T_CHECK(stubs().seen.size() == (r.object ? 1u : 0u));
            if (!r.object || stubs().seen.size() != 1u)
                return;
            const Seen &s = stubs().seen[0];
            GA2T_CHECK(s.stub == 1u);
            GA2T_CHECK(static_cast<uint32_t>(s.a0) == kObject + static_cast<uint32_t>(static_cast<int32_t>(r.adjust)));
            GA2T_CHECK(s.a1 == 3u && s.a2 == sx(kObject));
            GA2T_CHECK(s.peek != 0u && get32(s.peek + 8u) == 0x12345678u); // the key has left the list by then
        }
        void seedFlagged()
        {
            put32(kFlagged + kFlag0, 7u);
            put32(kFlagged + kFlag1, 7u);
        }
        void checkFlagged(bool set)
        {
            GA2T_CHECK(get32(kFlagged + kFlag0) == (set ? 1u : 7u));
            GA2T_CHECK(get32(kFlagged + kFlag1) == (set ? 1u : 7u));
        }
        void flag() { (void)Game_SetTwoWordsOne_C01910(gptr<void>(kFlagged)); }

        // C03008 and C03021: the flagged object's word at self + `at`
        void shotCases()
        {
            for (const Release r : kReleases)
            {
                same(
                    [&] {
                        seedRelease(r);
                        seedFlagged();
                        put32(kSelf + 0x9cu, kFlagged);
                    },
                    [&](Env &env) {
                        const uint64_t got = invoke<&Game_ReleaseShotModel_C03008>(
                            env, true, kAddr_Game_ReleaseShotModel_C03008, gptr<void>(kSelf));
                        GA2T_CHECK(got == 1u);
                        checkDestructor(r);
                        checkFlagged(true);
                    },
                    [&] {
                        modelDrop(r);
                        modelClump();
                        flag();
                    });
                same(
                    [&] {
                        seedRelease(r);
                        seedFlagged();
                        put32(kSelf + 0xe8u, kFlagged);
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_ReleaseShotModel_C03021>(env, true, kAddr_Game_ReleaseShotModel_C03021,
                                                                    gptr<void>(kSelf));
                        checkDestructor(r);
                        checkFlagged(true);
                    },
                    [&] {
                        modelDrop(r);
                        flag();
                        modelClump();
                    });
            }
        }

#if !GA2_FAMILY_IS(A)
        void blockCases()
        {
            for (const Release r : kReleases)
                for (const bool owned : {true, false})
                    for (const bool clump : {true, false})
                    {
                        uint32_t block = 0u;
                        uint64_t got = 0u, want = 0u;
                        uint32_t timerBefore = 0u, timerAfter = 0u;
                        same(
                            [&] {
                                seedRelease(r);
                                seedFlagged();
                                if (!clump)
                                    put32(kSelf + 0x64u, 0u);
                                put32(kSelf + 0xb0u, kFlagged);
                                block = owned ? t181test::heapTake(0x40u) : 0u;
                                put32(kSelf + 0xbcu, block);
                            },
                            [&](Env &env) {
                                if (owned)
                                    timerBefore = ::ga2::load<uint32_t>(0x10000000u);
                                got = invoke<&Game_ReleaseModelEffectAndBlock_C03125>(
                                    env, true, kAddr_Game_ReleaseModelEffectAndBlock_C03125, gptr<void>(kSelf));
                                if (owned)
                                    timerAfter = ::ga2::load<uint32_t>(0x10000000u);
                                checkDestructor(r);
                                checkFlagged(true);
                            },
                            [&] {
                                modelDrop(r);
                                flag();
                                if (clump)
                                    modelClump();
                                (void)C00060(gptr<void>(block));
                                // Without a clump the LUI preceding C00646 survives both calls.
                                want = clump ? sx(get32(kGame + kClumps + 0xcu)) : 0x002f0000u;
                            });
                        if (owned)
                        {
                            // C00060 returns a timer sample. The model runs later, so its sample can differ.
                            // Unsigned differences also handle a timer wrap during the call.
                            const uint32_t sample = static_cast<uint32_t>(got);
                            GA2T_CHECK(got == sx(sample));
                            GA2T_CHECK(sample - timerBefore <= timerAfter - timerBefore);
                        }
                        else
                            GA2T_CHECK(got == want);
                    }
        }

        // C02461. The model at +0x64 has no nodes, so the update only moves the clock: info +0 state (bit 0 running,
        // bit 1 looping), +4 time; the stream at +0x1c is two empty chunks and the frame count 600 (10 seconds).
        void updateCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kPaused = 0xd98u;
#else
            constexpr uint32_t kPaused = 0xbacu;
#endif
            constexpr uint32_t kTask = kTreeSelf, kModel = kRecord, kInfo = kRecA, kStream = kPoolA;
            struct Case
            {
                uint32_t paused, state;
                float time, after;
                uint32_t stateAfter;
                bool queued;
            };
            const Case cases[] = {{0u, 1u, 0.5f, 0.75f, 1u, false}, {0u, 2u, 0.5f, 0.75f, 2u, true},
                                  {0u, 3u, 0.5f, 0.75f, 3u, false}, {0u, 1u, 9.9f, 10.0f, 0u, true},
                                  {1u, 1u, 0.5f, 0.5f, 1u, false},  {0x80000000u, 2u, 0.5f, 0.5f, 2u, true}};
            for (const Case &k : cases)
                same(
                    [&] {
                        begin();
                        seedTree();
                        put32(kData_Ptr_Game_t238, kGame);
                        put32(kGame + kPaused, k.paused);
                        put32(kTask + 0x64u, kModel);
                        put32(kModel + 4u, kInfo);
                        put32(kModel + 8u, kRecB);
                        put32(kInfo, k.state);
                        putF(kInfo + 4u, k.time);
                        put32(kInfo + 0x1cu, kStream);
                        put16(kStream + 0x20u, 600u);
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_UpdateEffectModel_C02461>(env, true, kAddr_Game_UpdateEffectModel_C02461,
                                                                     gptr<void>(kTask), 0.25f);
                        GA2T_CHECK(getF(kInfo + 4u) == k.after && get32(kInfo) == k.stateAfter);
                        GA2T_CHECK(stubs().seen.size() == (k.queued ? 1u : 0u));
                        if (k.queued && stubs().seen.size() == 1u)
                            GA2T_CHECK(stubs().seen[0].stub == 0u &&
                                       static_cast<uint32_t>(stubs().seen[0].a0) == kTreeObject + 0x20u);
                    },
                    [&] {
                        if (k.paused == 0u)
                        {
                            EffectModelAnimUpdate(gptr<void>(kModel), 0.25f);
                            Common_UpdateObjectFrames(gptr<void>(kModel));
                        }
                        if (k.queued)
                            Common_QueueTreeOfWord30_C00090(gptr<void>(kTask));
                    });
        }
#else
        void familyACases()
        {
            for (const Release r : kReleases)
            {
                for (const uint32_t counter : {1u, 0u, 2u, 0x101u})
                    same(
                        [&] {
                            seedRelease(r);
                            put32(kSelf + 0x74u, counter);
                        },
                        [&](Env &env) {
                            (void)invoke<&Game_ReleaseCounterModel_C07099>(
                                env, true, kAddr_Game_ReleaseCounterModel_C07099, gptr<void>(kSelf));
                            checkDestructor(r);
                        },
                        [&] {
                            modelDrop(r);
                            if (counter == 1u)
                                modelClump();
                        });
                for (const bool flagged : {true, false})
                    same(
                        [&] {
                            seedRelease(r);
                            seedFlagged();
                            put32(kSelf + 0x134u, flagged ? kFlagged : 0u);
                        },
                        [&](Env &env) {
                            (void)invoke<&Game_ReleaseModelEffect_C07105>(
                                env, true, kAddr_Game_ReleaseModelEffect_C07105, gptr<void>(kSelf));
                            checkDestructor(r);
                            checkFlagged(flagged);
                        },
                        [&] {
                            modelDrop(r);
                            if (flagged)
                                flag();
                            modelClump();
                        });
            }
        }
#endif
    }

    int runW238Releases()
    {
        const int before = ::ga2test::counters().failures;
        shotCases();
#if GA2_FAMILY_IS(A)
        familyACases();
#else
        blockCases();
        updateCases();
#endif
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW238Releases);
}
GA2_END_DISC_NS
