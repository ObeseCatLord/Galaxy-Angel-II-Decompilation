// t232: the deleting destructors (C01888, C02067, C03049, C03332, C01312), the counter effect's release (C03164) and the model
// task updates. Each native runs from a seeded state; then the listing's callee sequence and stores, written out here, run
// from the same state: all memory below the stack must come out the same.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t105.h"
#include "ga2/fpu.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t232.h"
#include "w_t181_support.h"
#include "w_t197_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w232d
    {
        using ::ga2::gptr;
        using namespace t197test;

        constexpr uint32_t kBase = 0x00630000u;
        constexpr uint32_t kGame = kBase, kKid = kBase + 0x2000u, kRes = kBase + 0x3000u, kModel = kBase + 0x4000u,
                           kInfo = kBase + 0x4400u, kChunks = kBase + 0x4800u, kSource = kBase + 0x5400u,
                           kHolder = kBase + 0x7000u, kOwner = kBase + 0x7100u,
                           kSentinel = kBase + 0x7200u, kSelf = kBase + 0x8000u;

        void seedScene()
        {
            constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u;
            put32(kPool + 4u, kSlots);
            put32(kPool + 8u, kSlots + 0x10u);
            put32(kPool + 0x14u, kTags);
            put32(kPool + 0x18u, kTags + 0x10u);
            put32(kPool + 0x20u, kFree);
            put32(kPool + 0x24u, kFree);
            put32(kPool + 0x28u, kFree + 0x10u);
            put32(kPool + 0x2cu, kFree + 0x20u);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            put32(kData_Ptr_SceneHolder_t195, kHolder);
            put32(kData_Ptr_Holder_t205, kHolder);
            put32(kHolder + 4u, kOwner);
            put32(kOwner + 0x2cu, kSentinel);
            put32(kSentinel, kSentinel);
            put32(kSentinel + 4u, kSentinel);
        }

        // A task from the default heap with the pools behind it.
        uint32_t task(Env &env, uint32_t bytes)
        {
            seedScene();
            t181test::seedDefaultHeap();
            t181test::seedNodePool();
            t181test::seedCgPool();
            const uint32_t self = t181test::heapTake(bytes);
            std::memset(mem(self), 0, bytes);
            (void)Common_ConstructTaskBase_C00086(gptr<void>(self), 0x81u, 0u);
            fresh(env);
            return self;
        }

        // Both ways of calling, flags with and without bit 0; `model` returns the v0 the listing leaves.
        template <auto Fn, class Seed, class Model>
        void destroy(uint32_t entry, Seed seed, Model model, int line)
        {
            for (const uint64_t flags : {0ull, 1ull, 2ull, 3ull, 0x100000000ull})
                for (const bool guest : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    uint32_t self = 0u;
                    uint64_t got = 0u, want = 0u;
                    same(env, [&] { self = seed(env); },
                         [&] {
                             got = invoke<Fn>(env, guest, entry, gptr<void>(self), flags);
                             GA2T_CHECK(!guest || env.preserved());
                         },
                         [&] { want = model(self, (flags & 1u) != 0u); }, line);
                    GA2T_CHECK(got == want);
                }
        }

        void vtables(uint32_t self, uint32_t a, uint32_t b, uint32_t c)
        {
            put32(self + 8u, a);
            put32(self + 0x24u, b);
            put32(self + 0x2cu, c);
        }

        void slgtBox()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kManagerAt = 0x500u;
#elif GA2_FAMILY_IS(A)
            constexpr uint32_t kManagerAt = 0x458u;
#else
            constexpr uint32_t kManagerAt = 0x460u;
#endif
            for (const bool node : {false, true})
                for (const bool cache : {false, true})
                {
                    uint32_t held = 0u;
                    destroy<&CSLGTBoxManager_vfn_1>(
                        kAddr_CSLGTBoxManager_vfn_1,
                        [&](Env &env) {
                            const uint32_t self = task(env, 0x200u);
                            put32(kData_Ptr_Game_t232, kGame);
                            put32(kGame + kManagerAt, kKid);
                            held = t181test::heapTake(0x40u);
                            put32(self + 0x160u, node ? t181test::cgNode(1u) : 0u);
                            put32(self + 0x164u, cache ? held : 0u);
                            fresh(env);
                            return self;
                        },
                        [&](uint32_t self, bool release) -> uint64_t {
                            vtables(self, kData_Vt_SlgtBoxA_t232, kData_Vt_SlgtBoxB_t232, kData_Vt_SlgtBoxC_t232);
                            if (node)
                            {
                                Common_ReleaseCgNode_C00549(gptr<void>(kKid), gptr<void>(get32(self + 0x160u)));
                                put32(self + 0x160u, 0u);
                            }
                            if (cache)
                            {
                                Game_ReleaseResCacheIfSelected_C03269(gptr<void>(held), 3u);
                                put32(self + 0x164u, 0u);
                            }
                            (void)CObjBase_vfn_1(gptr<void>(self), 0u);
                            return release ? C00060(gptr<void>(self)) : 0u;
                        },
                        __LINE__);
                }
        }

        void ocHappy()
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kRecords = 0x9b0u, kBlock = 0x938u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kRecords = 0xba0u, kBlock = 0xb24u;
#else
            constexpr uint32_t kRecords = 0xaa0u, kBlock = 0xa1cu;
