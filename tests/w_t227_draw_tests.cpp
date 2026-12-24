// t227: the scroll list, the event overlay and the log entry. Each native is compared over all guest memory (without the
// dead stack) with a model that calls the same callees with values worked out here from the listings. The fixture
// follows w_t215_draw_tests.cpp.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t215.h"
#include "ga2/data_addr_wave_t227.h"
#include "ga2/data_addr_wave_t38.h"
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
    using namespace t183test;

    namespace
    {
        constexpr uint32_t kBuffer227d = 0x00a80000u, kTex227d = 0x00600000u, kText227d = 0x00605000u,
                           kSelf227d = 0x00606000u, kObj227d = 0x00608000u, kMessage227d = 0x00609000u,
                           kTable227d = 0x0060c000u, kSlots227d = 0x0060c100u, kGens227d = 0x0060c200u,
                           kMgr227d = 0x0060c300u, kDb227d = 0x0060c400u, kHeader227d = 0x0060c800u,
                           kRoot227d = 0x0060c900u, kValues227d = 0x0060ca00u, kRing227d = 0x0060d000u,
                           kMovie227d = 0x0060d100u, kEntry227d = 0x0060e000u;

        constexpr uint32_t perDisc227d(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
        {
            const uint32_t values[5]{a, b, c, d, e}; // zettai, mugen-1, mugen-2, eigou-1, eigou-2
            return values[GA2_DISC];
        }

        void putF227d(uint32_t at, float f)
        {
            uint32_t bits;
            std::memcpy(&bits, &f, 4u);
            put32(at, bits);
        }
        void text227d(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
        uint32_t texture227d(uint32_t i) { return kTex227d + 0x80u * i; }

        void seedDraw227()
        {
            t172test::openPacketState(kBuffer227d);
            openPacket(kBuffer227d);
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
            {
                const uint32_t at = texture227d(i);
                std::memset(mem(at), 0, 0x60u);
                put32(at, 0x76543210u);
                put32(at + 4u, 0x00000002u);
                put32(at + 8u, 0x21u);
                mem(at + 0x5au)[0] = 0x10u;
                put16(at + 0x54u, static_cast<uint16_t>(16u + 4u * i));
                put16(at + 0x56u, static_cast<uint16_t>(8u + 2u * i));
            }
            for (uint32_t c = 0x20u; c < 0x7fu; ++c)
            {
                const uint32_t slot = kData_Tab_GlyphAscii_t196 + (c - 0x20u) * 12u;
                put32(slot, (c & 15u) * 8u);
                put32(slot + 4u, c);
                put32(slot + 8u, 3u + c % 13u);
            }
            put32(kData_Word_GlyphUploadDbp_t196, 0x1234u);
            put32(kData_Word_GlyphTexture_t196, texture227d(10u));
            put32(kData_Word_AsciiTexture_t196, texture227d(11u));
            put32(kData_Word_AsciiTextureSeen_t196, 0u);
        }

        std::vector<uint8_t> run227d(const std::function<void()> &seed, const std::function<void()> &body)
        {
            World w;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            seedDraw227();
            seed();
            w.env.prepare();
            w.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            body();
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.data() + kStack - 0x3000u, 0, 0x3100u); // the dead stack
            return out;
        }

        void compare227d(const std::function<void()> &seed, const std::function<void()> &native,
                         const std::function<void()> &model, int line)
        {
            const std::vector<uint8_t> got = run227d(seed, native), want = run227d(seed, model);
            size_t i = 0;
            while (i < got.size() && got[i] == want[i])
                ++i;
            if (i != got.size())
                std::fprintf(stderr, "t227 draw line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i],
                             want[i]);
            GA2T_CHECK(i == got.size());
        }

        // ------------------------------------------------------------------------------------------- C01403
        void seedList227(uint32_t count, uint32_t top, int32_t movie, uint32_t visible, uint32_t title)
        {
            t157test::seedStdio();
            std::memset(mem(kSelf227d), 0, 0x40u);
            put32(kRing227d, kRing227d); // no sprites
            put32(kSelf227d, kRing227d);
            put32(kSelf227d + 4u, kMovie227d);
            put32(kSelf227d + 0xcu, kValues227d);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kValues227d + 4u * i, 0x1000u + i); // the movie names' words
            put32(kSelf227d + 0x10u, count);
            put32(kSelf227d + 0x14u, static_cast<uint32_t>(movie));
            put32(kSelf227d + 0x18u, top + 1u);
            put32(kSelf227d + 0x1cu, top);
            put32(kSelf227d + 0x24u, title);
            std::memset(mem(kMovie227d), 0, 0x40u);
            put32(kMovie227d + 8u, 4u);
            put32(kMovie227d + 0x10u, visible ? 0x20000000u : 0u);
            putF227d(kMovie227d + 0x30u, 2.0f);
            const char *lines[] = {"Ab", "C", "Defg", "h", "IJ", "klm"};
            for (uint32_t i = 0; i < 6u; ++i)
            {
                text227d(kText227d + 0x10u * i, lines[i]);
                put32(kData_Table_SaveLoadHelpText_t215 + 4u * i, kText227d + 0x10u * i);
            }
            text227d(kData_Str_ScrollListTitle_t227, "t");
        }

        void scrollListCases227()
        {
            const auto native = [] { Game_DrawScrollList_C01403(gptr<void>(kSelf227d)); };
            const auto sprites = [] { Common_DrawSpriteList_C00557(gptr<void>(kRing227d)); };
            struct Bar
            {
                uint32_t count, top;
                int32_t movie;
                uint32_t visible;
                int32_t y, height;
            };
            // thumb: top * 384 / count below 32, (end - top) * 384 / count high, end = min(top + 24, count)
            const Bar bars[] = {{40u, 30u, -1, 1u, 320, 96}, {100u, 0u, -1, 0u, 32, 92}, {7u, 2u, 3, 0u, 141, 274},
                                {24u, 30u, -5, 0u, 512, -96}};
            for (const Bar &k : bars)
                compare227d([&] { seedList227(k.count, k.top, k.movie, k.visible, 1u); }, native,
                            [&] {
                                sprites();
                                Common_FillRect_C00301(0x20, 0x20, 8, 0x180, 0x80303030u);
                                Common_FillRect_C00301(0x20, k.y, 8, k.height, 0x80606060u);
                                Game_DrawSaveLoadHelp_C01412();
                            },
                            __LINE__);
            // an empty list
            compare227d([] { seedList227(0u, 0u, -1, 0u, 1u); }, native, sprites, __LINE__);
            // a playing movie, without and with its title bar (the title text itself is formatted and thrown away)
            compare227d([] { seedList227(40u, 0u, 0, 1u, 0u); }, native, sprites, __LINE__);
            compare227d([] { seedList227(40u, 0u, 2, 1u, 1u); }, native,
                        [&] {
                            sprites();
                            Common_FillRect_C00301(0x3c, 0x1c, 0x140, 0x18, 0x50000000u);
                            // 2.0 s at 1/60 s a frame, rounded: frame 120; the word of movie 2
                            (void)Game_FormatDiscarded_C01402(0x40u, 0x20u,
                                                              gptr<const char>(kData_Str_ScrollListTitle_t227), 120u,
                                                              0x1002u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                                              0.0f, 0.0f);
                        },
                        __LINE__);
        }

        // ------------------------------------------------------------------------------------------- C03589
        constexpr uint32_t kTitle227 = perDisc227d(0xa0u, 0xa4u, 0xa0u, 0xccu, 0xa4u);
        constexpr uint32_t kMessageAt227 = perDisc227d(0x67cu, 0x680u, 0x67cu, 0x6a8u, 0x680u);
        constexpr uint32_t kSelected227 = perDisc227d(0x98u, 0x9cu, 0x98u, 0xc4u, 0x9cu);
        constexpr uint32_t kReady227 = GA2_DISC_IS(EIGOU_1) ? 0x1c0u : 0x1a8u,
                           kTime227 = GA2_DISC_IS(EIGOU_1) ? 0x1bcu : 0x1a4u,
                           kStateAt227 = GA2_DISC_IS(EIGOU_1) ? 0x1c4u : 0x1acu,
                           kModeAt227 = GA2_DISC_IS(EIGOU_1) ? 0x1c8u : 0x1b0u,
                           kIcon227 = GA2_DISC_IS(EIGOU_1) ? 0xdcu : 0xc4u;

        // the handle table and the interface manager, handle 4 being entry 2 (generation 3) of the table
        void seedHandle227()
        {
            put32(kData_Ptr_HandleTable_t104, kTable227d);
            put32(kData_Ptr_InterfaceMgr_t104, kMgr227d);
            std::memset(mem(kTable227d), 0, 0x400u);
            put32(kTable227d + 4u, kSlots227d);
            put32(kTable227d + 8u, kSlots227d + 0x20u);
            put32(kTable227d + 0x14u, kGens227d);
            put32(kGens227d + 8u, 3u);
            put32(kSlots227d + 8u, kObj227d);
            std::memset(mem(kMgr227d), 0, 0x80u);
            put32(kMgr227d + 0x14u, 0x00030002u);
        }

        void seedOverlay227(uint32_t flags, uint32_t ready, uint32_t state, uint32_t mode, const char *title)
        {
            seedHandle227();
            std::memset(mem(kObj227d), 0, 0x400u);
            put32(kObj227d + kReady227, ready);
            putF227d(kObj227d + kTime227, -1.0f);
            put32(kObj227d + kStateAt227, state);
            put32(kObj227d + kModeAt227, mode);
            put32(kObj227d + kIcon227, texture227d(3u));
            std::memset(mem(kSelf227d), 0, 0x700u);
            put32(kSelf227d + 0x48u, flags);
            put32(kSelf227d + kSelected227, 0xffffffffu);
            text227d(kSelf227d + kTitle227, title);
            put32(kSelf227d + kMessageAt227, kMessage227d);
            std::memset(mem(kMessage227d), 0, 0x2000u);
            for (uint32_t i = 0; i < 2u; ++i)
            {
                mem(kMessage227d + 8u * i + 1u)[0] = 18u;
                put16(kMessage227d + 8u * i + 2u, static_cast<uint16_t>('A' + i));
                put32(kMessage227d + 8u * i + 4u, 0x80808080u);
            }
            put32(kMessage227d + 0x1c08u, 2u);
            put32(kMessage227d + 0x1c0cu, 2u);
        }

        void overlayCases227()
        {
            const auto native = [] { Game_DrawEventOverlay_C03589(gptr<void>(kSelf227d)); };
            const auto nothing = [] {};
            // not active, hidden, not ready
            compare227d([] { seedOverlay227(0u, 1u, 0u, 0u, "Ti"); }, native, nothing, __LINE__);
            compare227d([] { seedOverlay227(0x50u, 1u, 0u, 0u, "Ti"); }, native, nothing, __LINE__);
            compare227d([] { seedOverlay227(0x10u, 0u, 0u, 0u, "Ti"); }, native, nothing, __LINE__);
            // bit 3: the choice list
            compare227d([] { seedOverlay227(0x18u, 1u, 0u, 0u, "Ti"); }, native,
                        [] { Game_DrawChoiceList_C03588(gptr<void>(kSelf227d)); }, __LINE__);
            struct Look
            {
                uint32_t state, mode, color;
                float line;
            };
            constexpr uint32_t kDark = 0x80000000u, kGrey = 0x80808080u;
#if GA2_DISC_IS(EIGOU_1)
            const Look looks[] = {{0u, 1u, kGrey, 376.0f},  {6u, 1u, kGrey, 376.0f},  {6u, 2u, kDark, 376.0f},
                                  {7u, 1u, kDark, 376.0f},  {11u, 1u, kDark, 376.0f}, {12u, 1u, kDark, 24.0f},
                                  {13u, 0u, kGrey, 376.0f}, {18u, 0u, kGrey, 376.0f}, {19u, 1u, kDark, 376.0f},
                                  {0xffffffffu, 1u, kDark, 376.0f}};
#else
            const Look looks[] = {{0u, 1u, kGrey, 376.0f},  {4u, 1u, kGrey, 376.0f},  {4u, 2u, kDark, 376.0f},
                                  {5u, 1u, kDark, 376.0f},  {9u, 1u, kDark, 376.0f},  {10u, 1u, kDark, 24.0f},
                                  {11u, 0u, kGrey, 376.0f}, {14u, 0u, kGrey, 376.0f}, {15u, 1u, kDark, 376.0f},
                                  {0xffffffffu, 1u, kDark, 376.0f}};
#endif
            for (const Look &k : looks)
                compare227d([&] { seedOverlay227(0x10u, 1u, k.state, k.mode, "Ti"); }, native,
                            [&] {
                                Game_DrawIconLabel_C03303(gptr<void>(kObj227d), k.color,
                                                          gptr<const uint8_t>(kSelf227d + kTitle227), 122.0f, k.line);
                                Game_DrawObjectText_C03282(gptr<const uint8_t>(kMessage227d), 0x00ffffffu, 122.0f,
                                                           k.line + 22.0f);
                            },
                            __LINE__);
            // no title: only the message, on the first line
            compare227d([] { seedOverlay227(0x10u, 1u, 0u, 0u, ""); }, native,
                        [] { Game_DrawObjectText_C03282(gptr<const uint8_t>(kMessage227d), 0x00ffffffu, 122.0f, 376.0f); },
                        __LINE__);
        }

        // ------------------------------------------------------------------------------------------- C03647
        constexpr uint32_t kSpeaker227 = perDisc227d(0x2cu, 0x3cu, 0x2cu, 0x4cu, 0x3cu);
        constexpr uint32_t kFace227 = perDisc227d(0x34u, 0x42u, 0x34u, 0x52u, 0x42u);
        constexpr uint32_t kBody227 = perDisc227d(0x40u, 0x4cu, 0x40u, 0x80u, 0x4cu);
        constexpr uint32_t kChoices227 = perDisc227d(0x36u, 0x42u, 0x36u, 0x52u, 0x42u);
        constexpr uint32_t kAnswer227 = perDisc227d(0x3eu, 0x4au, 0x3eu, 0x5au, 0x4au);
        constexpr uint32_t kNative227 = kStack - 0x2d0u; // the frame of the native

        void seedEntryCommon227(uint16_t kind)
        {
            seedHandle227();
            std::memset(mem(kObj227d), 0, 0x400u);
            put32(kObj227d + kIcon227, texture227d(3u));
            std::memset(mem(kSelf227d), 0, 0x100u);
            put32(kSelf227d + 0x94u, texture227d(1u));
            put32(kSelf227d + 0x98u, texture227d(2u));
            std::memset(mem(kEntry227d), 0, 0x400u);
            put16(kEntry227d + 0xau, kind);
        }
        // a resource database with the one key 3 whose entries are 40 bytes each
        void seedDb227()
        {
            put32(kData_Ptr_2d4820, kDb227d);
            std::memset(mem(kDb227d), 0, 0x160u);
            put32(kDb227d + 8u, kHeader227d);
            put32(kHeader227d + 4u, kRoot227d);
            std::memset(mem(kRoot227d), 0, 0x40u);
            put32(kRoot227d + 0x10u, 3u);
            put32(kRoot227d + 0x14u, kValues227d);
            std::memset(mem(kValues227d), 0, 0x200u);
            text227d(kValues227d + 40u, "Nm");
        }

        float g_height227 = -1.0f;
        void entry227(uint32_t color)
        {
            g_height227 = Game_DrawLogEntry_C03647(gptr<void>(kSelf227d), color, gptr<void>(kEntry227d), 60.0f, 100.0f);
        }
        // The model's calls run on the native's stack pointer, so that the buffers of the native are at the same place.
        template <class Body>
        void onFrame227(Body body)
        {
            R5900Context &c = *::ga2::g_env.ctx;
            const uint64_t stack = get(c, 29u);
            set(c, 29u, kNative227);
            body();
            set(c, 29u, stack);
        }
        uint32_t bits227d(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, 4u);
            return b;
        }

        void logEntryCases227()
        {
            constexpr uint32_t kColor = 0x80123456u, kMsg = kEntry227d + 0x20u;
            const auto native = [] { entry227(kColor); };

            // any other kind: nothing, one margin high
            g_height227 = -1.0f;
            compare227d([] { seedEntryCommon227(9u); }, native, [] {}, __LINE__);
            compare227d([] { seedEntryCommon227(9u); }, native, [] {}, __LINE__);
            GA2T_CHECK(bits227d(g_height227) == bits227d(22.0f));

            // a message without a speaker, and one whose speaker is not in the database, and one with a title
            for (const int32_t speaker : {-1, 5, 3})
            {
                const auto seed = [&] {
                    seedEntryCommon227(1u);
                    seedDb227();
                    put16(kMsg + kSpeaker227, static_cast<uint16_t>(speaker));
                    mem(kMsg + kFace227)[0] = 1u;
                    text227d(kMsg + kBody227, "Ab\nCd");
                };
                int32_t drawn = -1;
                g_height227 = -1.0f;
                compare227d(seed, native,
                            [&] {
                                onFrame227([&] {
                                    const gptr<void> buffer(kNative227);
                                    if (speaker >= 0)
                                    {
                                        const bool found = Game_CopyAdvResourceText_C03587(
                                                               gptr<char>(kNative227 + 0x200u), speaker, 1u) != 0;
                                        if (found)
                                            Game_DrawIconLabel_C03303(gptr<void>(kObj227d), kColor,
                                                                      gptr<const uint8_t>(kNative227 + 0x200u), 60.0f,
                                                                      100.0f);
                                    }
                                    (void)Game_ParseTextToBytes_C03283(buffer, 0x200,
                                                                       gptr<const uint8_t>(kMsg + kBody227));
                                    drawn = speaker >= 0
                                                ? Game_DrawTextLines_C03586(kColor, 0x13,
                                                                            gptr<const uint8_t>(kNative227), 60.0f,
                                                                            122.0f) + 1
                                                : Game_DrawTextLines_C03586(kColor, 0x14,
                                                                            gptr<const uint8_t>(kNative227), 60.0f,
                                                                            100.0f);
                                });
                            },
                            __LINE__);
                GA2T_CHECK(bits227d(g_height227) == bits227d(static_cast<float>(drawn * 22 + 22)));
                GA2T_CHECK(drawn >= (speaker >= 0 ? 2 : 1));
            }

            // a choice: found at the second place, not found, a negative count
            struct Choice
            {
                uint8_t count, chosen;
                int32_t found;
            };
            for (const Choice &k : {Choice{3u, 7u, 1}, Choice{3u, 5u, -1}, Choice{0x80u, 7u, -1}})
            {
                const auto seed = [&] {
                    seedEntryCommon227(2u);
                    mem(kMsg + kChoices227)[0] = k.count;
                    mem(kMsg + kChoices227 + 1u)[0] = k.chosen;
                    mem(kMsg + kChoices227 + 2u)[0] = 1u;
                    mem(kMsg + kChoices227 + 3u)[0] = 7u;
                    mem(kMsg + kChoices227 + 4u)[0] = 9u;
                    text227d(kMsg + kAnswer227 + 65u, "Yes");
                    text227d(kData_Str_LogNoAnswer_t227, "No");
                };
                g_height227 = -1.0f;
                compare227d(seed, native,
                            [&] {
                                onFrame227([&] {
                                    Game_DrawIndexedTexture_C03662(gptr<void>(kSelf227d), 0, 60.0f, 100.0f, 1.0f);
                                    const uint32_t line = k.found == 1 ? kMsg + 65u + kAnswer227
                                                                       : kData_Str_LogNoAnswer_t227;
                                    (void)Common_DrawSjisTextNoOutline_C00288(0x00ffffffu, 0x12, kColor,
                                                                              gptr<const uint8_t>(line), 78.0f, 100.0f);
                                });
                            },
                            __LINE__);
                GA2T_CHECK(bits227d(g_height227) == bits227d(44.0f));
            }

            // a numbered item: the node of kind 4 in the entry's list
            const auto seedItem = [] {
                seedEntryCommon227(3u);
                t157test::seedStdio();
                put16(kEntry227d + 8u, 2u);
                put32(kEntry227d + 0x10u, kEntry227d + 0x100u);
                put32(kEntry227d + 0x100u, kEntry227d + 0x10u);
                put16(kEntry227d + 0x10au, 4u);
                put32(kEntry227d + 0x114u, static_cast<uint32_t>(-7));
                text227d(kData_Str_LogItemFormat_t227, "N%d");
            };
            g_height227 = -1.0f;
            compare227d(seedItem, native,
                        [] {
                            onFrame227([] {
                                Game_DrawIndexedTexture_C03662(gptr<void>(kSelf227d), 1, 60.0f, 100.0f, 1.0f);
                                (void)Libc_sprintf_C05663(gptr<char>(kNative227 + 0x240u),
                                                          gptr<const char>(kData_Str_LogItemFormat_t227),
                                                          static_cast<uint64_t>(-7ll), 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f,
                                                          0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                                (void)Common_DrawSjisTextNoOutline_C00288(0x00ffffffu, 0x12, kColor,
                                                                          gptr<const uint8_t>(kNative227 + 0x240u),
                                                                          78.0f, 100.0f);
                            });
                        },
                        __LINE__);
            GA2T_CHECK(bits227d(g_height227) == bits227d(44.0f));
        }
    }

    int runW227Draws()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        scrollListCases227();
        overlayCases227();
        logEntryCases227();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW227Draws);
}
GA2_END_DISC_NS
