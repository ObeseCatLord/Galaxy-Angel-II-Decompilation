// t211 tests of the drawing functions C02284, C02307, C02763 and C02407. The models write the argument values out by
// hand from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t182.h"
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
        constexpr uint32_t kMap = 0x00664000u, kPlace = 0x00665000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kPulseColour = 0x2cd2a8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kPhase = 0x2e9af0u, kRibbonTexture = 0x2eb580u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kPulseColour = 0x2cedc8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kPhase = 0x2f7ba0u, kRibbonTexture = 0x2f9680u;
#else
        constexpr uint32_t kPhase = 0x2eaba0u, kRibbonTexture = 0x2ec640u;
#endif

        // ------------------------------------------------------------------------------------------------ C02284
        struct Glow
        {
            uint32_t state, texture;
            float on, scale;
            uint32_t depth;
        };

        void glowCases(Env &env)
        {
            const Glow cases[] = {
                {1u, kTexture, 1.0f, 0.5f, 0x123456u}, {1u, kTexture, -1.0f, 0.5f, 0xfffffff0u},
                {0u, kTexture, 1.0f, 0.5f, 1u},        {1u, 0u, 1.0f, 0.5f, 1u},
                {1u, kTexture, 0.0f, 0.5f, 1u},        {1u, kTexture, 1.0f, 0.0f, 1u},
                {1u, kTexture, 1.0f, -0.5f, 1u},
            };
            int index = 0;
            for (const Glow &c : cases)
            {
                const bool guest = (index++ & 1) == 0;
                const bool drawn = c.state != 0u && c.texture != 0u && c.on != 0.0f && c.scale > 0.0f;
                const auto seed = [&] {
                    seedSprite();
                    put32(kGame + kState, c.state);
                    std::memset(mem(kSelf), 0, 0x100u);
                    const uint32_t part = kSelf + 0x60u;
                    put32(part + 4u, c.texture);
                    putF(part + 8u, c.scale);
                    putF(part + 0xcu, 0.5f);
                    putF(part + 0x10u, c.on);
                    putF(part + 0x14u, 100.0f);
                    putF(part + 0x18u, 200.0f);
                    put32(part + 0x1cu, c.depth);
                    putHalf(kData_AxlBss - 0x2cc0u, 0x6c00u);      // origin x 1728
                    putHalf(kData_AxlBss - 0x2cc0u + 4u, 0x7900u); // origin y 1936
                };
                uint64_t returned = 0;
                same(env, seed, [&] {
                    returned = invoke<&Game_DrawScaledGlow_C02284>(env, guest, kAddr_Game_DrawScaledGlow_C02284,
                                                                   gptr<void>(kSelf));
                }, [&] {
                    if (!drawn)
                        return;
                    (void)Axl_GetEntry12(0u, gptr<uint32_t>(kScratch), gptr<uint32_t>(kScratch + 8u),
                                         gptr<uint32_t>(kScratch + 4u));
                    (void)Gs_SetAlphaPreset(0u, 1u);
                    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
                    (void)Gs_SetFrameMask(0u, 0u);
                    (void)Axl_SetRasterTextureState_C04711(kTexture, 0);
                    // texture 200 x 100, scale 0.5: x 1778 .. 1878, y 2111 .. 2161, texels 200.5 x 100.5
                    const uint64_t z = static_cast<uint64_t>(c.depth) << 32;
                    const uint64_t list[12] = {0x1d6u,
                                               0u,
                                               (uint64_t{64} << 24) | 0x3f80000000808080ull,
                                               1u,
                                               0x80008u,
                                               3u,
                                               (uint64_t{2111 * 16} << 16) | (1778 * 16) | z,
                                               5u,
                                               (uint64_t{1608} << 16) | 3208u,
                                               3u,
                                               (uint64_t{2161 * 16} << 16) | (1878 * 16) | z,
                                               5u};
                    std::memcpy(mem(kScratch + 0x20u), list, sizeof(list));
                    Gs_WriteRegisterList(gptr<void>(kScratch + 0x20u), 6);
                    (void)Gs_SetAlphaPreset(0u, 0u);
                    (void)Gs_SetZStateContext(0u, get32(kScratch), get32(kScratch + 8u), get32(kScratch + 4u));
                    (void)Gs_SetFrameMask(0u, 0xff000000u);
                }, __LINE__);
                GA2T_CHECK(static_cast<uint32_t>(returned) == 1u);
                GA2T_CHECK(packetUsed() == drawn);
            }
        }

        // ------------------------------------------------------------------------------------------------ C02307
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFlag[3] = {0x214u, 0x220u, 0x22cu}, kMax[3] = {0x200u, 0x218u, 0x224u},
                           kValue[3] = {0x208u, 0x21cu, 0x228u}, kWarning = 0x504u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kFlag[3] = {0x208u, 0x214u, 0x220u}, kMax[3] = {0x200u, 0x20cu, 0x218u},
                           kValue[3] = {0x204u, 0x210u, 0x21cu}, kWarning = 0x464u;
