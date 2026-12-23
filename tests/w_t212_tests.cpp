// t212 tests: the sprite callbacks, the deleting destructors, the view reset and the static initialisers. Memory left by
// each native is compared with that of a model that calls the same callees with arguments written out from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t127.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t212.h"
#include "w_t181_support.h"
#include "w_t212_support.h"

#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t212test;

    namespace
    {
        // ------------------------------------------------------------------------------------------ sprite callbacks
        using Callback212 = void (*)(uint64_t, uint64_t, uint64_t, gptr<void>, gptr<void>);

        void seedCallback212(uint32_t flag)
        {
            seedTextures212();
            seedSprite212(kTexA);
            std::memset(mem(kObject), 0, 0x200u);
            put32(kObject + 0x18u, kTexB);
            put32(kObject + 0x1cu, kTexC);
            put32(kObject + 0x20u, kTexD);
            put32(kObject + 0x24u, flag);
        }

        template <auto Fn>
        void textureCase212(Env &env, uint32_t entry, uint32_t texture)
        {
            for (const bool guest : {false, true})
            {
                same(env, [] { seedCallback212(0u); },
                     [&] {
                         invoke<Fn>(env, guest, entry, uint64_t{1}, uint64_t{2}, uint64_t{3}, gptr<void>(kSprite),
                                    gptr<void>(kObject));
                     },
                     [&] {
                         put32(kSprite + 0xcu, texture);
                         Common_DrawSpriteObject_C00527(gptr<void>(kSprite));
                         put32(kSprite + 0xcu, kTexA);
                     },
                     __LINE__);
                GA2T_CHECK(get32(kSprite + 0xcu) == kTexA);
            }
        }

        template <auto Fn>
        void flagCase212(Env &env, uint32_t entry, bool drawsWhenSet)
        {
            for (const uint32_t flag : {0u, 1u, 0x80000000u, 0x100u})
                for (const bool guest : {false, true})
                    same(env, [&] { seedCallback212(flag); },
                         [&] {
                             invoke<Fn>(env, guest, entry, uint64_t{1}, uint64_t{2}, uint64_t{3}, gptr<void>(kSprite),
                                        gptr<void>(kObject));
                         },
                         [&] {
                             if ((flag != 0u) == drawsWhenSet)
                                 Common_DrawSpriteObject_C00527(gptr<void>(kSprite));
                         },
                         __LINE__);
        }

        void spriteCallbacks212(Env &env)
        {
            textureCase212<&Game_DrawSpriteWithObjectTexture1C_C01428>(
                env, kAddr_Game_DrawSpriteWithObjectTexture1C_C01428, kTexC);
            textureCase212<&Game_DrawSpriteWithObjectTexture18_C01429>(
                env, kAddr_Game_DrawSpriteWithObjectTexture18_C01429, kTexB);
            textureCase212<&Game_DrawSpriteWithObjectTexture20_C01430>(
                env, kAddr_Game_DrawSpriteWithObjectTexture20_C01430, kTexD);
            flagCase212<&Game_DrawSpriteIfFlag_C01426>(env, kAddr_Game_DrawSpriteIfFlag_C01426, true);
            flagCase212<&Game_DrawSpriteIfNoFlag_C01427>(env, kAddr_Game_DrawSpriteIfNoFlag_C01427, false);
            // the comparisons above are not between untouched packets
            clearState();
            fresh(env);
            seedCallback212(1u);
            Game_DrawSpriteIfFlag_C01426(0u, 0u, 0u, gptr<void>(kSprite), gptr<void>(kObject));
            GA2T_CHECK(packetUsed());
        }

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        // ------------------------------------------------------------------------------------------------ C02770
        void modeSprite212(Env &env)
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kMode = 0x4f0u, kOtherMode = 0x450u;
#else
            constexpr uint32_t kMode = 0x450u, kOtherMode = 0x4f0u;
#endif
            constexpr uint32_t kGame = 0x00610000u, kHolder = 0x00611000u, kEntries = 0x00611100u, kEntry = 0x00611200u;
            struct Case
            {
                uint32_t mode, word;
                bool drawn;
            };
            for (const Case c : {Case{3u, 1u, true}, Case{3u, 0x80000000u, true}, Case{3u, 0u, false}, Case{2u, 1u, false},
                                 Case{4u, 1u, false}, Case{0x103u, 1u, false}})
                for (const bool guest : {false, true})
                    same(env,
                         [&] {
                             seedCallback212(0u);
                             put32(kData_Ptr_Game_t212, kGame);
                             put32(kData_Ptr_ModelSet_t212, kHolder);
                             put32(kHolder + 0xcu, kEntries);
                             put32(kEntries + 0xcu, kEntry);
                             put32(kGame + kMode, c.mode);
                             put32(kGame + kOtherMode, 3u);
                             put32(kEntry + 0x184u, c.word);
                             put32(kEntry, 1u);
                         },
                         [&] {
                             invoke<&Game_DrawSpriteInMode3_C02770>(env, guest, kAddr_Game_DrawSpriteInMode3_C02770,
                                                                    uint64_t{1}, uint64_t{2}, uint64_t{3},
                                                                    gptr<void>(kSprite));
                         },
                         [&] {
                             if (c.drawn)
                                 Common_DrawSpriteObject_C00527(gptr<void>(kSprite));
                         },
                         __LINE__);
        }
