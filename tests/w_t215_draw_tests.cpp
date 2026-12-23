// t215: the drawers C01412, C03303, C04195, C01618, C06744 and C01137. Each native is compared over all guest memory
// (without the dead stack) with a model that calls the same callees with values worked out here from the listings.
// The fixture follows w_t206_draw_tests.cpp.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t215.h"
#include "w_t157_support.h"
#include "w_t172_support.h"
#include "w_t183_support.h"

#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t183test;

    namespace
    {
        constexpr uint32_t kBuffer215 = 0x00a80000u, kTex215 = 0x00600000u, kText215 = 0x00605000u,
                           kSelf215 = 0x00606000u, kGroups215 = 0x00607000u, kRecords215 = 0x00608000u,
                           kPoints215 = 0x0060e000u, kValues215 = 0x0060f000u, kTable215 = 0x00610000u,
                           kScratch215 = kStack - 0x1800u;

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kPanelTable215 = 0x002bceb0u, kShort215 = 0x002dd8e0u, kFormat215 = 0x002dd8e8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kPanelTable215 = 0x002d93b0u, kShort215 = 0u, kFormat215 = 0x002fa350u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kPanelTable215 = 0x002be9b0u, kShort215 = 0x002df490u, kFormat215 = 0x002df498u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kPanelTable215 = 0x002e7430u, kShort215 = 0u, kFormat215 = 0x003086d0u;
#else
        constexpr uint32_t kPanelTable215 = 0x002da458u, kShort215 = 0u, kFormat215 = 0x002fb640u;
#endif

        void putF215(uint32_t at, float f)
        {
            uint32_t bits;
            std::memcpy(&bits, &f, 4u);
            put32(at, bits);
        }
        void text215(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
        uint32_t texture215(uint32_t i) { return kTex215 + 0x80u * i; }

        void seedTexture215(uint32_t at, uint32_t width, uint32_t height)
        {
            std::memset(mem(at), 0, 0x60u);
            put32(at, 0x76543210u);
            put32(at + 4u, 0x00000002u);
            put32(at + 8u, 0x21u);
            mem(at + 0x5au)[0] = 0x10u;
            put16(at + 0x54u, static_cast<uint16_t>(width));
            put16(at + 0x56u, static_cast<uint16_t>(height));
        }

        void seedDraw215()
        {
            t172test::openPacketState(kBuffer215);
            openPacket(kBuffer215);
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
            for (uint32_t i = 0; i < 12u; ++i)
                seedTexture215(texture215(i), 16u + 4u * i, 8u + 2u * i);
            for (uint32_t c = 0x20u; c < 0x7fu; ++c)
            {
                const uint32_t slot = kData_Tab_GlyphAscii_t196 + (c - 0x20u) * 12u;
                put32(slot, (c & 15u) * 8u);
                put32(slot + 4u, c);
                put32(slot + 8u, 3u + c % 13u);
            }
            put32(kData_Word_GlyphUploadDbp_t196, 0x1234u);
            put32(kData_Word_GlyphTexture_t196, texture215(10u));
            put32(kData_Word_AsciiTexture_t196, texture215(11u));
            put32(kData_Word_AsciiTextureSeen_t196, 0u);
        }

        std::vector<uint8_t> run215(const std::function<void()> &seed, const std::function<void()> &body)
        {
            World w;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            seedDraw215();
            seed();
            w.env.prepare();
            w.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            body();
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.data() + kStack - 0x2000u, 0, 0x2100u); // the dead stack
            return out;
        }

        void compare215d(const std::function<void()> &seed, const std::function<void()> &native,
                         const std::function<void()> &model, int line)
        {
            const std::vector<uint8_t> got = run215(seed, native), want = run215(seed, model);
            size_t i = 0;
            while (i < got.size() && got[i] == want[i])
                ++i;
            if (i != got.size())
                std::fprintf(stderr, "t215 draw line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i],
                             want[i]);
            GA2T_CHECK(i == got.size());
        }

        void print215(uint32_t color, uint32_t text, float x, float y)
        {
            (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x12, color, gptr<const uint8_t>(text), x, y);
        }
        void sprite215(float x, float y, float right, float bottom, float w, float h, float alpha)
        {
            Common_DrawTexturedSprite_C00198(1u, x, y, right, bottom, 0.0f, 0.0f, w, h, alpha);
        }
        void bind215(uint32_t texture) { (void)Axl_SetRasterTextureState_C04711(texture, 0); }

        // ------------------------------------------------------------------------------------------- C01412
        void helpCases()
        {
            const auto seed = [] {
                const char *lines[] = {"Ab", "C", "Defg", "h", "IJ", "klm"};
                for (uint32_t i = 0; i < 6u; ++i)
                {
                    text215(kText215 + 0x10u * i, lines[i]);
                    put32(kData_Table_SaveLoadHelpText_t215 + 4u * i, kText215 + 0x10u * i);
                }
            };
            compare215d(
                seed, [] { Game_DrawSaveLoadHelp_C01412(); },
                [] {
                    // 0x155388: six lines from y 340 in steps of 18, x 320, size 0x12, colour 0x80808080
                    for (uint32_t i = 0; i < 6u; ++i)
                        print215(0x80808080u, kText215 + 0x10u * i, 320.0f, 340.0f + 18.0f * static_cast<float>(i));
                },
                __LINE__);
        }

        // ------------------------------------------------------------------------------------------- C03303
        void iconLabelCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kIcon = 0xdcu;
#else
            constexpr uint32_t kIcon = 0xc4u;
#endif
            const auto seed = [] {
                std::memset(mem(kSelf215), 0, 0x100u);
                put32(kSelf215 + kIcon, texture215(3u)); // 28 x 14
                text215(kText215, "Label");
            };
            compare215d(
                seed,
                [] { Game_DrawIconLabel_C03303(gptr<void>(kSelf215), 0x80123456u, gptr<const uint8_t>(kText215), 40.0f, 50.0f); },
                [] {
                    bind215(texture215(3u));
                    sprite215(40.0f, 50.0f, 68.0f, 64.0f, 28.0f, 14.0f, 1.0f);
                    const float advance = Common_DrawSjisTextNoOutline_C00288(
                        0u, 0x12, 0x80123456u, gptr<const uint8_t>(kText215), 58.0f, 50.0f);
                    const float left = 58.0f + advance;
                    bind215(texture215(3u));
                    sprite215(left, 50.0f, left + 28.0f, 64.0f, 28.0f, 14.0f, 1.0f);
                },
                __LINE__);
        }

        // ------------------------------------------------------------------------------------------- C04195
        void glyphRowCases()
        {
            struct Case
            {
                int32_t index0, index1;
                float time0, length0, time1, length1, divisor;
                float alpha0, alpha1, shift; // expected: row 0 is 1 - time/length, row 1 time/length
            };
            const Case cases[] = {
                {0, 1, 1.0f, 4.0f, 3.0f, 4.0f, 0.0f, 0.75f, 0.75f, 0.0f},
                {0, -1, 1.0f, -2.0f, 0.0f, 0.0f, 8.0f, 0.0f, 1.0f, 2.5f},
                {-1, 0, 0.0f, 0.0f, 1.0f, 0.0f, -8.0f, 0.0f, 1.0f, 0.0f},
            };
            for (const Case &k : cases)
            {
                const auto seed = [&] {
                    std::memset(mem(kSelf215), 0, 0x80u);
                    put32(kSelf215 + 4u, kGroups215);
                    std::memset(mem(kGroups215), 0, 0x40u);
                    for (uint32_t g = 0; g < 2u; ++g)
                    {
                        put32(kGroups215 + 0x10u * g + 4u, kRecords215);
                        put32(kGroups215 + 0x10u * g + 8u, kRecords215 + 2u * 0x2au);
                    }
                    for (uint32_t i = 0; i < 2u; ++i)
                    {
                        const uint32_t at = kRecords215 + 0x2au * i;
                        std::memset(mem(at), 0, 0x2au);
                        text215(at, "Ab");
                        mem(at + 0x24u)[0] = 24u;
                        put16(at + 0x26u, static_cast<uint16_t>(30u + i));
                        put16(at + 0x28u, static_cast<uint16_t>(100u + 40u * i));
                    }
                    put32(kSelf215 + 0x10u, static_cast<uint32_t>(k.index0));
                    putF215(kSelf215 + 0x14u, k.time0);
                    putF215(kSelf215 + 0x18u, k.length0);
                    putF215(kSelf215 + 0x1cu, 50.0f);
                    put32(kSelf215 + 0x2cu, 0u);
                    put32(kSelf215 + 0x30u, static_cast<uint32_t>(k.index1));
                    putF215(kSelf215 + 0x34u, k.time1);
                    putF215(kSelf215 + 0x38u, k.length1);
                    putF215(kSelf215 + 0x3cu, 70.0f);
                    putF215(kSelf215 + 0x40u, 5.0f);
                    putF215(kSelf215 + 0x44u, k.divisor);
                    putF215(kSelf215 + 0x48u, 4.0f);
                    put32(kSelf215 + 0x4cu, 1u);
                };
                compare215d(
                    seed, [] { Game_DrawGlyphRows_C04195(gptr<void>(kSelf215)); },
                    [&] {
                        // row records at +0x10 and +0x30, scroll +0xc, state +0x1c of each
                        if (k.index0 >= 0)
                            put32(kSelf215 + 0x2cu, Game_DrawScrollGlyphs_C04193(gptr<void>(kSelf215), k.index0, 0u,
                                                                                 50.0f - k.shift, k.alpha0));
                        if (k.index1 >= 0)
                            put32(kSelf215 + 0x4cu, Game_DrawScrollGlyphs_C04193(gptr<void>(kSelf215), k.index1, 1u,
                                                                                 70.0f - k.shift, k.alpha1));
                    },
                    __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------- C01618
        void layeredCases()
        {
            struct Case
            {
                uint32_t flags, width, height;
                int32_t points, passes;
            };
            const Case cases[] = {{1u, 64u, 32u, 2, 1}, {0u, 128u, 64u, 3, 2}, {0u, 64u, 32u, 0, 2},
                                  {0u, 64u, 32u, -1, 1}, {2u, 64u, 32u, 2, 0}, {0u, 64u, 32u, 1, -3}};
            for (const Case &k : cases)
            {
                const auto seed = [&] {
                    put32(kSelf215, k.flags);
                    put32(kSelf215 + 4u, k.width);
                    put32(kSelf215 + 8u, k.height);
                    put32(kSelf215 + 0xcu, kPoints215);
                    put32(kSelf215 + 0x10u, static_cast<uint32_t>(k.points));
                    put32(kSelf215 + 0x14u, kValues215);
                    put32(kSelf215 + 0x18u, kValues215 + 0x40u);
                    put32(kSelf215 + 0x1cu, static_cast<uint32_t>(k.passes));
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        putF215(kPoints215 + 8u * i, 3.5f * static_cast<float>(i) - 2.0f);
                        putF215(kPoints215 + 8u * i + 4u, 1.25f * static_cast<float>(i) + 0.5f);
                        putF215(kValues215 + 4u * i, 1.0f + 0.5f * static_cast<float>(i));
                        putF215(kValues215 + 0x40u + 4u * i, 32.0f * static_cast<float>(i + 1u));
                    }
                };
                compare215d(
                    seed, [] { Game_DrawLayeredImage_C01618(gptr<void>(kSelf215)); },
                    [&] {
                        const uint32_t s = kScratch215;
                        const uint32_t screen = Axl_GetStateMember().addr;
                        (void)Axl_GetScaledPair(0u, gptr<float>(s), gptr<float>(s + 4u));
                        (void)Axl_GetEntry12(0u, gptr<uint32_t>(s + 8u), gptr<uint32_t>(s + 0xcu),
                                             gptr<uint32_t>(s + 0x10u));
                        float x, y;
                        std::memcpy(&x, mem(s), 4u);
                        std::memcpy(&y, mem(s + 4u), 4u);
                        const float sw = static_cast<float>(get32(screen + 8u)), sh = static_cast<float>(get32(screen + 0xcu));
                        const float u = static_cast<float>(k.width) + 0.5f, v = static_cast<float>(k.height) + 0.5f;
                        uint32_t texture;
                        if ((k.flags & 1u) != 0u)
                        {
                            texture = Game_ComposeLayeredTexture_C01617(gptr<void>(kSelf215)).addr;
                            bind215(texture);
                            (void)Gs_SetAlphaBlend(0u, 0u, 2u, 2u, 1u, 0x80u);
                            (void)Gs_SetZStateContext(0u, 0u, 2u, 0u);
                            Common_DrawSprite(1, x, y, x + sw, y + sh, 0.5f, 0.5f, u, v, 128.0f);
                        }
                        else
                        {
                            texture = AxlTexCreateFrameBufferCopyTexture(gptr<const char>(0u), 1, 0u, k.width, k.height).addr;
                            bind215(texture);
                            (void)Gs_SetAlphaPreset(0u, 1u);
                            (void)Gs_SetZStateContext(0u, 0u, 2u, 0u);
                            for (int32_t pass = 0; pass < k.passes; ++pass)
                                for (int32_t p = 0; p < k.points; ++p)
                                {
                                    const float scale = 1.0f + 0.5f * static_cast<float>(pass);
                                    const float px = (3.5f * static_cast<float>(p) - 2.0f) * scale + x;
                                    const float py = (1.25f * static_cast<float>(p) + 0.5f) * scale + y;
                                    Common_DrawSprite(1, px, py, px + sw, py + sh, 0.5f, 0.5f, u, v,
                                                      32.0f * static_cast<float>(pass + 1));
                                }
                        }
                        (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
                        (void)Gs_SetAlphaPreset(0u, 0u);
                        (void)Gs_SetZStateContext(0u, get32(s + 8u), get32(s + 0xcu), get32(s + 0x10u));
                    },
                    __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------- C06744, C01137
        // texture i of seedDraw215 is (16 + 4i) x (8 + 2i)
        float wide215(uint32_t i) { return static_cast<float>(16u + 4u * i); }
        float high215(uint32_t i) { return static_cast<float>(8u + 2u * i); }
        void mark215(uint32_t i, float x, float y, float alpha)
        {
            bind215(texture215(i));
            sprite215(x, y, x + wide215(i), y + high215(i), wide215(i), high215(i), alpha);
        }
        // the frame texture i at (100, 200) with the fade, scaled about its middle
        void frame215(uint32_t i, float fade)
        {
            const float tall = high215(i) * fade;
            const float top = 200.0f + (high215(i) - tall) * 0.5f;
            (void)Gs_SetAlphaPreset(0u, 0u);
            bind215(texture215(i));
            sprite215(100.0f, top, 100.0f + wide215(i), top + tall, wide215(i), high215(i), fade);
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void panelCases215()
        {
            struct Case
            {
                uint32_t w0, w8, wC, w10, picture;
                float fade, textFade;
                uint32_t frameTexture; // table slot +8 -> 2, +0 -> 0, +4 -> 1
            };
            const Case cases[] = {{1u, 0u, 0u, 0u, 0u, 0.0f, 1.0f, 2u}, {1u, 5u, 6u, 0u, 0u, 0.5f, 0.0f, 2u},
                                  {0u, 7u, 0u, 0u, 0u, 1.0f, 0.5f, 0u}, {0u, 0u, 9u, 0u, 0u, 0.5f, 1.0f, 0u},
                                  {0u, 0u, 0u, 0u, 0u, 0.25f, 1.0f, 1u}, {0u, 3u, 4u, 1u, 0u, 1.0f, 1.0f, 0u},
                                  {1u, 0u, 0u, 0u, 6u, 1.0f, 0.75f, 2u}};
            for (const Case &k : cases)
            {
                const auto seed = [&] {
                    t157test::seedStdio();
                    std::memset(mem(kSelf215), 0, 0x80u);
                    put32(kPanelTable215, kTable215);
                    for (uint32_t i = 0; i < 4u; ++i)
                        put32(kTable215 + 4u * i, texture215(i));
                    text215(kShort215, "Sh");
                    text215(kFormat215, "Nn");
                    put32(kSelf215, k.w0);
                    put32(kSelf215 + 4u, 42u);
                    put32(kSelf215 + 8u, k.w8);
                    put32(kSelf215 + 0xcu, k.wC);
                    put32(kSelf215 + 0x10u, k.w10);
                    text215(kSelf215 + 0x14u, "Name");
                    put32(kSelf215 + 0x54u, k.picture != 0u ? texture215(k.picture) : 0u);
                    putF215(kSelf215 + 0x58u, 100.0f);
                    putF215(kSelf215 + 0x5cu, 200.0f);
                    putF215(kSelf215 + 0x64u, k.fade);
                    putF215(kSelf215 + 0x68u, k.textFade);
                };
                compare215d(
                    seed, [] { Game_DrawNoticePanel_C06744(gptr<void>(kSelf215)); },
                    [&] {
                        if (k.fade == 0.0f)
                            return;
                        frame215(k.frameTexture, k.fade);
                        if (k.textFade == 0.0f)
                            return;
                        if (k.picture != 0u)
                        {
                            const uint32_t i = k.picture;
                            mark215(i, 100.0f + 197.0f - wide215(i) * 0.5f, 200.0f + 24.0f - high215(i) * 0.5f, k.textFade);
                            return;
                        }
                        mark215(3u, 334.0f, 217.0f, k.textFade);
                        const uint32_t color =
                            (static_cast<uint32_t>(static_cast<int32_t>(k.textFade * 128.0f)) << 24u) | 0x808080u;
                        if (k.w10 != 0u)
                            print215(color, kShort215, 130.0f, 214.0f);
                        else if (k.w8 != 0u || k.wC != 0u)
                            print215(color, kFormat215, 122.0f, 214.0f);
                        print215(color, kSelf215 + 0x14u, 162.0f, 214.0f);
                        (void)Common_DrawNumber_C00281(0u, 0x10, color, 0x11u, 0, 42, 466.0f, 216.0f);
                    },
                    __LINE__);
            }
        }
#else
        void panelCases215()
        {
            struct Case
            {
                uint32_t w0, wC, w10, w18, picture, first, second;
                int32_t time;
                float fade, textFade;
                uint32_t slot, state; // table offsets of the frame texture and of the state mark
            };
            const Case cases[] = {
                {1u, 0u, 0u, 0u, 0u, 0u, 0u, 5, 0.0f, 1.0f, 0xcu, 0x14u},
                {1u, 0u, 0u, 0u, 0u, 0u, 0u, 5, 0.5f, 0.0f, 0xcu, 0x14u},
                {0u, 0u, 0u, 1u, 0u, 0u, 0u, 123, 1.0f, 0.5f, 4u, 0x10u},
                {1u, 2u, 0u, 0u, 0u, 5u, 0u, -1, 0.5f, 1.0f, 8u, 0x14u},
                {0u, 0u, 3u, 1u, 0u, 0u, 6u, 0, 1.0f, 1.0f, 0u, 0x10u},
                {0u, 4u, 0u, 0u, 0u, 5u, 6u, 77, 0.25f, 0.75f, 0x20u, 0x24u},
                {2u, 0u, 0u, 0u, 7u, 5u, 6u, 77, 1.0f, 1.0f, 0xcu, 0x24u},
            };
            // table offset -> texture
            const uint32_t offsets[] = {0u, 4u, 8u, 0xcu, 0x10u, 0x14u, 0x20u, 0x24u};
            const auto textureOf = [&](uint32_t offset) {
                uint32_t i = 0;
                while (offsets[i] != offset)
                    ++i;
                return i;
            };
            for (const Case &k : cases)
            {
                const auto seed = [&] {
                    t157test::seedStdio();
                    std::memset(mem(kSelf215), 0, 0x80u);
                    put32(kPanelTable215, kTable215);
                    for (uint32_t i = 0; i < 8u; ++i)
                        put32(kTable215 + offsets[i], texture215(i));
                    text215(kFormat215, "Nn");
                    put32(kSelf215, k.w0);
                    put32(kSelf215 + 4u, 42u);
                    put32(kSelf215 + 8u, static_cast<uint32_t>(k.time));
                    put32(kSelf215 + 0xcu, k.wC);
                    put32(kSelf215 + 0x10u, k.w10);
                    put32(kSelf215 + 0x18u, k.w18);
                    text215(kSelf215 + 0x1cu, "Name");
                    put32(kSelf215 + 0x5cu, k.picture != 0u ? texture215(8u) : 0u);
                    put32(kSelf215 + 0x60u, k.first != 0u ? texture215(8u) : 0u);
                    put32(kSelf215 + 0x64u, k.second != 0u ? texture215(9u) : 0u);
                    putF215(kSelf215 + 0x68u, 100.0f);
                    putF215(kSelf215 + 0x6cu, 200.0f);
                    putF215(kSelf215 + 0x74u, k.fade);
                    putF215(kSelf215 + 0x78u, k.textFade);
                };
                compare215d(
                    seed, [] { Game_DrawNoticePanel_C01137(gptr<void>(kSelf215)); },
                    [&] {
                        if (k.fade == 0.0f)
                            return;
                        frame215(textureOf(k.slot), k.fade);
                        if (k.textFade == 0.0f)
                            return;
                        if (k.picture != 0u)
                        {
                            mark215(8u, 100.0f + 300.0f - wide215(8u) * 0.5f, 200.0f + 24.0f - high215(8u) * 0.5f,
                                    k.textFade);
                            return;
                        }
                        if (k.first != 0u)
                            mark215(8u, 439.0f, 202.0f, k.textFade);
                        if (k.second != 0u)
                            mark215(9u, 548.0f, 203.0f, k.textFade);
                        mark215(textureOf(k.state), 429.0f, 231.0f, k.textFade);
                        const uint32_t color =
                            (static_cast<uint32_t>(static_cast<int32_t>(k.textFade * 128.0f)) << 24u) | 0x808080u;
                        print215(color, kSelf215 + 0x1cu, 132.0f, 214.0f);
                        if (k.time >= 0)
                            (void)Common_DrawAlignedSjisTextFormatted_C00280(
                                0u, 0x10, color, 0u, 1u, gptr<const char>(kFormat215),
                                static_cast<uint64_t>(k.time / 10), static_cast<uint64_t>(k.time % 10), 534.0f, 214.0f,
                                0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                        (void)Common_DrawNumber_C00281(0u, 0x10, color, 0x11u, 0, 42, 690.0f, 214.0f);
                    },
                    __LINE__);
            }
        }
#endif
    }

    int runW215Draw()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        helpCases();
        iconLabelCases();
        glyphRowCases();
        layeredCases();
        panelCases215();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW215Draw);
}
GA2_END_DISC_NS
