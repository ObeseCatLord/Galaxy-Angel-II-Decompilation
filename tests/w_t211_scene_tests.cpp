// t211 tests of the background step C03372, the picture change C03380, the map marker C07017, the map models C02256 and
// C02302 and the screen flip step C01828.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t100b.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/fpu.h"
#include "w_t211_support.h"

#include <cmath>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t211test;

    namespace
    {
        constexpr uint32_t kNodes = 0x00700000u, kSentinel = 0x00602000u, kRecords = 0x00710000u, kHeap = 0x00800000u,
                           kTable = 0x00660000u, kMode = 0x00661000u, kHeld = 0x00662000u, kMap = 0x00664000u,
                           kPlace = 0x00665000u, kObjects = 0x00670000u, kRows = 0x00680000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kTablePtr = 0x2b64c0u, kModePtr = 0x2d4814u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kTablePtr = 0x2d29c0u, kModePtr = 0x2f0e68u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTablePtr = 0x2b7fc0u, kModePtr = 0x2d6314u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTablePtr = 0x2e0a40u, kModePtr = 0x2feff8u;
#else
        constexpr uint32_t kTablePtr = 0x2d3a40u, kModePtr = 0x2f1f28u;
#endif
#if GA2_DISC_IS(EIGOU_1)
        constexpr int32_t kDone = 7;
        constexpr uint32_t kModeSize = 0x138u, kSlots = 0x80u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr int32_t kDone = 6;
        constexpr uint32_t kModeSize = 0x100u, kSlots = 0x70u;
#else
        constexpr int32_t kDone = 6;
        constexpr uint32_t kModeSize = 0xf8u, kSlots = 0x68u;
#endif

        void seedPool(uint32_t pool, uint32_t base, uint32_t size, uint32_t count)
        {
            put32(pool, base);
            put32(pool + 4u, size);
            put32(pool + 8u, count);
            put32(pool + 0xcu, 0u);
            put32(pool + 0x10u, 0u);
        }

        // ------------------------------------------------------------------------------------------------ C03372
        struct Step
        {
            int32_t state, other, current;
            float time, length, dt;
            bool made;
        };

        void seedBackground(const Step &c)
        {
            seedHeap(kData_Heap_Default, kHeap, 0x20000u);
            seedPool(kData_Pool_CgNodes_t173, kNodes, 0x40u, 64u);
            seedPool(kData_Obj_CgSlotPool_t197, kRecords, 0x40u, 16u);
            std::memset(mem(kSelf), 0, 0x200u);
            uint32_t previous = kSentinel;
            for (uint32_t i = 0; i < 2u; ++i)
            {
                const uint32_t node = kNodes + 0x40u * i;
                std::memset(mem(node), 0, 0x40u);
                put32(node, i == 0u ? node + 0x40u : kSentinel);
                put32(node + 4u, previous);
                put32(node + 8u, 3u); // a kind with nothing to release
                previous = node;
                put32(kSelf + 0x50u + 4u * i, node);
            }
            put32(kSentinel, kNodes);
            put32(kSentinel + 4u, previous);
            put32(kSelf + 0x48u, 0x81u);
            put32(kSelf + 0x4cu, kSpare);
            put32(kSelf + 0x9cu, static_cast<uint32_t>(c.current));
            put32(kSelf + 0xa0u, static_cast<uint32_t>(c.other));
            put32(kSelf + 0xa4u, static_cast<uint32_t>(c.state));
            // eigou-1 state 6 is timed by the pan timer (+0x80 / +0x84), the rest by +0xC0 / +0xC4
            putF(kSelf + 0x80u, c.length);
            putF(kSelf + 0x84u, c.time);
            putF(kSelf + 0xc0u, c.length);
            putF(kSelf + 0xc4u, c.time);

            // the event mode's CG slots: one record with nothing in it, in the object that handle 0x70002 names
            std::memset(mem(kHeld), 0, 0x200u);
            put32(kHeld + kSlots, kRecords);
            std::memset(mem(kRecords), 0, 0x40u);
            std::memset(mem(0x40u), 0, 0x100u); // what a null object's slots read
            std::memset(mem(kTable), 0, 0x400u);
            put32(kTable + 4u, kTable + 0x100u);
            put32(kTable + 8u, kTable + 0x140u);
            put32(kTable + 0x14u, kTable + 0x200u);
            put32(kTable + 0x108u, kHeld);
            put32(kTable + 0x208u, 7u);
            std::memset(mem(kMode), 0, 0x140u);
            put32(kMode + 0x18u, 0x00070002u);
            put32(kTablePtr, c.made ? kTable : 0u);
            put32(kModePtr, c.made ? kMode : 0u);
        }

        void releaseAt(uint32_t index)
        {
            const uint32_t slot = kSelf + 0x50u + 4u * index;
            Common_ReleaseCgNode_C00549(gptr<void>(get32(kSelf + 0x4cu)), gptr<void>(get32(slot)));
            put32(slot, 0u);
        }

        void modelBackground(const Step &c)
        {
            Game_StepCgPairAnim(gptr<void>(kSelf), c.dt);
            const int32_t state = c.state;
            const uint32_t next = static_cast<uint32_t>(static_cast<int32_t>(c.current + 1) % 2);
            bool finished = false;
            if (state == 4)
            {
                putF(kSelf + 0xc4u, c.time + c.dt);
                if (c.length <= c.time + c.dt)
                {
                    putF(kSelf + 0xc4u, c.length);
                    put32(kSelf + 0x48u, 0x80u);
                    releaseAt(next);
                    if (c.other < 0)
                        releaseAt(static_cast<uint32_t>(c.current));
                    finished = true;
                }
            }
            else if (state == 1 || state == 5)
            {
                putF(kSelf + 0xc4u, c.time + c.dt);
                if (c.length <= c.time + c.dt)
                {
                    releaseAt(next);
                    if (c.other < 0)
                        releaseAt(static_cast<uint32_t>(c.current));
                    put32(kSelf + 0x48u, 0x80u);
                    finished = true;
                }
            }
#if GA2_DISC_IS(EIGOU_1)
            else if (state == 6)
            {
                // the pan step above has moved +0x84
                if (getF(kSelf + 0x80u) <= getF(kSelf + 0x84u))
                {
                    releaseAt(next);
                    if (c.other < 0)
                        releaseAt(static_cast<uint32_t>(c.current));
                    finished = true;
                }
            }
#endif
            if (finished)
                put32(kSelf + 0xa4u, static_cast<uint32_t>(kDone));
            if (!finished || state == kDone)
                return;
            uint32_t table = get32(kTablePtr);
            if (table == 0u)
            {
                table = C00059(0x144cu).addr;
                Common_InitRaHandleTables_C00077(gptr<void>(table));
                put32(kTablePtr, table);
            }
            uint32_t mode = get32(kModePtr);
            if (mode == 0u)
            {
                mode = C00059(kModeSize).addr;
                AdvMode_CEventMode_CEventMode(gptr<void>(mode));
                put32(kModePtr, mode);
            }
            const uint32_t handle = Game_GetTableWord14(gptr<void>(mode), 1u);
            Common_ReleaseCgSlots_C03423(gptr<void>(HandleTable_GetValue(gptr<void>(table), handle)));
        }

        void backgroundCases(Env &env)
        {
            const Step cases[] = {
                {0, 1, 0, 9.0f, 10.0f, 2.0f, true},   {4, 1, 0, 1.0f, 10.0f, 2.0f, true},
                {4, 1, 0, 9.0f, 10.0f, 2.0f, true},   {4, -1, 1, 8.0f, 10.0f, 2.0f, true},
                {1, 0, 1, 9.0f, 10.0f, 2.0f, true},   {1, -1, 0, 9.0f, 10.0f, 2.0f, false},
                {5, -5, 0, 9.0f, 10.0f, 2.0f, true},  {5, 2, 0, 1.0f, 10.0f, 2.0f, true},
                {6, 1, 0, 10.0f, 10.0f, 2.0f, true},  {6, -1, 1, 1.0f, 10.0f, 2.0f, true},
                {7, 1, 0, 10.0f, 10.0f, 2.0f, true},  {2, 1, 0, 10.0f, 10.0f, 2.0f, true},
            };
            int index = 0;
            for (const Step &c : cases)
            {
                const bool guest = (index++ & 1) == 0;
                same(env, [&] { seedBackground(c); }, [&] {
                    invoke<&AdvMode_CBgMgr_vfn_2>(env, guest, kAddr_AdvMode_CBgMgr_vfn_2, gptr<void>(kSelf), c.dt);
                }, [&] { modelBackground(c); }, __LINE__);
                if (c.state == 4 && c.time == 9.0f)
                {
                    GA2T_CHECK(getF(kSelf + 0xc4u) == 10.0f);
                    GA2T_CHECK(get32(kSelf + 0xa4u) == static_cast<uint32_t>(kDone));
                    GA2T_CHECK(get32(kSelf + 0x54u) == 0u && get32(kSelf + 0x50u) != 0u);
                    GA2T_CHECK(get32(kHeld + kSlots) == 0u);
                }
            }
        }

        // ------------------------------------------------------------------------------------------------ C03380
        void seedPicture(int32_t state, uint32_t flags)
        {
            seedSprite(); // the packet and a texture
            put32(kTexture + 0x18u, 2u);
            std::memset(mem(kSelf), 0, 0x200u);
            put32(kSelf + 0x48u, flags);
            put32(kSelf + 0x9cu, 1u);
            put32(kSelf + 0xa4u, static_cast<uint32_t>(state));
            put32(kSelf + 0xacu, 2u);
            putF(kSelf + 0xb4u, -100.0f);
            putF(kSelf + 0xb8u, 500.0f);
            putF(kSelf + 0xbcu, 200.0f);
            putF(kSelf + 0xc0u, 8.0f);
            putF(kSelf + 0xc4u, 3.0f);
            put32(kSelf + 0xc8u, kTexture);
            putF(kSelf + 0x88u, 5.0f);
            putF(kSelf + 0x8cu, 7.0f);
            putF(kSelf + 0x58u, 11.0f); // slot 0 position: (index 1 + 1) % 2 = 0
            putF(kSelf + 0x5cu, 13.0f);
            putHalf(kData_AxlBss - 0x2cc0u, 0x6c00u); // 1728
            putHalf(kData_AxlBss - 0x2cc0u + 4u, 0x7900u); // 1936
        }

        void modelPicture(int32_t state)
        {
            if (state == 5)
            {
                (void)Axl_SetRasterTextureState_C04711(kTexture, 0);
                const float c = Cg_SampleCurve(0.375f, 6);
                const float x = 1728.0f + (5.0f + 11.0f), y = 1936.0f + (7.0f + 13.0f);
                const float wide = (c * 0.5f + 1.0f) * 640.0f - 640.0f;
                const float high = (1.0f - c) * 480.0f - 480.0f;
                Common_DrawSprite(1, -wide * 0.5f + x, -high * 0.5f + y, wide * 0.5f + 640.0f + x,
                                  high * 0.5f + 480.0f + y, 0.0f, 0.0f, 640.0f, 480.0f, 1.0f);
            }
            else
            {
                uint32_t alpha = 0x80u;
                if (state == 1)
                {
                    alpha = 80u; // (8 - 3) / 8 * 128
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
                    (void)Gs_SetAlphaPreset(0u, 0u);
#endif
                }
                else if (state == 4)
                {
                    Game_DrawAnimatedBar_C03379(gptr<void>(kSelf));
                    (void)Gs_SetAlphaBlend(0u, 0u, 1u, 1u, 1u, 0u);
                }
                else
                    return;
                (void)Axl_SetRasterTextureState_C04711(kTexture, 0);
                Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, alpha);
                Axl_SetRect(0, 0, 200, 100);
                Axl_SetRecordCorners4_2cf4a0(0x00ffffffu, 0.0f, 0.0f, 640.0f, 480.0f);
                (void)Axl_CopyRecordTail_C04798();
                if (state == 4)
                    (void)Gs_SetAlphaPreset(0u, 0u);
            }
            (void)Axl_ReleaseTexture_C04692(gptr<void>(kTexture));
            put32(kSelf + 0xc8u, 0u);
        }

        void pictureCases(Env &env)
        {
            int index = 0;
            for (const int32_t state : {0, 1, 2, 4, 5, 6})
                for (const uint32_t flags : {1u, 2u})
                {
                    const bool guest = (index++ & 1) == 0;
                    same(env, [&] { seedPicture(state, flags); }, [&] {
                        invoke<&Game_DrawPictureChange_C03380>(env, guest, kAddr_Game_DrawPictureChange_C03380,
                                                               gptr<void>(kSelf));
                    }, [&] {
                        if ((flags & 1u) != 0u)
                            modelPicture(state);
                    }, __LINE__);
                    const bool released = flags == 1u && (state == 1 || state == 4 || state == 5);
                    GA2T_CHECK(get32(kSelf + 0xc8u) == (released ? 0u : kTexture));
                    GA2T_CHECK(packetUsed() == released);
                }
        }

        // ------------------------------------------------------------------------------------------------ C07017
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kMarker = 0x00666000u, kDesc = 0x00667000u, kManager = 0x00668000u, kGrid = 0x00669000u;
        struct Mark
        {
            uint32_t state, kind, unit, shown;
            int32_t life;
            bool hit;
            float cx, cy;
        };

        void seedMarker(const Mark &c)
        {
            std::memset(mem(kSelf), 0, 0x200u);
            std::memset(mem(kGame), 0, 0x800u);
            std::memset(mem(kMarker), 0, 0x80u);
            std::memset(mem(kDesc), 0, 0x100u);
            std::memset(mem(kGrid), 0, 0x800u);
            std::memset(mem(kUnit), 0, 0x400u);
            put32(kGamePtr, kGame);
            put32(kGame + 0x448u, c.state);
            put32(kGame + 0x458u, kManager);
            put32(kGame + 0x514u, kSpare);
            put32(kSpare + 8u, c.kind);
            put32(kGame + 0x510u, kGrid);
            put32(kGame + 0x174u + 4u * 3u, c.unit);
            put32(kSelf + 0x60u, kMarker);
            put32(kSelf + 0x64u, 1u);
            put32(kSelf + 0x78u, 0xaa112233u);
            put32(kSelf + 0x7cu, 0xbb445566u);
            put32(kSelf + 0x80u, 3u);
            put32(kUnit + 0x364u, c.shown);
            put32(kUnit + 0x1d0u, static_cast<uint32_t>(c.life));
            putF(kUnit + 0x1a0u, c.cx);
            putF(kUnit + 0x1a4u, c.cy);
            put32(kMapPtr, kMap);
            put32(kMap + 0xcu, kMap + 0x100u);
            put32(kMap + 0x100u + 4u * c.state, kPlace);
            put32(kPlace, 0u);
            put32(kPlace + 8u, 0u);
            // the grid cell of (0, 0): 16 x 16, column 1, row 1, a list of one triangle (or none)
            put32(kGrid + 4u, 16u);
            put32(kGrid + 8u, 16u);
            put32(kGrid + 0x14u, kGrid + 0x100u);
            put32(kGrid + 0x104u, kGrid + 0x200u);
            put32(kGrid + 0x20cu, kGrid + 0x300u); // cell (1,1): +4 is the list
            put32(kGrid + 0x300u, c.hit ? kGrid + 0x340u : kGrid + 0x300u);
            put32(kGrid + 0x340u, kGrid + 0x300u);
            put32(kGrid + 0x348u, kGrid + 0x380u);
            putQ(kGrid + 0x380u, -10.0f, 0.0f, -10.0f, 0.0f);
            putQ(kGrid + 0x390u, 10.0f, 0.0f, -10.0f, 0.0f);
            putQ(kGrid + 0x3a0u, 0.0f, 0.0f, 10.0f, 0.0f);
            put32(kGrid + 0x38cu, 0x1234u);
            put32(kMarker + 8u, 2u); // a point node
            put32(kMarker + 0x28u, kDesc);
            put32(kData_Obj_PointTables_t190 + 0x30u, 1u); // kind 0 wants one point: a count of 0 draws nothing
            put32(kDesc + 4u, 0u);
            put32(kDesc + 0xcu, 0u);
            put32(kDesc + 0x10u, kDesc + 0x80u);
            put32(kDesc + 0x14u, kDesc + 0xc0u);
        }

        void modelMarker(const Mark &c)
        {
            const auto hide = [] { (void)Cg_SetVisible(gptr<void>(kManager), gptr<void>(kMarker), 0); };
            if (c.state == 0u)
            {
                if (c.kind >= 11u)
                    return;
                if (c.kind == 2u && c.unit != 0u && c.shown != 0u && c.life > 0)
                {
                    const uint32_t colour = c.hit ? 0x00112233u : 0x00445566u, solid = colour | 0x80000000u;
                    const uint32_t data = Cg_GetData(gptr<void>(kManager), gptr<void>(kMarker),
                                                     gptr<uint32_t>(kScratch)).addr;
                    put32(data + 0x14u, colour);
                    put32(data + 0x50u, solid);
                    put32(data + 0x8u, colour);
                    for (const uint32_t at : {0x20u, 0x2cu, 0x38u, 0x44u})
                        put32(data + at, solid);
                    Common_FlipAndDrawPoints_C00584(kManager, kMarker, static_cast<int32_t>(get32(kScratch)));
                    Game_PlaceMarker_C07016(gptr<void>(kSelf), 320.0f, 240.0f, c.cx < -1727.0f ? -1727.0f : c.cx,
                                            c.cy < -1807.0f ? -1807.0f : c.cy, -32.0f);
                    return;
                }
            }
            hide();
        }

        void markerCases(Env &env)
        {
            const Mark cases[] = {
                {0u, 2u, kUnit, 1u, 5, true, 10.0f, 20.0f},     {0u, 2u, kUnit, 1u, 5, false, 10.0f, 20.0f},
                {0u, 2u, kUnit, 1u, 1, true, -5000.0f, 20.0f},  {0u, 2u, kUnit, 1u, 1, false, 10.0f, -5000.0f},
                {0u, 2u, 0u, 1u, 5, true, 10.0f, 20.0f},        {0u, 2u, kUnit, 0u, 5, true, 10.0f, 20.0f},
                {0u, 2u, kUnit, 1u, 0, true, 10.0f, 20.0f},     {0u, 2u, kUnit, 1u, -1, true, 10.0f, 20.0f},
                {0u, 1u, kUnit, 1u, 5, true, 10.0f, 20.0f},     {0u, 10u, kUnit, 1u, 5, true, 10.0f, 20.0f},
                {0u, 11u, kUnit, 1u, 5, true, 10.0f, 20.0f},    {0u, 0xffffffffu, kUnit, 1u, 5, true, 10.0f, 20.0f},
                {1u, 2u, kUnit, 1u, 5, true, 10.0f, 20.0f},     {1u, 11u, kUnit, 1u, 5, true, 10.0f, 20.0f},
            };
            int index = 0;
            for (const Mark &c : cases)
            {
                const bool guest = (index++ & 1) == 0;
                same(env, [&] { seedMarker(c); }, [&] {
                    invoke<&Game_UpdateUnitMarker_C07017>(env, guest, kAddr_Game_UpdateUnitMarker_C07017,
                                                          gptr<void>(kSelf));
                }, [&] { modelMarker(c); }, __LINE__);
                if (c.state == 0u && c.kind == 2u && c.unit != 0u && c.shown != 0u && c.life > 0)
                    GA2T_CHECK(get32(kDesc + 0x1cu + 0x14u) == (c.hit ? 0x00112233u : 0x00445566u));
                else
                    GA2T_CHECK(get32(kDesc + 0x1cu + 0x14u) == 0u);
            }
        }
