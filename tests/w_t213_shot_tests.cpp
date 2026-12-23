// t213: the shot effect (C03145, C07080) and the sprite effect (C02377). The camera matrices are identities (but for
// the shot's third row) so the expected matrices can be written out.
#include "ga2gen.h"

#include "w_t213_support.h"

#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t213test;

    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kShot = 0x001b4710u, kSprite = 0x001944e0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kShot = 0x001db8e8u, kSprite = 0x001a2370u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kShot = 0x001b61b0u, kSprite = 0x00195f80u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kShot = 0x001e3270u, kSprite = 0x001a78c8u;
#else
        constexpr uint32_t kShot = 0x001dc480u, kSprite = 0x001a2ef8u;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr auto kShotFn = &Game_DrawShotEffect_C07080;
        constexpr bool kWholeScale = true; // all three diagonals follow the size
        constexpr uint32_t kSize = 0x20u, kMode = 0x5cu, kAngle = 0x58u, kStart = 0x48u, kTime = 0x4cu, kSlot = 0x50u;
#else
        constexpr auto kShotFn = &Game_DrawShotEffect_C03145;
        constexpr bool kWholeScale = false;
        constexpr uint32_t kSize = 0x60u, kMode = 0x9cu, kAngle = 0x98u, kStart = 0x88u, kTime = 0x8cu, kSlot = 0x90u;