#else
        constexpr uint32_t kFlag[3] = {0x1d4u, 0x1e0u, 0x1ecu}, kMax[3] = {0x1ccu, 0x1d8u, 0x1e4u},
                           kValue[3] = {0x1d0u, 0x1dcu, 0x1e8u};
#endif

        // The quad both functions end with: halved colour (rounded up), textured or flat.
        void quad(uint32_t texture, uint32_t argb, float x, float y, float width, float height)
        {
            const uint32_t r = (((argb >> 16) & 0xffu) + 1u) / 2u, g = (((argb >> 8) & 0xffu) + 1u) / 2u,
                           b = ((argb & 0xffu) + 1u) / 2u, a = ((argb >> 24) + 1u) / 2u;
            if (texture != 0u)
            {
                (void)Axl_SetRasterTextureState_C04711(texture, 0);
                Axl_SetRecordBytes_2cf4a0(r, g, b, a);
                Axl_SetRect(0, 0, 200, 100);
                Axl_SetRecordCorners4_2cf4a0(0u, x, y, x + width, y + height);
                (void)Axl_CopyRecordTail_C04798();
                return;
            }
            Axl_SetRecordBytes_2cf4e0(r, g, b, a);
            Axl_SetRecordCorners4_2cf4e0(0u, x, y, x + width, y + height);
            (void)Axl_CopyFloatBlock3ToPacket();
        }

        struct Gauge
        {
            int64_t which;
            uint32_t unit, flag;
            int32_t value, maximum;
            uint32_t texture, colour; // colour: the pulse word (zettai / mugen-2) or the game's warning word
        };

        void gaugeCases(Env &env)
        {
            const Gauge cases[] = {
                {4, kUnit, 1u, 25, 100, kTexture, 0x80402011u},  {5, kUnit, 1u, 25, 100, 0u, 0x80402011u},
                {6, kUnit, 1u, 50, 100, kTexture, 0x80402011u},  {6, kUnit, 1u, 5, 100, kTexture, 0x80402011u},
                {4, kUnit, 1u, 5, 100, kTexture, 0xffff00ffu},   {5, kUnit, 1u, 5, 100, 0u, 0xffffff00u},
                {4, kUnit, 1u, 5, 100, kTexture, 0xffffffffu},   {5, kUnit, 1u, 5, 100, kTexture, 0xff00ffffu},
                {4, kUnit, 1u, 5, 100, kTexture, 0x80402011u},   {4, kUnit, 1u, 100, 100, kTexture, 0u},
                {4, kUnit, 1u, 0, 100, kTexture, 0u},            {4, kUnit, 0u, 25, 100, kTexture, 0u},
                {3, kUnit, 1u, 25, 100, kTexture, 0u},           {7, kUnit, 1u, 25, 100, kTexture, 0u},
                {0x100000004, kUnit, 1u, 25, 100, kTexture, 0u}, {-4, kUnit, 1u, 25, 100, kTexture, 0u},
                {4, 0u, 1u, 25, 100, kTexture, 0u},              {4, kUnit, 1u, 150, 100, kTexture, 0x80402011u},
            };
            int index = 0;
            for (const Gauge &c : cases)
            {
                const bool guest = (index++ & 1) == 0;
                const bool named = c.unit != 0u && c.which >= 4 && c.which <= 6 && c.flag != 0u;
                // the value of 0 leaves the level at 1: nothing drawn, as for a gauge that is off
                const bool drawn = named && c.value != 0;
                const auto seed = [&] {
                    seedSprite();
                    put32(kSprite + 0xcu, c.texture);
                    put32(kObject + 0xa0u, c.unit);
                    std::memset(mem(kUnit), 0, 0x400u);
                    for (uint32_t i = 0; i < 3u; ++i)
                    {
                        put32(kUnit + kFlag[i], c.flag);
                        // only the asked gauge has the case's numbers
                        const bool asked = c.which >= 4 && static_cast<uint64_t>(c.which - 4) == i;
                        put32(kUnit + kValue[i], static_cast<uint32_t>(asked ? c.value : 77));
                        put32(kUnit + kMax[i], static_cast<uint32_t>(asked ? c.maximum : 1000));
                    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                    put32(kPulseColour, c.colour);
#else
                    put32(kGame + kWarning, c.colour);
#endif
                };
                same(env, seed, [&] {
                    invoke<&Game_DrawGaugeShade_C02307>(env, guest, kAddr_Game_DrawGaugeShade_C02307, 1u, 2u, c.which,
                                                        sprite(), object());
                }, [&] {
                    if (!drawn)
                        return;
                    const float level = 1.0f - static_cast<float>(c.value) / static_cast<float>(c.maximum);
                    const float bottom = 110.0f - 100.0f * level;
                    putF(kSprite + 0x1cu, bottom);
                    uint32_t colour = 0x98123456u; // the sprite's own bytes
                    if (!(level < 0.9f) && c.which != 6)
                    {
                        colour = c.colour;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                        colour = c.colour == 0xffff00ffu   ? 0xffffff00u
                                 : c.colour == 0xffffff00u ? 0xffffffffu
                                 : c.colour == 0xffffffffu ? 0xff00ffffu
                                 : c.colour == 0xff00ffffu ? 0xffff00ffu
                                                           : c.colour;
                        put32(kPulseColour, colour);
#endif
                    }
                    // origin (4 * 2, 8 * 0.5)
                    quad(c.texture, colour, 14.0f - 8.0f, 28.0f - 4.0f, (bottom - 10.0f) * 2.0f, 100.0f);
                }, __LINE__);
                GA2T_CHECK(packetUsed() == drawn);
            }
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        // ------------------------------------------------------------------------------------------------ C02763
        void pulseCases(Env &env)
        {
            // the word Game_TestWord700Bit2 reads
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kWord700 = 0xd90u;
#else
            constexpr uint32_t kWord700 = 0xba4u;
#endif
            int index = 0;
            for (const uint32_t word : {0u, 4u, 0xfffffffbu})
                for (const float phase : {0.0f, 1.0f, 3.14159274f})
                    for (const uint32_t texture : {kTexture, 0u})
                    {
                        const bool guest = (index++ & 1) == 0;
                        const bool drawn = (word & 4u) != 0u;
                        const auto seed = [&] {
                            seedSprite();
                            put32(kSprite + 0xcu, texture);
                            put32(kGame + kWord700, word);
                            putF(kPhase, phase);
                        };
                        same(env, seed, [&] {
                            invoke<&Game_DrawPulsingSprite_C02763>(env, guest, kAddr_Game_DrawPulsingSprite_C02763,
                                                                   1u, 2u, 3u, sprite());
                        }, [&] {
                            if (!drawn)
                                return;
                            const auto alpha = static_cast<uint32_t>(86.0f * std::fabs(Libc_cosf(phase)));
                            quad(texture, (alpha << 24) | 0x123456u, 6.0f, 24.0f, 200.0f, 100.0f);
                        }, __LINE__);
                        GA2T_CHECK(packetUsed() == drawn);
                    }
        }

        // ------------------------------------------------------------------------------------------------ C02407
        struct Ribbon
        {
            uint32_t state;
            int32_t index, points;
            float stepX, stepZ, strength, width;
        };

        // The primitive path: an open chunk, a renderer whose +0x20 reports room and whose other functions are stubs.
        constexpr uint32_t kRenderer = 0x006a0000u, kChunk = 0x006b0000u;
        void seedPrimitive()
        {
            put32(kData_PacketState_t171 + 4u, kPacket);
            const uint32_t chunks = kData_Obj_Chunks_C04762;
            put32(chunks + 4u, kChunk);
            put32(chunks + 8u, 100u);
            put32(kChunk + 8u, kChunk + 0x1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            put32(kData_AxlBss - 0x370u, kRenderer);
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kRenderer + o, stubAddress(1));
            put32(kRenderer + 0x20u, kRoom);
        }

        void seedRibbon(const Ribbon &c)
        {
            openPacket();
            seedPrimitive();
            seedTexture(kTexture, 64u, 64u);
            put32(kRibbonTexture, kTexture);
            put32(kGamePtr, kGame);
            std::memset(mem(kGame), 0, 0x800u);
            put32(kGame + kState, c.state);
            put32(kMapPtr, kMap);
            put32(kMap + 4u, kMap + 0x200u);
            put32(kMap + 0x240u, 0x00ff00ffu);
            put32(kMap + 0xcu, kMap + 0x100u);
            put32(kMap + 0x100u + 4u * c.state, kPlace);
            std::memset(mem(kPlace), 0, 0x100u);
            putQ(kPlace + 0x20u, 1.0f, 0.0f, 0.0f, 0.0f);
            putQ(kPlace + 0x30u, 0.0f, 1.0f, 0.0f, 0.0f);
            putQ(kPlace + 0x40u, 0.0f, 0.0f, 1.0f, 0.0f);
            putQ(kPlace + 0x50u, 10.0f, 20.0f, 30.0f, 1.0f);
            std::memset(mem(kSelf), 0, 0x200u);
            const uint32_t part = kSelf + 0x60u;
            putF(part + 4u, 90.0f); // turned: (100, 200, 300)
            putF(part + 8u, 180.0f);
            putF(part + 0xcu, 270.0f);
            for (int32_t i = 0; i < 3; ++i)
            {
                // every other ring point is the step behind the new position, the older one exactly
                const float behind = i == (c.index + 1) % 3 ? 1.0f : 0.5f;
                putF(part + 0x10u + 12u * static_cast<uint32_t>(i), 100.0f - c.stepX * behind);
                putF(part + 0x14u + 12u * static_cast<uint32_t>(i), 200.0f);
                putF(part + 0x18u + 12u * static_cast<uint32_t>(i), 300.0f - c.stepZ * behind);
            }
            put32(part + 0x40u, static_cast<uint32_t>(c.index));
            put32(part + 0x44u, static_cast<uint32_t>(c.points));
            putF(part + 0x4cu, c.width);
        }

        void modelRibbon(const Ribbon &c)
        {
#if GA2_DISC_IS(EIGOU_1)
            if (c.state == 0u)
                return;
#endif
            const uint32_t part = kSelf + 0x60u, identity = kScratch;
            std::memset(mem(identity), 0, 0x40u);
            for (uint32_t i = 0; i < 4u; ++i)
                putF(identity + 0x14u * i, 1.0f);
            (void)Gs_SetAlphaPreset(0u, 1u);
            (void)Gs_SetFrameMask(0u, 0u);
            (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
            AxlPlgSetPlugInID(1u);
            (void)Gs_SetZState(6u, 0u);
            (void)Gs_SetZState(5u, 0u);
            (void)Gs_SetZState(4u, 0u);
            AxlAddMatrix(1u, gptr<float>(identity));
            (void)Axl_SetRenderParam7_C04746(kTexture);
            Axl_SetFlag(1);
            Axl_ClearFlag(3);
            Axl_ClearFlag(5);
            Axl_ClearFlag(6);
            Axl_ClearFlag(7);
            Axl_ClearFlag(8);
            Axl_ClearFlag(2);
            Axl_SetFlag(4);
            AxlAddMatrix(0u, gptr<float>(identity));
            const uint32_t newest = part + 0x10u + 12u * static_cast<uint32_t>(c.index);
            putF(newest, 100.0f);
            putF(newest + 4u, 200.0f);
            putF(newest + 8u, 300.0f);
            if (c.points >= 2)
            {
                // step (x, 0, z) cross up (0, 0, 1) = (0, -x, 0), brought to half the width
                const float ay0 = c.stepX == 0.0f ? 0.0f : (c.stepX > 0.0f ? -c.width * 0.5f : c.width * 0.5f);
                Axl_BeginPrimitive_C04761(0x13u);
                int32_t at = c.index;
                for (int32_t i = 0; i < c.points; ++i)
                {
                    const float age = static_cast<float>(c.points - i) / static_cast<float>(c.points);
                    const uint32_t point = part + 0x10u + 12u * static_cast<uint32_t>(at);
                    const float x = getF(point), y = getF(point + 4u), z = getF(point + 8u);
                    Axl_SetVec4(255.0f, 255.0f, 255.0f, age * 64.0f * c.strength);
                    (void)Axl_AddChunkPoint_C04765(x, y + ay0 * age, z);
                    (void)Axl_AddChunkPoint_C04765(x, y - ay0 * age, z);
                    at = (at + 1) % 3;
                }
                (void)Axl_CountAndFlush_C04764();
            }
            AxlAddMatrix(0u, gptr<float>(kPlace + 0x20u));
            (void)Gs_SetAlphaPreset(0u, 0u);
            (void)Gs_SetFrameMask(0u, 0x00ff00ffu);
            (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        }

        void ribbonCases(Env &env)
        {
            const Ribbon cases[] = {
                {1u, 0, 3, 4.0f, 0.0f, 1.0f, 8.0f},     {1u, 1, 2, -4.0f, 0.0f, 1.0f, 8.0f},
                {1u, 2, 4, 4.0f, 0.0f, 1.0f, 16.0f},    {1u, 0, 1, 4.0f, 0.0f, 1.0f, 8.0f},
                {1u, 0, 0, 4.0f, 0.0f, 1.0f, 8.0f},     {1u, 0, -1, 4.0f, 0.0f, 1.0f, 8.0f},
                {1u, 1, 3, 128.0f, 0.0f, 0.72f, 8.0f},  {1u, 1, 3, 256.0f, 0.0f, 0.0f, 8.0f},
                {1u, 1, 3, 0.0f, 8.0f, 0.0f, 8.0f},     {1u, 1, 3, 0.0f, -8.0f, 1.0f, 8.0f},
                {0u, 0, 3, 256.0f, 0.0f, 1.0f, 8.0f},
            };
            int index = 0;
            for (const Ribbon &c : cases)
            {
                const bool guest = (index++ & 1) == 0;
                uint64_t returned = 0;
                same(env, [&] { seedRibbon(c); }, [&] {
                    returned = invoke<&Game_DrawTrailRibbon_C02407>(env, guest, kAddr_Game_DrawTrailRibbon_C02407,
                                                                    gptr<void>(kSelf));
                }, [&] { modelRibbon(c); }, __LINE__);
                GA2T_CHECK(static_cast<uint32_t>(returned) == 1u);
            }
        }
#endif
    }

    int runW211Draw()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        glowCases(env);
        gaugeCases(env);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        pulseCases(env);
        GA2T_CHECK(env.scope.runtime.registerFunction(kRoom, &roomHandler));
        ribbonCases(env);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW211Draw);
}
GA2_END_DISC_NS