#endif

        // ------------------------------------------------------------------------------------------ C02256, C02302
        uint32_t objectAt(uint32_t i) { return kObjects + 0x400u * i; }
        uint32_t nodeAt(uint32_t i) { return objectAt(i) + 0x300u; }

        // A model object whose motion step writes its matrix +0x90 into the clump node's matrix at +0x70.
        void seedObject(uint32_t i)
        {
            const uint32_t o = objectAt(i);
            std::memset(mem(o), 0, 0x400u);
            put32(o + 0x24u, o + 0x200u);
            put32(o + 0x200u, o + 0x210u);
            put32(o + 0x214u, o + 0x220u); // object + 4: the clump
            put32(o + 0x22cu, nodeAt(i));
            put32(o + 0x44u, o + 0x230u);
            put32(o + 0x230u, o + 0x240u);
            put32(o + 0x244u, 0xffffffffu); // no animation
            putQ(nodeAt(i) + 0x30u, 1.0f, 0.0f, 0.0f, 0.0f);
            putQ(nodeAt(i) + 0x40u, 0.0f, 1.0f, 0.0f, 0.0f);
            putQ(nodeAt(i) + 0x50u, 0.0f, 0.0f, 1.0f, 0.0f);
            putQ(nodeAt(i) + 0x60u, 0.0f, 0.0f, 0.0f, 1.0f);
            for (uint32_t k = 0; k < 8u; ++k)
                putF(o + 0x70u + 4u * k, 0.25f * static_cast<float>(k));
        }

        void seedPlace(uint32_t state)
        {
            put32(kGamePtr, kGame);
            std::memset(mem(kGame), 0, 0x800u);
            put32(kGame + kState, state);
            put32(kMapPtr, kMap);
            put32(kMap + 0xcu, kMap + 0x100u);
            put32(kMap + 0x100u + 4u * state, kPlace);
            std::memset(mem(kPlace), 0, 0x100u);
        }

        void placeCases(Env &env)
        {
            int index = 0;
            for (const uint32_t state : {0u, 2u})
                for (const float dt : {0.0f, 1.0f})
                {
                    const bool guest = (index++ & 1) == 0;
                    const auto seed = [&] {
                        seedPlace(state);
                        putQ(kPlace, 300.0f, -20.0f, 50.0f, 9.0f);
                        std::memset(mem(kSelf), 0, 0x100u);
                        for (uint32_t i = 0; i < 9u; ++i)
                        {
                            seedObject(i);
                            put32(kSelf + 0x60u + 4u * i, i == 4u ? 0u : objectAt(i));
                        }
                    };
                    same(env, seed, [&] {
                        invoke<&Game_PlaceMapModels_C02256>(env, guest, kAddr_Game_PlaceMapModels_C02256,
                                                            gptr<void>(kSelf), dt);
                    }, [&] {
                        for (uint32_t i = 0; i < 9u; ++i)
                        {
                            if (i == 4u)
                                continue;
                            const uint32_t o = objectAt(i);
                            putF(o + 0x70u, 300.0f);
                            putF(o + 0x74u, -20.0f);
                            putF(o + 0x78u, 50.0f);
                            if (state == 0u)
                            {
                                putF(o + 0x88u, 300.0f * 0x1.47ae14p-7f);
                                putF(o + 0x80u, -50.0f * 0x1.47ae14p-7f);
                            }
                            else
                            {
                                put32(o + 0x80u, 0u);
                                put32(o + 0x84u, 0u);
                                put32(o + 0x88u, 0u);
                            }
                            Common_UpdateModelMotion_C00398(gptr<void>(o), dt);
                        }
                    }, __LINE__);
                }
        }

        struct Drift
        {
            uint32_t state, cell;
            float x, level, plane, dt;
        };

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kGrid510 = 0x510u, kCells = 0x24u, kPlanes = 0x460u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kGrid510 = 0x5c0u, kCells = 0x2cu, kPlanes = 0x510u;
#else
        constexpr uint32_t kGrid510 = 0x520u, kCells = 0x2cu, kPlanes = 0x470u;