#endif
            for (const bool storage : {false, true})
                destroy<&CUnitOCHappy_vfn_1>(
                    kAddr_CUnitOCHappy_vfn_1,
                    [&](Env &env) {
                        const uint32_t self = task(env, 0xc00u);
                        put32(self + kBlock, t181test::heapTake(0x400u));
                        put32(self + kBlock + 4u, t181test::heapTake(0x400u));
                        const uint32_t begin = storage ? t181test::heapTake(0x20u) : 0u;
                        put32(self + kRecords + 4u, begin);
                        put32(self + kRecords + 8u, begin);
                        fresh(env);
                        return self;
                    },
                    [&](uint32_t self, bool release) -> uint64_t {
                        vtables(self, kData_Vt_OCHappyA_t232, kData_Vt_OCHappyB_t232, kData_Vt_OCHappyC_t232);
                        if (storage)
                            (void)C00024(gptr<void>(kData_Heap_Default_t232), gptr<void>(get32(self + kRecords + 4u)),
                                         wide(kData_Str_OCHappyFile_t232), 0x86u);
                        CUnitOldCrest_vfn_1(gptr<void>(self), 0u);
                        return release ? C00060(gptr<void>(self)) : 0u;
                    },
                    __LINE__);
        }

        void claw()
        {
            for (const bool tree : {false, true})
                destroy<&COCKungFuClaw_vfn_1>(
                    kAddr_COCKungFuClaw_vfn_1,
                    [&](Env &env) {
                        const uint32_t self = task(env, 0x100u);
                        uint32_t other = 0u;
                        if (tree)
                        {
                            other = t181test::heapTake(0x100u);
                            std::memset(mem(other), 0, 0x100u);
                            (void)Common_ConstructTaskBase_C00086(gptr<void>(other), 0x81u, 0u);
                            // the base table has no function at +0x18, which queueing the task calls
                            constexpr uint32_t kChildTable = kBase + 0x9400u;
                            put32(kChildTable + 0x18u, 0u);
                            put32(kChildTable + 0x1cu, stubAddress(0));
                            put32(other + 8u, kChildTable);
                        }
                        put32(self + 0x58u, other);
                        fresh(env);
                        return self;
                    },
                    [&](uint32_t self, bool release) -> uint64_t {
                        vtables(self, kData_Vt_ClawA_t232, kData_Vt_ClawB_t232, kData_Vt_ClawC_t232);
                        Game_QueueTreeAt58AndClear_C03054(gptr<void>(self));
                        const uint64_t base = CTaskBase_vfn_1(gptr<void>(self), 0u);
                        return release ? C00060(gptr<void>(self)) : base;
                    },
                    __LINE__);
        }

        void guideWin()
        {
            for (const uint32_t present : {0u, 5u, 7u})
                destroy<&AdvMode_CGuideWin_vfn_1>(
                    kAddr_AdvMode_CGuideWin_vfn_1,
                    [&](Env &env) {
                        const uint32_t self = task(env, 0x100u);
                        put32(self + 0x48u, kKid);
                        for (uint32_t i = 0; i < 3u; ++i)
                            put32(self + 0x4cu + 4u * i, (present >> i) & 1u ? t181test::cgNode(1u + i) : 0u);
                        fresh(env);
                        return self;
                    },
                    [&](uint32_t self, bool release) -> uint64_t {
                        vtables(self, kData_Vt_GuideA_t232, kData_Vt_GuideB_t232, kData_Vt_GuideC_t232);
                        for (uint32_t i = 0; i < 3u; ++i)
                        {
                            Common_ReleaseCgNode_C00549(gptr<void>(kKid), gptr<void>(get32(self + 0x4cu + 4u * i)));
                            put32(self + 0x4cu + 4u * i, 0u);
                        }
                        (void)CTaskBase_vfn_1(gptr<void>(self), 0u);
                        return release ? C00060(gptr<void>(self)) : 0u;
                    },
                    __LINE__);
        }

        void gameOver()
        {
            for (const bool manager : {false, true})
                destroy<&CScene_GameOver_vfn_7>(
                    kAddr_CScene_GameOver_vfn_7,
                    [&](Env &env) {
                        const uint32_t self = task(env, 0x100u);
                        uint32_t list = 0u;
                        if (manager)
                        {
                            list = t181test::heapTake(0x20u);
                            put32(list, list);
                            put32(list + 4u, list);
                        }
                        put32(self + 0xcu, list);
                        for (uint32_t i = 0; i < 4u; ++i)
                            put32(self + 0x10u + 4u * i, manager ? t181test::cgNode(1u + i) : 0u);
                        fresh(env);
                        return self;
                    },
                    [&](uint32_t self, bool release) -> uint64_t {
                        const uint32_t list = get32(self + 0xcu);
                        put32(self + 4u, kData_Vt_GameOver_t232);
                        if (manager)
                        {
                            for (uint32_t i = 0; i < 4u; ++i)
                                Common_ReleaseCgNode_C00549(gptr<void>(list), gptr<void>(get32(self + 0x10u + 4u * i)));
                            Common_DeleteCgNodeList_C00578(gptr<void>(list), 3u);
                            put32(self + 0xcu, 0u);
                        }
                        put32(self + 4u, kData_Vt_Scene_t232);
                        return release ? C00060(gptr<void>(self)) : wide(kData_Vt_Scene_t232);
                    },
                    __LINE__);
        }

