// t217: the point quads, the unit clumps and the two state models, each compared over guest memory with the sequence of
// its listing written out by hand.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t189.h"
#include "w_t217_support.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t217test;

    namespace
    {
        constexpr uint32_t kChunk = 0x00dc0000u, kRenderer = 0x00630000u, kParam = 0x00631000u, kPlugIn = 0x00631100u,
                           kRender = 0x00632000u, kTex = 0x00600000u, kSelf = 0x00640000u;

        // the state the draw callees read
        void seedRender()
        {
            openPacket();
            put32(kData_PacketState_t171 + 4u, kPacket);
            const uint32_t state = kData_Obj_Chunks_C04762;
            put32(state + 4u, kChunk);
            put32(state + 8u, 100u);
            put32(kChunk + 8u, kChunk + 0x1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            put32(kData_AxlBss - 0x370u, kRenderer);
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kRenderer + o, stubAddress(1));
            put32(kRenderer + 0x20u, kRoom);
            for (uint32_t i = 0; i < 0x40u; i += 4u)
                put32(kParam + i, 0x51000000u + i);
            put32(kData_Ptr_RenderParam_t189, kParam);
            put16(kData_Param_7fba60_t171, 4u);
            put32(kData_PlugInTable_t159, 0u);
            put32(kData_PlugInTable_t159 + 4u, 1u);
            put32(kData_PlugInTable_t159 + 8u, kPlugIn);
            put32(kData_PlugInTable_t159 + 0x4cu, 1u);
            // AxlPlgSetPlugInID(1) makes the plug-in object the current renderer: stubs at all of its functions
            for (uint32_t o = 4u; o < 0x100u; o += 4u)
                put32(kPlugIn + o, stubAddress(1));
            put32(kPlugIn, 1u);
            put32(kPlugIn + 0x18u, stubAddress(3));
            put32(kPlugIn + 0x20u, kRoom);
            put32(kRender, 0x11u);
            put32(kRender + 0x18u, stubAddress(1));
            put32(kRender + 0x70u, stubAddress(2));
            put32(kData_Obj_C04725, kRender);
            put32(kData_Obj_C04725 + 0x4cu, 1u);
            renders().clear();
            stubs().effect = &recordRender;
        }

        // the calls every draw of this slice makes between its alpha/z setup and its own work
        void states217()
        {
            AxlPlgSetPlugInID(1u);
            (void)Gs_SetZState(6u, 0u);
            (void)Gs_SetZState(5u, 0u);
            (void)Gs_SetZState(4u, 1u);
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kScreenAt = 0x4f0u, kImageAt = 0x6f8u;
#else
        constexpr uint32_t kScreenAt = 0x450u, kImageAt = 0x634u;
#endif
        constexpr uint32_t kGame = 0x00650000u, kViews = 0x00651000u, kCameraTable = 0x00651100u,
                           kCamera = 0x00652000u, kPoint = 0x00653000u, kItem = 0x00654000u, kImage = 0x00655000u;

        // ------------------------------------------------------------------------------------------ C03087, C03157, C03175
        void quads217(Env &env)
        {
            struct Kind
            {
                uint32_t entry, pointAt, uv;
                bool whole;
            };
            const Kind kinds[] = {
                {kAddr_Game_DrawPointQuadB4_C03087, 0xb4u, kData_Arr_QuadUvB4_t217, false},
                {kAddr_Game_DrawPointQuadBC_C03157, 0xbcu, kData_Arr_QuadUvBC_t217, false},
                {kAddr_Game_DrawPointQuadB8_C03175, 0xb8u, kData_Arr_QuadUvB8_t217, true}};
            struct Case
            {
                uint32_t screen, hidden;
                float fade, w;
            };
            const Case cases[] = {{2u, 0u, 0.5f, 2.0f}, {1u, 0u, 1.25f, 1.0f}, {0u, 0u, 0.5f, 2.0f},
                                  {2u, 1u, 0.5f, 2.0f}, {2u, 0x80000000u, 0.5f, 2.0f}};
            for (unsigned k = 0; k < 3u; ++k)
                for (const Case &c : cases)
                {
                    const Kind &kind = kinds[k];
                    const auto seed = [&] {
                        seedRender();
                        seedTexture(kTex, 64u, 64u);
                        put32(kData_Word_QuadGame_t217, kGame);
                        put32(kGame + kScreenAt, c.screen);
                        put32(kGame + kImageAt, kImage);
                        put32(kImage + 0x20u, kTex);
                        put32(kData_Word_QuadViews_t217, kViews);
                        put32(kViews + 0xcu, kCameraTable);
                        for (uint32_t i = 0; i < 4u; ++i)
                            put32(kCameraTable + 4u * i, i == c.screen ? kCamera : kCamera + 0x400u);
                        for (uint32_t i = 0; i < 16u; ++i)
                        {
                            putF(kCamera + 0x20u + 4u * i, 0.25f * static_cast<float>(i) - 1.5f);
                            putF(kCamera + 0x420u + 4u * i, 9.0f);
                        }
                        // the two other point slots lead to a hidden point, so that reading the wrong one shows
                        for (const uint32_t at : {0xb4u, 0xb8u, 0xbcu})
                            put32(kSelf + at, kPoint + 0x200u);
                        put32(kPoint + 0x250u, 1u);
                        put32(kSelf + kind.pointAt, kPoint);
                        putF(kPoint, 3.0f);
                        putF(kPoint + 4u, -5.0f);
                        putF(kPoint + 8u, 7.0f);
                        putF(kPoint + 12u, c.w);
                        put32(kPoint + 0x50u, c.hidden);
                        put32(kSelf + 0xb0u, kItem);
                        putF(kItem + 0x228u, c.fade);
                        put32(kData_Word_QuadDrawParam_t217, kParam);
                        for (uint32_t i = 0; i < 8u; ++i)
                            putF(kind.uv + 4u * i, 0.0625f * static_cast<float>(i + 8u * k + 1u));
                    };
                    same(env, seed,
                         [&] {
                             int32_t got = 0;
                             if (k == 0u)
                                 got = static_cast<int32_t>(invoke<&Game_DrawPointQuadB4_C03087>(env, true, kind.entry,
                                                                                                 gptr<void>(kSelf)));
                             else if (k == 1u)
                                 got = static_cast<int32_t>(invoke<&Game_DrawPointQuadBC_C03157>(env, true, kind.entry,
                                                                                                 gptr<void>(kSelf)));
                             else
                                 got = static_cast<int32_t>(invoke<&Game_DrawPointQuadB8_C03175>(env, true, kind.entry,
                                                                                                 gptr<void>(kSelf)));
                             GA2T_CHECK(got == 1 && env.preserved());
                         },
                         [&] {
                             if (c.screen == 0u || c.hidden != 0u)
                                 return;
                             (void)Gs_SetAlphaPreset(0u, 1u);
                             (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
                             states217();
                             const gptr<float> identity(kScratch);
                             sceVu0UnitMatrix(identity);
                             AxlAddMatrix(1u, identity);
                             (void)Axl_SetRenderParam7_C04746(uint64_t{kParam});
                             Axl_SetFlag(1);
                             for (const int flag : {3, 5, 6, 7, 8})
                                 Axl_ClearFlag(flag);
                             Axl_SetFlag(2);
                             Axl_SetFlag(4);
                             const float p[4] = {3.0f, -5.0f, 7.0f, kind.whole ? c.w : 1.0f};
                             float at[4];
                             for (uint32_t i = 0; i < 4u; ++i)
                             {
                                 const uint32_t m = kCamera + 0x20u + 4u * i;
                                 at[i] = getF(m) * p[0] + getF(m + 16u) * p[1] + getF(m + 32u) * p[2] + getF(m + 48u) * p[3];
                             }
                             AxlAddMatrix(0u, identity);
                             (void)Axl_SetRasterTextureState_C04711(kTex, 0);
                             Axl_BeginPrimitive_C04761(0x13u);
                             Axl_SetVec4(128.0f, 128.0f, 128.0f, c.fade * 128.0f);
                             const float corner[4][2]{{-10.0f, -10.0f}, {10.0f, -10.0f}, {-10.0f, 10.0f}, {10.0f, 10.0f}};
                             for (uint32_t i = 0; i < 4u; ++i)
                             {
                                 Axl_SetVec2Slot(getF(kind.uv + 8u * i), getF(kind.uv + 8u * i + 4u), 0u);
                                 (void)Axl_AddChunkPoint_C04765(corner[i][0] + at[0], corner[i][1] + at[1], at[2]);
                             }
                             (void)Axl_CountAndFlush_C04764();
                             AxlAddMatrix(0u, gptr<float>(kCamera + 0x20u));
                             (void)Gs_SetAlphaPreset(0u, 0u);
                             (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                         },
                         __LINE__);
                }
        }
#endif

        // A clump with `count` atomics on a list at `links` (link k: atomic +0, next +0x18); its root frame has no child.
        void seedClump(uint32_t clump, uint32_t links, uint32_t atomics, int32_t count)
        {
            const uint32_t root = clump + 0x100u;
            put32(clump + 0xcu, root);
            put32(clump + 0x1cu, static_cast<uint32_t>(count));
            for (uint32_t i = 0; i < 16u; ++i)
                putF(root + 0x30u + 4u * i, static_cast<float>(i + 1u));
            put32(root + 0x18u, 0u);
            put32(root + 0x20u, 0u);
            for (int32_t k = 0; k < 3; ++k)
            {
                const uint32_t link = links + 0x20u * static_cast<uint32_t>(k), atomic = atomics + 0x20u * static_cast<uint32_t>(k);
                put32(link, atomic);
                put32(link + 0x18u, link + 0x20u);
                put32(atomic, 1u);
                put32(atomic + 0xcu, kRender);
            }
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kSlotAt = 0x00660000u, kClumpAt = 0x00664000u, kLinkAt = 0x00668000u, kAtomicAt = 0x0066c000u,
                           kBitAt = 0x0066f000u;

        // ------------------------------------------------------------------------------------------ C03132
        void clumps217(Env &env)
        {
            struct Case
            {
                uint32_t cached, screen, kind, present, visible; // present/visible: one bit per slot
            };
            const Case cases[] = {{5u, 0u, 0u, 0xfu, 0xfu},  {5u, 2u, 0u, 0xfu, 0xfu},  {2u, 2u, 0u, 0xfu, 0xfu},
                                  {0u, 0u, 1u, 0xfu, 0xfu},  {0u, 0u, 2u, 0xfu, 0xeu},  {0u, 0u, 0u, 0xfu, 0xdu},
                                  {0u, 0u, 0u, 0xfu, 0xbu},  {0u, 0u, 0u, 0x0u, 0xfu},  {0u, 0u, 1u, 0x7u, 0xfu},
                                  {0u, 0u, 0u, 0xfu, 0x7u},  {1u, 0u, 1u, 0x8u, 0x0u}};
            const int32_t counts[4] = {2, 1, 0, -1};
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    seedRender();
                    put32(kData_Word_QuadGame_t217, kGame);
                    put32(kGame + kScreenAt, c.screen);
                    put32(kData_Word_QuadDrawParam_t217, kParam);
                    put32(kSelf + 0x118u, c.cached);
                    put32(kSelf + 0xecu, c.kind);
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        const uint32_t entry = kSlotAt + 0x100u * i, clump = kClumpAt + 0x400u * i,
                                       links = kLinkAt + 0x100u * i;
                        put32(kSelf + 0x64u + 4u * i, (c.present >> i) & 1u ? entry : 0u);
                        put32(entry, clump);
                        put32(entry + 4u, kBitAt + 0x10u * i);
                        put32(kBitAt + 0x10u * i, (c.visible >> i) & 1u ? 0x80000001u : 0xfffffffeu);
                        put32(entry + 8u, links);
                        for (uint32_t j = 0; j < 16u; ++j)
                            putF(entry + 0x10u + 4u * j, 100.0f + static_cast<float>(j + 16u * i));
                        seedClump(clump, links, kAtomicAt + 0x100u * i, i == 2u ? 3 : counts[i]);
                    }
                    for (uint32_t j = 0; j < 16u; ++j)
                        putF(kSelf + 0x90u + 4u * j, 1.5f * static_cast<float>(j) - 4.0f);
                    for (uint32_t j = 0; j < 4u; ++j)
                        putF(kSelf + 0xd0u + 4u * j, 250.0f * static_cast<float>(j + 1u));
                };
                std::vector<std::pair<uint64_t, uint64_t>> mine;
                same(env, seed,
                     [&] {
                         GA2T_CHECK(invoke<&Game_DrawUnitClumps_C03132>(env, true, kAddr_Game_DrawUnitClumps_C03132,
                                                                        gptr<void>(kSelf)) == 1u);
                         GA2T_CHECK(env.preserved());
                         mine = renders();
                     },
                     [&] {
                         if (c.cached != c.screen)
                         {
                             // the effect is the fourth slot: its matrix at +0x10 becomes identity times +0x90
                             const uint32_t m = kSlotAt + 0x300u + 0x10u;
                             const float scale = c.screen == 0u ? ::ga2::floatFromBits(0x3a83126eu) : 1.0f;
                             for (uint32_t j = 0; j < 12u; ++j)
                                 putF(m + 4u * j, (1.5f * static_cast<float>(j) - 4.0f) * scale);
                             for (uint32_t j = 12u; j < 16u; ++j)
                                 putF(m + 4u * j, 1.5f * static_cast<float>(j) - 4.0f);
                             if (c.screen == 0u)
                             {
                                 putF(m + 0x30u, 250.0f * ::ga2::floatFromBits(0x3a83126eu));
                                 put32(m + 0x34u, 0u);
                                 putF(m + 0x38u, 750.0f * ::ga2::floatFromBits(0x3a83126eu));
                             }
                             else
                             {
                                 putF(m + 0x30u, 250.0f);
                                 putF(m + 0x34u, 500.0f);
                                 putF(m + 0x38u, 750.0f);
                             }
                             put32(kSelf + 0x118u, c.screen);
                         }
                         (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
                         (void)Gs_SetAlphaPreset(0u, 1u);
                         states217();
                         (void)Axl_SetRenderParam7_C04746(uint64_t{kParam});
                         Axl_SetFlag(4);
                         const uint32_t slots = c.kind == 1u ? 3u : 4u;
                         for (uint32_t i = 0; i < slots; ++i)
                         {
                             if (((c.present >> i) & 1u) == 0u || (i < 3u && ((c.visible >> i) & 1u) == 0u))
                                 continue;
                             const uint32_t entry = kSlotAt + 0x100u * i;
                             (void)EffectModelClumpUpdateFrame(uint64_t{kClumpAt + 0x400u * i}, gptr<float>(entry + 0x10u));
                             const int32_t n = i == 2u ? 3 : counts[i];
                             for (int32_t j = 0; j < n; ++j)
                                 (void)AxlAtomicRender(uint64_t{kAtomicAt + 0x100u * i + 0x20u * static_cast<uint32_t>(j)});
                         }
                         (void)Gs_SetAlphaPreset(0u, 0u);
                         (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                     },
                     __LINE__);
                GA2T_CHECK(mine == renders());
                if (c.present == 0xfu && c.visible == 0xfu)
                    GA2T_CHECK(mine.size() == 6u);
            }
        }
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kOwner = 0x00660000u, kModel = 0x00661000u, kHeader = 0x00661100u, kLinks = 0x00661200u,
                           kClump = 0x00662000u, kAtomics = 0x00663000u, kPipes = 0x00664000u, kPlace = 0x00665000u,
                           kParts = 0x00666000u, kChunkData = 0x00667000u, kTable = 0x00668000u, kUnits = 0x00668100u,
                           kUnit = 0x00669000u;

        // ------------------------------------------------------------------------------------------ C06973
        void stateModel217(Env &env)
        {
            struct Case
            {
                bool placed;
                uint32_t state, cached;
                float wait;
            };
            const Case cases[] = {{false, 0u, 7u, -1.0f}, {false, 1u, 7u, 0.5f}, {false, 1u, 7u, 0.0f},
                                  {false, 2u, 7u, -3.0f}, {true, 0u, 5u, 9.0f},  {true, 2u, 0u, -1.0f},
                                  {true, 3u, 3u, -1.0f},  {true, 0u, 0u, -1.0f}};
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    seedRender();
                    put32(kData_Word_ScreenOwner_t217, kOwner);
                    put32(kOwner + 0x448u, c.state);
                    put32(kData_Word_ModelDrawParam_t217, kParam);
                    put32(kSelf + 0x6cu, c.placed ? kPlace : 0u);
                    put32(kSelf + 0x64u, kModel);
                    put32(kSelf + 0xb4u, c.cached);
                    putF(kSelf + 0xb0u, c.wait);
                    for (uint32_t j = 0; j < 16u; ++j)
                    {
                        putF(kSelf + 0x70u + 4u * j, 2.0f * static_cast<float>(j) - 7.0f);
                        putF(kModel + 0x10u + 4u * j, 55.0f);
                    }
                    const float place[4] = {1000.0f, 2000.0f, 3000.0f, 4000.0f};
                    for (uint32_t j = 0; j < 4u; ++j)
                        putF(kPlace + 0x180u + 4u * j, place[j]);
                    put32(kModel, kClump);
                    put32(kModel + 4u, kHeader);
                    put32(kModel + 8u, kLinks);
                    // an animation of duration 0, which the update ends: header word 0 and time become 0
                    put32(kHeader, 1u);
                    putF(kHeader + 4u, 3.0f);
                    put32(kHeader + 0x1cu, kChunkData);
                    put16(kHeader + 8u, 1u);
                    put16(kHeader + 0xau, 0u);
                    seedClump(kClump, kLinks, kAtomics, 3);
                    const uint32_t pipes[3] = {20000u, 19999u, 20000u};
                    for (uint32_t i = 0; i < 3u; ++i)
                    {
                        put32(kAtomics + 0x20u * i + 0x10u, kPipes + 0x10u * i);
                        put32(kPipes + 0x10u * i + 4u, pipes[i]);
                    }
                    // the list's part fields, read by the frame update
                    put32(kLinks + 4u, kParts);
                    put32(kLinks + 0xcu, kParts + 0x400u);
                    put32(kParts + 0x404u, 0x1234u);
                };
                const bool drawn = c.placed || (c.state != 0u && !(0.0f < c.wait));
                std::vector<std::pair<uint64_t, uint64_t>> mine;
                same(env, seed,
                     [&] {
                         GA2T_CHECK(invoke<&Game_DrawStateModel_C06973>(env, true, kAddr_Game_DrawStateModel_C06973,
                                                                        gptr<void>(kSelf)) == 1u);
                         GA2T_CHECK(env.preserved());
                         mine = renders();
                     },
                     [&] {
                         if (!drawn)
                             return;
                         if (c.placed && c.cached != c.state)
                         {
                             const float scale = c.state == 0u ? ::ga2::floatFromBits(0x3a83126eu) : 1.0f;
                             for (uint32_t j = 0; j < 12u; ++j)
                                 putF(kModel + 0x10u + 4u * j, (2.0f * static_cast<float>(j) - 7.0f) * scale);
                             put32(kModel + 0x40u, 0u);
                             put32(kModel + 0x44u, 0u);
                             put32(kModel + 0x48u, 0u);
                             putF(kModel + 0x4cu, 1.0f);
                             put32(kSelf + 0xb4u, c.state);
                             putF(kModel + 0x40u, c.state == 0u ? 1000.0f * ::ga2::floatFromBits(0x3a83126eu) : 1000.0f);
                             putF(kModel + 0x44u, c.state == 0u ? 0.0f : 2000.0f);
                             putF(kModel + 0x48u, c.state == 0u ? 3000.0f * ::ga2::floatFromBits(0x3a83126eu) : 3000.0f);
                             putF(kModel + 0x4cu, 4000.0f);
                             EffectModelAnimUpdate(gptr<void>(kModel), 0.0f);
                             Common_UpdateObjectFrames(gptr<void>(kModel));
                         }
                         (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
                         states217();
                         (void)Axl_SetRenderParam7_C04746(uint64_t{kParam});
                         Axl_SetFlag(4);
                         (void)EffectModelClumpUpdateFrame(uint64_t{kClump}, gptr<float>(kModel + 0x10u));
                         const uint32_t preset[3] = {1u, 0u, 1u};
                         for (uint32_t i = 0; i < 3u; ++i)
                         {
                             (void)Gs_SetAlphaPreset(0u, preset[i]);
                             (void)AxlAtomicRender(uint64_t{kAtomics + 0x20u * i});
                         }
                         (void)Gs_SetAlphaPreset(0u, 0u);
                         (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                     },
                     __LINE__);
                GA2T_CHECK(mine == renders() && mine.size() == (drawn ? 3u : 0u));
            }
        }

        // ------------------------------------------------------------------------------------------ C07004
        void partModel217(Env &env)
        {
            struct Case
            {
                uint32_t state;
                uint16_t parts;
                int32_t atomics;
            };
            const Case cases[] = {{0u, 3u, 3}, {1u, 3u, 3}, {2u, 3u, 0}, {2u, 0u, 2}};
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    seedRender();
                    put32(kData_Word_ScreenOwner_t217, kOwner);
                    put32(kOwner + 0x448u, c.state);
                    put32(kData_Word_ModelDrawParam_t217, kParam);
                    put32(kData_Word_UnitTable_t217, kTable);
                    put32(kTable + 0xcu, kUnits);
                    for (uint32_t u = 0; u < 3u; ++u)
                    {
                        put32(kUnits + 4u * u, kUnit + 0x200u * u);
                        for (uint32_t j = 0; j < 16u; ++j)
                        {
                            putF(kUnit + 0x200u * u + 0x20u + 4u * j, static_cast<float>(j + 1u + 100u * u));
                            putF(kUnit + 0x200u * u + 0x60u + 4u * j, -static_cast<float>(j + 1u));
                        }
                    }
                    put32(kSelf + 0x64u, kModel);
                    put32(kModel, kClump);
                    put32(kModel + 4u, kHeader);
                    put32(kModel + 8u, kLinks);
                    put16(kHeader + 8u, c.parts);
                    seedClump(kClump, kLinks, kAtomics, c.atomics);
                    for (uint32_t i = 0; i < 3u; ++i)
                    {
                        const uint32_t part = kLinks + 0x20u * i, frame = kParts + 0x100u * i,
                                       info = kParts + 0x800u + 0x40u * i;
                        put32(part + 4u, frame);
                        put32(part + 0xcu, info);
                        put32(info, i == 1u ? 0x80000001u : 0xfffffffeu);
                        // the output matrix (+0x70) ends where its source offsets (+0xa0) lie: fill it first
                        for (uint32_t j = 0; j < 16u; ++j)
                            putF(frame + 0x70u + 4u * j, 66.0f);
                        for (uint32_t k = 0; k < 3u; ++k)
                        {
                            putF(info + 0x30u + 4u * k, static_cast<float>(2u + k + 3u * i));
                            putF(frame + 0xa0u + 4u * k, static_cast<float>(10u * (k + 1u) + 100u * i));
                        }
                    }
                };
                std::vector<std::pair<uint64_t, uint64_t>> mine;
                same(env, seed,
                     [&] {
                         GA2T_CHECK(invoke<&Game_DrawPartModel_C07004>(env, true, kAddr_Game_DrawPartModel_C07004,
                                                                       gptr<void>(kSelf)) == 1u);
                         GA2T_CHECK(env.preserved());
                         mine = renders();
                     },
                     [&] {
                         if (c.state == 0u)
                             return;
                         (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
                         (void)Gs_SetAlphaPreset(0u, 1u);
                         states217();
                         (void)Axl_SetRenderParam7_C04746(uint64_t{kParam});
                         Axl_SetFlag(4);
                         (void)EffectModelClumpUpdateFrame(uint64_t{kClump}, gptr<float>(kModel + 0x10u));
                         const float base = static_cast<float>(100u * c.state);
                         for (uint32_t i = 0; i < c.parts; ++i)
                         {
                             if (i == 1u)
                                 continue;
                             const uint32_t out = kParts + 0x100u * i + 0x70u;
                             // rows of the unit's matrix at +0x20 transposed and scaled; the last row is the part's
                             // offset with that matrix's last word
                             for (uint32_t row = 0; row < 3u; ++row)
                             {
                                 const float s = static_cast<float>(2u + row + 3u * i);
                                 for (uint32_t col = 0; col < 3u; ++col)
                                     putF(out + 16u * row + 4u * col, s * (static_cast<float>(4u * col + row + 1u) + base));
                                 putF(out + 16u * row + 12u, 0.0f);
                                 putF(out + 0x30u + 4u * row, static_cast<float>(10u * (row + 1u) + 100u * i));
                             }
                             putF(out + 0x3cu, 16.0f + base);
                         }
                         for (int32_t j = 0; j < c.atomics; ++j)
                             (void)AxlAtomicRender(uint64_t{kAtomics + 0x20u * static_cast<uint32_t>(j)});
                         (void)Gs_SetAlphaPreset(0u, 0u);
                         (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                     },
                     __LINE__);
                GA2T_CHECK(mine == renders() && mine.size() == (c.state != 0u ? static_cast<size_t>(c.atomics) : 0u));
            }
        }
#endif
    }

    int runW217Draws()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        GA2T_CHECK(env.scope.runtime.registerFunction(kRoom, &roomHandler));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        quads217(env);
        clumps217(env);
#else
        stateModel217(env);
        partModel217(env);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW217Draws);
}
GA2_END_DISC_NS
