// t219: the digits of C06767 and the quads of C02952 and C03531 against a model that calls the listing's callees; the hover sprite C02671 by the
// frames its callee leaves (a tail call for state 0x2b) and by the texture each disc picks for state 0x15; the early
// returns of the placed effect tasks C02398 and C03100.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t219.h"
#include <utility>
#include "w_t197_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t197test;

    namespace
    {
        constexpr uint32_t kTexture219 = 0x00600000u, kSprite219 = 0x00610000u, kOwner219 = 0x00620000u,
                           kObject219 = 0x00630000u, kCounters219 = 0x00640000u, kHolder219 = 0x00650000u,
                           kEntry219 = 0x00660000u, kTable219 = 0x00670000u, kTask219 = 0x00680000u;

        // ---------------------------------------------------------------- C02952
        void scrolledQuadCases()
        {
            struct Case
            {
                float quadTop, rectTop, rectHeight;
            };
            // image 64x32 shown 128 high from y 10 (rows per pixel 0.25)
            const Case cases[] = {{30.0f, 5.0f, 10.0f}, {2.0f, 0.0f, 8.0f}, {10.0f, 0.0f, 10.0f}};
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                const auto seed = [] {
                    openPacket();
                    seedTexture(kTexture219, 64u, 32u);
                };
                uint64_t got = 1u, want = 2u;
                same(
                    env, seed,
                    [&] {
                        got = invoke<&Game_DrawScrolledQuad_C02952>(env, true, kAddr_Game_DrawScrolledQuad_C02952,
                                                                    static_cast<uint64_t>(kTexture219), 0x80402010u, 0u,
                                                                    100.0f, 10.5f, 50.0f, 128.0f, c.quadTop, 40.0f);
                    },
                    [&] {
                        (void)Axl_SetRasterTextureState_C04711(kTexture219, 0);
                        Axl_SetRecordBytes_2cf4a0(0x20u, 0x10u, 0x08u, 0x40u);
                        Axl_SetRectF(0.0f, c.rectTop, 64.0f, c.rectHeight);
                        Axl_SetRecordCorners4_2cf4a0(0u, 99.5f, c.quadTop, 149.5f, c.quadTop + 40.0f);
                        want = Axl_CopyRecordTail_C04798().addr;
                    },
                    __LINE__);
                GA2T_CHECK(static_cast<uint32_t>(got) == static_cast<uint32_t>(want));
                GA2T_CHECK(env.preserved());
            }
        }

        // ---------------------------------------------------------------- C01623
        // zettai 0x15c238: the groups at +0x1c, the pairs at +0xc (+0x10 of them), the factors at +0x14, the alphas at +0x18.
        void spriteGroupCases()
        {
            struct Case
            {
                int32_t groups, pairs;
            };
            for (const Case c : {Case{2, 2}, Case{1, 1}, Case{2, 0}, Case{0, 2}, Case{-1, 2}})
            {
                Env env;
                GA2T_CHECK(env.ok);
                const uint32_t pairs = kCounters219, factors = kCounters219 + 0x100u, alphas = kCounters219 + 0x200u;
                const auto seed = [&] {
                    openPacket();
                    std::memset(mem(kObject219), 0, 0x40u);
                    put32(kObject219 + 0xcu, pairs);
                    put32(kObject219 + 0x10u, static_cast<uint32_t>(c.pairs));
                    put32(kObject219 + 0x14u, factors);
                    put32(kObject219 + 0x18u, alphas);
                    put32(kObject219 + 0x1cu, static_cast<uint32_t>(c.groups));
                    putF(pairs, 1.0f);
                    putF(pairs + 4u, 2.0f);
                    putF(pairs + 8u, -3.0f);
                    putF(pairs + 12u, 4.0f);
                    putF(factors, 1.5f);
                    putF(factors + 4u, 0.5f);
                    putF(alphas, 64.0f);
                    putF(alphas + 4u, 128.0f);
                };
                same(
                    env, seed,
                    [&] {
                        (void)invoke<&Game_DrawSpriteGroups_C01623>(
                            env, true, kAddr_Game_DrawSpriteGroups_C01623, gptr<void>(kObject219), int64_t{16},
                            int64_t{8}, int64_t{32}, int64_t{24}, 100.0f, 50.0f, 2.0f, 0.5f);
                    },
                    [&] {
                        // corner = pair * factor * scale + (100, 50); 16 x 8; texture to (32.5, 24.5); alpha * 0.5
                        const float spread[2]{3.0f, 1.0f}, alpha[2]{32.0f, 64.0f};
                        const float pair[2][2]{{1.0f, 2.0f}, {-3.0f, 4.0f}};
                        for (int32_t group = 0; group < c.groups; ++group)
                            for (int32_t i = 0; i < c.pairs; ++i)
                            {
                                const float left = pair[i][0] * spread[group] + 100.0f;
                                const float top = pair[i][1] * spread[group] + 50.0f;
                                Common_DrawSprite(1, left, top, left + 16.0f, top + 8.0f, 0.5f, 0.5f, 32.5f, 24.5f,
                                                  alpha[group]);
                            }
                    },
                    __LINE__);
                GA2T_CHECK(env.preserved());
            }
        }

        // ---------------------------------------------------------------- C03531
        void scanlineCases()
        {
            for (const uint32_t height : {20u, 0u, 8u})
            {
                Env env;
                GA2T_CHECK(env.ok);
                const uint32_t screen = Axl_GetStateMember().addr;
                const auto seed = [&] {
                    openPacket();
                    put32(screen + 8u, 640u);
                    put32(screen + 0xcu, height);
                    std::memset(mem(kObject219), 0, 0x40u);
                    putF(kObject219 + 0x20u, 100.0f);
                    putF(kObject219 + 0x24u, 30.0f);
                };
                uint64_t got = 1u;
                same(
                    env, seed,
                    [&] {
                        got = invoke<&Game_DrawScanlineBackdrop_C03531>(env, true, kAddr_Game_DrawScanlineBackdrop_C03531,
                                                                        gptr<void>(kObject219));
                    },
                    [&] {
                        (void)Axl_GetScaledPair(0u, gptr<float>(kScratch), gptr<float>(kScratch + 4u));
                        (void)Gs_SetAlphaPreset(0u, 0u);
                        const float x = getF(kScratch), y = getF(kScratch + 4u);
                        // four vertices of 0x18 bytes: x, y, z, colour, u, v
                        const uint32_t quad = kScratch + 0x10u, lines = kScratch + 0x70u;
                        std::memset(mem(quad), 0, 0xc0u);
                        const auto vertex = [](uint32_t at, float vx, float vy, uint32_t colour) {
                            putF(at, vx);
                            putF(at + 4u, vy);
                            put32(at + 0xcu, colour);
                        };
                        vertex(quad, 0.0f, 70.0f, 0u);
                        vertex(quad + 0x18u, 640.0f, 70.0f, 0u);
                        vertex(quad + 0x30u, 0.0f, 100.0f, 0x10000000u);
                        vertex(quad + 0x48u, 640.0f, 100.0f, 0x10000000u);
                        Common_DrawVertices(0x4cu, gptr<void>(quad), 4, x, y);
                        vertex(lines, 0.0f, 0.0f, 0x10ff0000u);
                        vertex(lines + 0x18u, 640.0f, 480.0f, 0x10ff0000u);
                        // the second sprite is the register save area of the frame
                        const uint64_t saved[5]{pattern(16u), pattern(17u), pattern(18u), pattern(19u), kReturn};
                        std::memcpy(mem(lines + 0x30u), saved, sizeof saved);
                        Common_DrawVertices(0x4eu, gptr<void>(lines), 4, x, y);
                        put32(lines + 0xcu, 0x08000000u);
                        put32(lines + 0x24u, 0x08000000u);
                        for (uint32_t row = 0u; row < height; row += 8u)
                        {
                            putF(lines + 4u, static_cast<float>(row));
                            putF(lines + 0x1cu, static_cast<float>(row + 4u));
                            Common_DrawVertices(0x4eu, gptr<void>(lines), 4, x, y);
                        }
                    },
                    __LINE__);
                GA2T_CHECK(got == 0u);
                GA2T_CHECK(env.preserved());
            }
        }