#if !GA2_FAMILY_IS(A)
        void counterEffect()
        {
            constexpr uint32_t kOwnerList = kBase + 0x9000u, kList = kBase + 0x9100u, kEnd = kBase + 0x9200u,
                               kObject = kBase + 0x9300u, kTable = kBase + 0x9400u, kClump = kBase + 0x9500u,
                               kPool = kBase + 0xa000u, kPool2 = kBase + 0xb000u, kRecord = kBase + 0xc000u;
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kClumpsAt = 0x734u;
#else
            constexpr uint32_t kClumpsAt = 0x670u;
#endif
            for (const bool object : {false, true})
                for (const uint32_t word74 : {0u, 1u, 2u})
                    for (const uint32_t number : {0u, 1u, 15u, 16u})
                        for (const bool guest : {false, true})
                        {
                            Env env;
                            GA2T_CHECK(env.ok);
                            same(
                                env,
                                [&] {
                                    put32(kData_Ptr_Game_t232, kGame);
                                    put32(kData_Ptr_HandleOwner_t232, kOwnerList);
                                    put32(kOwnerList + 4u, kList);
                                    put32(kList + 0x28u + 4u, kEnd);
                                    put32(kEnd, kEnd);
                                    put32(kEnd + 4u, kEnd);
                                    put32(kSelf + 0x60u, object ? kObject : 0u);
                                    put32(kSelf + 0x64u, kClump);
                                    put32(kSelf + 0x68u, kRecord);
                                    put32(kSelf + 0x74u, word74);
                                    put32(kObject + 0x1cu, kTable);
                                    put16(kTable + 8u, 0xfff0u);
                                    put32(kTable + 0xcu, stubAddress(0));
                                    AxlFixedMemPool_Init(gptr<void>(kGame + kClumpsAt), kPool, 0x400, 0x100);
                                    AxlFixedMemPool_Init(gptr<void>(kGame + kClumpsAt + 0x18u), kPool2, 0x400, 0x100);
                                    put32(kRecord + 0x170u, number);
                                    put32(kGame + 0xb80u, 0xffffffffu);
                                },
                                [&] {
                                    (void)invoke<&Game_ReleaseCounterEffect_C03164>(
                                        env, guest, kAddr_Game_ReleaseCounterEffect_C03164, gptr<void>(kSelf));
                                    GA2T_CHECK(!guest || env.preserved());
                                    GA2T_CHECK(stubs().seen.size() == (object ? 1u : 0u));
                                    if (object && stubs().seen.size() == 1u)
                                        GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0) == kObject - 0x10u &&
                                                   stubs().seen[0].a1 == 3u && stubs().seen[0].a2 == wide(kObject));
                                },
                                [&] {
                                    Common_RemoveWordFromList28_C00429(gptr<void>(kList), object ? kObject : 0u);
                                    if (object)
                                        ::ga2::call<void(uint32_t, uint64_t, uint64_t)>(stubAddress(0), kObject - 0x10u, 3u,
                                                                                        uint64_t{kObject});
                                    if (word74 == 1u)
                                        Common_ReleaseClumpParts_C00646(gptr<void>(kGame + kClumpsAt), gptr<void>(kClump));
#if GA2_DISC_IS(EIGOU_1)
                                    if (number >= 1u && number <= 15u)
                                        put32(kGame + 0xb80u, 0xffffffffu & ~(1u << number));
#endif
                                },
                                __LINE__);
                        }
        }
