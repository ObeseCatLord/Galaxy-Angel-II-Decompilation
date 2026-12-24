// t228: the model draws (C02507, C02513, C03007), the texture draws (C01615, C03299) and the angel select background
// (C01287). Each native is compared over all guest memory with the callees of its listing run by hand.
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t228.h"
#include "w_t213_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w228d
    {
        using ::ga2::gptr;
        using namespace t213test;

        constexpr uint32_t kBase = 0x00630000u, kBaseSize = 0x10000u;
        constexpr uint32_t kSet = kBase, kSetClump = kBase + 0x100u, kSetRoot = kBase + 0x200u,
                           kSetHeader = kBase + 0x400u, kNodes = kBase + 0x500u, kNodeAtomics = kBase + 0x700u,
                           kMarks = kBase + 0x900u, kFrames = kBase + 0xb00u, kObject = kBase + 0x1000u,
                           kBuffers228 = kBase + 0x1100u;

        void clear() { std::memset(mem(kBase), 0, kBaseSize); }
        uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

#if GA2_FAMILY_IS(A)
        constexpr uint32_t kShown = 0x448u, kState = 0x178u, kStateFirst = 4u;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kShown = 0x450u, kState = 0x1a0u, kStateFirst = 4u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kShown = 0x4f0u, kState = 0x1b0u, kStateFirst = 6u;
#endif

        // A model set of three atomics at kSet; atomic i's +0x10 record holds marks[i] at +4.
        void seedSet(uint32_t shown, int32_t count, const uint32_t (&marks)[3])
        {
            clear();
            put32(kData_Ptr_GameObject_t228, kObject);
            put32(kObject + kShown, shown);
            put32(kData_Ptr_GameManager_t228, kBuffers228);
            put32(kBuffers228 + 4u, kBuffers228 + 0x100u);
            put32(kBuffers228 + 0x140u, 0x00ff55aau);
            put32(kData_Ptr_RenderParam_t228, kParam);
            put32(kSelf + 0x64u, kSet);
            put32(kSet, kSetClump);
            put32(kSet + 4u, kSetHeader);
            put32(kSet + 8u, kNodes);
            for (uint32_t i = 0; i < 16u; ++i)
            {
                putF(kSet + 0x10u + 4u * i, i % 5u == 0u ? 2.0f : 0.0f);
                putF(kSetRoot + 0x30u + 4u * i, static_cast<float>(i + 1u));
            }
            put32(kSetClump + 0xcu, kSetRoot);
            put32(kSetClump + 0x1cu, static_cast<uint32_t>(count));
            for (uint32_t i = 0; i < 3u; ++i)
            {
                const uint32_t node = kNodes + 0x20u * i, atomic = kNodeAtomics + 0x20u * i;
                put32(node, atomic);
                put32(node + 4u, kFrames + 0x100u * i);
                put32(node + 0x18u, i < 2u ? node + 0x20u : 0u);
                put32(atomic, 1u);
                put32(atomic + 0xcu, kRender);
                put32(atomic + 0x10u, kMarks + 0x20u * i);
                put32(kMarks + 0x20u * i + 4u, marks[i]);
            }
        }

        void setup()
        {
            AxlPlgSetPlugInID(1u);
            (void)Gs_SetZState(6u, 0u);
            (void)Gs_SetZState(5u, 0u);
            (void)Gs_SetZState(4u, 1u);
            (void)Axl_SetRenderParam7_C04746(uint64_t{kParam});
            Axl_SetFlag(4);
            (void)EffectModelClumpUpdateFrame(uint64_t{kSetClump}, gptr<float>(kSet + 0x10u));
        }

        // ---------------------------------------------------------------------------------- C02507, C02513, C03007
        void modelCases()
        {
            struct Case
            {
                uint32_t shown;
                int32_t count;
                uint32_t marks[3];
            };
            const Case cases[] = {{2u, 3, {20000u, 19999u, 20000u}},
                                  {0x80000000u, 3, {0u, 20000u, 20001u}},
                                  {1u, 1, {20000u, 0u, 0u}},
                                  {1u, 0, {20000u, 0u, 0u}},
                                  {1u, -2, {20000u, 0u, 0u}},
                                  {0u, 3, {20000u, 0u, 0u}}};
            for (const Case &c : cases)
            {
                const auto seed = [&] { seedSet(c.shown, c.count, c.marks); };
                const auto marked = [&] {
                    if (c.shown == 0u)
                        return;
                    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
                    setup();
                    for (int32_t i = 0; i < c.count; ++i)
                    {
                        (void)Gs_SetAlphaPreset(0u, c.marks[i] == 20000u ? 1u : 0u);
                        (void)AxlAtomicRender(uint64_t{kNodeAtomics + 0x20u * static_cast<uint32_t>(i)});
                    }
                    (void)Gs_SetAlphaPreset(0u, 0u);
                    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                };
                same(seed, draws<&Game_DrawMarkedModelAtomics_C02507>(kAddr_Game_DrawMarkedModelAtomics_C02507), marked);
                same(seed, draws<&Game_DrawMarkedModelAtomics_C02513>(kAddr_Game_DrawMarkedModelAtomics_C02513), marked);
                same(seed, draws<&Game_DrawModelAtomicsMasked_C03007>(kAddr_Game_DrawModelAtomicsMasked_C03007), [&] {
                    if (c.shown == 0u)
                        return;
                    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                    setup();
                    (void)Gs_SetFrameMask(0u, 0u);
                    (void)Gs_SetAlphaPreset(0u, 3u);
                    for (int32_t i = 0; i < c.count; ++i)
                        (void)AxlAtomicRender(uint64_t{kNodeAtomics + 0x20u * static_cast<uint32_t>(i)});
                    (void)Gs_SetFrameMask(0u, 0x00ff55aau);
                    (void)Gs_SetAlphaPreset(0u, 0u);
                    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                });
            }
        }

        // ------------------------------------------------------------------------------------------------- C01615
        void bandCases()
        {
            for (const auto &[texture, width, height] :
                 {std::tuple<uint32_t, uint32_t, uint32_t>{kTexA, 64u, 32u}, {kTexB, 16u, 8u}})
                same([] { clear(); },
                     [texture = texture](Env &env) {
                         (void)invoke<&Game_DrawTextureBand_C01615>(env, true, kAddr_Game_DrawTextureBand_C01615,
                                                                    texture);
                     },
                     [width = width, height = height] {
                         const uint32_t top = 448u - height;
                         (void)Gs_SetAlphaPreset(0u, 0u);
                         Axl_SetRecordBytes_2cf4e0(0xffu, 0xffu, 0xffu, 0x80u);
                         Axl_SetRecordCentered4_2cf4e0(0u, top, width, 448u, 0xffffffu);
                         (void)Axl_CopyFloatBlock3ToPacket();
                         (void)Gs_SetAlphaBlend(0u, 1u, 2u, 0u, 2u, 0u);
                         Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, 0x80u);
                         Axl_SetRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
                         Common_C04796(0, static_cast<int16_t>(top), static_cast<int16_t>(width), 448, 0xffffffu);
                         (void)Axl_CopyRecordTail_C04798();
                         (void)Gs_SetAlphaPreset(0u, 0u);
                     });
        }

        // ------------------------------------------------------------------------------------------------- C03299
        void scaledCases()
        {
            struct Case
            {
                float alpha;
                uint32_t level; // 0: nothing is drawn
            };
            for (const Case &k : {Case{0.5f, 64u}, Case{1.0f, 128u}, Case{0.0078125f, 1u}, Case{0.005f, 0u},
                                  Case{0.0f, 0u}, Case{-1.0f, 0u}})
                same([] { clear(); },
                     [&](Env &env) {
                         (void)invoke<&Game_DrawScaledTexture_C03299>(
                             env, true, kAddr_Game_DrawScaledTexture_C03299, uint64_t{kTexA}, 0u, 0x00aabbccu, 10.5f,
                             20.25f, 1.5f, 0.5f, k.alpha);
                     },
                     [&] {
                         if (k.level == 0u)
                             return;
                         (void)Axl_SetRasterTextureState_C04711(uint64_t{kTexA}, 0);
                         Axl_SetRecordBytes_2cf4a0(0xccu, 0xbbu, 0xaau, k.level);
                         Axl_SetRect(0, 0, 64, 32);
                         Axl_SetRecordCorners4_2cf4a0(0u, 10.5f, 20.25f, 10.5f + 96.0f, 20.25f + 16.0f);
                         (void)Axl_CopyRecordTail_C04798();
                     });
        }

        // ------------------------------------------------------------------------------------------------- C01287
        void angelSelectCases()
        {
            constexpr uint32_t kPool = kBase + 0x2000u, kSlots = kBase + 0x5000u, kGens = kBase + 0x5100u,
                               kRecord = kBase + 0x6000u, kSprites = kBase + 0x7000u, kCopy = kScratch + 0x100u;
            struct Case
            {
                bool found;
                uint32_t state;
                bool drawn;
            };
            const Case cases[] = {{true, 0u, true},
                                  {true, kStateFirst - 1u, true},
                                  {true, kStateFirst, false},
                                  {true, kStateFirst + 2u, false},
                                  {true, kStateFirst + 3u, true},
                                  {false, 0u, false}};
            for (const Case &k : cases)
                same(
                    [&] {
                        clear();
                        put32(kData_Ptr_RaHandlePool_t228, kPool);
                        put32(kPool + 4u, kSlots);
                        put32(kPool + 8u, kSlots + 0x10u);
                        put32(kPool + 0x14u, kGens);
                        put32(kGens + 4u, 7u);
                        put32(kSlots + 4u, kRecord);
                        put32(kRecord + kState, k.state);
                        put32(kSelf + 8u, kSprites);
                        put32(kSelf + 0xcu, k.found ? (7u << 16) | 1u : (6u << 16) | 1u);
                        put32(kSprites, kSprites);
                        put32(Axl_GetStateMember().addr + 0x1cu, 640u);
                        for (uint32_t i = 0; i < 12u; ++i)
                            *mem(kData_Str_AngelSelectImage_t228 + i) = static_cast<uint8_t>(0x20u + i);
                    },
                    [](Env &env) {
                        (void)invoke<&CScene_AngelSelect_vfn_3>(env, true, kAddr_CScene_AngelSelect_vfn_3,
                                                                gptr<void>(kSelf));
                    },
                    [&] {
                        if (!k.drawn)
                            return;
                        (void)Gs_SetFrameMask(0u, 0xff000000u);
                        Common_DrawSpriteList_C00557(gptr<void>(kSprites));
                        (void)Gs_SetFrameMask(0u, 0u);
                        std::memcpy(mem(kCopy + 0x20u), mem(kData_Str_AngelSelectImage_t228), 12u);
                        Game_InitRecordWithDataPointers(gptr<void>(kCopy));
                        put32(kCopy + 8u, 0x140u);
                        put32(kCopy + 0x18u, kCopy + 0x20u);
                        put32(kCopy + 4u, 0x140u);
                        Game_DrawLayeredImage_C01618(gptr<void>(kCopy));
                    });
        }
    }

    int runW228Draw()
    {
        const int before = ::ga2test::counters().failures;
        w228d::modelCases();
        w228d::bandCases();
        w228d::scaledCases();
        w228d::angelSelectCases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW228Draw);
}
GA2_END_DISC_NS
