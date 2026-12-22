// t204 tests: the fade textures (C01101) and the sprite record callback (C00529). The expected callee sequence with its
// arguments is written out from the listings and run from the same state; all memory below the snapshot must agree.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t187.h"
#include "w_t197_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace draw204
    {
        using namespace t197test;

        constexpr uint32_t kObject = 0x00600000u, kTexA = 0x00610000u, kTexB = 0x00611000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFields = 0x18u;
#else
        constexpr uint32_t kFields = 0u;
#endif

        // ------------------------------------------------------------------------------------------ C01101
        struct Draw
        {
            uint32_t texture, r, g, b, a;
        };
        struct Fade
        {
            int32_t texture;
            uint32_t colour;
            int32_t next;
            uint32_t from;
            float elapsed, span;
            std::vector<Draw> draws;
        };

        void fadeCases(Env &env)
        {
            // colours 0, 1, 2
            const uint8_t colours[12]{200, 100, 50, 255, 10, 20, 30, 40, 250, 240, 230, 201};
            const Draw one{0, 10, 20, 30, 40};
            const Fade cases[]{
                {0, 1, -1, 0, -1.0f, 4.0f, {one}},
                {-1, 1, -1, 0, -1.0f, 4.0f, {}},
                {1, 2, -1, 0, 1.0f, 4.0f, {{1, 250, 240, 230, 50}}},
                {1, 2, -1, 0, 8.0f, 4.0f, {{1, 250, 240, 230, 201}}},
                {1, 2, -1, 0, 1.0f, 0.0f, {{1, 250, 240, 230, 201}}},
                {1, 2, -1, 0, 0.0f, 0.0f, {{1, 250, 240, 230, 201}}},
                {1, 2, -1, 0, 1.0f, -4.0f, {{1, 250, 240, 230, 0}}},
                {-1, 2, 1, 0, 1.0f, 4.0f, {{1, 200, 100, 50, 191}}},
                {0, 2, 0, 1, 1.0f, 4.0f, {{0, 70, 75, 80, 80}}},
                {0, 1, 0, 2, 1.0f, 4.0f, {{0, 190, 185, 180, 160}}},
                {0, 2, 1, 0, 1.0f, 4.0f, {{1, 200, 100, 50, 255}, {0, 250, 240, 230, 50}}},
            };
            for (const Fade &c : cases)
                for (const bool guest : {false, true})
                {
                    const auto seed = [&] {
                        openPacket();
                        seedTexture(kTexA, 111u, 222u);
                        seedTexture(kTexB, 320u, 240u);
                        std::memset(mem(kObject), 0, 0x80u);
                        put32(kObject, kTexA);
                        put32(kObject + 4u, kTexB);
                        std::memcpy(mem(kObject + 8u), colours, sizeof colours);
                        put32(kObject + kFields + 0x28u, static_cast<uint32_t>(c.texture));
                        put32(kObject + kFields + 0x2cu, c.colour);
                        put32(kObject + kFields + 0x30u, static_cast<uint32_t>(c.next));
                        put32(kObject + kFields + 0x34u, c.from);
                        putF(kObject + kFields + 0x38u, c.elapsed);
                        putF(kObject + kFields + 0x3cu, c.span);
                        put32(kData_AxlBss - 0x2460u + 8u, 640u);
                        put32(kData_AxlBss - 0x2460u + 0xcu, 448u);
                    };
                    same(
                        env, seed,
                        [&] {
                            invoke<&Common_DrawFadeTextures_C01101>(env, guest, kAddr_Common_DrawFadeTextures_C01101,
                                                                    gptr<void>(kObject));
                            GA2T_CHECK(packetUsed() == !c.draws.empty());
                        },
                        [&] {
                            for (const Draw &d : c.draws)
                                Common_DrawScreenTexture_C01100(gptr<void>(kObject), d.texture, d.r, d.g, d.b, d.a);
                        },
                        __LINE__);
                }
        }

        // ------------------------------------------------------------------------------------------ C00529
        constexpr uint32_t kSprite = 0x00600000u, kPart = 0x00602000u;

        void seedSprite(int32_t kind, uint32_t flags, bool part, float ax, float ay, float az)
        {
            openPacket();
            seedTexture(kTexA, 111u, 222u);
            seedTexture(kTexB, 320u, 240u);
            std::memset(mem(kSprite), 0, 0x200u);
            std::memset(mem(kPart), 0, 0x80u);
            put32(kSprite + 8u, static_cast<uint32_t>(kind));
            put32(kSprite + 0x10u, flags);
            put32(kSprite + 0x14u, part ? kPart : 0u);
            put32(kSprite + 0x28u, kTexA);
            put32(kSprite + 0x2cu, kTexB);
            put32(kSprite + 0x30u, kTexA);
            put32(kSprite + 0x38u, 0x80402010u);
            putF(kSprite + 0x3cu, 100.0f);
            putF(kSprite + 0x40u, 50.0f);
            putF(kSprite + 0x44u, 4.0f);
            putF(kSprite + 0x48u, 2.0f);
            putF(kSprite + 0x4cu, 32.0f);
            putF(kSprite + 0x50u, 16.0f);
            putF(kSprite + 0x54u, ax);
            putF(kSprite + 0x58u, ay);
            putF(kSprite + 0x5cu, az);
            putF(kSprite + 0x60u, 2.0f);
            putF(kSprite + 0x64u, 0.5f);
            putF(kPart + 0x3cu, 10.0f);
            putF(kPart + 0x40u, 20.0f);
            putF(kPart + 0x44u, 1.0f);
            putF(kPart + 0x48u, 3.0f);
        }

        struct Quad
        {
            int32_t kind;
            uint32_t flags;
            bool part;
            float ax, ay, az;
            uint32_t texture, second;
            int preset; // the second argument of the alpha preset, -1: none
        };

        void quadCases(Env &env)
        {
            const Quad cases[]{
                {0, 0x00u, false, 0, 0, 0, kTexA, 0u, 0},
                {0, 0x10u, true, 0, 0, 0, kTexA, 0u, 1},
                {0, 0x01000020u, false, 0, 0, 0, kTexA, kTexB, 2},
                {0, 0x02000030u, false, 0, 0, 0, kTexA, kTexA, -1},
                {0, 0x03000040u, false, 0, 0, 0, kTexA, kTexB, 0},
                {0, 0x01000000u, false, 0, 0, 0.5f, kTexA, kTexB, 0},
                {0, 0x00000010u, true, 0, 0, 0.5f, kTexA, 0u, 1},
                {0, 0x01000000u, false, 0.25f, 0, 0, kTexA, kTexB, 0},
                {0, 0x00000000u, true, 0, 0.75f, 0.5f, kTexA, 0u, 0},
                {1, 0x01000000u, false, 0, 0, 0, 0u, 0u, 0},
                {1, 0x00000020u, true, 0, 0, 1.0f, 0u, 0u, 2},
                {3, 0x02000000u, false, 0.5f, 0.25f, 0, 0u, 0u, 0},
            };
            for (const Quad &c : cases)
                for (const bool guest : {false, true})
                {
                    const float x = c.part ? 11.0f : 104.0f, y = c.part ? 23.0f : 52.0f;
                    const float originX = c.part ? -178.0f : 8.0f, originY = c.part ? -13.5f : 1.0f;
                    const float width = 64.0f, height = 8.0f;
                    same(
                        env, [&] { seedSprite(c.kind, c.flags, c.part, c.ax, c.ay, c.az); },
                        [&] {
                            // kind 1 ignores a model
                            if (c.kind == 1)
                                put32(kSprite + 0x78u, 0x00604000u);
                            invoke<&Common_DrawSpriteRecord_C00529>(env, guest, kAddr_Common_DrawSpriteRecord_C00529,
                                                                    gptr<void>(kSprite), 0u);
                            GA2T_CHECK(packetUsed());
                            if (c.kind == 1)
                                put32(kSprite + 0x78u, 0u);
                        },
                        [&] {
                            if (c.preset >= 0)
                                (void)Gs_SetAlphaPreset(0u, static_cast<uint32_t>(c.preset));
                            for (const uint32_t texture : {c.texture, c.second})
                            {
                                if (texture == 0u && texture != c.texture)
                                    continue;
                                if (c.ax == 0.0f && c.ay == 0.0f && c.az == 0.0f)
                                    (void)Common_DrawQuad_C00519(texture, 0x80402010u, 0u, x - originX, y - originY, width,
                                                                 height);
                                else if (c.ax == 0.0f && c.ay == 0.0f)
                                    (void)Common_DrawRotatedQuad_C00520(texture, 0x80402010u, 0u, x, y, width, height, originX,
                                                                        originY, c.az);
                                else
                                    (void)Common_DrawSpunQuad_C00521(texture, 0x80402010u, 0u, x, y, width, height, originX,
                                                                     originY, c.ax, c.ay, c.az);
                                if (c.second == 0u)
                                    break;
                            }
                        },
                        __LINE__);
                }
        }

        // kinds outside 0..3, kind 2 with flag 0x10000 and kind 0 without a texture draw nothing
        void nothingCases(Env &env)
        {
            struct Case
            {
                int32_t kind;
                uint32_t flags, texture;
            };
            for (const Case &c : {Case{-1, 0u, kTexA}, Case{4, 0u, kTexA}, Case{2, 0x10000u, kTexA}, Case{0, 0u, 0u}})
                for (const bool guest : {false, true})
                    same(
                        env,
                        [&] {
                            seedSprite(c.kind, c.flags, false, 0, 0, 0);
                            put32(kSprite + 0x28u, c.texture);
                            if (c.kind == 2)
                                put32(kSprite + 0x78u, stubAddress(0)); // the flag is tested first
                        },
                        [&] {
                            invoke<&Common_DrawSpriteRecord_C00529>(env, guest, kAddr_Common_DrawSpriteRecord_C00529,
                                                                    gptr<void>(kSprite), 0u);
                            GA2T_CHECK(!packetUsed() && get32(kData_StateBlock_7f8d20 + 0x10u) == kPacket);
                        },
                        [] {}, __LINE__);
        }

        // +0x78 set (kinds 0, 2 and 3): C00528 (0x11ccf8) is entered with self and the entry a1 as a whole register
        constexpr uint32_t kRecord = 0x00603000u;
        void callbackCases(Env &env)
        {
            const uint64_t arg = 0x8877665544332211ull;
            for (const int32_t kind : {0, 2, 3})
                for (const bool guest : {false, true})
                {
                    std::vector<uint64_t> first;
                    same(
                        env,
                        [&] {
                            seedSprite(kind, 0x20u, false, 0, 0, 0);
                            put32(kSprite + 0x78u, stubAddress(0));
                        },
                        [&] {
                            invoke<&Common_DrawSpriteRecord_C00529>(env, guest, kAddr_Common_DrawSpriteRecord_C00529,
                                                                    gptr<void>(kSprite), arg);
                            GA2T_CHECK(!packetUsed());
                            GA2T_CHECK(stubs().seen.size() == 1u);
                            if (!stubs().seen.empty())
                            {
                                GA2T_CHECK(stubs().seen[0].a0 == arg);
                                GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a1) == kSprite);
                                first = {stubs().seen[0].a0, stubs().seen[0].a1, stubs().seen[0].a2, stubs().seen[0].a3};
                            }
                        },
                        [&] {
                            (void)Common_CallRecordCallback_C00528(gptr<void>(kSprite), arg);
                            GA2T_CHECK(stubs().seen.size() == 1u && first.size() == 4u);
                            if (!stubs().seen.empty() && first.size() == 4u)
                                GA2T_CHECK(first[0] == stubs().seen[0].a0 && first[1] == stubs().seen[0].a1 &&
                                           first[2] == stubs().seen[0].a2);
                        },
                        __LINE__);
                }
        }

        // kind 2 without a callback: byte 0x19 of the model record at +0x28 takes byte 0x18, the preset is chosen by the
        // flags and C00524 (0x11c0e0) draws self + 0x28, whose first word is that record (frame counter past the limit)
        constexpr uint32_t kClump = 0x00664200u, kColors = 0x00664400u, kContext = 0x00664500u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kLimits = 0x2da3e8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kLimits = 0x2f6bf8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kLimits = 0x2dbf68u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kLimits = 0x304e78u;