#endif

        // ------------------------------------------------------------------------------------------ model task updates
        constexpr uint32_t kDt = 0x3e800000u; // 0.25

        // `state` is the first word of the clump animation (bit 0: still running); `source` the position/matrix object.
        void seedModel(uint32_t state)
        {
            std::memset(mem(kModel), 0, 0x200u);
            for (uint32_t i = 0x10u; i < 0x50u; i += 4u)
                put32(kModel + i, 0x51000000u + i);
            put32(kModel + 4u, kInfo);
            put32(kModel + 8u, kChunks + 0x800u);
            put32(kInfo, state);
            put32(kInfo + 4u, 0x3f000000u);
            put32(kInfo + 0x1cu, kChunks);
            put16(kChunks + 0x20u, 0x7fffu);
            put32(kData_Word_C00090_HandleTable_t131, 0u);
            put32(kSelf + 0x30u, 0u);
            put32(kSelf + 0x64u, kModel);
            put32(kSelf + 0x68u, kSource);
            put32(kSelf + 0x80u, 0x40400000u); // 3.0
            putF(kSelf + 0x70u, 2.0f);
            putF(kSelf + 0x74u, -3.5f);
            putF(kSelf + 0x78u, 10.25f);
            for (uint32_t i = 0; i < 0x200u; i += 4u)
                putF(kSource + i, 0.5f + static_cast<float>(i));
        }

        void identityModel()
        {
            for (uint32_t i = 0; i < 16u; ++i)
                put32(kModel + 0x10u + 4u * i, i % 5u == 0u ? 0x3f800000u : 0u);
        }
        void animate(float dt)
        {
            EffectModelAnimUpdate(gptr<void>(kModel), dt);
            Common_UpdateObjectFrames(gptr<void>(kModel));
        }

        template <auto Fn, class Model>
        void model(uint32_t entry, Model want, int line)
        {
            for (const uint32_t state : {0u, 1u, 2u, 3u})
                for (const bool guest : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    same(env, [&] { seedModel(state); },
                         [&] {
                             (void)invoke<Fn>(env, guest, entry, gptr<void>(kSelf), floatOf(kDt));
                             GA2T_CHECK(!guest || env.preserved());
                         },
                         [&] { want(state); }, line);
                }
        }

        void copied(uint32_t state, uint32_t timeBits, uint32_t word)
        {
            identityModel();
            std::memcpy(mem(kModel + 0x10u), mem(kSource), 0x40u);
            animate(floatOf(kDt));
            if ((state & 1u) == 0u)
            {
                put32(kInfo + 4u, timeBits);
                put32(kInfo, word);
            }
        }

        void placed(uint32_t state, uint32_t offset, bool scaled)
        {
            identityModel();
            if (scaled)
                for (const uint32_t at : {0x10u, 0x38u, 0x24u})
                    put32(kModel + at, 0x40400000u);
            const float base[]{2.0f, -3.5f, 10.25f};
            for (uint32_t i = 0; i < 3u; ++i)
                putF(kModel + 0x40u + 4u * i, base[i] + (0.5f + static_cast<float>(offset + 4u * i)));
            animate(floatOf(kDt));
            if ((state & 1u) == 0u)
                Common_QueueTreeOfWord30_C00090(gptr<void>(kSelf));
        }

        void models()
        {
            model<&Game_UpdateCopiedModel_C02505>(kAddr_Game_UpdateCopiedModel_C02505,
                                                  [](uint32_t s) { copied(s, 0u, 1u); }, __LINE__);
            model<&Game_UpdateCopiedModel_C02511>(kAddr_Game_UpdateCopiedModel_C02511,
                                                  [](uint32_t s) { copied(s, 0x3f800000u, 0u); }, __LINE__);
            model<&Game_UpdateCopiedModel_C02517>(kAddr_Game_UpdateCopiedModel_C02517,
                                                  [](uint32_t s) { copied(s, 0x3f000000u, 1u); }, __LINE__);
            model<&Game_UpdateModelTask_C02440>(
                kAddr_Game_UpdateModelTask_C02440,
                [](uint32_t state) {
                    identityModel();
                    const float base[]{2.0f, -3.5f, 10.25f};
                    for (uint32_t i = 0; i < 3u; ++i)
                        putF(kModel + 0x40u + 4u * i, base[i]);
#if GA2_FAMILY_IS(A)
                    animate(floatOf(kDt));
#else
                    animate(::ga2::fdivS(0.25f, 3.0f));
#endif
                    if ((state & 1u) == 0u)
                        Common_QueueTreeOfWord30_C00090(gptr<void>(kSelf));
                },
                __LINE__);
#if GA2_FAMILY_IS(A)
            model<&Game_UpdatePlacedModel_C07119>(kAddr_Game_UpdatePlacedModel_C07119,
                                                  [](uint32_t s) { placed(s, 0x180u, false); }, __LINE__);
            model<&Game_UpdatePlacedModel_C07125>(kAddr_Game_UpdatePlacedModel_C07125,
                                                  [](uint32_t s) { placed(s, 0x180u, false); }, __LINE__);
#else
            model<&Game_UpdateScaledPlacedModel_C03105>(kAddr_Game_UpdateScaledPlacedModel_C03105,
                                                        [](uint32_t s) { placed(s, 0x190u, true); }, __LINE__);
            model<&Game_UpdatePlacedModel_C03115>(kAddr_Game_UpdatePlacedModel_C03115,
                                                  [](uint32_t s) { placed(s, 0x190u, false); }, __LINE__);
#endif
        }
    }

    int runW232Destroy()
    {
        const int before = ::ga2test::counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        w232d::slgtBox();
        w232d::ocHappy();
        w232d::claw();
        w232d::guideWin();
        w232d::gameOver();
#if !GA2_FAMILY_IS(A)
        w232d::counterEffect();
#endif
        w232d::models();
        ::ga2::g_env = saved;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW232Destroy);
}
GA2_END_DISC_NS
