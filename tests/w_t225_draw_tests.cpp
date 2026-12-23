// t225 tests of the draws and of the model object's creation: each native and the callee sequence of its listing are run
// from the same state and all memory below the stack is compared (w_t197_support.h).
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t225.h"
#include "ga2/types/CIdxRead.h"
#include "w_t197_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t197test;

    namespace
    {
        constexpr uint32_t kTex = 0x00600000u, kEntry = 0x00601000u, kSelf = 0x00602000u, kPoints = 0x00603000u,
                           kSystem = 0x00610000u, kList = 0x00611000u, kSentinel = 0x00611100u, kOwner = 0x00620000u,
                           kTable = 0x00630000u, kRoot = 0x00631000u, kModel = 0x00640000u, kClump = 0x00641000u,
                           kFrameNode = 0x00642000u, kNode = 0x00643000u, kAtomic = 0x00644000u, kObject = 0x00645000u,
                           kBox = 0x00646000u, kInfo = 0x00647000u, kArray = 0x00648000u, kText = 0x00649000u,
                           kIdx = 0x0064a000u, kIdxData = 0x0064a100u, kSection = 0x0064a200u, kKey = 0x0064a300u,
                           kDesc = 0x00800000u, kClumpDesc = 0x00801000u, kFrames = 0x00802000u,
                           kMaterials = 0x00803000u, kElements = 0x00804000u, kAtomics = 0x00805000u,
                           kKeys = 0x00806000u, kMotion = 0x00808000u, kState = 0x00807000u, kObjects = 0x00810000u,
                           kAtoms = 0x00820000u, kHeap = 0x00900000u;

        void seedDraw()
        {
            openPacket();
            seedTexture(kTex, 64u, 32u);
        }

        // ------------------------------------------------------------------------------------------ C01189, C01197
        void textureCases225(Env &env)
        {
            struct Case
            {
                float alpha;
                uint32_t level;
            };
            // the low 8 bits of the unsigned conversion of alpha * 128; the last two are above 2^31, and in the last one
            // cvt.w.s saturates (the rest above 2^31 is itself 2^31 or more)
            const Case cases[] = {{1.0f, 0x80u}, {0.5f, 0x40u}, {2.0f, 0u}, {1.9921875f, 0xffu}, {20000000.0f, 0u},
                                  {16777218.0f * 2.0f, 0xffu}};
            for (const Case &c : cases)
                for (const bool second : {false, true})
                    for (const bool guest : {false, true})
                    {
                        uint32_t got = 1u, want = 2u;
                        same(
                            env, seedDraw,
                            [&] {
                                env.ctx.f[12] = 0.0f;
                                got = static_cast<uint32_t>(
                                    second ? invoke<&Game_DrawTextureAlpha_C01197>(
                                                 env, guest, kAddr_Game_DrawTextureAlpha_C01197, gptr<void>(kTex), 11.0f,
                                                 22.0f, c.alpha)
                                           : invoke<&Game_DrawTextureAlpha_C01189>(
                                                 env, guest, kAddr_Game_DrawTextureAlpha_C01189, gptr<void>(kTex), 11.0f,
                                                 22.0f, c.alpha));
                            },
                            [&] {
                                (void)Gs_SetAlphaPreset(0u, 0u);
                                (void)Axl_SetRasterTextureState_C04711(wide(kTex), 0);
                                Axl_SetRectF(0.0f, 0.0f, 64.0f, 32.0f);
                                Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, c.level);
                                Axl_SetRecordCorners4_2cf4a0(0u, 11.0f, 22.0f, 75.0f, 54.0f);
                                want = Axl_CopyRecordTail_C04798().addr;
                            },
                            __LINE__);
                        GA2T_CHECK(got == want);
                        GA2T_CHECK(packetUsed());
                    }
        }

        // ------------------------------------------------------------------------------------------------ C01622
        void spriteCases225(Env &env)
        {
            const float points[] = {1.0f, 2.0f, 10.0f, 20.0f, -3.0f, 4.5f};
            const auto seed = [&] {
                seedDraw();
                std::memcpy(mem(kPoints), points, sizeof points);
            };
            struct Case
            {
                int64_t count;
                uint64_t u, v;
                float u1, v1;
            };
            // u and v: unsigned conversions; the halving arm follows the sign of the whole register
            const Case cases[] = {{3, 64u, 32u, 64.5f, 32.5f},
                                  {1, 0x80000000u, 7u, -2147483648.0f + 0.5f, 7.5f},
                                  {2, ~uint64_t{0}, 0x100000005ull, 4294967296.0f, 5.5f},
                                  {0, 1u, 1u, 1.5f, 1.5f},
                                  {-1, 1u, 1u, 1.5f, 1.5f}};
            for (const Case &c : cases)
                for (const bool guest : {false, true})
                {
                    clearState();
                    stubs().reset();
                    fresh(env);
                    seed();
                    (void)invoke<&Game_DrawSpriteList_C01622>(env, guest, kAddr_Game_DrawSpriteList_C01622,
                                                              gptr<const float>(kPoints), c.count, c.u, c.v, 2.0f, 0.75f,
                                                              100.0f, 200.0f, 16.0f, 8.0f);
                    const std::vector<uint8_t> got(mem(0), mem(0) + kSnap);
                    clearState();
                    fresh(env);
                    seed();
                    for (int64_t i = 0; i < c.count; ++i)
                    {
                        const float x = points[2 * i] * 2.0f + 100.0f, y = points[2 * i + 1] * 2.0f + 200.0f;
                        Common_DrawSprite(1, x, y, x + 16.0f, y + 8.0f, 0.5f, 0.5f, c.u1, c.v1, 0.75f);
                    }
                    GA2T_CHECK(std::memcmp(got.data(), mem(0), kSnap) == 0);
                    GA2T_CHECK(packetUsed() == (c.count > 0));
                }
        }

        // ------------------------------------------------------------------------------------------------ C03312
        void entryCases225(Env &env)
        {
            const auto seed = [] {
                seedDraw();
                put32(kEntry, kTex);
                put32(kEntry + 4u, static_cast<uint32_t>(-7));
                put32(kEntry + 8u, 5u);
            };
            for (const uint64_t mirrored : {uint64_t{0}, uint64_t{1}, uint64_t{0x100000000ull}})
                for (const bool guest : {false, true})
                {
                    uint32_t got = 1u, want = 2u;
                    same(
                        env, seed,
                        [&] {
                            got = static_cast<uint32_t>(invoke<&Game_DrawTextureEntry_C03312>(
                                env, guest, kAddr_Game_DrawTextureEntry_C03312, gptr<void>(kEntry), 3u, mirrored, 100.0f,
                                50.0f));
                        },
                        [&] {
                            const float x = mirrored != 0u ? 107.0f : 93.0f;
#if GA2_FAMILY_IS(A)
                            (void)Axl_SetRasterTextureState_C04711(wide(kTex), 0);
#else
                            (void)Axl_SetRasterTextureStateModified_C04712(wide(kTex), 0, 1u, 0u, 0u, 0u, 0u);
#endif
                            Axl_SetRect(0, 0, 64, 32);
                            Axl_SetRecordCorners4_2cf4a0(3u, x, 55.0f, mirrored != 0u ? x - 64.0f : x + 64.0f, 87.0f);
                            want = Axl_CopyRecordTail_C04798().addr;
                        },
                        __LINE__);
                    GA2T_CHECK(got == want);
                    GA2T_CHECK(packetUsed());
                }
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // ------------------------------------------------------------------------------------------------ C07056
        void effectCases225(Env &env)
        {
            struct Case
            {
                uint32_t systemWord, hidden;
            };
            for (const Case &c : {Case{1u, 0u}, Case{0u, 0u}, Case{1u, 1u}})
                for (const bool guest : {false, true})
                {
                const auto seed = [&] {
                    openPacket();
                    put32(kData_Ptr_GameSystem_t225, kSystem);
                    put32(kSystem + 0x448u, c.systemWord);
                    put32(kSelf + 0x64u, kModel);
                    put32(kSelf + 0x100u, c.hidden);
                    put32(kData_Word_RenderParam_t225, kEntry);
                    put32(kModel, kClump);
                    put32(kModel + 8u, kNode);
                    put32(kClump + 0xcu, kFrameNode);
                    put32(kClump + 0x1cu, 2u);
                    for (uint32_t i = 0; i < 2u; ++i)
                    {
                        put32(kNode + 0x100u * i, kAtomic + 0x100u * i);
                        put32(kNode + 0x100u * i + 0x18u, kNode + 0x100u * (i + 1u));
                        put32(kAtomic + 0x100u * i, 1u);
                        put32(kAtomic + 0x100u * i + 0xcu, kObject);
                    }
                    put32(kObject + 0x70u, stubAddress(0));
                    // the first atomic finds the current object forced out, so the object's +0x18 callback runs once
                    put32(kData_Obj_C04725 + 0x4cu, 1u);
                    put32(kObject + 0x18u, stubAddress(1));
                };
                int32_t got = 99;
                std::vector<uint64_t> calls;
                clearState();
                stubs().reset();
                fresh(env);
                seed();
                got = static_cast<int32_t>(invoke<&Game_DrawModelEffect_C07056>(
                    env, guest, kAddr_Game_DrawModelEffect_C07056, gptr<void>(kSelf)));
                GA2T_CHECK(got == 1);
                for (const Seen &s : stubs().seen)
                    calls.push_back(s.a0);
                const std::vector<uint8_t> image(mem(0), mem(0) + kSnap);
                const bool draws = c.systemWord != 0u && c.hidden == 0u;
                GA2T_CHECK(calls.size() == (draws ? 3u : 0u));
                if (draws && calls.size() == 3u)
                {
                    GA2T_CHECK(stubs().seen[0].stub == 1u && static_cast<uint32_t>(calls[0]) == kObject);
                    GA2T_CHECK(static_cast<uint32_t>(calls[1]) == kAtomic && static_cast<uint32_t>(calls[2]) == kAtomic + 0x100u);
                }
                clearState();
                stubs().reset();
                fresh(env);
                seed();
                if (draws)
                {
                    (void)Gs_SetAlphaPreset(0u, 1u);
                    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
                    AxlPlgSetPlugInID(1u);
                    (void)Gs_SetZState(6u, 0u);
                    (void)Gs_SetZState(5u, 0u);
                    (void)Gs_SetZState(4u, 1u);
                    for (uint32_t i = 0; i < 16u; ++i)
                        putF(kScratch + 4u * i, i % 5u == 0u ? 1.0f : 0.0f);
                    AxlAddMatrix(1u, gptr<float>(kScratch));
                    (void)Axl_SetRenderParam7_C04746(wide(kEntry));
                    Axl_SetFlag(1);
                    for (const int32_t flag : {3, 5, 6, 7, 8})
                        Axl_ClearFlag(flag);
                    Axl_SetFlag(2);
                    Axl_SetFlag(4);
                    (void)EffectModelClumpUpdateFrame(wide(kClump), gptr<float>(kModel + 0x10u));
                    (void)AxlAtomicRender(wide(kAtomic));
                    (void)AxlAtomicRender(wide(kAtomic + 0x100u));
                    (void)Gs_SetAlphaPreset(0u, 0u);
                    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                }
                size_t i = 0;
                while (i < kSnap && image[i] == mem(0)[i])
                    ++i;
                GA2T_CHECK(i == kSnap);
                if (i != kSnap)
                    std::fprintf(stderr, "t225 effect: first difference at %zx\n", i);
            }
        }
#else
        // ------------------------------------------------------------------------------------------------ C02773
        void labelCases225(Env &env)
        {
            struct Case
            {
                uint32_t flags;
                bool object;
                const char *name; // of the box's object; null: no object
                uint32_t size;    // 0: nothing is drawn
            };
            const Case cases[] = {{1u, true, nullptr, 0u},    {2u, true, nullptr, 0u},  {4u, true, nullptr, 0x10u},
                                  {0u, false, nullptr, 0x10u}, {0u, true, "other", 0x10u}, {0u, true, "special", 0x12u}};
            for (const Case &c : cases)
                for (const bool guest : {false, true})
                {
                    const auto seed = [&] {
                        openPacket();
                        for (const uint32_t code : {0x41u, 0x42u})
                        {
                            const uint32_t slot = kData_Tab_GlyphAscii_t196 + (code - 0x20u) * 12u;
                            put32(slot, code - 0x30u);
                            put32(slot + 4u, code);
                            put32(slot + 8u, code - 0x39u);
                        }
                        put32(kData_Word_GlyphUploadDbp_t196, 0x1234u);
                        put32(kData_Word_GlyphTexture_t196, kTex);
                        put32(kData_Word_AsciiTexture_t196, kTex);
                        seedTexture(kTex, 64u, 32u);
                        std::memcpy(mem(kText), "AB", 3u);
                        std::memcpy(mem(kData_Str_LabelSpecial_t225), "special", 8u);
                        put32(kInfo + 0x64u, kArray);
                        put32(kInfo + 0x70u, 2u);
                        put32(kArray + 8u, c.object ? kObject : 0u);
                        put32(kObject + 0x10u, c.flags);
                        put32(kBox + 0xcu, c.name != nullptr ? kModel : 0u);
                        if (c.name != nullptr)
                            std::memcpy(mem(kModel + 0x34u), c.name, std::strlen(c.name) + 1u);
                        putF(kBox + 0x14u, 100.7f);
                        putF(kBox + 0x18u, 50.2f);
                        putF(kBox + 0x24u, 20.3f);
                        putF(kBox + 0x28u, 10.6f);
                        putF(kBox + 0x38u, 2.0f);
                        putF(kBox + 0x3cu, 3.0f);
                        put32(kData_Ptr_LabelIdx_t225, kIdx);
                        put32(kIdx + 4u, 2u);
                        put32(kIdx + 0xcu, kIdxData);
                        put32(kIdxData + 8u, kSection);
                        put32(kIdxData + 0xcu, kKey);
                        put32(kIdxData + 0x10u, 1u);
                        put32(kIdxData + 0x14u, 1u);
                        put32(kKey + 4u, 8u); // the id looked up is index + 1
                        put32(kKey + 0xcu, kText);
                    };
                    same(
                        env, seed,
                        [&] {
                            (void)invoke<&Game_DrawEntryLabel_C02773>(env, guest, kAddr_Game_DrawEntryLabel_C02773,
                                                                      gptr<void>(kSelf), 0u, 7, gptr<void>(kBox),
                                                                      gptr<void>(kInfo));
                        },
                        [&] {
                            // right 121 - width 40, bottom 60 - height 31
                            if (c.size != 0u)
                                (void)Common_DrawSjisTextNoOutline_C00288(0u, static_cast<int32_t>(c.size), 0xffffffffu,
                                                                          gptr<const uint8_t>(kText), 81.0f, 29.0f);
                        },
                        __LINE__);
                    GA2T_CHECK(packetUsed() == (c.size != 0u));
                }
        }

        // ------------------------------------------------------------------------------------------------ C03205
#if GA2_FAMILY_IS(B)
        constexpr uint32_t kDescSlot = 0x664u, kPools = 0x670u;
#else
        constexpr uint32_t kDescSlot = 0x728u, kPools = 0x734u;
#endif
        void seedObjects225()
        {
            ::t36test::seedHeap(kData_Heap_Default, kHeap, 0x10000u);
            constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u;
            const uint32_t words[][2] = {{kPool + 4u, kSlots},      {kPool + 8u, kSlots + 0x10u}, {kPool + 0x14u, kTags},
                                         {kPool + 0x18u, kTags + 0x10u}, {kPool + 0x20u, kFree},  {kPool + 0x24u, kFree},
                                         {kPool + 0x28u, kFree + 0x10u}, {kPool + 0x2cu, kFree + 0x20u}};
            for (const auto &w : words)
                put32(w[0], w[1]);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            put32(kData_Ptr_DrawRoot_t225, kRoot);
            put32(kRoot + 4u, kList);
            put32(kList + 0x2cu, kSentinel);
            put32(kSentinel, kSentinel);
            put32(kSentinel + 4u, kSentinel);
            put32(kData_Word_ModelObjCount_t225, 41u);
            put32(kData_Ptr_GameSystem_t225, kOwner);
            put32(kOwner + kDescSlot, kTable);
            put32(kTable + 0x108u, kDesc);
            put32(kData_Word_2cf7a4, 0x21u);
            put32(kData_Word_2cf78c, 0x31u);
            AxlFixedMemPool_Init(gptr<void>(kOwner + kPools), kObjects, 0x800u, 0x400u);
            AxlFixedMemPool_Init(gptr<void>(kOwner + kPools + 0x18u), kAtoms, 0x2000u, 0x800u);
            put32(kDesc + 0xcu, kClumpDesc);
            put32(kDesc + 0x1cu, kMotion);
            put32(kMotion + 0x10u, 0x5f544d41u);
            put32(kMotion + 0x14u, 1u);
            put32(kClumpDesc + 4u, kFrames);
            put32(kClumpDesc + 8u, 2u);
            put32(kClumpDesc + 0x10u, kMaterials);
            put32(kClumpDesc + 0x14u, 2u);
            put32(kClumpDesc + 0x18u, kAtomics);
            put32(kClumpDesc + 0x1cu, 2u);
            put32(kClumpDesc + 0x20u, kState);
            for (uint32_t i = 0; i < 2u; ++i)
            {
                const uint32_t frame = kFrames + 0xc0u * i, material = kMaterials + 0x80u * i,
                               element = kElements + 0x100u * i;
                put32(frame, i + 1u);
                put32(frame + 0xcu, i == 0u ? 0u : 1u);
                put32(frame + 0x1cu, i == 0u ? 2u : 0u);
                put32(material, 0xaa01u + i);
                put32(material + 0x50u, element + 0x10u);
                put32(material + 0x54u, element + 0x10u);
                put32(material + 0x58u, 1u);
                put32(element + 0x10u, material + 0x50u);
                put32(kAtomics + 0x40u * i + 0x10u, kKeys);
                put32(kAtomics + 0x40u * i + 0x14u, kKeys + 4u);
            }
            put32(kKeys, 1u);
            put32(kKeys + 4u, 0xaa01u);
        }

        void createCases225(Env &env)
        {
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kHandler = 0x1e2210u, kUpdate = 0x1e2010u, kCallback = 0x1e1ed8u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kHandler = 0x1ec150u, kUpdate = 0x1ebf50u, kCallback = 0x1ebe18u;
#else
            constexpr uint32_t kHandler = 0x1e2df0u, kUpdate = 0x1e2bf0u, kCallback = 0x1e2ab8u;
#endif
            for (const uint32_t owner : {0u, 0x89abcdefu})
                for (const bool guest : {false, true})
                {
                    uint32_t got = 0u, want = 1u;
                    same(
                        env, seedObjects225,
                        [&] {
                            got = static_cast<uint32_t>(invoke<&Game_CreateModelObject_C03205>(
                                env, guest, kAddr_Game_CreateModelObject_C03205, owner));
                        },
                        [&] {
                            const uint32_t object = C00059(0x160u).addr;
                            (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x82u, kHandler, 0u);
                            put32(object + 8u, kData_Vtbl_ModelObjA_t225);
                            put32(object + 0x2cu, kData_Vtbl_ModelObjB_t225);
                            put32(object + 0x24u, kData_Vtbl_ModelObjC_t225);
                            put32(kData_Word_ModelObjCount_t225, 42u);
                            put32(object + 0x50u, kUpdate);
                            const uint32_t record = C00059(0x28u).addr;
                            const uint32_t words[10] = {3u, 0u, 0u, 0u, 0u, 0u, 0u, kData_Vtbl_ModelBlock_t225, 0u, 0u};
                            for (uint32_t i = 0; i < 10u; ++i)
                                put32(record + 4u * i, words[i]);
                            put32(object + 0x60u, record);
                            C00422(gptr<void>(kList), record);
                            put32(record + 0x24u, object);
                            put32(record + 0x20u, kCallback);
                            put32(record + 0x18u, 1u);
                            put32(record + 0x10u, 1u);
                            put32(record + 0x14u, 0u);
                            put32(object + 0x68u, owner);
                            const uint32_t clone =
                                Common_CloneModel_C00641(gptr<void>(kOwner + kPools), gptr<void>(kDesc)).addr;
                            put32(object + 0x64u, clone);
                            Axl_SetFloat_4(gptr<void>(get32(clone + 4u)), 0.0f);
                            Axl_SetWord_0(gptr<void>(get32(get32(object + 0x64u) + 4u)), 1u);
                            want = object;
                        },
                        __LINE__);
                    GA2T_CHECK(got == want && want >= kHeap && want < kHeap + 0x10000u);
                }
        }
#endif
    }

    int runW225Draw()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        textureCases225(env);
        spriteCases225(env);
        entryCases225(env);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        effectCases225(env);
#else
        labelCases225(env);
        createCases225(env);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW225Draw);
}
GA2_END_DISC_NS