#endif

        void seedDrift(const Drift &c)
        {
            constexpr uint32_t grid = 0x00669000u;
            seedPlace(c.state);
            putQ(kPlace, 100.0f, 200.0f, 300.0f, 1.0f);
            // the inverse of this rigid matrix maps p to (p.y - 2, p.z - 3, p.x - 1)
            putQ(kPlace + 0x20u, 0.0f, 1.0f, 0.0f, 0.0f);
            putQ(kPlace + 0x30u, 0.0f, 0.0f, 1.0f, 0.0f);
            putQ(kPlace + 0x40u, 1.0f, 0.0f, 0.0f, 0.0f);
            putQ(kPlace + 0x50u, 1.0f, 2.0f, 3.0f, 1.0f);
            for (uint32_t k = 0; k < 16u; ++k)
                putF(kPlace + 0x60u + 4u * k, 1000.0f + static_cast<float>(k));
            putF(kPlace + 0xbcu, 30.0f);
            put32(kGame + kGrid510, grid);
            std::memset(mem(grid), 0, 0x400u);
            put32(grid + 4u, 64u);
            put32(grid + 8u, 64u);
            put32(grid + kCells, grid + 0x100u);
            for (uint32_t k = 0; k < 8u; ++k)
                put32(grid + 0x100u + 4u * k, grid + 0x200u);
            for (uint32_t k = 0; k < 8u; ++k)
                put32(grid + 0x200u + 4u * k, c.cell);
            putF(kGame + kPlanes, c.plane);
            std::memset(mem(kSelf), 0, 0x100u);
            seedObject(0u);
            const uint32_t o = objectAt(0u);
            put32(kSelf + 0x60u, o);
            putF(o + 0x70u, 100.0f + c.x);
            putF(o + 0x74u, 200.0f);
            putF(o + 0x78u, 300.0f);
            putF(o + 0xd4u, c.level);
            put32(o + 0xdcu, 1u); // the motion step keeps the matrix at +0x90
            put32(kData_RandomIndex, 5u);
            for (uint32_t i = 0; i < 0x209u; ++i)
                put32(kData_RandomState + 4u * i, 0x1234567u * (i + 3u));
        }

        void modelDrift(const Drift &c)
        {
            const uint32_t o = objectAt(0u);
            if (c.state == 0u)
            {
                put32(o + 0xd0u, 0u);
                Common_UpdateModelMotion_C00398(gptr<void>(o), c.dt);
                return;
            }
            put32(o + 0xd0u, 1u);
            // inside the planes: (x + 100) * plane <= 2000 (the plane only has an x part); near: |x| <= 400
            const bool gone = c.cell == 0u || (100.0f + c.x) * c.plane > 2000.0f || c.x * c.x > 160000.0f;
            float level = c.level;
            if (gone)
            {
                if (level > 0.0f)
                {
                    level = level - c.dt / 0x1.333332p-2f;
                    if (level < 0.0f)
                        level = 0.0f;
                }
            }
            else if (level < 1.0f)
            {
                level = level + c.dt / 0x1.333332p-2f;
                if (level > 1.0f)
                    level = 1.0f;
            }
            putF(o + 0xd4u, level);
            if (c.cell != 0u)
            {
                if (level == 0.0f)
                {
                    const auto random = [] { return static_cast<float>(static_cast<int32_t>(Common_RandomNext31())); };
                    float p[3];
                    p[0] = random() * 640.0f / 2147483520.0f - 320.0f;
                    p[1] = random() * 480.0f / 2147483520.0f - 240.0f;
                    p[2] = 30.0f;
                    const float length = std::sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
                    const float scale = ::ga2::fdivS(random() * 200.0f / 2147483520.0f + 200.0f, length);
                    for (float &v : p)
                        v = v * scale;
                    putF(o + 0x70u, p[1] - 2.0f);
                    putF(o + 0x74u, p[2] - 3.0f);
                    putF(o + 0x78u, p[0] - 1.0f);
                }
                std::memcpy(mem(o + 0x90u), mem(kPlace + 0x60u), 0x40u);
                for (uint32_t k = 0; k < 3u; ++k)
                    put32(o + 0xc0u + 4u * k, get32(o + 0x70u + 4u * k));
            }
            Common_UpdateModelMotion_C00398(gptr<void>(o), c.dt);
        }

        void driftCases(Env &env)
        {
            const Drift cases[] = {
                {0u, 1u, 5.0f, 0.5f, 0.0f, 0.1f},   {2u, 0u, 5.0f, 0.5f, 0.0f, 0.1f},
                {2u, 0u, 5.0f, 0.1f, 0.0f, 0.1f},   {2u, 0u, 5.0f, 0.0f, 0.0f, 0.1f},
                {2u, 1u, 5.0f, 0.5f, 0.0f, 0.1f},   {2u, 1u, 5.0f, 0.9f, 0.0f, 0.1f},
                {2u, 1u, 5.0f, 1.0f, 0.0f, 0.1f},   {2u, 1u, 5.0f, 2.0f, 0.0f, 0.1f},
                {2u, 1u, 400.0f, 0.5f, 0.0f, 0.1f}, {2u, 1u, 401.0f, 0.5f, 0.0f, 0.1f},
                {2u, 1u, 300.0f, 0.5f, 10.0f, 0.1f}, {2u, 1u, 100.0f, 0.5f, 10.0f, 0.1f},
                {2u, 1u, 401.0f, 0.0f, 0.0f, 0.1f}, {2u, 1u, 401.0f, 0.2f, 0.0f, 0.1f},
                {2u, 1u, 5.0f, 0.0f, 0.0f, 0.0f},
            };
            int index = 0;
            for (const Drift &c : cases)
            {
                const bool guest = (index++ & 1) == 0;
                same(env, [&] { seedDrift(c); }, [&] {
                    invoke<&Game_StepDriftingModel_C02302>(env, guest, kAddr_Game_StepDriftingModel_C02302,
                                                           gptr<void>(kSelf), c.dt);
                }, [&] { modelDrift(c); }, __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------------ C01828
        struct Flip
        {
            uint32_t mode, wanted, mark;
            float left, dt;
        };

        void seedFlip(const Flip &c)
        {
            openPacket();
            put32(kData_AxlBss - 0x2dd0u, 0u);
            seedTexture(kTexture, 200u, 100u);
            for (uint32_t i = 0; i < 0x209u; ++i)
                put32(kData_RandomState + 4u * i, 0x1234567u * (i + 3u));
            put32(kData_RandomIndex, 0x206u);
            AxlFixedMemPool_Init(gptr<void>(kData_TexPool), 0x00a90000u, 0x60 * 4, 0x60);
            put32(kData_TexList, kData_TexList);
            put32(kData_TexList + 4u, kData_TexList);
            const uint32_t state = Axl_GetStateMember().addr;
            put32(state + 4u, 0u);
            put32(state + 0x14u, 2u);
            put32(state + 0x18u, 640u);
            put32(state + 0x1cu, 448u);
            put32(state + 0x20u, 0x8cu);
            put32(state + 0x28u, 0x118u);
            Axl_SetSlotHeader(11u, 22u);
            std::memset(mem(kSelf), 0, 0x200u);
            put32(kSelf + 0x160u, c.mode);
            put32(kSelf + 0x164u, c.wanted);
            put32(kSelf + 0x168u, c.mark);
            put32(kSelf + 0x180u, 2u);
            put32(kSelf + 0x16cu, 40u);
            put32(kSelf + 0x170u, 90u);
            putF(kSelf + 0x184u, c.left);
        }

        void modelFlip(const Flip &c)
        {
            put32(kSelf + 0x160u, c.wanted);
            uint32_t mark = c.mode != c.wanted ? 1u : c.mark;
            put32(kSelf + 0x168u, mark);
            if (c.wanted == 0u)
            {
                if (mark != 0u)
                {
                    Axl_SetSlotHeader(0u, 0u);
                    put32(kSelf + 0x168u, 0u);
                }
                return;
            }
            if (c.wanted != 1u)
                return;
            if (mark != 0u)
            {
                const int32_t count = static_cast<int32_t>(Common_RandomNext31()) % 3 + 3;
                put32(kSelf + 0x180u, static_cast<uint32_t>(count));
                for (int32_t i = 0; i < count; ++i)
                    put32(kSelf + 0x16cu + 4u * static_cast<uint32_t>(i),
                          static_cast<uint32_t>(static_cast<int32_t>(Common_RandomNext31()) % 480));
                put32(kSelf + 0x168u, 0u);
            }
            Game_DrawJitterSnapshot_C01614(gptr<int32_t>(kSelf + 0x16cu),
                                           static_cast<int32_t>(get32(kSelf + 0x180u)));
            const float left = c.left - c.dt;
            putF(kSelf + 0x184u, left);
            if (left <= 0.0f)
            {
                putF(kSelf + 0x184u, 0.0f);
                Game_ClearWords184And164_C01832(gptr<void>(kSelf));
            }
        }

        void flipCases(Env &env)
        {
            const Flip cases[] = {
                {1u, 0u, 0u, 5.0f, 1.0f}, {0u, 0u, 1u, 5.0f, 1.0f}, {0u, 0u, 0u, 5.0f, 1.0f},
                {0u, 1u, 0u, 5.0f, 1.0f}, {1u, 1u, 0u, 5.0f, 1.0f}, {1u, 1u, 1u, 5.0f, 1.0f},
                {1u, 1u, 0u, 1.0f, 1.0f}, {1u, 1u, 0u, 0.5f, 1.0f}, {0u, 2u, 0u, 5.0f, 1.0f},
                {2u, 2u, 1u, 0.5f, 1.0f},
            };
            int index = 0;
            for (const Flip &c : cases)
            {
                const bool guest = (index++ & 1) == 0;
                same(env, [&] { seedFlip(c); }, [&] {
                    invoke<&CSLGEffectFlip_vfn_2>(env, guest, kAddr_CSLGEffectFlip_vfn_2, gptr<void>(kSelf), c.dt);
                }, [&] { modelFlip(c); }, __LINE__);
            }
        }
    }

    int runW211Scene()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        backgroundCases(env);
        pictureCases(env);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        markerCases(env);
#endif
        placeCases(env);
        driftCases(env);
        flipCases(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW211Scene);
}
GA2_END_DISC_NS
