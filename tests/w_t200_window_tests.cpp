// t200 tests of the portrait window C03290. The memory below the stacks after the native is compared with that after a
// model that draws the quads listed by hand here (the listing's order), each through the same callees.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t197_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t197test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00600000u, kTextures = 0x00610000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kS = 0x18u, kBase = 0x68u, kSetSize = 13u, kKinds = 7u, kPlates = 5u, kBannerSecond = 22u;
#else
        constexpr uint32_t kS = 0u, kBase = 0x60u, kSetSize = 11u, kKinds = 5u, kPlates = 3u, kBannerSecond = 20u;
#endif

        // texture n: 10 + n wide, 40 + n high
        uint32_t texture(uint32_t n) { return kTextures + 0x100u * n; }

        struct Window
        {
            uint32_t hidden, kind, mode;
            float time, opacity, fullHeight, plate;
            float fullWidth = 424.0f;
        };

        void seedWindow(const Window &c)
        {
            openPacket();
            std::memset(mem(kSelf), 0x77, 0x300u);
            for (uint32_t n = 0; n < 40u; ++n)
                seedTexture(texture(n), 10u + n, 40u + n);
            for (uint32_t n = 0; n < 26u; ++n)
                put32(kSelf + kBase + 4u * n, texture(n));
            for (uint32_t i = 0; i < 3u; ++i)
            {
                put32(kSelf + kS + 0xb8u + 4u * i, texture(30u + i));
                putF(kSelf + kS + 0x14cu + 8u * i, 11.0f + static_cast<float>(i));
                putF(kSelf + kS + 0x150u + 8u * i, 21.0f + static_cast<float>(i));
            }
            const uint32_t at = kSelf + kS;
            put32(at + 0xc8u, 8u);    // left cap
            put32(at + 0xccu, 64u);   // stretched width
            put32(at + 0xd0u, 12u);   // right cap
            put32(at + 0xd4u, 6u);    // top cap
            put32(at + 0xd8u, 32u);   // stretched height
            put32(at + 0xdcu, 10u);   // bottom cap
            put32(at + 0xe0u, c.hidden);
            putF(at + 0xe4u, 300.0f); // target
            putF(at + 0xe8u, 80.0f);
            putF(at + 0xecu, c.fullWidth); // full size
            putF(at + 0xf0u, c.fullHeight);
            putF(at + 0xf4u, 100.0f); // start
            putF(at + 0xf8u, 200.0f);
            putF(at + 0xfcu, 0.5f);
            putF(at + 0x100u, c.opacity);
            putF(at + 0x164u, c.time);
            put32(at + 0x1acu, c.kind);
            put32(at + 0x1b0u, c.mode);
            for (uint32_t k = 0; k < 8u; ++k)
                putF(kData_PortraitPlate_t200 + 4u * k, c.plate);
        }

        void quad(uint32_t tex, int32_t alpha, int32_t width, int32_t height, float x, float y, float right,
                  float bottom)
        {
            (void)Axl_SetRasterTextureState_C04711(wide(tex), 0);
            Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, static_cast<uint32_t>(alpha));
            Axl_SetRect(0, 0, width, height);
            Axl_SetRecordCorners4_2cf4a0(0x00ffffffu, x, y, right, bottom);
            (void)Axl_CopyRecordTail_C04798();
        }

        // picture n at (x, y), stretched by (sx, sy), if the opacity reaches one step
        void picture(uint32_t n, int32_t alpha, float x, float y, float sx, float sy)
        {
            if (alpha > 0)
                quad(texture(n), alpha, static_cast<int32_t>(10u + n), static_cast<int32_t>(40u + n), x, y,
                     x + static_cast<float>(10u + n) * sx, y + static_cast<float>(40u + n) * sy);
        }

        void flash(uint32_t i, int32_t alpha)
        {
            const uint32_t n = 30u + i;
            const float x = 11.0f + static_cast<float>(i), y = 21.0f + static_cast<float>(i);
            quad(texture(n), alpha, static_cast<int32_t>(10u + n), static_cast<int32_t>(40u + n), x, y,
                 x + static_cast<float>(10u + n), y + static_cast<float>(40u + n));
        }

        struct Flashes
        {
            float time;
            int32_t alpha[3]; // 0: not drawn
        };

        void modelWindow(const Window &c, const Flashes &flashes)
        {
            if (static_cast<int32_t>(c.hidden) >= 0)
                return;
            const bool second = c.kind < kKinds && c.mode == 1u;
            const uint32_t set = second ? kSetSize : 0u;
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            (void)Gs_SetAlphaPreset(0u, 0u);
#endif
            for (uint32_t i = 0; i < 3u; ++i)
                if (flashes.alpha[i] > 0)
                    flash(i, flashes.alpha[i]);
            if (c.opacity <= 0.0f)
                return;
            const int32_t alpha = c.opacity == 0.75f ? 96 : c.opacity == 1.0f ? 128 : 0;
            const bool low = c.fullHeight == 104.0f;
            // open 0.5: the window's corner is (200, 140); 202 to spread sideways
            const bool narrow = c.fullWidth == 44.0f;
            const float left = 200.0f, top = 140.0f, barX = narrow ? 0.1875f : 3.15625f;
            const float barY = low ? 1.375f : 3.375f, bottomY = low ? 187.0f : 251.0f;
            const float middleX = 204.0f, middleY = 143.0f, rightX = narrow ? 216.0f : 406.0f;
            if (c.kind == 0u && low)
            { // the banner is drawn whatever its opacity
                const uint32_t n = second ? kBannerSecond : 9u;
                quad(texture(n), alpha, 27, 0x80, 190.5f, 127.0f, 204.0f, 191.0f);
            }
            else if (!(kS != 0u && c.kind == 1u))
            {
                picture(set + 0u, alpha, left, top, 0.5f, 0.5f);
                picture(set + 1u, alpha, left, middleY, 0.5f, barY);
                picture(set + 2u, alpha, left, bottomY, 0.5f, 0.5f);
            }
            if (c.kind >= 1u && c.kind <= kPlates && low)
            {
                const float nameX = 100.0f + (c.plate - 127.0f) * 0.5f, nameY = 127.0f, nameRight = nameX + 24.0f;
                uint32_t n = second ? 21u : 10u;
                if (kS != 0u)
                {
                    n = second ? 23u : 10u;
                    if (c.kind == 1u)
                        n += 1u;
                    if (c.kind == 5u)
                        n += 2u;
                }
                picture(n, alpha, nameX, nameY, 0.5f, 0.5f);
                if (middleX < nameX)
                {
                    const float scale = (nameX - middleX) / 64.0f;
                    picture(set + 3u, alpha, middleX, top, scale, 0.5f);
                    picture(set + 4u, alpha, middleX, middleY, scale, barY);
                    picture(set + 5u, alpha, middleX, bottomY, scale, 0.5f);
                }
                if (nameRight < rightX)
                {
                    const float scale = (rightX - nameRight) / 64.0f;
                    picture(set + 3u, alpha, nameRight, top, scale, 0.5f);
                    picture(set + 4u, alpha, nameRight, middleY, scale, barY);
                    picture(set + 5u, alpha, nameRight, bottomY, scale, 0.5f);
                }
            }
            else
            {
                picture(set + 3u, alpha, middleX, top, barX, 0.5f);
                picture(set + 4u, alpha, middleX, middleY, barX, barY);
                picture(set + 5u, alpha, middleX, bottomY, barX, 0.5f);
            }
            if (kS != 0u && c.kind == 5u)
                return;
            picture(set + 6u, alpha, rightX, top, 0.5f, 0.5f);
            picture(set + 7u, alpha, rightX, middleY, 0.5f, barY);
            picture(set + 8u, alpha, rightX, bottomY, 0.5f, 0.5f);
        }

        void windowCases200(Env &env)
        {
            const Flashes none{0.0f, {0, 0, 0}};
            const auto check = [&](const Window &c, const Flashes &flashes, int line) {
                same(
                    env, [&] { seedWindow(c); },
                    [&] {
                        Game_DrawPortraitWindow_C03290(gptr<void>(kSelf));
                    },
                    [&] { modelWindow(c, flashes); }, line);
            };
            // every kind, both picture sets, both heights, with the name plate in the middle
            for (const uint32_t kind : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 0x80000000u})
                for (const uint32_t mode : {0u, 1u, 2u})
                    for (const float height : {104.0f, 232.0f})
                        check({0xffffffffu, kind, mode, 0.0f, 0.75f, height, 527.0f}, none, __LINE__);
            // the name plate against the two ends of the stretched part
            for (const float plate : {227.0f, 335.0f, 527.0f, 691.0f, 727.0f})
                for (const uint32_t kind : {1u, 2u, 3u, 5u})
                    check({0x80000000u, kind, 0u, 0.0f, 1.0f, 104.0f, plate}, none, __LINE__);
            // a window so narrow that the plate covers the whole stretched part: no side bar
            for (const uint32_t kind : {0u, 1u, 2u, 5u})
                for (const float height : {104.0f, 232.0f})
                    check({0xffffffffu, kind, 0u, 0.0f, 0.75f, height, 335.0f, 44.0f}, none, __LINE__);
            // shown only while the hide word is negative
            check({0u, 2u, 0u, 1.0f, 0.75f, 104.0f, 527.0f}, none, __LINE__);
            check({0x7fffffffu, 2u, 0u, 1.0f, 0.75f, 104.0f, 527.0f}, none, __LINE__);
            // no window without opacity; an opacity that rounds to nothing still draws the banner
            for (const float opacity : {0.0f, -1.0f, 0.001f})
                for (const uint32_t kind : {0u, 2u})
                    check({0xffffffffu, kind, 0u, 0.0f, opacity, 104.0f, 527.0f}, none, __LINE__);
            // the three flashes, on their own and under the window
            const Flashes times[] = {{1.0f, {128, 128, 128}},    {0.875f, {64, 96, 106}}, {0.75f, {0, 64, 85}},
                                     {0.5f, {0, 0, 42}},         {0.2500001f, {0, 0, 0}}, {-1.0f, {0, 0, 0}},
                                     {0.8125f, {32, 80, 96}}};
            for (const Flashes &f : times)
                for (const float opacity : {0.0f, 0.75f})
                    check({0xffffffffu, 2u, 1u, f.time, opacity, 232.0f, 527.0f}, f, __LINE__);
            // something was drawn at all
            clearState();
            fresh(env);
            seedWindow({0xffffffffu, 2u, 0u, 1.0f, 0.75f, 104.0f, 527.0f});
            Game_DrawPortraitWindow_C03290(gptr<void>(kSelf));
            GA2T_CHECK(packetUsed());
        }
    }

    int runW200Window()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        windowCases200(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW200Window);
}
GA2_END_DISC_NS