#if GA2_FAMILY_IS(A)
        // ---------------------------------------------------------------- C06767
        // Digits of +0xa8 from the right, each 15 further left, textures from the ten words at +0x14; one digit for 0.
        void numberCases()
        {
            for (const int32_t value : {0, 7, 120, 2147483647})
            {
                Env env;
                GA2T_CHECK(env.ok);
                const auto seed = [&] {
                    openPacket();
                    std::memset(mem(kObject219), 0, 0x100u);
                    for (uint32_t digit = 0u; digit < 10u; ++digit)
                    {
                        seedTexture(kTexture219 + 0x100u * digit, 16u, 24u);
                        put32(kObject219 + 0x14u + 4u * digit, kTexture219 + 0x100u * digit);
                    }
                    put32(kObject219 + 0xa8u, static_cast<uint32_t>(value));
                    putF(kSprite219 + 0x18u, 40.0f);
                    putF(kSprite219 + 0x1cu, 300.0f);
                };
                same(
                    env, seed,
                    [&] {
                        (void)invoke<&Game_DrawNumber_C06767>(env, true, kAddr_Game_DrawNumber_C06767,
                                                              gptr<void>(kObject219), uint64_t{0}, uint64_t{0},
                                                              uint64_t{0}, gptr<float>(kSprite219));
                    },
                    [&] {
                        int32_t rest = value;
                        float edge = 300.0f;
                        do
                        {
                            (void)Axl_SetRasterTextureState_C04711(kTexture219 + 0x100u * static_cast<uint32_t>(rest % 10),
                                                                   0);
                            Common_DrawTexturedSprite_C00198(1u, edge - 16.0f, 40.0f, edge, 64.0f, 0.0f, 0.0f, 16.0f,
                                                             24.0f, 1.0f);
                            edge -= 15.0f;
                            rest /= 10;
                        } while (rest > 0);
                    },
                    __LINE__);
                GA2T_CHECK(env.preserved());
            }
        }
