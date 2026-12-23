// t218: the drawing of C02948 (gauge quad), C01129 (sprite glyphs) and C04093 (option menu). Each native is compared with
// a model that calls the same callees with values worked out here by hand: memory below the stack must come out equal.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t218.h"
#include "w_t157_support.h"
#include "w_t172_support.h"
#include "w_t183_support.h"

#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace draw218
    {
        using namespace t183test;

        constexpr uint32_t kBuffer = 0x00a80000u, kTexA = 0x00600000u, kTexB = 0x00601000u, kSelf = 0x00606000u,
                           kRecord = 0x00609000u, kSprite = 0x00609400u, kRows = 0x0060a000u, kTable = 0x0060a800u,
                           kLabels = 0x0060b000u, kGlyphs = 0x0060c000u, kEntries = 0x00610000u;
        constexpr uint32_t kCompared = 0x01f00000u;

        void putF(uint32_t at, float f) { put32(at, floatBitsOf(f)); }

        void texture(uint32_t at, uint32_t width, uint32_t height)
        {
            std::memset(mem(at), 0, 0x60u);
            put32(at, 0x76543210u);
            put32(at + 4u, 0x00000002u);
            put32(at + 8u, 0x21u);
            mem(at + 0x5au)[0] = 0x10u;
            put16(at + 0x54u, static_cast<uint16_t>(width));
            put16(at + 0x56u, static_cast<uint16_t>(height));
        }

        // an open packet, the register block, the video memory tables and a texture pool of eight entries
        void seedDraw()
        {
            t172test::openPacketState(kBuffer);
            for (uint32_t i = 0; i < 0xc0u; ++i)
                mem(Axl_AddrOf_7f8e10().addr + i)[0] = static_cast<uint8_t>(i * 5u + 3u);
            put32(Axl_GetStateMember().addr + 8u, 640u);
            put32(Axl_GetStateMember().addr + 0xcu, 448u);
            put32(Axl_GetStateMember().addr + 0x1cu, 640u);
            put32(Axl_GetStateMember().addr + 0x28u, 0x8cu);
            constexpr uint32_t table = kData_BlockTable_7f96e8;
            put16(table + 0x2004u, 0u);
            put16(table + 0x2008u, 2u);
            put16(table + 0x200au, 0x100u);
            put16(table + 0x200cu, 2u);
            put32(kData_NodeList_7fb700, kData_NodeList_7fb700);
            put32(kData_NodeList_7fb700 + 4u, kData_NodeList_7fb700);
            AxlFixedMemPool_Init(gptr<void>(kData_TexPool), kTexEntries, 0x60 * 8, 0x60);
            texture(kTexA, 64u, 32u);
            texture(kTexB, 16u, 8u);
        }

        std::vector<uint8_t> run(const std::function<void()> &seed, const std::function<void()> &body)
        {
            World w;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            std::memset(mem(kSelf), 0, 0x1000u);
            seedDraw();
            seed();
            w.env.prepare();
            w.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            ::ga2::g_env.ctx = &w.env.ctx;
            body();
            return std::vector<uint8_t>(mem(0u), mem(0u) + kCompared);
        }

        // `draws` says whether the case puts anything into the packet buffer
        void compare(const std::function<void()> &seed, const std::function<void()> &native,
                     const std::function<void()> &model, bool draws, int line)
        {
            const std::vector<uint8_t> before = run(seed, [] {});
            const std::vector<uint8_t> got = run(seed, native);
            const std::vector<uint8_t> want = run(seed, model);
            size_t i = 0;
            while (i < kCompared && got[i] == want[i])
                ++i;
            if (i != kCompared)
                std::fprintf(stderr, "t218 draw line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i],
                             want[i]);
            GA2T_CHECK(i == kCompared);
            const bool drawn = std::memcmp(got.data() + kBuffer, before.data() + kBuffer, 0x2000u) != 0;
            GA2T_CHECK(drawn == draws);
        }

        // ---------------------------------------------------------------- C02948
        void gauge()
        {
            struct Case
            {
                uint32_t blend;
                int preset; // the alpha preset selected, -1 none
                float objectX;
            };
            const Case cases[] = {{0u, 0, 10.0f}, {1u, 1, 10.0f}, {2u, 2, 10.0f}, {3u, -1, 10.0f}, {0x11u, 1, 1.0f}};
            for (const Case &c : cases)
            {
                compare(
                    [&] {
                        put32(kRecord + 0x8u, c.blend);
                        put32(kRecord + 0xcu, kTexA);
                        put32(kRecord + 0x10u, 0x000180ffu); // +0x10 ff, +0x11 80, +0x12 01, +0x13 00
                        putF(kRecord + 0x14u, 4.0f);
                        putF(kRecord + 0x18u, 8.0f);
                        putF(kRecord + 0x1cu, 20.0f);
                        putF(kRecord + 0x20u, 24.0f);
                        putF(kRecord + 0x24u, 2.0f);
                        putF(kRecord + 0x28u, 4.0f);
                        putF(kRecord + 0x38u, 2.0f);
                        putF(kRecord + 0x3cu, 2.0f);
                        putF(kSelf + 0x70u, c.objectX);
                        putF(kSelf + 0x74u, 20.0f);
                    },
                    [] {
                        (void)Game_DrawGaugeQuad_C02948(0u, 0u, 0u, gptr<void>(kRecord), gptr<void>(kSelf));
                    },
                    [&] {
                        // 16 by 16, offset (2, 4) and scale 2: u = 4 + 2 - 4 - 0.5, textureY = 8 + 4 - 8 - 0.5 = 3.5;
                        // ratio = texture height 32 / height 32 = 1
                        if (c.preset >= 0)
                            (void)Gs_SetAlphaPreset(0u, static_cast<uint32_t>(c.preset));
                        (void)Axl_SetRasterTextureState_C04711(uint64_t{kTexA}, 0);
                        Axl_SetRecordBytes_2cf4a0(128u, 64u, 1u, 0u);
                        if (c.objectX == 10.0f)
                            Axl_SetRectF(0.0f, 6.5f, 64.0f, 20.0f);
                        else
                            Axl_SetRectF(0.0f, 0.0f, 64.0f, 17.5f); // shifted = -2.5
                        Axl_SetRecordCorners4_2cf4a0(0u, 1.5f, c.objectX, 33.5f, c.objectX + 20.0f);
                        (void)Axl_CopyRecordTail_C04798();
                    },
                    true, __LINE__);
            }
        }

        // ---------------------------------------------------------------- C01129
        void glyphs()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kTextures = 0xd0u + 0xcu, kStride = 0x150u;
#else
            constexpr uint32_t kTextures = 0xc0u + 0xcu, kStride = 0x12cu;
#endif
            struct Case
            {
                uint32_t opacity, alpha;
                int16_t number;
            };
            // the glyph number must be at least 2 for the two textures; 51 / 255 of 128 truncates to 25
            for (const Case c : {Case{255u, 128u, 2}, Case{51u, 25u, 3}, Case{255u, 128u, 1}, Case{255u, 128u, -1}})
            {
                const bool two = c.number >= 2;
                compare(
                    [&] {
                        std::memset(mem(kSprite), 0, 0x40u);
                        put32(kSprite, 1u); // a kind C00527 does not draw
                        mem(kSprite + 0x13u)[0] = static_cast<uint8_t>(c.opacity);
                        putF(kSprite + 0x14u, 100.0f);
                        putF(kSprite + 0x18u, 50.0f);
                        std::memset(mem(kGlyphs), 0, 0x4000u);
                        // code 0x1b is glyph 1; row 2: entry 13
                        const uint32_t entry = kGlyphs + 13u * kStride;
                        put16(entry + 4u, static_cast<uint16_t>(c.number));
                        put16(entry + 6u, 1u);
#if GA2_DISC_IS(EIGOU_1)
                        put32(kSelf + 0x10cu, 2u);
                        put32(kSelf + 0x11cu, kRows);
                        put32(kRows + 0x34u, kGlyphs);
#else
                        put32(kSelf + 0xf8u, 2u);
                        put32(kSelf + 0xf4u, 1u);
                        put32(kSelf + 0x108u, kRows);
                        put32(kRows + 0x10u + 0x14u, kGlyphs);
#endif
                        put32(kSelf + kTextures + 4u, kTexA);
                        put32(kSelf + kTextures + 8u, kTexB);
                        put32(kSelf + kTextures + 12u, kTexB);
                    },
                    [] {
                        Game_DrawSpriteGlyphs_C01129(gptr<void>(kSelf), 0u, 0u, 0x1bu, gptr<void>(kSprite));
                    },
                    [&] {
                        Common_DrawSpriteObject_C00527(gptr<void>(kSprite));
                        if (!two)
                            return;
                        const auto one = [&](uint32_t texture, float x, float y, float w, float h) {
                            (void)Gs_SetAlphaPreset(0u, 0u);
                            (void)Axl_SetRasterTextureState_C04711(uint64_t{texture}, 0);
                            Axl_SetRectF(0.0f, 0.0f, w, h);
                            Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, c.alpha);
                            Axl_SetRecordCorners4_2cf4a0(0u, x, y, x + w, y + h);
                            (void)Axl_CopyRecordTail_C04798();
                        };
                        // the first is texture entry+6 at (+10, +9), the second texture entry+4 at (+35, +9)
                        one(kTexA, 110.0f, 59.0f, 64.0f, 32.0f);
                        one(kTexB, 135.0f, 59.0f, 16.0f, 8.0f);
                    },
                    two, __LINE__);
            }
        }

        // ---------------------------------------------------------------- C04093
        uint32_t label(uint32_t n) { return kLabels + 8u * n; }

        void optionMenu()
        {
            compare(
                [] {
                    t157test::seedStdio(); // the "%d" of the number rows
                    for (uint32_t code = 0x20u; code < 0x7fu; ++code)
                    {
                        const uint32_t slot = kData_Tab_GlyphAscii_t196 + (code - 0x20u) * 12u;
                        put32(slot, 0x11u);
                        put32(slot + 4u, code);
                        put32(slot + 8u, 8u);
                    }
                    put32(kData_Word_GlyphUploadDbp_t196, 0x1234u);
                    put32(kData_Word_GlyphTexture_t196, kTexA);
                    put32(kData_Word_AsciiTexture_t196, kTexB);
                    put32(kData_Word_AsciiTextureSeen_t196, 0u);

                    const auto text = [](uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); };
                    text(kData_Str_MenuTitle_t218, "M");
                    text(kData_Str_MenuNumber_t218, "%d");
                    text(kData_Str_MenuNoChoice_t218, "J");
                    text(kData_Str_MenuOn_t218, "K");
                    text(kData_Str_MenuOff_t218, "L");
                    for (uint32_t i = 0; i < 9u; ++i)
                    {
                        const char one[2] = {static_cast<char>('A' + i), '\0'};
                        text(label(i), one);
                    }
                    put32(kSelf + 0x48u, 1u);
                    put32(kSelf + 0x4cu, 1u); // the first row is scrolled off
                    put32(kSelf + 0x50u, 2u); // the chosen row
                    put32(kSelf + 0x58u, kRows);
                    put32(kSelf + 0x5cu, kRows + 7u * 0x20u);
                    std::memset(mem(kRows), 0, 7u * 0x20u);
                    const uint32_t kinds[7] = {0u, 0u, 1u, 1u, 1u, 2u, 2u};
                    const uint32_t values[7] = {5u, 7u, 1u, 0xffffffffu, 2u, 1u, 0u};
                    for (uint32_t i = 0; i < 7u; ++i)
                    {
                        put32(kRows + 0x20u * i, label(i));
                        put32(kRows + 0x20u * i + 4u, kinds[i]);
                        put32(kRows + 0x20u * i + 0x10u, values[i]);
                        put32(kRows + 0x20u * i + 0x1cu, kTable);
                    }
                    put32(kTable + 4u, kEntries);
                    put32(kTable + 8u, kEntries + 16u); // two choices
                    put32(kEntries + 4u, label(7u));
                    put32(kEntries + 12u, label(8u));
                },
                [] { Game_DrawOptionMenu_C04093(gptr<void>(kSelf)); },
                [] {
                    const auto text = [](uint32_t color, uint32_t at, float x, float y) {
                        (void)Common_DrawSjisTextNoOutline_C00288(0x00ffffffu, 0x12, color, gptr<const uint8_t>(at), x, y);
                    };
                    Common_FillRect_C00301(0x76, 0x18, 0x1b8, 0x12, 0x80d0d0d0u);
                    text(0x80000000u, kData_Str_MenuTitle_t218, 122.0f, 24.0f);
                    Common_FillRect_C00301(0x76, 0x2a, 0x1b8, 0x198, 0x60000000u);
                    // 7 rows, top 1: thumb at 408 / 7 = 58 below the track's top, 6 * 408 / 7 = 349 high
                    Common_FillRect_C00301(0x226, 0x2a, 8, 0x198, 0x80303030u);
                    Common_FillRect_C00301(0x226, 0x2a + 58, 8, 349, 0x80606060u);
                    const uint32_t plain = 0x80808080u, chosen = 0x80000080u;
                    text(plain, label(1u), 122.0f, 46.0f);
                    (void)Common_PrintAlignedText_C00279(0x00ffffffu, 0x12, plain,
                                                         gptr<const char>(kData_Str_MenuNumber_t218), 7u, 0u, 0u, 0u,
                                                         410.0f, 46.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                    text(chosen, label(2u), 122.0f, 66.0f);
                    text(chosen, label(8u), 410.0f, 66.0f); // choice 1
                    text(plain, label(3u), 122.0f, 86.0f);
                    text(plain, kData_Str_MenuNoChoice_t218, 410.0f, 86.0f); // choice -1
                    text(plain, label(4u), 122.0f, 106.0f);
                    text(plain, kData_Str_MenuNoChoice_t218, 410.0f, 106.0f); // choice 2 of 2
                    text(plain, label(5u), 122.0f, 126.0f);
                    text(plain, kData_Str_MenuOn_t218, 410.0f, 126.0f);
                    text(plain, label(6u), 122.0f, 146.0f);
                    text(plain, kData_Str_MenuOff_t218, 410.0f, 146.0f);
                },
                true, __LINE__);
        }
    }

    int runW218Draws()
    {
        const int before = draw218::counters().failures;
        draw218::gauge();
        draw218::glyphs();
        draw218::optionMenu();
        return draw218::counters().failures - before;
    }
    GA2T_REGISTER(runW218Draws);
}
GA2_END_DISC_NS