#endif

        // ----------------------------------------------------------------------------------- deleting destructors
        constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u,
                           kAllocator = 0x00620000u, kClump = 0x00620100u;

        void seedHandles212()
        {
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
        }

        // A task base object from the default heap, the node pool and the CG pool.
        uint32_t seedTask212(uint32_t bytes)
        {
            seedHandles212();
            t181test::seedDefaultHeap();
            t181test::seedNodePool();
            t181test::seedCgPool();
            const uint32_t self = t181test::heapTake(bytes);
            std::memset(mem(self), 0, bytes);
            (void)Common_ConstructTaskBase_C00086(gptr<void>(self), 2u, 0u);
            return self;
        }

        template <auto Fn, class Seed, class Model>
        void destroy212(Env &env, uint32_t entry, Seed seed, Model model, bool returnsBase, int line)
        {
            for (const uint64_t flags : {0ull, 1ull, 2ull, 3ull, 0x100000000ull, 0x100000001ull})
                for (const bool guest : {false, true})
                {
                    uint32_t self = 0u;
                    uint64_t got = 0u, base = 0u;
                    same(env, [&] { self = seed(); },
                         [&] { got = invoke<Fn>(env, guest, entry, gptr<void>(self), flags); },
                         [&] { base = model(self, (flags & 1u) != 0u); }, line);
                    if ((flags & 1u) == 0u)
                        GA2T_CHECK(got == (returnsBase ? base : 0u));
                    else
                        GA2T_CHECK(got == base);
                }
        }

        void storeVtables212t(uint32_t self, uint32_t a, uint32_t b, uint32_t c)
        {
            put32(self + 8u, a);
            put32(self + 0x24u, b);
            put32(self + 0x2cu, c);
        }

        void axo212(Env &env)
        {
            for (const bool hasClump : {false, true})
                for (const bool hasBlock : {false, true})
                    destroy212<&CAxo_vfn_1>(
                        env, kAddr_CAxo_vfn_1,
                        [&] {
                            t181test::seedDefaultHeap();
                            const uint32_t self = t181test::heapTake(0x20u);
                            const uint32_t block = t181test::heapTake(0x20u);
                            std::memset(mem(kClump), 0, 0x40u);
                            put32(kClump + 0x24u, kAllocator);
                            put32(kAllocator, 0x1234u);
                            put32(kAllocator + 8u, stubAddress(0));
                            put32(self, hasBlock ? block : 0u);
                            put32(self + 4u, hasClump ? kClump : 0u);
                            put32(self + 8u, 0x55555555u);
                            return self;
                        },
                        [&](uint32_t self, bool release) -> uint64_t {
                            put32(self + 8u, kData_Vtbl_Axo_t212);
                            if (hasClump)
                                (void)AxlClumpDestroy(gptr<void>(kClump));
                            if (hasBlock)
                                (void)C00060(gptr<void>(get32(self)));
                            return release ? C00060(gptr<void>(self)) : 0u;
                        },
                        false, __LINE__);
            // the clump goes to its allocator's release function
            clearState();
            stubs().reset();
            fresh(env);
            std::memset(mem(kClump), 0, 0x40u);
            put32(kClump + 0x24u, kAllocator);
            put32(kAllocator, 0x1234u);
            put32(kAllocator + 8u, stubAddress(0));
            put32(kObject, 0u);
            put32(kObject + 4u, kClump);
            GA2T_CHECK(CAxo_vfn_1(gptr<void>(kObject), 0u) == 0u);
            GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a0 == 0x1234u && stubs().seen[0].a1 == kClump);
            GA2T_CHECK(get32(kObject + 8u) == kData_Vtbl_Axo_t212);
        }

        void slgObj212(Env &env)
        {
            for (const uint32_t count : {0u, 1u, 7u})
                destroy212<&CSlgObj_vfn_1>(
                    env, kAddr_CSlgObj_vfn_1,
                    [&] {
                        const uint32_t self = seedTask212(0x160u);
                        put32(kData_Word_ObjectCount_t212, count);
                        return self;
                    },
                    [&](uint32_t self, bool release) -> uint64_t {
                        storeVtables212t(self, kData_Vtbl_SlgObjA_t212, kData_Vtbl_SlgObjB_t212, kData_Vtbl_SlgObjC_t212);
                        put32(kData_Word_ObjectCount_t212, count - 1u);
                        (void)CObjBase_vfn_1(gptr<void>(self), 0u);
                        return release ? C00060(gptr<void>(self)) : 0u;
                    },
                    false, __LINE__);
        }

        template <auto Fn>
        void delegate212(Env &env, uint32_t entry, int line)
        {
            destroy212<Fn>(
                env, entry, [] { return seedTask212(0x60u); },
                [](uint32_t self, bool release) -> uint64_t {
                    const uint64_t base = CTaskBase_vfn_1(gptr<void>(self), 0u);
                    return release ? C00060(gptr<void>(self)) : base;
                },
                true, line);
        }

        void ending212(Env &env)
        {
            for (const bool hasNode : {false, true})
                for (const bool hasBlock : {false, true})
                    for (const bool hasVector : {false, true})
                    {
                        const auto seed = [&] {
                            const uint32_t self = seedTask212(0x100u);
                            const uint32_t block = t181test::heapTake(0x20u);
                            const uint32_t vector = t181test::heapTake(0x20u);
                            std::memset(mem(vector), 0, 0x20u);
                            put32(self + 0x4cu, 0x1234u);
                            put32(self + 0x50u, hasNode ? t181test::cgNode(0u) : 0u);
                            put32(self + 0x54u, hasVector ? vector : 0u);
                            put32(self + 0x58u, hasBlock ? block : 0u);
                            return self;
                        };
                        destroy212<&AdvMode_CEndingMgr_vfn_1>(
                            env, kAddr_AdvMode_CEndingMgr_vfn_1, seed,
                            [&](uint32_t self, bool release) -> uint64_t {
                                storeVtables212t(self, kData_Vtbl_EndingA_t212, kData_Vtbl_EndingB_t212,
                                                 kData_Vtbl_EndingC_t212);
                                Game_DestroyMembers_C04214(gptr<void>(self));
                                Common_ReleaseCgNode_C00549(gptr<void>(0x1234u), gptr<void>(get32(self + 0x50u)));
                                if (hasBlock)
                                {
                                    (void)C00062(gptr<void>(get32(self + 0x58u)));
                                    put32(self + 0x58u, 0u);
                                }
                                (void)CTaskBase_vfn_1(gptr<void>(self), 0u);
                                return release ? C00060(gptr<void>(self)) : 0u;
                            },
                            false, __LINE__);
                    }
        }

        void textDisp212(Env &env)
        {
            for (const uint32_t mask : {0u, 1u, 8u, 5u, 15u})
            {
                const auto seed = [&] {
                    const uint32_t self = seedTask212(0x300u);
                    put32(self + 0x48u, 0x1234u);
                    put32(self + 0x4cu, t181test::cgNode(0u));
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        const uint32_t entry = t181test::heapTake(0x20u);
                        put32(self + 0x50u + 0xa0u * i, (mask >> i) & 1u ? entry : 0u);
                    }
                    return self;
                };
                destroy212<&AdvMode_CAdvTextDispMgr_vfn_1>(
                    env, kAddr_AdvMode_CAdvTextDispMgr_vfn_1, seed,
                    [&](uint32_t self, bool release) -> uint64_t {
                        storeVtables212t(self, kData_Vtbl_TextDispA_t212, kData_Vtbl_TextDispB_t212,
                                         kData_Vtbl_TextDispC_t212);
                        Common_ReleaseCgNode_C00549(gptr<void>(0x1234u), gptr<void>(get32(self + 0x4cu)));
                        for (uint32_t i = 0; i < 4u; ++i)
                            if ((mask >> i) & 1u)
                                (void)C00060(gptr<void>(get32(self + 0x50u + 0xa0u * i))); // what C03269(entry, 3) does
                        (void)CTaskBase_vfn_1(gptr<void>(self), 0u);
                        return release ? C00060(gptr<void>(self)) : 0u;
                    },
                    false, __LINE__);
            }
        }

        void thumbnail212(Env &env)
        {
            for (const bool hasBlock : {false, true})
            {
                const auto seed = [&] {
                    const uint32_t self = seedTask212(0x60u);
                    if (kData_Heap_Thumbnail_t212 != kData_Heap_t181)
                        seedHeap(kData_Heap_Thumbnail_t212, 0x00c80000u, 0x1000u);
                    put32(0x00930300u, 0u);
                    const uint32_t block = C00022(gptr<void>(kData_Heap_Thumbnail_t212), 0x20u, 0x10u,
                                                  gptr<const char>(0x00930300u), gptr<const char>(0x00930300u), 1u)
                                               .addr;
                    put32(self + 0x4cu, 0x1234u);
                    put32(self + 0x50u, t181test::cgNode(0u));
                    put32(self + 0x54u, hasBlock ? block : 0u);
                    return self;
                };
                destroy212<&AdvMode_CThumbnailMaker_vfn_1>(
                    env, kAddr_AdvMode_CThumbnailMaker_vfn_1, seed,
                    [](uint32_t self, bool release) -> uint64_t {
                        storeVtables212t(self, kData_Vtbl_ThumbnailA_t212, kData_Vtbl_ThumbnailB_t212,
                                         kData_Vtbl_ThumbnailC_t212);
                        Common_ReleaseCgNode_C00549(gptr<void>(0x1234u), gptr<void>(get32(self + 0x50u)));
                        (void)C00024(gptr<void>(kData_Heap_Thumbnail_t212), gptr<void>(get32(self + 0x54u)),
                                     wide(kData_Str_ThumbnailFile_t212), 0xb2u);
                        const uint64_t base = CTaskBase_vfn_1(gptr<void>(self), 0u);
                        return release ? C00060(gptr<void>(self)) : base;
                    },
                    true, __LINE__);
            }
        }

        void advCtrl212(Env &env)
        {
            for (const bool queued : {false, true})
            {
                const auto seed = [&] {
                    const uint32_t self = seedTask212(0x100u);
                    put32(kData_Word_2b64c0_t127, kPool);
                    put32(kData_Word_C04067_Handle_t127, queued ? 5u : 0u);
                    put32(kData_Word_AdvCtrl_t212, 0x77u);
                    put32(self + 0x9cu, queued ? 6u : 0u);
                    return self;
                };
                destroy212<&AdvMode_CAdvCtrl_vfn_1>(
                    env, kAddr_AdvMode_CAdvCtrl_vfn_1, seed,
                    [](uint32_t self, bool release) -> uint64_t {
                        storeVtables212t(self, kData_Vtbl_AdvCtrlA_t212, kData_Vtbl_AdvCtrlB_t212,
                                         kData_Vtbl_AdvCtrlC_t212);
                        (void)AdvMode_CAdvCtrl_vfn_3(gptr<void>(self));
                        put32(kData_Word_AdvCtrl_t212, 0u);
                        const uint64_t base = CTaskBase_vfn_1(gptr<void>(self), 0u);
                        return release ? C00060(gptr<void>(self)) : base;
                    },
                    true, __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------------ C02558
        void view212(Env &env)
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kCamera = 0x5e0u, kMode = 0x4f8u, kFade = 0x3cu, kFlags = 0x198u;
#elif GA2_FAMILY_IS(A)
            constexpr uint32_t kCamera = 0x530u, kMode = 0x450u, kFade = 0x38u, kFlags = 0xa8u;
#else
            constexpr uint32_t kCamera = 0x540u, kMode = 0x458u, kFade = 0x3cu, kFlags = 0x198u;
#endif
            constexpr uint32_t kSelf = 0x00600000u, kGame = 0x00610000u, kCameraObject = 0x00612000u,
                               kHolder = 0x00613000u, kList = 0x00613100u, kFirst = 0x00614000u, kBank = 0x00620000u,
                               kScene = 0x00630000u, kSceneInner = 0x00631000u;
            struct Case
            {
                uint32_t mode, state;
                float fade;
            };
            const Case cases[] = {{0u, 0u, 1.0f}, {1u, 7u, 0.0f}, {2u, 9u, 0.0f},          {3u, 5u, 0.0f},
                                  {4u, 0u, 1.0f}, {0xffffffffu, 0u, 1.0f}, {0x101u, 0u, 1.0f}};
            for (const Case &c : cases)
                for (const uint32_t on : {0u, 1u, 0x80000000u})
                    for (const bool guest : {false, true})
                    {
                        clearState();
                        fresh(env);
                        std::memset(mem(kSelf), 0x5a, 0x100u);
                        put32(kSelf + 0x10u, kScene);
                        put32(kSelf + 0x30u, on);
                        put32(kScene + 0x60u, kSceneInner);
                        put32(kSceneInner + 0xd4u, 0x12345678u);
                        put32(kData_Ptr_Game_t212, kGame);
                        put32(kData_Ptr_ModelSet_t212, kHolder);
                        put32(kHolder + 0xcu, kList);
                        put32(kList, kFirst);
                        put32(kFirst + 0x150u, 0x99u);
                        put32(kGame + kCamera, kCameraObject);
                        put32(kGame + kMode, c.mode);
                        put32(kCameraObject + kFlags, 0xf0u | 2u);
                        put32(kData_Ptr_2badf0_t119, kBank);
                        put32(kBank + 0x20u, kBank + 0x20u);
                        put32(kBank + 0x24u, kBank + 0x20u);
                        invoke<&CSLGMapViewManager_vfn_3>(env, guest, kAddr_CSLGMapViewManager_vfn_3, gptr<void>(kSelf));
                        GA2T_CHECK(get32(kSelf + 0x20u) == 0u && get32(kSelf + 0x24u) == 0u && get32(kSelf + 0x2cu) == 0u);
                        GA2T_CHECK(get32(kCameraObject + kFlags) == (on != 0u ? 0xf2u : 0xf0u));
                        GA2T_CHECK(get32(kFirst + 0x150u) == 0u);
                        GA2T_CHECK(get32(kSceneInner + 0xd4u) == floatBitsOf(c.fade));
                        GA2T_CHECK(get32(kSelf + kFade) == floatBitsOf(c.fade));
                        GA2T_CHECK(get32(kSelf + (kFade == 0x38u ? 0x3cu : 0x38u)) == 0x5a5a5a5au);
                        GA2T_CHECK(get32(kSelf + 8u) == c.state && get32(kSelf + 0xcu) == c.state);
                    }
        }

        // ------------------------------------------------------------------------------------- static initialisers
        template <auto Fn>
        void ctor212(Env &env, uint32_t entry, uint32_t target, int line)
        {
            for (const bool guest : {false, true})
            {
                clearState();
                fresh(env);
                put32(target - 4u, 0x5a5a5a5au);
                put32(target, 0x5a5a5a5au);
                put32(target + 4u, 0x5a5a5a5au);
                invoke<Fn>(env, guest, entry);
                ::ga2test::check(get32(target) == 0u && get32(target - 4u) == 0x5a5a5a5au &&
                                     get32(target + 4u) == 0x5a5a5a5au,
                                 "static initialiser clears its word", GA2_DISC_NAME, line);
            }
        }
    }

    int runW212()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        spriteCallbacks212(env);
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        modeSprite212(env);
#endif
        axo212(env);
        slgObj212(env);
        delegate212<&Game_DeleteSceneAdvTask_C06280>(env, kAddr_Game_DeleteSceneAdvTask_C06280, __LINE__);
        delegate212<&Game_DeleteRamblingModeTask_C06610>(env, kAddr_Game_DeleteRamblingModeTask_C06610, __LINE__);
        ending212(env);
        textDisp212(env);
        thumbnail212(env);
        advCtrl212(env);
        view212(env);
#if GA2_DISC_IS(ZETTAI)
        ctor212<&Game_GlobalCtor_C02325>(env, kAddr_Game_GlobalCtor_C02325, 0x007eb5d8u, __LINE__);
#elif GA2_DISC_IS(MUGEN_2)
        ctor212<&Game_GlobalCtor_C02325>(env, kAddr_Game_GlobalCtor_C02325, 0x007ed268u, __LINE__);
#else
        ctor212<&Game_GlobalCtor_C02325>(env, kAddr_Game_GlobalCtor_C02325, kData_Word_StaticInit_t195, __LINE__);
#endif
        ctor212<&Game_GlobalCtor_C02655>(env, kAddr_Game_GlobalCtor_C02655, kData_Word_DebugDrawA_t197, __LINE__);
        ctor212<&Game_GlobalCtor_C02695>(env, kAddr_Game_GlobalCtor_C02695, kData_Word_DebugDrawB_t197, __LINE__);
        ctor212<&Game_GlobalCtor_C02772>(env, kAddr_Game_GlobalCtor_C02772, kData_Word_DebugDrawC_t197, __LINE__);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW212);
}
GA2_END_DISC_NS
