// t213: the line effect (C03000), the beam effect (C03026) and the ranged beam (C02360). The inputs are chosen so
// that the geometry is exact: the line or beam runs along x, the camera sits straight above (+y), so the side vector is
// along z.
#include "ga2gen.h"

#include "w_t213_support.h"

#include <bit>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t213test;

    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kLine = 0x001c1ab0u, kBeam = 0x001c4e80u, kRanged = 0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kLine = 0x001c60b0u, kBeam = 0x001c9550u, kRanged = 0x0019e0a0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kLine = 0x001c3550u, kBeam = 0x001c6920u, kRanged = 0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kLine = 0x001cd6a0u, kBeam = 0x001d0ba0u, kRanged = 0x001a3560u;
#else
        constexpr uint32_t kLine = 0x001c6c48u, kBeam = 0x001ca0e8u, kRanged = 0x0019ec28u;
#endif
        constexpr uint32_t kM = kScratch;
        constexpr float kUnit = std::bit_cast<float>(0x3a83126eu);

        void seedLine(uint32_t flag, float time)
        {
            put32(kGame + kFlagAt, flag);
            put32(kSelf + 0x64u, kHolder);
            putF(kHolder + 8u + 0x10u, 2.0f);
            putF(kSelf + 0x84u, time);
            put3(kSelf + 0x68u, 1000.0f, 0.0f, 3000.0f);
            put3(kSelf + 0x74u, flag != 0u ? 1010.0f : 2000.0f, 0.0f, flag != 0u ? 3000.0f : 4000.0f);
            put3(kCamera + 0x200u, 1000.0f, 20.0f, 3000.0f);
            uvTable(kData_Tbl_LineUv_t213);
            put32(kImages + kLineImage, kTexA);
        }

        void lineFlat(float time, float alpha)
        {
            same([time] { seedLine(0u, time); }, draws<&Game_DrawLineEffect_C03000>(kLine), [alpha] {
                (void)Gs_SetAlphaPreset(0u, 1u);
                effectState(0u, kM);
                Axl_ClearFlag(2);
                Axl_SetFlag(4);
                Axl_BeginPrimitive_C04761(2u);
                Axl_SetVec4(0.0f, alpha * 0.5f, alpha, alpha);
                point(1000.0f * kUnit, 0.0f, 3000.0f * kUnit);
                point(2000.0f * kUnit, 0.0f, 4000.0f * kUnit);
                (void)Axl_CountAndFlush_C04764();
                restore();
            });
        }

        // the textured line: half width = fade(10) * 0.5 along +z
        void lineQuad(float time, float half)
        {
            same([time] { seedLine(1u, time); }, draws<&Game_DrawLineEffect_C03000>(kLine), [half] {
                (void)Gs_SetAlphaPreset(0u, 1u);
                effectState(1u, kM);
                Axl_SetFlag(2);
                Axl_SetFlag(4);
                (void)Axl_SetRasterTextureState_C04711(uint64_t{kTexA}, 0);
                (void)Gs_SetFrameMask(0u, 0u);
                Axl_BeginPrimitive_C04761(0x13u);
                const float corners[4][3] = {{1000.0f, 0.0f, 3000.0f + half},
                                             {1000.0f, 0.0f, 3000.0f - half},
                                             {1010.0f, 0.0f, 3000.0f + half},
                                             {1010.0f, 0.0f, 3000.0f - half}};
                quad(corners, 80.0f);
                (void)Axl_CountAndFlush_C04764();
                (void)Gs_SetFrameMask(0u, 0x00ff00ffu);
                restore();
            });
        }

        void seedBeam(uint32_t flag, uint32_t kind, uint32_t object)
        {
            put32(kGame + kFlagAt, flag);
            put32(kSelf + 0x64u, object);
            put32(kSelf + 0x94u, kOwner);
            put32(kOwner + 0x168u, kind);
            put3(kSelf + 0x6cu, 1000.0f, 0.0f, 3000.0f);
            put3(kSelf + 0x78u, 1030.0f, 0.0f, 3000.0f);
            put3(kCamera + 0x200u, 1030.0f, 20.0f, 3000.0f);
            uvTable(kData_Tbl_BeamUv_t213);
            put32(kImages + kBeamImage, kTexB);
        }

        // the listing's compare: `addiu a0, zero, 0x37`, on eigou-1 0x41
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBluish = 0x41u;
#else
        constexpr uint32_t kBluish = 0x37u;