#endif

        // ---------------------------------------------------------------- C02671
        // The sprite's rectangle is (100, 200) .. (150, 230), scales 1; its kind word draws nothing, so C00527 only
        // leaves its frame: 0xc0 bytes with ra at +0x80.
        void seedHover(float cursorX, float cursorY)
        {
            std::memset(mem(kSprite219), 0, 0x100u);
            std::memset(mem(kOwner219), 0, 0x200u);
            put32(kSprite219, 1u);
            putF(kSprite219 + 0x14u, 100.0f);
            putF(kSprite219 + 0x18u, 200.0f);
            putF(kSprite219 + 0x1cu, 150.0f);
            putF(kSprite219 + 0x20u, 230.0f);
            putF(kSprite219 + 0x38u, 1.0f);
            putF(kSprite219 + 0x3cu, 1.0f);
#if !GA2_FAMILY_IS(A)
            const uint32_t at = kOwner219 + 0x60u + 0xb0u;
#else
            const uint32_t at = kOwner219 + 0x60u + 0xe0u;
#endif
            putF(at, cursorX);
            putF(at + 4u, cursorY);
        }

        uint64_t savedReturn(uint32_t depth) { return ::t115test::get64(kStack - depth - 0xc0u + 0x80u); }

        void hover(Env &env, uint64_t state)
        {
            std::memset(mem(kStack - 0x200u), 0, 0x200u);
            fresh(env);
            (void)invoke<&Game_DrawHoverSprite_C02671>(env, true, kAddr_Game_DrawHoverSprite_C02671, uint64_t{0},
                                                       uint64_t{0}, static_cast<int64_t>(state), gptr<void>(kSprite219),
                                                       gptr<void>(kOwner219));
        }

        void hoverCases()
        {
            Env env;
            GA2T_CHECK(env.ok);
            // state 0x14: the rectangle starts at (110, 202); the cursor's box is 64 wide, the edges included
            clearState();
            seedHover(46.0f, 138.0f);
            hover(env, 0x14u);
            GA2T_CHECK(savedReturn(0x30u) == 0u);
            GA2T_CHECK(savedReturn(0u) == 0u);
            for (const auto &point : {std::pair<float, float>{45.5f, 138.0f}, {150.5f, 202.0f},
                                      {46.0f, 137.5f}, {110.0f, 230.5f}})
            {
                seedHover(point.first, point.second);
                hover(env, 0x14u);
                GA2T_CHECK(savedReturn(0x30u) != 0u);
            }
            seedHover(150.0f, 230.0f);
            hover(env, 0x14u);
            GA2T_CHECK(savedReturn(0x30u) == 0u);
            // The upper half of the state word counts. The default rectangle is at zero.
            seedHover(46.0f, 138.0f);
            hover(env, 0x100000014ull);
            GA2T_CHECK(savedReturn(0x30u) != 0u);
            // state 0x2b: a tail call, and only when the counters allow it
            for (const bool allowed : {true, false})
            {
                clearState();
                seedHover(288.0f, 208.0f);
#if !GA2_FAMILY_IS(A)
                put32(kOwner219 + 0x60u + 0xacu, kCounters219);
#if GA2_DISC_IS(EIGOU_1)
                const uint32_t first = kCounters219 + 0x224u, second = kCounters219 + 0x228u;
#else
                const uint32_t first = kCounters219 + 0x218u, second = kCounters219 + 0x21cu;
#endif
                put32(first, 5u);
                put32(second, allowed ? 5u : 4u); // drawn unless the second is below the first
#else
                put32(kOwner219 + 0x60u + 0xdcu, kCounters219);
                put32(kCounters219 + 0x1e4u, 5u);
                put32(kCounters219 + 0x1e8u, allowed ? 5u : 6u); // drawn when the two are equal
#endif
                hover(env, 0x2bu);
                GA2T_CHECK((savedReturn(0u) == kReturn) == allowed);
                GA2T_CHECK(savedReturn(0x30u) != kReturn);
            }
            // state 0x15: the sprite's texture comes from a table that differs by disc
            clearState();
            seedHover(98.0f - 64.0f, 188.0f - 64.0f);
            put32(kData_Word_ModeObject_t219, kHolder219);
#if !GA2_FAMILY_IS(A)
            put32(kOwner219 + 0x60u + 0xacu, kTable219);
#if GA2_DISC_IS(EIGOU_1)
            put32(kHolder219 + 0x5fcu, 2u);
            put32(kHolder219 + 0x178u + 8u, kEntry219);
            *mem(kEntry219 + 0x748u) = 3u;
            put32(kTable219 + 0xba8u + 12u, 0x00abcde0u);
#else
            put32(kHolder219 + 0x554u, 2u);
            put32(kHolder219 + 0x178u + 8u, kEntry219);
            *mem(kEntry219 + 0x668u) = 3u;
            put32(kTable219 + 0xaa8u + 12u, 0x00abcde0u);
#endif
#else
            put32(kHolder219 + 0x544u, 2u);
            put32(kHolder219 + 0x174u + 8u, kEntry219);
            put32(kEntry219 + 0x608u, 0xfu); // only bits 0 and 2: the sixth word
            put32(kData_Table_HoverTextures_t219 + 20u, 0x00abcde0u);
#endif
            hover(env, 0x15u);
            GA2T_CHECK(get32(kSprite219 + 0xcu) == 0x00abcde0u);
            GA2T_CHECK(savedReturn(0x30u) == 0u);
        }