#else
        constexpr uint32_t kLimits = 0x2f7cf8u;
#endif

        void modelCases(Env &env)
        {
            constexpr uint32_t kModelSelf = kSprite + 0x28u;
            for (const uint32_t flags : {0x00u, 0x10u, 0x20u, 0x30u, 0x40u})
                for (const bool guest : {false, true})
                    same(
                        env,
                        [&] {
                            openPacket();
                            std::memset(mem(kSprite), 0, 0x200u);
                            std::memset(mem(kRecord), 0, 0x40u);
                            put32(kSprite + 8u, 2u);
                            put32(kSprite + 0x10u, flags);
                            put32(kModelSelf, kRecord);
                            put32(kRecord + 4u, 3u);
                            put32(kLimits + 12u, 10u);
                            put32(kRecord + 8u, 10u);
                            put32(kRecord + 0x10u, kClump);
                            *mem(kRecord + 0x18u) = 0u;
                            *mem(kRecord + 0x19u) = 0x5cu;
                            put32(kClump + 0xcu, 1u);
                            for (uint32_t o = 0x14u; o <= 0x3cu; o += 4u)
                                putF(kModelSelf + o, 0.25f * static_cast<float>(o));
                            put32(kModelSelf + 0x10u, 0x804020c8u);
                            put32(kData_Ptr_CgDrawColors_t187, kColors);
                            put32(kData_AxlBss - 0x2460u + 8u, 640u);
                            put32(kData_AxlBss - 0x2460u + 0xcu, 448u);
                            put32(kData_Ptr_CgDrawContext_t187, kContext);
                            put32(kContext + 0xcu, kContext + 0x40u);
                        },
                        [&] {
                            invoke<&Common_DrawSpriteRecord_C00529>(env, guest, kAddr_Common_DrawSpriteRecord_C00529,
                                                                    gptr<void>(kSprite), 0u);
                            GA2T_CHECK(get32(kContext + 0x58u) == 0xffffffffu && *mem(kRecord + 0x19u) == 0u);
                        },
                        [&] {
                            *mem(kRecord + 0x19u) = 0u;
                            if (flags != 0x30u)
                                (void)Gs_SetAlphaPreset(0u, flags == 0x20u ? 2u : flags == 0x10u ? 1u : 0u);
                            Common_DrawModelObject_C00524(gptr<void>(kModelSelf));
                        },
                        __LINE__);
        }
    }

    int runW204Draw()
    {
        const int before = t197test::counters().failures;
        draw204::Env env;
        GA2T_CHECK(env.ok);
        if (env.ok)
        {
            draw204::fadeCases(env);
            draw204::quadCases(env);
            draw204::nothingCases(env);
            draw204::callbackCases(env);
            draw204::modelCases(env);
        }
        return t197test::counters().failures - before;
    }
    GA2T_REGISTER(runW204Draw);
}
GA2_END_DISC_NS
