// t206: the drawing functions C00279, C00289, C03662 and C04193. Each native is compared with a model that calls the
// drawing callees with values worked out here from the listing. The packet and font fixture is w_t203_draw_tests.cpp's.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t196.h"
#include "w_t172_support.h"
#include "w_t183_support.h"
#include "w_t185_support.h"

#include <cstring>
#include <functional>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t183test;

    namespace
    {
        constexpr uint32_t kDrawBuffer206 = 0x00a80000u, kTexA206 = 0x00600000u, kTexB206 = 0x00601000u,
                           kText206 = 0x00605000u, kSelf206 = 0x00606000u, kGroups206 = 0x00607000u,
                           kRecords206 = 0x00608000u, kFormat206 = 0x0060c000u;

        void texture206(uint32_t at, uint32_t width, uint32_t height)
        {
            std::memset(mem(at), 0, 0x60u);
            put32(at, 0x76543210u);
            put32(at + 4u, 0x00000002u);
            put32(at + 8u, 0x21u);
            mem(at + 0x5au)[0] = 0x10u;
            put16(at + 0x54u, static_cast<uint16_t>(width));
            put16(at + 0x56u, static_cast<uint16_t>(height));
        }

        void seedDraw206()
        {
            t172test::openPacketState(kDrawBuffer206);
            openPacket(kDrawBuffer206);
            put32(Axl_GetStateMember().addr + 8u, 640u);
            put32(Axl_GetStateMember().addr + 0xcu, 448u);
            put32(Axl_GetStateMember().addr + 0x28u, 0x8cu);
            constexpr uint32_t table = kData_BlockTable_7f96e8;
            put16(table + 0x2004u, 0u);
            put16(table + 0x2008u, 2u);
            put16(table + 0x200au, 0x100u);
            put16(table + 0x200cu, 2u);
            put32(kData_NodeList_7fb700, kData_NodeList_7fb700);
            put32(kData_NodeList_7fb700 + 4u, kData_NodeList_7fb700);
            AxlFixedMemPool_Init(gptr<void>(kData_TexPool), kTexEntries, 0x60 * 4, 0x60);
            texture206(kTexA206, 64u, 32u);
            texture206(kTexB206, 16u, 8u);
            for (uint32_t c = 0x20u; c < 0x7fu; ++c)
            {
                const uint32_t slot = kData_Tab_GlyphAscii_t196 + (c - 0x20u) * 12u;
                put32(slot, (c & 15u) * 8u);
                put32(slot + 4u, c);
                put32(slot + 8u, 3u + c % 13u);
            }
            put32(kData_Word_GlyphUploadDbp_t196, 0x1234u);
            put32(kData_Word_GlyphTexture_t196, kTexA206);
            put32(kData_Word_AsciiTexture_t196, kTexB206);
            put32(kData_Word_AsciiTextureSeen_t196, 0u);
        }

        std::vector<uint8_t> run206(const std::function<void()> &seed, const std::function<void()> &body)
        {
            World w;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            seedDraw206();
            seed();
            w.env.prepare();
            body();
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.data() + kStack - 0x2000u, 0, 0x2100u); // the dead stack
            return out;
        }

        // ------------------------------------------------------------------------------------------- C00289
        void narrowTextCases()
        {
            for (const int32_t size : {36, 20, 4})
            {
                float got = -1.0f, want = -2.0f;
                const auto seed = [] { text(kText206, "Narrow text!"); };
                const auto a = run206(seed, [&] {
                    got = Common_DrawSjisTextNarrow_C00289(kTexA206, size, 0x80402010u, gptr<const uint8_t>(kText206), 30.0f,
                                                           40.0f);
                });
                const auto b = run206(seed, [&] {
                    want = Common_DrawSjisText_C00278(kTexA206, size, size - 4, 0x80402010u, gptr<const uint8_t>(kText206),
                                                      30.0f, 40.0f);
                });
                GA2T_CHECK(a == b);
                GA2T_CHECK(floatBitsOf(got) == floatBitsOf(want));
            }
        }

        // ------------------------------------------------------------------------------------------- C00279
        void printTextCases()
        {
            for (const int alignment : {0, 1})
            {
                float got = -1.0f, want = -2.0f;
                std::string buffer;
                const auto seed = [] {
                    t185test::seedStdout();
                    text(kFormat206, "%d:%d:%d:%d");
                };
                const float x = 100.0f + static_cast<float>(alignment), y = 50.0f;
                const auto a = run206(seed, [&] {
                    got = Common_PrintAlignedText_C00279(kTexA206, 36, 0x80112233u, gptr<const char>(kFormat206), 11u, 22u,
                                                         33u, 44u, x, y, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f);
                    buffer = reinterpret_cast<const char *>(mem(kStack - 0x470u));
                });
                const auto b = run206(seed, [&] {
                    text(kText206, "11:22:33:44");
                    want = Common_DrawAlignedSjisText_C00277(kTexA206, 36, 0x80112233u, 0u, 0u,
                                                             gptr<const uint8_t>(kText206), x, y);
                    std::memset(mem(kText206), 0, 12u);
                });
                GA2T_CHECK(buffer == "11:22:33:44");
                GA2T_CHECK(a == b);
                GA2T_CHECK(floatBitsOf(got) == floatBitsOf(want));
            }
            // the frame: the four register arguments at +0x450, the float arguments at +0x438, the cut at +0x3ff
            run206(
                [] {
                    t185test::seedStdout();
                    text(kFormat206, "");
                },
                [] {
                    mem(kStack - 0x470u + 0x3ffu)[0] = 0x77u;
                    (void)Common_PrintAlignedText_C00279(kTexA206, 36, 1u, gptr<const char>(kFormat206), 0xa1u, 0xa2u, 0xa3u,
                                                         0xa4u, 0.0f, 0.0f, 1.5f, 2.5f, 3.5f, 4.5f, 5.5f, 6.5f);
                    const uint32_t sp = kStack - 0x470u;
                    GA2T_CHECK(mem(sp + 0x3ffu)[0] == 0u);
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        GA2T_CHECK(get32(sp + 0x450u + 8u * i) == 0xa1u + i);
                        GA2T_CHECK(get32(sp + 0x454u + 8u * i) == 0u);
                    }
                    for (uint32_t i = 0; i < 6u; ++i)
                        GA2T_CHECK(get32(sp + 0x438u + 4u * i) == floatBitsOf(1.5f + static_cast<float>(i)));
                });
        }

        // ------------------------------------------------------------------------------------------- C03662
        void indexedTextureCases()
        {
            for (const int32_t index : {0, 3})
                for (const float alpha : {1.0f, 0.25f})
                {
                    const auto seed = [&] {
                        std::memset(mem(kSelf206), 0, 0x200u);
                        put32(kSelf206 + 0x94u + 4u * static_cast<uint32_t>(index), kTexA206);
                    };
                    const auto a = run206(seed, [&] {
                        Game_DrawIndexedTexture_C03662(gptr<void>(kSelf206), index, 12.0f, 34.0f, alpha);
                    });
                    const auto b = run206(seed, [&] {
                        (void)Axl_SetRasterTextureState_C04711(kTexA206, 0);
                        Common_DrawTexturedSprite_C00198(1u, 12.0f, 34.0f, 76.0f, 66.0f, 0.0f, 0.0f, 64.0f, 32.0f, alpha);
                    });
                    GA2T_CHECK(a == b);
                }
        }

        // ------------------------------------------------------------------------------------------- C04193
        struct Glyph
        {
            int16_t x, y;
            uint8_t size, kind;
        };

        void scrollGlyphCases()
        {
            const std::vector<Glyph> glyphs = {
                {10, -300, 24, 0}, // above the screen
                {20, -124, 24, 0}, // its bottom edge at 0 with scroll 100: skipped
                {30, -123, 24, 0}, // one line of it visible
                {40, 0, 30, 1},    {50, 100, 20, 2},
                {60, 380, 24, 3},  // at 480: drawn
                {70, 381, 24, 0},  // below
                {80, 900, 24, 0},  // far below
                {90, 10, 24, 0},
            };
            const int32_t index = 2;
            const float scroll = 100.0f;
            struct Level
            {
                float alpha;
                uint32_t outline;
            };
            const Level levels[] = {{1.0f, 0x80000000u}, {0.5f, 0x40000000u}, {-1.0f, 0x80000000u}, {33554432.0f, 0xff000000u}};
            for (const Level &level : levels)
                for (const uint32_t first : {0u, 1u, 4u, 6u, 9u, 0xffffffffu})
                {
                    const auto seed = [&] {
                        std::memset(mem(kSelf206), 0, 0x20u);
                        put32(kSelf206 + 4u, kGroups206);
                        std::memset(mem(kGroups206), 0, 0x40u);
                        put32(kGroups206 + 0x20u + 4u, kRecords206);
                        put32(kGroups206 + 0x20u + 8u, kRecords206 + 0x2au * static_cast<uint32_t>(glyphs.size()));
                        std::memset(mem(kRecords206), 0, 0x200u);
                        for (uint32_t i = 0; i < glyphs.size(); ++i)
                        {
                            const uint32_t at = kRecords206 + 0x2au * i;
                            text(at, "Ab");
                            mem(at + 0x24u)[0] = glyphs[i].size;
                            mem(at + 0x25u)[0] = glyphs[i].kind;
                            put16(at + 0x26u, static_cast<uint16_t>(glyphs[i].x));
                            put16(at + 0x28u, static_cast<uint16_t>(glyphs[i].y));
                        }
                    };
                    uint32_t got = 0x1234u, want = first;
                    const auto a = run206(seed, [&] {
                        got = Game_DrawScrollGlyphs_C04193(gptr<void>(kSelf206), index, first, scroll, level.alpha);
                    });
                    const auto b = run206(seed, [&] {
                        bool drawn = false;
                        for (uint32_t i = first; i < glyphs.size(); ++i)
                        {
                            const Glyph &g = glyphs[i];
                            const float y = static_cast<float>(g.y) + scroll;
                            if (y + static_cast<float>(g.size) <= 0.0f || y > 480.0f)
                                continue;
                            if (!drawn)
                                want = i;
                            drawn = true;
                            const uint32_t flags = g.kind == 1u ? 10u : g.kind == 2u ? 9u : 8u;
                            (void)Common_DrawAlignedSjisText_C00277(0u, g.size, level.outline | 0x707070u, level.outline, flags,
                                                                    gptr<const uint8_t>(kRecords206 + 0x2au * i),
                                                                    static_cast<float>(g.x), y);
                        }
                    });
                    GA2T_CHECK(a == b);
                    GA2T_CHECK(got == want);
                }
        }
    }

    int runW206Draw()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        narrowTextCases();
        printTextCases();
        indexedTextureCases();
        scrollGlyphCases();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW206Draw);
}
GA2_END_DISC_NS
