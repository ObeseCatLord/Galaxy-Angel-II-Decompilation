// t196: the drawing routines (C00276, C00282, C01273, C03648, C03308). The whole memory image after the native is
// compared with that after a model which calls the same drawing callees with arguments worked out here, by hand where
// possible. Glyph boxes use a size of 36, so one of the 18 glyph units is exactly 2 pixels.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/fpu.h"
#include "w_t172_support.h"
#include "w_t183_support.h"

#include <cstring>
#include <functional>
#include <initializer_list>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t183test;

    namespace
    {
        constexpr uint32_t kDrawBuffer = 0x00a80000u;
        constexpr uint32_t kTexA = 0x00600000u, kTexB = 0x00601000u, kTexC = 0x00602000u, kTexD = 0x00603000u,
                           kTarget = 0x00604000u, kText = 0x00605000u, kSelf = 0x00606000u, kBox = 0x00607000u;

        void texture196(uint32_t at, uint32_t width, uint32_t height)
        {
            std::memset(mem(at), 0, 0x60u);
            put32(at, 0x76543210u);
            put32(at + 4u, 0x00000002u);
            put32(at + 8u, 0x21u);
            mem(at + 0x5au)[0] = 0x10u; // a render target of neither buffer: always usable
            put16(at + 0x54u, static_cast<uint16_t>(width));
            put16(at + 0x56u, static_cast<uint16_t>(height));
        }

        void seedDraw196()
        {
            t172test::openPacketState(kDrawBuffer);
            openPacket(kDrawBuffer);
            for (uint32_t i = 0; i < 0xc0u; ++i)
                mem(Axl_AddrOf_7f8e10().addr + i)[0] = static_cast<uint8_t>(i * 5u + 3u);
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
            texture196(kTexA, 64u, 32u);
            texture196(kTexB, 16u, 8u);
            texture196(kTexC, 24u, 12u);
            texture196(kTexD, 48u, 40u);
        }

        std::vector<uint8_t> memory196()
        {
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.data() + kStack - 0x2000u, 0, 0x2100u); // the dead stack
            return out;
        }

        // Runs `seed` then `body` in a fresh world and returns the memory left.
        std::vector<uint8_t> run196(const std::function<void()> &seed, const std::function<void()> &body)
        {
            World w;
            seedDraw196();
            seed();
            w.env.prepare();
            body();
            return memory196();
        }
        void same196(const std::function<void()> &seed, const std::function<void()> &native,
                     const std::function<void()> &model)
        {
            const std::vector<uint8_t> got = run196(seed, native);
            const std::vector<uint8_t> want = run196(seed, model);
            GA2T_CHECK(got == want);
        }

        // ---------------------------------------------------------------- the two fonts
        constexpr uint32_t kDbp = 0x1234u;
        struct Ascii
        {
            uint32_t code, u, v, w;
        };
        const Ascii kA{'A', 10u, 20u, 7u}, kB{'B', 40u, 60u, 17u}, kN{'~', 3u, 5u, 1u}, kBang{'!', 0u, 0u, 8u};

        void seedFonts(uint32_t seen)
        {
            for (const Ascii &g : {kA, kB, kN, kBang})
            {
                const uint32_t slot = kData_Tab_GlyphAscii_t196 + (g.code - 0x20u) * 12u;
                put32(slot, g.u);
                put32(slot + 4u, g.v);
                put32(slot + 8u, g.w);
            }
            put32(kData_Word_GlyphUploadDbp_t196, kDbp);
            put32(kData_Word_GlyphTexture_t196, kTexA);
            put32(kData_Word_AsciiTexture_t196, kTexB);
            put32(kData_Word_AsciiTextureSeen_t196, seen);
        }
        uint64_t clampOf(const Ascii &g)
        {
            return 0xaull | (uint64_t{g.u} << 4) | (uint64_t{g.u + g.w - 1u} << 14) | (uint64_t{g.v} << 24) |
                   (uint64_t{g.v + 17u} << 34);
        }
        // one glyph as the listing draws it
        void ascii196(const Ascii &g, bool setTexture, float x, float y, float right, float bottom)
        {
            if (setTexture)
                (void)Axl_SetRasterTextureStateModified_C04712(kTexB, 0, 8u, 0u, 0u, 0u, clampOf(g));
            else
                (void)Gs_SetClamp(0u, clampOf(g));
            Axl_SetRect(static_cast<int32_t>(g.u), static_cast<int32_t>(g.v), static_cast<int32_t>(g.w), 18);
            Axl_SetRecordCorners4_2cf4a0(kTarget, x, y, right, bottom);
            (void)Axl_CopyRecordTail_C04798();
        }
        void kanji196(uint32_t at, bool setTexture, float x, float y, float size)
        {
            const uint32_t record =
                Sjis_FindGlyphRecord(gptr<const uint8_t>(at), gptr<void>(kData_Tab_GlyphKanji_t196)).addr;
            (void)AxlTexMgrAddUploadImagePacket(kDbp, 2u, 0x14u, 0u, 0u, 24u, 24u, record);
            if (setTexture)
            {
                (void)Axl_SetRasterTextureState_C04711(kTexA, 0);
                Axl_SetRect(0, 0, 24, 24);
            }
            else
                (void)Gs_WriteRegister(0x3fu, 0u);
            Axl_SetRecordCorners4_2cf4a0(kTarget, x, y, x + size, y + size);
            (void)Axl_CopyRecordTail_C04798();
        }

        // ---------------------------------------------------------------- C00276
        void textCases()
        {
            // A, B, a full width space, two kanji (lead bytes of both ranges), '~', an unprintable byte, a half width
            // katakana byte, '!', then A again
            const uint8_t text[] = {'A', 'B', 0x81, 0x40, 0x82, 0xa0, 0xe0, 0x41, 0x81, 0x41, '~', 0x1f, 0xb1, '!',
                                    'A', 0};
            for (const bool proportional : {false, true})
                for (const uint32_t seen : {static_cast<uint32_t>(kTexB), 0x5555u, 0u})
                {
                    float result = 0.0f, want = 0.0f;
                    const auto seed = [&] {
                        seedFonts(seen);
                        std::memcpy(mem(kText), text, sizeof text);
                    };
                    same196(
                        seed,
                        [&] {
                            result = Common_DrawSjisText_C00276(kTarget, 36, 0x80402010u, proportional ? 7 : 0,
                                                                gptr<const uint8_t>(kText), 100.0f, 200.0f);
                        },
                        [&] {
                            Axl_SetRecordBytes_2cf4a0(0x10u, 0x20u, 0x40u, 0x80u);
                            uint32_t bound = 0u;
                            float x = 100.0f;
                            const float y = 200.0f;
                            const auto small = [&](const Ascii &g) {
                                const bool set = bound != seen;
                                ascii196(g, set, x, y, x + 2.0f * static_cast<float>(g.w), y + 36.0f);
                                if (set)
                                    bound = kTexB;
                                const float wide = 2.0f * static_cast<float>(g.w + 1u);
                                x += proportional && wide < 18.0f ? 18.0f : wide;
                            };
                            const auto big = [&](uint32_t offset) {
                                const bool set = bound != kTexA;
                                kanji196(kText + offset, set, x, y, 36.0f);
                                bound = kTexA;
                                x += 36.0f;
                            };
                            const auto none = [&] { x += 20.0f; };
                            small(kA); // 16 wide: below half of 36
                            small(kB); // 36 wide
                            x += 36.0f;
                            big(4u);
                            big(6u);
                            big(8u);
                            small(kN); // 4 wide
                            none();
                            none();
                            small(kBang); // 18 wide: not below half
                            small(kA);
                            want = x;
                        });
                    GA2T_CHECK(floatBitsOf(result) == floatBitsOf(want));
                }
            // the empty string only sets the colour
            float result = 0.0f;
            same196([] { seedFonts(0u); put32(kText, 0u); },
                    [&] {
                        result = Common_DrawSjisText_C00276(kTarget, 36, 0x01020304u, 0, gptr<const uint8_t>(kText), 3.0f,
                                                            4.0f);
                    },
                    [] { Axl_SetRecordBytes_2cf4a0(4u, 3u, 2u, 1u); });
            GA2T_CHECK(floatBitsOf(result) == floatBitsOf(3.0f));
        }

        // ---------------------------------------------------------------- C00282
        struct Record
        {
            uint8_t first, size;
            uint16_t code;
            uint32_t color;
        };
        constexpr uint32_t kC1 = 0x80402010u, kC2 = 0x01ffee22u, kNone = 0x00ffffffu;

        void runCases()
        {
            // line 1: A (36), kanji (18), newline (54: the tallest of the line)
            // line 2: B with no alpha (36), full width space (36), kanji without alpha (36), a double byte code whose
            //         low byte is no lead (36), an unprintable byte (36), B (18)
            const Record records[] = {{0, 36, 'A', kC1},    {0, 18, 0xa082, kC2},  {0, 54, 0x0a, kC1},
                                      {0, 36, 'B', kNone},  {0, 36, 0x4081, kC1},  {0, 36, 0xa082, kNone},
                                      {0, 36, 0x4141, kC1}, {0, 36, 0x1f, kC2},    {0, 18, 'B', kC2}};
            constexpr int32_t kCount = 9;
            struct Case
            {
                uint32_t align;
                int32_t count, shown;
                uint32_t seen;
            };
            // widths: line 1 = 16 + 18 = 34; line 2 = 36 + 36 + 36 + 36 + 20 + 18 = 182
            const Case cases[] = {{0u, kCount, kCount, 0x5555u}, {1u, kCount, kCount, static_cast<uint32_t>(kTexB)},
                                  {2u, kCount, kCount, 0u},      {3u, kCount, kCount, 0x5555u},
                                  {5u, kCount, kCount, 0x5555u}, {2u, 5, kCount, 0x5555u},
                                  {1u, kCount, 2, 0x5555u},      {2u, kCount, 0, 0x5555u},
                                  {2u, kCount, -1, 0x5555u},     {1u, 0, 1, 0x5555u}};
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    seedFonts(c.seen);
                    for (uint32_t i = 0; i < static_cast<uint32_t>(kCount); ++i)
                    {
                        const uint32_t at = kText + 8u * i;
                        mem(at)[0] = records[i].first;
                        mem(at + 1u)[0] = records[i].size;
                        put16(at + 2u, records[i].code);
                        put32(at + 4u, records[i].color);
                    }
                };
                same196(
                    seed,
                    [&] {
                        Common_DrawTextRun_C00282(kTarget, gptr<const uint8_t>(kText), c.count, c.shown, c.align, 500.0f,
                                                  100.0f, 3.0f);
                    },
                    [&] {
                        if (c.shown <= 0)
                            return;
                        const auto colour = [](uint32_t v) {
                            Axl_SetRecordBytes_2cf4a0(v & 0xffu, (v >> 8) & 0xffu, (v >> 16) & 0xffu, v >> 24);
                        };
                        const auto start = [&](float width) {
                            if ((c.align & 3u) == 1u)
                                return 500.0f - width;
                            if ((c.align & 3u) == 2u)
                                return 500.0f - width * 0.5f;
                            return 500.0f;
                        };
                        const float width1 = c.count == 0 ? 0.0f : 34.0f;
                        const float tall1 = c.count == 0 ? 0.0f : 54.0f;
                        uint32_t bound = 0u;
                        float x = start(width1);
                        float base = 100.0f + tall1;
                        { // A
                            colour(kC1);
                            const bool set = bound != c.seen;
                            ascii196(kA, set, x, base - 36.0f, x + 14.0f, base);
                            if (set)
                                bound = kTexB;
                            x += 16.0f;
                        }
                        if (c.shown < 2)
                            return;
                        colour(kC2);
                        {
                            const bool set = bound != kTexA;
                            kanji196(kText + 8u + 2u, set, x, base - 18.0f, 18.0f);
                            bound = kTexA;
                            x += 18.0f;
                        }
                        if (c.shown < 3)
                            return;
                        // line 2 (count 5 cuts its measure after the space)
                        const float width2 = c.count == 5 ? 72.0f : 182.0f;
                        x = start(width2);
                        base = base + 3.0f + 36.0f;
                        colour(kNone); // B: not drawn
                        x += 36.0f;
                        colour(kC1); // the full width space
                        x += 36.0f;
                        colour(kNone);
                        x += 36.0f;
                        colour(kC1);
                        x += 36.0f;
                        colour(kC2); // unprintable: 10 units
                        x += 20.0f;
                        colour(kC2); // B at half size: 1 pixel per unit
                        const bool set = bound != c.seen;
                        ascii196(kB, set, x, base - 18.0f, x + 17.0f, base);
                    });
            }
        }

        // ---------------------------------------------------------------- C03648
        void windowCases()
        {
            struct Case
            {
                float alpha;
                uint32_t level;
                float height;
            };
            const Case cases[] = {{1.0f, 128u, 100.0f}, {0.5f, 64u, 32.0f}, {0.0f, 0u, 100.0f}, {-1.0f, 0u, 100.0f},
                                  {1.0f, 128u, 31.75f}};
            for (const Case &c : cases)
            {
                const auto seed = [] {
                    put32(kSelf, kTexA);
                    put32(kSelf + 4u, kTexB);
                    put32(kSelf + 8u, kTexC);
                    put32(kSelf + 0xcu, kTexD);
                };
                same196(
                    seed,
                    [&] { Common_DrawFourPieceWindow_C03648(gptr<void>(kSelf), 40.0f, 60.0f, 200.0f, c.height, c.alpha); },
                    [&] {
                        if (c.height < 32.0f || c.level == 0u)
                            return;
                        const float x0 = 40.0f, x1 = 56.0f, x2 = 224.0f, x3 = 240.0f;
                        const float y0 = 60.0f, y1 = 76.0f, y2 = 60.0f + c.height - 16.0f, y3 = 60.0f + c.height;
                        const auto piece = [&](uint32_t texture, int32_t w, int32_t h, float a, float b, float cc, float d) {
                            (void)Axl_SetRasterTextureState_C04711(texture, 0);
                            Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, c.level);
                            Axl_SetRect(0, 0, w, h);
                            Axl_SetRecordCorners4_2cf4a0(0x00ffffffu, a, b, cc, d);
                            (void)Axl_CopyRecordTail_C04798();
                        };
                        piece(kTexA, 64, 32, x0, y0, x1, y1);
                        piece(kTexB, 16, 8, x0, y1, x1, y2);
                        piece(kTexA, 64, 32, x0, y3, x1, y2);
                        piece(kTexC, 24, 12, x1, y0, x2, y1);
                        piece(kTexD, 48, 40, x1, y1, x2, y2);
                        piece(kTexC, 24, 12, x1, y3, x2, y2);
                        piece(kTexA, 64, 32, x3, y0, x2, y1);
                        piece(kTexB, 16, 8, x3, y1, x2, y2);
                        piece(kTexA, 64, 32, x3, y3, x2, y2);
                    });
            }
        }

        // ---------------------------------------------------------------- C01273
        void rippleCases()
        {
            constexpr uint32_t kVertices = 0x00608000u;
            struct Case
            {
                float x, y, alpha, phase, amplitude;
                uint32_t level;
            };
            const Case cases[] = {{320.0f, 224.0f, 1.0f, 0.25f, 0.5f, 128u}, {10.5f, -20.0f, 0.5f, -3.0f, 2.0f, 64u},
                                  {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0u}};
            for (const Case &c : cases)
            {
                const auto seed = [] {
                    // the descriptor word: 2^7 by 2^6 texels
                    put64(kTexA, (uint64_t{7u} << 26) | (uint64_t{6u} << 30) | 0x123u);
                    put16(kData_AxlBss - 0x2cc0u, 0x6c00u);
                    put16(kData_AxlBss - 0x2cc0u + 4u, 0x7200u);
                };
                same196(
                    seed,
                    [&] {
                        Common_DrawRippleTexture_C01273(kTexA, c.x, c.y, c.alpha, c.phase, c.amplitude);
                    },
                    [&] {
                        const float perU = 1.0f / 128.0f, perV = 1.0f / 64.0f;
                        const float halfU = 32.0f * perU, halfV = 16.0f * perV;
                        const float step = 32.0f * floatOf(0x3fb504f3u) * 0.0625f;
                        const float turn = floatOf(0x3fe231d5u), slice = floatOf(0x3ec90fdau);
                        (void)Axl_SetRasterTextureState_C04711(kTexA, 0);
                        const uint32_t colour = (c.level << 24) | 0x808080u;
                        for (int ring = 0; ring < 16; ++ring)
                        {
                            const float k = static_cast<float>(ring), next = static_cast<float>(ring + 1);
                            const float wobble0 = Axl_Sin(c.phase + k * turn) * c.amplitude * step;
                            const float wobble1 = Axl_Sin(c.phase + next * turn) * c.amplitude * step;
                            for (int i = 0; i < 17; ++i)
                            {
                                const float s = Axl_Sin(static_cast<float>(i) * slice);
                                const float co = Axl_Cos(static_cast<float>(i) * slice);
                                for (int side = 0; side < 2; ++side)
                                {
                                    const float radius = (side == 0 ? k : next) * step;
                                    const float texel = radius + (side == 0 ? wobble0 : wobble1);
                                    const uint32_t v = kVertices + 24u * static_cast<uint32_t>(2 * i + side);
                                    put32(v, floatBitsOf(c.x + radius * co));
                                    put32(v + 4u, floatBitsOf(c.y + radius * s));
                                    put32(v + 8u, 0u);
                                    put32(v + 0xcu, colour);
                                    put32(v + 0x10u, floatBitsOf(halfU + texel * co * perU));
                                    put32(v + 0x14u, floatBitsOf(halfV + texel * s * perV));
                                }
                            }
                            Common_DrawVertices(0x5cu, gptr<void>(kVertices), 34, 0x6c00 * 0.0625f, 0x7200 * 0.0625f);
                        }
                        std::memset(mem(kVertices), 0, 24u * 34u);
                    });
            }
        }

        // ---------------------------------------------------------------- C03308
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        struct Portrait
        {
            uint32_t flags;
            uint32_t box; // 0 or kBox
            float x, y, alpha;
            int mode;
            float blink;
            int tick;       // table slot holding the frame, -1 none
            int8_t frame;   // value in it
            bool frameEmpty;
            uint32_t mouth;
            uint32_t showEyes, showMouth;
            int32_t halfWidth, quarterHeight;
            float scale;
        };

        void seedPortrait(const Portrait &c)
        {
            put32(kSelf, c.flags);
            put32(kSelf + 8u, kTexA);
            put32(kSelf + 0xcu, 7u);
            put32(kSelf + 0x10u, 3u);
            put32(kSelf + 0x14u, static_cast<uint32_t>(c.halfWidth));
            put32(kSelf + 0x18u, static_cast<uint32_t>(c.quarterHeight));
            put32(kSelf + 0x1cu, floatBitsOf(c.scale));
            put16(kSelf + 0x40u, static_cast<uint16_t>(c.mode));
            put32(kSelf + 0xa4u, floatBitsOf(c.blink));
            put32(kSelf + 0xacu, c.mouth);
            for (uint32_t i = 0; i < 11u; ++i)
                mem(kData_Tab_PortraitBlink_t196 + i)[0] =
                    static_cast<int>(i) == c.tick ? static_cast<uint8_t>(c.frame) : 0u;
            const uint32_t eye = kSelf + 0x38u + static_cast<uint32_t>(c.frame * 12);
            if (c.frame != 0)
            {
                put32(eye, c.frameEmpty ? 0u : kTexB);
                put32(eye + 4u, 5u);
                put32(eye + 8u, 6u);
            }
            if (c.mouth != 0u)
            {
                put32(kSelf + 0x50u + 12u * c.mouth, kTexC);
                put32(kSelf + 0x54u + 12u * c.mouth, 9u);
                put32(kSelf + 0x58u + 12u * c.mouth, 11u);
            }
            put32(kData_Word_PortraitShowEyes_t196, c.showEyes);
            put32(kData_Word_PortraitShowMouth_t196, c.showMouth);
            mem(kBox + 0x13u)[0] = 51u; // a fifth
            put32(kBox + 0x14u, floatBitsOf(10.0f));
            put32(kBox + 0x18u, floatBitsOf(20.0f));
            put32(kBox + 0x1cu, floatBitsOf(110.0f));
            put32(kBox + 0x20u, floatBitsOf(270.0f));
            put16(0x54u, 0u);
            put16(0x56u, 0u);
        }

        void modelPortrait(const Portrait &c)
        {
            const bool flipped = (c.flags & 4u) != 0u;
            const bool mirrored = flipped && c.box == 0u;
            const float alpha = c.box != 0u ? c.alpha * (51.0f / 255.0f) : c.alpha;
            uint8_t saved[0xc0];
            std::memcpy(saved, mem(Axl_AddrOf_7f8e10().addr), 0xc0u);
            const float x = mirrored ? c.x + 7.0f : c.x - 7.0f;
            float y = c.y - 3.0f;
            if (c.box != 0u && y < 0.0f)
                y = 0.0f;
            if (y + 32.0f < 0.0f)
                return;
            const uint32_t scratch = Game_CreateClearedDepthTarget_C03309(0u, 640u, 448u).addr;
            (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
            (void)Gs_SetAlphaPreset(0u, 0u);
            Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, 0x80u);
            (void)Axl_SetRasterTextureStateModified_C04712(kTexA, 0, 1u, 0u, 0u, 0u, 0u);
            Axl_SetRect(0, 0, 64, 32);
            Axl_SetRecordCorners4_2cf4a0(kTarget, x, y, mirrored ? x - 64.0f : x + 64.0f, y + 32.0f);
            (void)Axl_CopyRecordTail_C04798();
            (void)Gs_SetFrameMask(0u, 0xff000000u);
            const auto part = [&](uint32_t texture, int32_t w, int32_t h, float dx, float dy) {
                const float left = mirrored ? x - dx : x + dx;
                const float top = y + dy;
                (void)Axl_SetRasterTextureStateModified_C04712(texture, 0, 1u, 0u, 0u, 0u, 0u);
                Axl_SetRect(0, 0, w, h);
                Axl_SetRecordCorners4_2cf4a0(kTarget, left, top,
                                             mirrored ? left - static_cast<float>(w) : left + static_cast<float>(w),
                                             top + static_cast<float>(h));
                (void)Axl_CopyRecordTail_C04798();
            };
            if (c.showEyes != 0u)
                Axl_SetRecordBytes_2cf4a0(0x80u, 0u, 0u, 0x80u);
            if (c.mode == 2 && c.tick >= 0 && c.frame != 0)
            {
                if (c.frameEmpty)
                { // an empty frame still draws, from its empty entry
                    put16(0x54u, 0u);
                    part(0u, 0, 0, 5.0f, 6.0f);
                }
                else
                    part(kTexB, 16, 8, 5.0f, 6.0f);
            }
            if (c.showMouth != 0u)
                Axl_SetRecordBytes_2cf4a0(0u, 0x80u, 0u, 0x80u);
            if (c.mouth != 0u)
                part(kTexC, 24, 12, 9.0f, 11.0f);
            (void)Gs_SetFrameMask(0u, 0u);
            std::memcpy(mem(0x00609000u), saved, 0xc0u);
            Gs_LoadRegisterBlock(gptr<void>(0x00609000u));
            std::memset(mem(0x00609000u), 0, 0xc0u);
            Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, static_cast<uint32_t>(::ga2::cvtWS(alpha * 128.0f)));
            (void)Axl_SetRasterTextureState_C04711(scratch, 0);
            if (c.box != 0u)
            {
                const float left = 0.0f < x ? x : 0.0f, top = 0.0f < y ? y : 0.0f;
                int32_t halfWidth = c.halfWidth, quarterHeight = c.quarterHeight;
                float scale = c.scale;
                if (halfWidth < 0)
                {
                    halfWidth = 32;
                    put32(kSelf + 0x14u, 32u);
                }
                if (quarterHeight < 0)
                {
                    quarterHeight = 8;
                    put32(kSelf + 0x18u, 8u);
                }
                if (scale <= 0.0f)
                {
                    scale = floatOf(0x3f199999u);
                    put32(kSelf + 0x1cu, 0x3f199999u);
                }
                const float w = 100.0f / scale, h = 250.0f / scale;
                Axl_SetRectF(left + static_cast<float>(halfWidth) - w * 0.5f,
                             top + static_cast<float>(quarterHeight) - h * 0.5f,
                             static_cast<float>(static_cast<int32_t>(w)), static_cast<float>(static_cast<int32_t>(h)));
                if (flipped)
                    Axl_SetRecordCorners4_2cf4a0(kTarget, 110.0f, 20.0f, 10.0f, 270.0f);
                else
                    Axl_SetRecordCorners4_2cf4a0(kTarget, 10.0f, 20.0f, 110.0f, 270.0f);
            }
            else
            {
                const float left = mirrored ? x - 64.0f : x, right = mirrored ? x : x + 64.0f;
                const float bottom = y + 32.0f;
                const float u = left < 0.0f ? 0.0f : left, v = y < 0.0f ? 0.0f : y;
                Axl_SetRectF(u, v, right - u, bottom - v);
                Axl_SetRecordCorners4_2cf4a0(kTarget, u, v, right, bottom);
            }
            (void)Axl_CopyRecordTail_C04798();
            (void)Axl_ReleaseTexture_C04692(gptr<void>(scratch));
        }

        void portraitCases()
        {
            const Portrait cases[] = {
                {0u, 0u, 100.0f, 200.0f, 1.0f, 0, 0.5f, -1, 0, false, 0u, 0u, 0u, -1, -1, 0.0f},
                {4u, 0u, 30.0f, 1.0f, 0.5f, 2, 0.05f, 3, 1, false, 1u, 0u, 0u, -1, -1, 0.0f},
                {0u, 0u, -20.0f, -10.0f, 1.0f, 2, 1.0f, 10, 2, false, 2u, 1u, 0u, -1, -1, 0.0f},
                {4u, 0u, 100.0f, -100.0f, 1.0f, 2, 0.05f, 3, 1, false, 1u, 0u, 1u, -1, -1, 0.0f}, // wholly above
                {0u, 0u, 100.0f, -29.0f, 1.0f, 2, 0.001f, 0, 1, false, 0u, 1u, 1u, -1, -1, 0.0f}, // bottom at 0
                {0u, 0u, 100.0f, 200.0f, 1.0f, 2, 0.05f, 3, 0, false, 1u, 0u, 0u, -1, -1, 0.0f},
                {0u, 0u, 100.0f, 200.0f, 1.0f, 2, -0.05f, -1, 0, false, 0u, 0u, 0u, -1, -1, 0.0f},
                {0u, 0u, 100.0f, 200.0f, 1.0f, 3, 0.05f, -1, 0, false, 0u, 0u, 0u, -1, -1, 0.0f},
                {0u, kBox, 100.0f, 200.0f, 1.0f, 2, 0.05f, 3, 1, false, 1u, 0u, 0u, -1, -1, 0.0f},
                {4u, kBox, 3.0f, -50.0f, 0.5f, 0, 0.0f, -1, 0, false, 1u, 0u, 0u, 4, 5, 2.0f},
                {0u, kBox, 100.0f, 200.0f, 1.0f, 0, 0.0f, -1, 0, false, 0u, 0u, 0u, 0, 0, -1.0f},
            };
            for (const Portrait &c : cases)
                same196([&] { seedPortrait(c); },
                        [&] {
                            Game_DrawPortrait_C03308(gptr<void>(kSelf), kTarget, gptr<void>(c.box), c.x, c.y, c.alpha);
                        },
                        [&] { modelPortrait(c); });
        }
#endif
    }

    int runW196Draw()
    {
        textCases();
        runCases();
        windowCases();
        rippleCases();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        portraitCases();
#endif
        return 0;
    }
    GA2T_REGISTER(runW196Draw);
}
GA2_END_DISC_NS