#if !GA2_FAMILY_IS(A)
        // ---------------------------------------------------------------- C02398
        void placedEffectDelayCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t flag = 0xd98u;
#else
            constexpr uint32_t flag = 0xbacu;
#endif
            for (const float limit : {10.0f, 0.625f})
            {
                Env env;
                GA2T_CHECK(env.ok);
                clearState();
                put32(kData_Word_ModeObject_t219, kHolder219);
                put32(kHolder219 + flag, 0u);
                const uint32_t task = kTask219 + 0x60u;
                putF(task + 0x50u, 1.0f);
                putF(task + 0x54u, limit);
                putF(task + 0x58u, 0.5f);
                fresh(env);
                (void)invoke<&Game_UpdatePlacedEffect_C02398>(env, true, kAddr_Game_UpdatePlacedEffect_C02398,
                                                              gptr<void>(kTask219), 0.25f);
                GA2T_CHECK(getF(task + 0x50u) == 0.75f);
                GA2T_CHECK(getF(task + 0x58u) == (limit < 0.75f ? limit : 0.75f));
                GA2T_CHECK(env.preserved());
            }
        }

        // ---------------------------------------------------------------- C03100
        void placedEffectSkipCases()
        {
            struct Case
            {
                float shown;
                uint32_t count;
            };
            for (const Case c : {Case{0.0f, 0u}, Case{-0.0f, 0u}, Case{1.0f, 3u}})
            {
                Env env;
                GA2T_CHECK(env.ok);
                clearState();
                std::memset(mem(kTask219), 0, 0x200u);
                putF(kTask219 + 0x68u, c.shown);
                put32(kTask219 + 0x104u, c.count);
                fresh(env);
                const uint64_t result = invoke<&Game_DrawPlacedEffect_C03100>(
                    env, true, kAddr_Game_DrawPlacedEffect_C03100, gptr<void>(kTask219));
                GA2T_CHECK(result == 1u);
                GA2T_CHECK(get32(kTask219 + 0x114u) == 0u);
                GA2T_CHECK(env.preserved());
            }
        }
#endif
    }

    int runW219Draw()
    {
        const int before = counters().failures;
        scrolledQuadCases();
        spriteGroupCases();
        scanlineCases();
        hoverCases();
#if GA2_FAMILY_IS(A)
        numberCases();
#endif
#if !GA2_FAMILY_IS(A)
        placedEffectDelayCases();
        placedEffectSkipCases();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW219Draw);
} // namespace tests
GA2_END_DISC_NS