#endif
        void beamColor(uint32_t kind, float alpha)
        {
            if (kind == kBluish)
                Axl_SetVec4(123.0f, 252.0f, 255.0f, alpha);
            else
                Axl_SetVec4(255.0f, 200.0f, 4.0f, alpha);
        }

        void beamCases(uint32_t kind)
        {
            same([kind] { seedBeam(0u, kind, 0u); }, draws<&Game_DrawBeamEffect_C03026>(kBeam), [kind] {
                effectState(0u, kM);
                Axl_ClearFlag(2);
                Axl_ClearFlag(4);
                Axl_BeginPrimitive_C04761(1u);
                beamColor(kind, 255.0f);
                point(1030.0f * kUnit, 0.0f, 3000.0f * kUnit);
                (void)Axl_CountAndFlush_C04764(); // and no restore
            });
            // no model: 15 units back from the head, half width 1.5
            same([kind] { seedBeam(1u, kind, 0u); }, draws<&Game_DrawBeamEffect_C03026>(kBeam), [kind] {
                (void)Gs_SetAlphaPreset(0u, 1u);
                effectState(0u, kM);
                Axl_SetFlag(2);
                Axl_SetFlag(4);
                (void)Axl_SetRasterTextureState_C04711(uint64_t{kTexB}, 0);
                Axl_BeginPrimitive_C04761(0x13u);
                const float corners[4][3] = {{1030.0f, 0.0f, 3001.5f},
                                             {1030.0f, 0.0f, 2998.5f},
                                             {1015.0f, 0.0f, 3001.5f},
                                             {1015.0f, 0.0f, 2998.5f}};
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    Axl_SetVec2Slot(0.25f * static_cast<float>(i), 0.25f * static_cast<float>(i) + 0.125f, 0u);
                    beamColor(kind, i < 2u ? 255.0f : 0.0f);
                    point(corners[i][0], corners[i][1], corners[i][2]);
                }
                (void)Axl_CountAndFlush_C04764();
                restore();
            });
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kOtherBlock = 0x2cu;
#else
        constexpr uint32_t kOtherBlock = 0x28u;