#endif
        constexpr uint32_t kM = kScratch, kVec = kScratch + 0x100u;
        // 0.001 as the listing loads it
        inline float unit()
        {
            uint32_t bits = 0x3a83126eu;
            float v;
            std::memcpy(&v, &bits, 4);
            return v;
        }

        struct Shot
        {
            uint32_t flag = 1u, stored = 5u, enable = 1u, second = 1u;
            float time = 0.0f, size = 2.0f, detail = 1.0f;
        };

        void seedShot(const Shot &s)
        {
            put32(kGame + kFlagAt, s.flag);
            put32(kSelf + 0x104u, s.enable);
            putF(kSelf + 0x70u, s.time);
            putF(kSelf + 0x120u, s.size);
            put32(kSelf + 0x12cu, s.stored);
            put32(kSelf + 0x64u, kModel);
            put32(kSelf + 0x68u, s.second != 0u ? kModel2 : 0u);
            identity(kSelf + 0xb0u);
            put3(kSelf + 0x80u, 7.0f, 8.0f, 9.0f);
            put3(kSelf + 0xd0u, 1.0f, 2.0f, 3.0f);
            putF(kSelf + 0xdcu, 4.0f);
            putF(kSelf + 0x124u, 2.0f);
            putF(kData_Float_ShotDetail_t213, s.detail);
            put32(kSizes + 0x40u, 1u); // the second node is skipped
            put32(kSizes, 0u);
        }

        void modelShot(const Shot &s)
        {
            if (s.stored != s.flag)
            {
                identity(kModel + 0x10u);
                if (s.flag == 0u)
                {
                    const float depth = s.size * unit();
                    diagonal(kModel + 0x10u, kWholeScale ? depth : unit(), kWholeScale ? depth : unit(), depth);
                    put3(kModel + 0x40u, 7.0f * unit(), 0.0f, 9.0f * unit());
                }
                else
                {
                    diagonal(kModel + 0x10u, kWholeScale ? s.size : 1.0f, kWholeScale ? s.size : 1.0f, s.size);
                    sceVu0TransMatrix(gptr<float>(kModel + 0x10u), gptr<float>(kModel + 0x10u),
                                      gptr<float>(kSelf + 0x80u));
                }
                // the camera matrix at self+0xb0 has its third row at self+0xd0, which is also the second model's offset
                // (lq 0x70 of the block at self+0x60), so the model's z row comes out as its z scale times (1, 2, 3, 4)
                const float depth = getF(kModel + 0x38u);
                for (uint32_t i = 0; i < 4u; ++i)
                    putF(kModel + 0x30u + 4u * i, depth * static_cast<float>(i + 1u));
                EffectModelAnimUpdate(gptr<void>(kModel), 0.0f);
                Common_UpdateObjectFrames(gptr<void>(kModel));
                if (s.second != 0u)
                {
                    identity(kModel2 + 0x10u);
                    // offset (1,2,3,4) * (2 * 25), then xyz plus the position
                    put3(kVec, 57.0f, 108.0f, 159.0f);
                    putF(kVec + 0xcu, 200.0f);
                    sceVu0TransMatrix(gptr<float>(kModel2 + 0x10u), gptr<float>(kModel2 + 0x10u), gptr<float>(kVec));
                    if (s.flag == 0u)
                    {
                        const float x = getF(kModel2 + 0x40u) * unit(), z = getF(kModel2 + 0x48u) * unit();
                        put3(kModel2 + 0x40u, x, 0.0f, z);
                    }
                    EffectModelAnimUpdate(gptr<void>(kModel2), 0.0f);
                    Common_UpdateObjectFrames(gptr<void>(kModel2));
                }
                put32(kSelf + 0x12cu, s.flag);
            }
            (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
            (void)Gs_SetAlphaPreset(0u, 1u);
            AxlPlgSetPlugInID(1u);
            (void)Gs_SetZState(6u, 0u);
            (void)Gs_SetZState(5u, 0u);
            (void)Gs_SetZState(4u, 1u);
            (void)Axl_SetRenderParam7_C04746(uint64_t{kParam});
            identity(kM);
            AxlAddMatrix(1u, gptr<float>(kM));
            Axl_SetFlag(1);
            Axl_ClearFlag(3);
            Axl_ClearFlag(5);
            Axl_ClearFlag(6);
            Axl_ClearFlag(7);
            Axl_ClearFlag(8);
            Axl_SetFlag(4);
            Axl_SetFlag(2);
            const auto render = [] {
                (void)AxlAtomicRender(uint64_t{kAtomics});
                (void)AxlAtomicRender(uint64_t{kAtomics + 0x40u});
            };
            if (s.detail < 2.0f)
            {
                (void)EffectModelClumpUpdateFrame(uint64_t{kClump}, gptr<float>(kModel + 0x10u));
                render();
            }
            if (s.second != 0u)
            {
                (void)EffectModelClumpUpdateFrame(uint64_t{kClump}, gptr<float>(kModel2 + 0x10u));
                float x = 2.0f * s.size, y = 4.0f * s.size, z = 8.0f * s.size;
                if (s.flag == 0u)
                {
                    x *= unit();
                    y *= unit();
                    z *= unit();
                }
                const float tx = getF(kData + 0xa0u), ty = getF(kData + 0xa4u), tz = getF(kData + 0xa8u);
                diagonal(kData + 0x70u, x, y, z);
                put3(kData + 0x70u + 0x30u, tx, ty, tz);
                render();
            }
            restore();
        }

        void shotCase(const Shot &s, bool drawn)
        {
            same([s] { seedShot(s); }, draws<kShotFn>(kShot), [s, drawn] {
                if (drawn)
                    modelShot(s);
            });
        }

        // ------------------------------------------------------------------------------------------------ sprite
        void seedSprite(uint32_t flag, uint32_t mode)
        {
            put32(kGame + kFlagAt, flag);
            const uint32_t beam = kSelf + 0x60u;
            put32(kSelf + 0x64u, kBlock);
            put3(beam + 0x10u, flag != 0u ? 1000.0f : 0.0f, 0.0f, flag != 0u ? 3000.0f : 0.0f);
            putF(beam + kSize, 1.0f);
            put32(beam + kMode, mode);
            putF(beam + kAngle, 0.0f);
            putF(beam + kStart, 0.0f);
            putF(beam + kTime, 0.2f);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            put32(kBlock + 8u + 0xcu, 1u);
            put32(kData_Tbl_SpriteImage_t213 + 0x10u, 0u);
            put32(kData_Tbl_SpriteImage_t213 + 0x14u, 1u);
#else
            put32(kBlock + 8u, 1u);
            put32(kData_Tbl_SpriteImage_t213 + 0xcu, 0u);
            put32(kData_Tbl_SpriteImage_t213 + 0x10u, 1u);
#endif
            uvTable(kData_Tbl_SpriteUv_t213);
        }

        // the screen matrix: translation (2048 + dx, 2048, 0, w)
        void screen(float dx, float w)
        {
            const uint32_t matrix = Game_FieldAddr4C0(gptr<void>(kGame)).addr;
            identity(matrix);
            put3(matrix + 0x30u, 2048.0f + dx, 2048.0f, 0.0f);
            putF(matrix + 0x3cu, w);
        }

        void spriteFlat(float dx, float w, bool shown)
        {
            same(
                [dx, w] {
                    seedSprite(0u, 0u);
                    screen(dx, w);
                },
                draws<&Game_DrawSpriteEffect_C02377>(kSprite), [shown] {
                    (void)Axl_GetEntry12(0u, gptr<uint32_t>(kVec), gptr<uint32_t>(kVec + 8u),
                                         gptr<uint32_t>(kVec + 4u));
                    (void)Gs_SetZStateContext(0u, 0u, 2u, 0u);
                    Axl_SetFlag(4);
                    (void)Axl_SetRasterTextureState_C04711(uint64_t{kTexA}, 0);
                    Axl_SetRect(0, 0, 64, 32);
                    (void)Gs_SetAlphaPreset(0u, 1u);
                    Axl_SetRecordBytes_2cf4a0(255u, 255u, 255u, 255u);
                    if (shown)
                    {
                        Axl_SetRecordCorners4_2cf4a0(0u, 316.0f, 236.0f, 324.0f, 244.0f);
                        (void)Axl_CopyRecordTail_C04798();
                    }
                    (void)Gs_SetZStateContext(0u, get32(kVec), get32(kVec + 8u), get32(kVec + 4u));
                });
        }

        void spriteWorld(uint32_t mode)
        {
            same([mode] { seedSprite(1u, mode); }, draws<&Game_DrawSpriteEffect_C02377>(kSprite), [mode] {
                (void)Gs_SetAlphaPreset(0u, 1u);
                effectState(0u, kM);
                Axl_SetFlag(2);
                Axl_SetFlag(4);
                AxlAddMatrix(0u, gptr<float>(kM));
                if (mode < 2u)
                    (void)Axl_SetRasterTextureState_C04711(uint64_t{mode == 0u ? kTexA : kTexB}, 0);
                // side 25 around (1000, 0, 3000); the angle is 0
                const float corners[4][3] = {{987.5f, -12.5f, 3000.0f},
                                             {1012.5f, -12.5f, 3000.0f},
                                             {987.5f, 12.5f, 3000.0f},
                                             {1012.5f, 12.5f, 3000.0f}};
                if (mode < 2u)
                {
                    Axl_BeginPrimitive_C04761(0x13u);
                    Axl_SetVec4(255.0f, 255.0f, 255.0f, 128.0f);
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        if (mode == 0u)
                            Axl_SetVec2Slot(0.25f * static_cast<float>(i), 0.25f * static_cast<float>(i) + 0.125f, 0u);
                        else // cell 6 of the 4 x 4 sheet: column 2, row 1
                            Axl_SetVec2Slot(i % 2u == 0u ? 0.5f : 0.75f, i < 2u ? 0.25f : 0.5f, 0u);
                        point(corners[i][0], corners[i][1], corners[i][2]);
                    }
                    (void)Axl_CountAndFlush_C04764();
                }
                AxlAddMatrix(0u, gptr<float>(kCamera + 0x200u + 0x20u));
                restore();
            });
        }
    }

    int runW213Shots()
    {
        const int before = counters().failures;
        for (const uint32_t flag : {0u, 1u})
        {
            Shot s;
            s.flag = flag;
            shotCase(s, true);
            s.stored = flag; // placed already: only the drawing
            shotCase(s, true);
        }
        {
            Shot s;
            s.second = 0u;
            shotCase(s, true);
            s.detail = 2.0f;
            shotCase(s, true);
            Shot off;
            off.flag = 0u;
            off.enable = 0u;
            shotCase(off, false);
            off.flag = 1u; // the flag word alone enables it
            shotCase(off, true);
            Shot waiting;
            waiting.time = 0.5f;
            shotCase(waiting, false);
            Shot flat;
            flat.size = 0.0f;
            shotCase(flat, false);
        }
        spriteFlat(0.0f, 1.0f, true);
        spriteFlat(1000.0f, 1.0f, false);
        spriteFlat(0.0f, 0.0f, false);
        for (uint32_t mode = 0; mode < 3u; ++mode)
            spriteWorld(mode);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW213Shots);
}
GA2_END_DISC_NS
