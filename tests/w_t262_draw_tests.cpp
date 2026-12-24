// t262: the sprite wrappers read a3, and the cursor wrapper reads t0.
// Compare the packet and drawing state with a direct call on the selected object.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t185.h"
#include "w_t185_support.h"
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
        constexpr uint32_t kSprite0 = 0x00610000u, kSprite1 = 0x00611000u, kSprite2 = 0x00612000u,
                           kSprite3 = 0x00613000u, kTexture = 0x00618000u;
        constexpr uint64_t kHigh = 0x9abcde1200000000ull;
        void seedSprites262()
        {
            openPacket();
            seedTexture(kTexture, 200u, 100u);
            const uint32_t sprites[]{kSprite0, kSprite1, kSprite2, kSprite3};
            for (unsigned i = 0; i < 4u; ++i)
            {
                const uint32_t s = sprites[i];
                std::memset(mem(s), 0, 0x80u);
                put32(s, 0u);                 // quad
                put32(s + 8u, 3u);            // keep the current blend preset
                put32(s + 0xcu, (i & 1u) ? kTexture : 0u);
                put32(s + 0x10u, 0x98123456u + i);
                putF(s + 0x14u, 10.0f + 20.0f * i);
                putF(s + 0x18u, 20.0f + 10.0f * i);
                putF(s + 0x1cu, 110.0f + 20.0f * i);
                putF(s + 0x20u, 70.0f + 10.0f * i);
                putF(s + 0x24u, 4.0f);
                putF(s + 0x28u, 8.0f);
                putF(s + 0x38u, 1.0f);
                putF(s + 0x3cu, 0.5f);
            }
        }

        std::vector<uint8_t> drawing262()
        {
            std::vector<uint8_t> out(mem(kPacket), mem(kPacket) + 0x4000u);
            out.insert(out.end(), mem(kData_StateBlock_7f8d20), mem(kData_StateBlock_7f8d20) + 0x70u);
            return out;
        }

        template <auto Fn>
        int runSprite262(uint32_t entry)
        {
            EnvGuard guard;
            const int before = counters().failures;
            std::vector<uint8_t> previous;
            for (bool guest : {true, false})
                for (uint32_t selected : {kSprite2, kSprite3})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    clearState();
                    stubs().reset();
                    fresh(env);
                    seedSprites262();
                    invoke<Fn>(env, guest, entry, kHigh | kSprite0, kHigh | kSprite1, kHigh | kSprite2, kHigh | selected);
                    const auto got = drawing262();
                    GA2T_CHECK(packetUsed() && get64(kStack - 0x10u) == kReturn);
                    clearState();
                    stubs().reset();
                    fresh(env);
                    seedSprites262();
                    Common_DrawSpriteObject_C00527(gptr<void>(selected));
                    GA2T_CHECK(got == drawing262());
                    if (!previous.empty())
                        GA2T_CHECK(got != previous);
                    previous = got;
                }
            return counters().failures - before;
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCursor0 = 0x00640000u, kCursor1 = 0x00640100u, kCursor2 = 0x00640200u,
                           kCursor3 = 0x00640300u, kCursorSpriteA = 0x00641000u, kCursorSpriteB = 0x00642000u,
                           kCursorTexA = 0x00644000u, kCursorTexB = 0x00645000u;

        void seedCursors262()
        {
            t185test::seedStdout();
            std::memcpy(mem(kData_Str_LoadFail1_t180), "W ", 3u);
            std::memcpy(mem(kData_Str_ClutUploadImage_t185), "I\n", 3u);
            openPacket();
            seedTexture(kCursorTexA, 64u, 32u);
            seedTexture(kCursorTexB, 16u, 8u);
            for (uint32_t sprite : {kCursorSpriteA, kCursorSpriteB})
            {
                put32(sprite + 8u, sprite == kCursorSpriteA ? kCursorTexA : kCursorTexB);
                put32(sprite + 0xcu, 7u);
                put32(sprite + 0x10u, 3u);
            }
            const uint32_t cursors[]{kCursor0, kCursor1, kCursor2, kCursor3};
            for (unsigned i = 0; i < 4u; ++i)
            {
                const uint32_t c = cursors[i];
                std::memset(mem(c), 0, 0x80u);
                put32(c + 0x10u, i == 0u ? 0u : kCursorSpriteB);
                put32(c + 0x14u, i >= 2u ? kCursorSpriteA : 0u);
                putF(c + 0x1cu, 100.0f + 10.0f * i);
                putF(c + 0x20u, 200.0f);
                putF(c + 0x24u, 5.5f);
                putF(c + 0x28u, -8.0f);
                putF(c + 0x34u, 0.75f);
                putF(c + 0x38u, 0.2f * i);
            }
        }
#endif
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    int runW262CursorC07201()
    {
        EnvGuard guard;
        const int before = counters().failures;
        for (bool guest : {true, false})
            for (uint32_t selected : {kCursor0, kCursor1, kCursor2, kCursor3})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                clearState();
                stubs().reset();
                fresh(env);
                seedCursors262();
                invoke<&Game_DrawCursorCrossFadeFromT0_C07201>(env, guest, kAddr_Game_DrawCursorCrossFadeFromT0_C07201,
                    kHigh | kCursor0, kHigh | kCursor1, kHigh | kCursor2, kHigh | kCursor3, kHigh | selected);
                const auto got = drawing262();
                GA2T_CHECK(packetUsed() == (selected != kCursor0));
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                clearState();
                stubs().reset();
                fresh(env);
                seedCursors262();
                Game_DrawCursorCrossFade_C07195(gptr<void>(selected));
                GA2T_CHECK(got == drawing262());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW262CursorC07201);
#endif
    int runW262SpriteC02649() { return runSprite262<&Game_DrawSpriteFromA3_C02649>(kAddr_Game_DrawSpriteFromA3_C02649); }
    GA2T_REGISTER(runW262SpriteC02649);
    int runW262SpriteC02689() { return runSprite262<&Game_DrawSpriteFromA3_C02689>(kAddr_Game_DrawSpriteFromA3_C02689); }
    GA2T_REGISTER(runW262SpriteC02689);
#if !GA2_FAMILY_IS(A)
    int runW262SpriteC02740() { return runSprite262<&Game_DrawSpriteFromA3_C02740>(kAddr_Game_DrawSpriteFromA3_C02740); }
    GA2T_REGISTER(runW262SpriteC02740);
#endif
    int runW262SpriteC02741() { return runSprite262<&Game_DrawSpriteFromA3_C02741>(kAddr_Game_DrawSpriteFromA3_C02741); }
    GA2T_REGISTER(runW262SpriteC02741);
#if !GA2_FAMILY_IS(A)
    int runW262SpriteC02778() { return runSprite262<&Game_DrawSpriteFromA3_C02778>(kAddr_Game_DrawSpriteFromA3_C02778); }
    GA2T_REGISTER(runW262SpriteC02778);
#endif
}
GA2_END_DISC_NS