#endif
        // `range` is what the block the case selects holds; `preset` is a static already taken (0: none)
        void seedRanged(uint32_t flag, float range, float preset, bool hit)
        {
            put32(kGame + kFlagAt, flag);
            put32(kSelf + 0x64u, kBlock);
            put3(kSelf + 0x68u, 1000.0f, 0.0f, 3000.0f);
            put3(kSelf + 0x74u, 1200.0f, 0.0f, 3000.0f);
            put3(kCamera + 0x200u, 1200.0f, 20.0f, 3000.0f);
            putF(kBlock + 0xcu + 0x10u, hit ? 1.0f : range);
            putF(kBlock + kOtherBlock + 0x10u, hit ? range : 1.0f);
            if (hit)
            {
                put32(kSelf + 0x90u, kOwner);
                slotHit(kOwner);
            }
            put32(kData_Word_BeamRangeSet_t213, preset != 0.0f ? 1u : 0u);
            putF(kData_Static_BeamRange_t213, preset);
            put32(kBlock + 8u, 1u); // the object kind that picks the image
            put32(kData_Tbl_BeamImageIndex_t213 + 4u, 1u);
            uvTable(kData_Tbl_RangedBeamUv_t213);
        }

        void rangedQuad()
        {
            (void)Axl_SetRasterTextureState_C04711(uint64_t{kTexB}, 0);
            Axl_BeginPrimitive_C04761(0x13u);
            const float corners[4][3] = {{1200.0f, 0.0f, 3001.5f},
                                         {1200.0f, 0.0f, 2998.5f},
                                         {1100.0f, 0.0f, 3001.5f},
                                         {1100.0f, 0.0f, 2998.5f}};
            quad(corners, 255.0f);
            (void)Axl_CountAndFlush_C04764();
            restore();
        }

        void rangedStart()
        {
            (void)Gs_SetAlphaPreset(0u, 1u);
            effectState(0u, kM);
            Axl_SetFlag(2);
            Axl_SetFlag(4);
        }

        void rangedCases()
        {
            // flat: head and the point 100 back, coordinates times 0.001, no restore
            same([] { seedRanged(0u, 50.0f, 0.0f, false); }, draws<&Game_DrawRangedBeam_C02360>(kRanged), [] {
                effectState(0u, kM);
                Axl_ClearFlag(2);
                Axl_ClearFlag(4);
                Axl_BeginPrimitive_C04761(2u);
                Axl_SetVec4(255.0f, 255.0f, 200.0f, 255.0f);
                point(1200.0f * kUnit, 0.0f, 3000.0f * kUnit);
                point(1100.0f * kUnit, 0.0f, 3000.0f * kUnit);
                (void)Axl_CountAndFlush_C04764();
            });
            for (const bool hit : {false, true})
            {
                // within range: the static is taken from the selected block
                same([hit] { seedRanged(1u, 50.0f, 0.0f, hit); }, draws<&Game_DrawRangedBeam_C02360>(kRanged), [] {
                    rangedStart();
                    put32(kData_Word_BeamRangeSet_t213, 1u);
                    putF(kData_Static_BeamRange_t213, 50.0f);
                    rangedQuad();
                });
            }
            // too far (20 > 10): returns with the state left as it is
            same([] { seedRanged(1u, 10.0f, 0.0f, false); }, draws<&Game_DrawRangedBeam_C02360>(kRanged), [] {
                rangedStart();
                put32(kData_Word_BeamRangeSet_t213, 1u);
                putF(kData_Static_BeamRange_t213, 10.0f);
            });
            // exactly at the range still draws; a static already taken is kept
            same([] { seedRanged(1u, 1.0f, 20.0f, false); }, draws<&Game_DrawRangedBeam_C02360>(kRanged), [] {
                rangedStart();
                rangedQuad();
            });
        }
#endif
    }

    int runW213Lines()
    {
        const int before = counters().failures;
        const float span = std::bit_cast<float>(0x3dccccccu);
        lineFlat(1.0f, 255.0f);
        lineFlat(0.05f, 0.05f / span * 255.0f);
        lineFlat(1.95f, (1.95f - (2.0f - span)) / span * 255.0f);
        lineQuad(1.0f, 5.0f);
        beamCases(0x37u);
        beamCases(0x38u);
        beamCases(0x41u);
        // with a model: its clump is placed and both atomics are rendered; no primitive
        same([] { seedBeam(1u, 1u, kModel); }, draws<&Game_DrawBeamEffect_C03026>(kBeam), [] {
            (void)Gs_SetAlphaPreset(0u, 1u);
            effectState(1u, kM);
            Axl_SetFlag(2);
            Axl_SetFlag(4);
            (void)EffectModelClumpUpdateFrame(uint64_t{kClump}, gptr<float>(kModel + 0x10u));
            (void)AxlAtomicRender(uint64_t{kAtomics});
            (void)AxlAtomicRender(uint64_t{kAtomics + 0x40u});
            restore();
        });
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        rangedCases();
#else
        (void)kRanged;
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW213Lines);
}
GA2_END_DISC_NS
