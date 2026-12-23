// t222: the sprite list draws (C02985, C02984), the following model draw (C02478, C02484), the textured clump
// (C04971) and the rolling digits (C06765). Each case compares the memory image with the one the listing's sequence of
// callees leaves (w_t213_support.h).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_wave_t222.h"
#include "ga2/fpu.h"
#include "w_t213_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t213test;

    namespace
    {
        constexpr uint32_t kParams222 = 0x00630000u, kNodes222 = 0x00631000u, kParent222 = 0x00632000u,
                           kRecord222 = 0x00634000u, kTextures222 = 0x00635000u, kObject222 = 0x00636000u,
                           kPipeline222 = 0x00637000u, kHeads222 = 0x00638000u;

        // ------------------------------------------------------------------------------------------ C02985, C02984
        void seedSprites222(uint32_t view, uint32_t mode, bool list)
        {
            std::memset(mem(kParams222), 0, 0x2000u);
            // the plug-in this draw asks for, as a second entry of the table (+4 is the count)
            constexpr uint32_t kBatchPlugIn = 0x00639000u;
            // it becomes the renderer the draw calls (+0x1c, +0x30 and the primitive path): stubs, room at +0x20
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kBatchPlugIn + o, stubAddress(1));
            put32(kBatchPlugIn, 0x1000u);
            put32(kBatchPlugIn + 0x18u, stubAddress(3));
            put32(kBatchPlugIn + 0x20u, t197test::kRoom);
            put32(kData_PlugInTable_t159 + 4u, 2u);
            put32(kData_PlugInTable_t159 + 0xcu, kBatchPlugIn);
            put32(kData_Ptr_Game_t222, kGame);
            put32(kGame + kFlagAt, view);
            put32(kSelf + 0x64u, kParams222);
            put32(kSelf + 0x6cu, list ? kNodes222 : 0u);
            put32(kSelf + 0x78u, mode);
            put32(kParams222 + 0x10u, 1u);
            putF(kParams222 + 0x14u, 2.0f);
            putF(kParams222 + 0x18u, 3.0f);
            put32(kParams222 + 0x1cu, 1u);
            for (uint32_t i = 0; i < 2u; ++i)
            {
                const uint32_t node = kNodes222 + 0x80u * i;
                put3(node, 1.0f + i, 2.0f, 3.0f);
                put3(node + 0x30u, 0.125f, 0.5f, 0.25f);
                putF(node + 0x3cu, 0.75f);
                putF(node + 0x44u, 0.5f + 0.25f * i);
                putF(node + 0x48u, 2.0f + i);
                put32(node + 0x74u, i == 0u ? node + 0x80u : 0u);
            }
        }

        void spriteModel222(bool perNode)
        {
            AxlPlgSetPlugInID(0x1000u);
            ::ga2::call<void()>(get32(Axl_GetObjectPtr().addr + 0x1cu));
            ::ga2::call<void()>(get32(Axl_GetObjectPtr().addr + 0x30u));
            const uint32_t block = kScratch, matrix = kScratch + 0x30u;
            putF(block, 2.0f);
            putF(block + 4u, 3.0f);
            put32(block + 8u, 0u);
            putF(block + 0xcu, 1.0f);
            put32(block + 0x10u, 0u);
            putF(block + 0x14u, 1.0f);
            for (uint32_t o = 0x18u; o <= 0x24u; o += 4u)
                put32(block + o, 0x80u);
            if (!perNode)
                (void)Axl_SubmitTransformPacket_C04555(block);
            identity(matrix);
            AxlAddMatrix(1u, gptr<float>(matrix));
            (void)Axl_SetRenderParam8_C04748(kData_Obj_SpriteParam_t222);
            (void)Axl_SetRasterTextureState_C04711(uint64_t{kTexB}, 0);
            Axl_SetFlag(1);
            Axl_SetFlag(2);
            Axl_ClearFlag(3);
            Axl_SetFlag(4);
            for (int flag = 5; flag <= 8; ++flag)
                Axl_ClearFlag(flag);
            (void)Gs_SetAlphaPreset(0u, 1u);
            (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
            if (!perNode)
                Axl_BeginObjectPacket_C04556();
            for (uint32_t i = 0; i < 2u; ++i)
            {
                if (perNode)
                {
                    putF(block, 2.0f * (2.0f + i));
                    putF(block + 4u, 3.0f * (2.0f + i));
                    (void)Axl_SubmitTransformPacket_C04555(block);
                    Axl_BeginObjectPacket_C04556();
                }
                Axl_AddBatchSprite_C04553(i == 0u ? 64u : 96u, 1.0f + i, 2.0f, 3.0f, 0.125f, 0.25f, 0.5f, 0.75f);
                if (perNode)
                    Axl_CloseSpriteBatch_C04551();
            }
            if (!perNode)
                Axl_CloseSpriteBatch_C04551();
            (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
            (void)Gs_SetAlphaPreset(0u, 0u);
        }

        void spriteCases()
        {
            same([] { seedSprites222(1u, 0u, true); }, draws<&Game_DrawSpriteList_C02985>(kAddr_Game_DrawSpriteList_C02985),
                 [] { spriteModel222(true); });
            same([] { seedSprites222(1u, 1u, true); },
                 draws<&Game_DrawSpriteBatch_C02984>(kAddr_Game_DrawSpriteBatch_C02984), [] { spriteModel222(false); });
            for (uint32_t k = 0; k < 3u; ++k) // view off, mode 2, empty list
            {
                const auto seed = [k] { seedSprites222(k == 0u ? 0u : 1u, k == 1u ? 2u : 0u, k != 2u); };
                same(seed, draws<&Game_DrawSpriteList_C02985>(kAddr_Game_DrawSpriteList_C02985), [] {});
                same(seed, draws<&Game_DrawSpriteBatch_C02984>(kAddr_Game_DrawSpriteBatch_C02984), [] {});
            }
        }

        // ------------------------------------------------------------------------------------------ C02478, C02484
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kPosAt = 0x180u, kMatAt = 0x710u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kPosAt = 0x190u, kMatAt = 0x870u;
#else
        constexpr uint32_t kPosAt = 0x190u, kMatAt = 0x780u;
#endif

        void seedFollow222(uint32_t view, uint32_t last)
        {
            std::memset(mem(kParent222), 0, 0x1000u);
            put32(kData_Ptr_Game_t222, kGame);
            put32(kGame + kFlagAt, view);
            put32(kSelf + 0x64u, kModel);
            put32(kSelf + 0x68u, kParent222);
            put32(kSelf + 0x6cu, last);
            diagonal(kModel + 0x10u, 7.0f, 7.0f, 7.0f);
            put3(kParent222 + kPosAt, 1000.0f, 2000.0f, 3000.0f);
            diagonal(kParent222 + kMatAt, 2.0f, 3.0f, 4.0f);
            putF(kParent222 + kMatAt + 0x30u, 5.0f);
            put32(kData_Word_EffectParam_t222, kParam);
        }

        void followModel222(uint32_t view, uint32_t last)
        {
            const uint32_t matrix = kModel + 0x10u;
            if (view != last)
            {
                identity(matrix);
                put32(kSelf + 0x6cu, view);
                if (view == 0u)
                {
                    const float small = floatOf(0x3a83126eu);
                    putF(kModel + 0x10u, small);
                    putF(kModel + 0x24u, small);
                    putF(kModel + 0x38u, small);
                    putF(kModel + 0x40u, 1000.0f * small);
                    put32(kModel + 0x44u, 0u);
                    putF(kModel + 0x48u, 3000.0f * small);
                }
                else
                {
                    std::memcpy(mem(matrix), mem(kParent222 + kMatAt), 0x40u);
                    put3(kModel + 0x40u, 1000.0f, 2000.0f, 3000.0f);
                }
            }
            (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
            (void)Gs_SetAlphaPreset(0u, 1u);
            AxlPlgSetPlugInID(1u);
            (void)Gs_SetZState(6u, 0u);
            (void)Gs_SetZState(5u, 0u);
            (void)Gs_SetZState(4u, 1u);
            (void)Axl_SetRenderParam7_C04746(uint64_t{kParam});
            Axl_SetFlag(4);
            (void)EffectModelClumpUpdateFrame(uint64_t{kClump}, gptr<float>(matrix));
            (void)AxlAtomicRender(uint64_t{kAtomics});
            (void)AxlAtomicRender(uint64_t{kAtomics + 0x40u});
            (void)Gs_SetAlphaPreset(0u, 0u);
            (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        }

        void followCases()
        {
            const struct
            {
                uint32_t view, last;
            } cases[]{{1u, 0u}, {0u, 1u}, {1u, 1u}, {0u, 0u}};
            for (const auto &k : cases)
            {
                same([&] { seedFollow222(k.view, k.last); },
                     draws<&Game_DrawFollowModel_C02478>(kAddr_Game_DrawFollowModel_C02478),
                     [&] { followModel222(k.view, k.last); });
                same([&] { seedFollow222(k.view, k.last); },
                     draws<&Game_DrawFollowModel_C02484>(kAddr_Game_DrawFollowModel_C02484),
                     [&] { followModel222(k.view, k.last); });
            }
        }

        // ------------------------------------------------------------------------------------------------- C04971
        struct Clump222
        {
            bool object = true, matrix = true, clump = true, params = true, texture0 = true, texture1 = true,
                 source = true;
            uint32_t flags = 0x81u;
        };
        constexpr uint32_t kOffset222 = 0x200u;

        void seedClump222(const Clump222 &k)
        {
            std::memset(mem(kRecord222), 0, 0x6000u);
            const uint32_t self = kSelf;
            put32(self + 8u, k.flags);
            put32(self + 0x10u, k.matrix ? kParams222 : 0u);
            put32(self + 0x14u, k.clump ? kObject222 : 0u);
            put32(self + 0x1cu, k.object ? kRecord222 : 0u);
            put32(kData_Obj_ClumpPlg_t161 + 0x50u, kOffset222);
            put32(self + kOffset222, kTextures222 - 4u);
            std::memset(mem(kParams222), 0, 0x200u);
            identity(kParams222 + 0x70u);
            if (!k.params) // no parameter block: the render parameter form
                put32(self + 0x10u, 0u);
            putF(kParams222 + 0xb0u, 0.5f);
            put32(kObject222 + 0x5cu, k.texture0 ? kHeads222 : 0u);
            put32(kObject222 + 0x60u, 0x25u);
            put32(kTextures222, k.texture1 ? kHeads222 + 0x40u : 0u);
            put32(kTextures222 + 4u, 0x1bu);
            putF(kTextures222 + 8u, 1.5f);
            put32(kTextures222 + 0xcu, k.source ? kHeads222 + 0x100u : 0u);
            put64(kHeads222, 0x1111222233334444ull);
            put64(kHeads222 + 0x40u, 0x5555666677778888ull);
            diagonal(kHeads222 + 0x100u, 2.0f, 2.0f, 2.0f);
            for (uint32_t i = 0; i < 5u; ++i)
                diagonal(kData_InverseSource_t171 + 0x10u * 0u + 0x40u * i, 1.0f + i, 2.0f, 3.0f);
            // the object whose callbacks run last: its pipeline's functions are the render stubs
            put32(kRecord222 + 4u, kPipeline222);
            put32(kRecord222 + 8u, 0x77u);
            std::memcpy(mem(kPipeline222), mem(kRender), 0x100u);
            put32(kPipeline222 + 0x34u, stubAddress(2));
            put32(kPipeline222 + 0x2cu, 0u);
            put32(kPipeline222 + 0x1cu, stubAddress(1));
            put32(kPipeline222 + 0x30u, stubAddress(1));
        }

        void clumpModel222(const Clump222 &k)
        {
            if (!k.object)
                return;
            const uint32_t flags = kScratch, unit = kScratch + 0x20u, out = kScratch + 0x60u,
                           rows = kScratch + 0xa0u;
            const uint32_t params = k.matrix && k.params ? kParams222 : 0u;
            put32(flags, k.flags);
            if (params != 0u)
                AxlAddMatrix(1u, gptr<float>(params + 0x70u));
            else
            {
                sceVu0UnitMatrix(gptr<float>(unit));
                AxlAddMatrix(1u, gptr<float>(unit));
            }
            if (k.clump)
            {
                if (k.flags != 0u)
                {
                    if (params != 0u)
                        Axl_SetScaledParam7_C04747(gptr<void>(kObject222 + 0x10u), 0.5f);
                    else
                        Axl_SetRenderParam7_C04746(uint64_t{kObject222 + 0x10u});
                }
                if (k.texture0 && k.texture1)
                {
                    Axl_SetTexturePairState_C04713(uint64_t{kHeads222}, 8u, 0u, 0u, 0u, 5u, uint64_t{kHeads222 + 0x40u},
                                                   8u, 0u, 0u, 0u, 0xbu);
                    // the listing loads both words after that call, which writes the first one of each
                    Axl_SubmitTex2Regs_C04953(get64(kHeads222), get64(kHeads222 + 0x40u), 1u, 1.5f);
                }
                else
                    Axl_SubmitTex2Regs_C04953(0u, 0u, 1u, 0.0f);
                if ((k.flags & 0x80u) != 0u)
                {
#if GA2_FAMILY_IS(A)
                    (void)rows;
                    if (k.source)
                        sceVu0MulMatrix(gptr<float>(out), gptr<float>(kHeads222 + 0x100u),
                                        gptr<float>(kData_InverseSource_t171));
                    else
                        std::memcpy(mem(out), mem(kData_InverseSource_t171), 0x40u);
#else
                    for (uint32_t i = 0; i < 3u; ++i)
                        sceVu0Normalize(gptr<float>(rows + 0x10u * i), gptr<float>(kData_InverseSource_t171 + 0x10u * i));
                    std::memcpy(mem(rows + 0x30u), mem(kData_InverseSource_t171 + 0x30u), 0x10u);
                    sceVu0MulMatrix(gptr<float>(out), gptr<float>(kData_InverseSource_t171 + 0x40u), gptr<float>(rows));
#endif
                    Axl_SetTableMatrix(gptr<const void>(out), 1);
                }
            }
            Axl_RunObjectCallbacks_C04840(uint64_t{kRecord222}, uint64_t{flags});
        }

        void clumpCases()
        {
            std::vector<Clump222> cases(9);
            cases[1].object = false;
            cases[2].matrix = false;
            cases[3].clump = false;
            cases[4].params = false;
            cases[4].source = false;
            cases[5].texture0 = false;
            cases[5].flags = 0u;
            cases[6].texture1 = false;
            cases[6].flags = 1u;
            cases[7].source = false;
            cases[8].flags = 0x80u;
            for (const Clump222 &k : cases)
                same([&] { seedClump222(k); },
                     draws<&Axl_DrawTexturedClump_C04971>(kAddr_Axl_DrawTexturedClump_C04971),
                     [&] { clumpModel222(k); });
        }

        // ------------------------------------------------------------------------------------------------- C06765
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void seedDigits222(int32_t count, int32_t fixed, int32_t value)
        {
            put32(kSelf + 0xd4u, static_cast<uint32_t>(count));
            put32(kSelf + 0xd8u, static_cast<uint32_t>(fixed));
            putF(kSelf + 0xbcu, 0.5f);
            put32(kSelf + 0xc0u + 4u * 2u, static_cast<uint32_t>(value));
            for (uint32_t i = 0; i < 10u; ++i)
                put32(kSelf + 0x14u + 4u * i, i % 2u == 0u ? kTexA : kTexB);
            putF(kParams222 + 0x18u, 100.0f);
            putF(kParams222 + 0x1cu, 300.0f);
        }

        void digitModel222(const std::vector<uint32_t> &digits)
        {
            const float stretch = Axl_Sin(0.5f * floatOf(0x3fc90fdau));
            float right = 300.0f;
            for (const uint32_t d : digits)
            {
                (void)Axl_SetRasterTextureState_C04711(uint64_t{d % 2u == 0u ? kTexA : kTexB}, 0);
                const float width = 64.0f, height = 32.0f;
                Common_DrawTexturedSprite_C00198(1u, right - width, (1.0f - stretch) * height * 0.5f + 100.0f, right,
                                                 (stretch + 1.0f) * height * 0.5f + 100.0f, 0.0f, 0.0f, width, height,
                                                 0.5f);
                right -= 15.0f;
            }
        }

        void digitCases()
        {
            const struct
            {
                int32_t count, fixed, value, place;
                std::vector<uint32_t> digits;
            } cases[]{{2, 4, 25, 7, {5u, 2u, 0u, 0u}},
                      {5, 0, 1234, 7, {4u, 3u, 2u, 1u}},
                      {5, 0, 0, 7, {0u}},
                      {2, 0, 25, 7, {}},
                      {1, 4, 25, 7, {}}};
            for (const auto &k : cases)
                same([&] { seedDigits222(k.count, k.fixed, k.value); },
                     [&](Env &env) {
                         (void)invoke<&Game_DrawRollingDigits_C06765>(env, true, kAddr_Game_DrawRollingDigits_C06765,
                                                                      gptr<void>(kSelf), uint64_t{1}, uint64_t{2},
                                                                      int32_t{k.place}, gptr<void>(kParams222));
                     },
                     [&] { digitModel222(k.digits); });
        }
#endif
    }

    int runW222Draw()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        spriteCases();
        followCases();
        clumpCases();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        digitCases();
#endif
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW222Draw);
}
GA2_END_DISC_NS
