// t197: the 2D drawers. Each is compared over guest memory against the callee sequence of its listing written out here;
// values (texture coordinates, corners, colours, advances) are computed from the listing independently.
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t197.h"
#include "w_t197_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t197test;

    namespace
    {
        constexpr uint32_t kTexA = 0x00600000u, kTexB = 0x00600100u, kText = 0x00601000u, kObj = 0x00602000u,
                           kTable = 0x00603000u, kRows = 0x00604000u;

        // ------------------------------------------------------------------------------------------ C00393
        struct Cell
        {
            int32_t column, row;
        };
        void fixedText197(Env &env)
        {
            // signed characters, truncating division by 16: 'A' = 65, 'z' = 122, 0x7f, 0x81 = -127, 0x80 = -128, 0xff = -1
            const uint8_t text[] = {'A', 'z', 0x7f, 0x81, 0x80, 0xff, 0};
            const Cell cells[] = {{8, 64}, {80, 112}, {120, 112}, {-120, -112}, {0, -128}, {-8, 0}};
            const std::pair<const uint8_t *, int> cases[] = {{text, 6}, {text + 6, 0}, {text, 1}};
            int index = 0;
            for (const auto &c : cases)
            {
                const auto seed = [&] {
                    openPacket();
                    seedTexture(kTexA, 64u, 64u);
                    put32(kData_Ptr_TextTexture_t197, kTexA);
                    put32(kData_Ptr_TextTexture_t197 + 4u, 0x40302010u);
                    std::memcpy(mem(kText), c.first, static_cast<size_t>(c.second));
                    mem(kText)[c.second] = 0u;
                };
                const bool guest = (index++ & 1) == 0;
                same(env, seed,
                     [&] {
                         invoke<&Common_DrawFixedText_C00393>(env, guest, kAddr_Common_DrawFixedText_C00393, -3, 100,
                                                              gptr<const char>(kText));
                     },
                     [&] {
                         (void)Axl_SetRasterTextureState_C04711(kTexA, 0);
                         Axl_SetRecordBytes_2cf4a0(0x10u, 0x20u, 0x30u, 0x40u);
                         int32_t x = -3;
                         for (int i = 0; i < c.second; ++i, x += 8)
                         {
                             Axl_SetRect(cells[i].column, cells[i].row, 8, 16);
                             Common_C04796(static_cast<int16_t>(x), 100, static_cast<int16_t>(x + 8), 116, 0xfffff0u);
                             (void)Axl_CopyRecordTail_C04798();
                         }
                     },
                     __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------ C00278
        constexpr uint32_t kLatin = 0x00606000u, kState = 0x00606100u, kGlyph = 0x00606200u;

        void seedSjis197(const std::vector<uint8_t> &text, uint32_t latinWord, uint32_t stateWord, uint32_t glyphWord)
        {
            openPacket();
            seedTexture(kLatin, 128u, 128u);
            seedTexture(kState, 128u, 128u);
            seedTexture(kGlyph, 24u, 24u);
            std::memset(mem(kText), 0, 0x40u);
            std::memcpy(mem(kText), text.data(), text.size());
            put32(kData_Ptr_FontTexture_t197, latinWord);
            put32(kData_Ptr_FontState_t197, stateWord);
            put32(kData_Ptr_SjisBound_t197, glyphWord);
            put32(kData_Word_SjisUploadDbp_t197, 0x2d00u);
            // x, y, width of the printable characters
            for (uint32_t c = 0x21u; c < 0x7fu; ++c)
            {
                const uint32_t record = kData_Arr_FontGlyphs_t197 + 12u * (c - 0x20u);
                put32(record, (c & 15u) * 16u);
                put32(record + 4u, (c >> 4u) * 18u);
                put32(record + 8u, 5u + (c % 11u));
            }
        }

        // The listing's calls for one string; returns the width.
        float modelSjis197(uint32_t id, int32_t size, int32_t advance, uint32_t color, float x, float y)
        {
            const float height = static_cast<float>(size);
            const float step = static_cast<float>(advance);
            const float unit = height * bitsF(0x3d638e38u);
            const float narrow = (unit * step) / height;
            float cursor = x;
            if (mem(kText)[0] == 0u)
                return 0.0f;
            Axl_SetRect(0, 0, 24, 24);
            Axl_SetRecordBytes_2cf4a0(color & 0xffu, (color >> 8) & 0xffu, (color >> 16) & 0xffu, color >> 24);
            uint32_t bound = 0u;
            for (uint32_t at = kText; *mem(at) != 0u;)
            {
                const uint32_t c = *mem(at);
                if ((c >= 0x81u && c <= 0x9fu) || (c >= 0xe0u && c <= 0xfcu))
                {
                    if (!(c == 0x81u && *mem(at + 1u) == 0x40u))
                    {
                        const uint32_t glyph = Sjis_FindGlyphRecord(gptr<const uint8_t>(at),
                                                                    gptr<void>(kData_Obj_SjisGlyphTable_t197))
                                                   .addr;
                        (void)AxlTexMgrAddUploadImagePacket(0x2d00u, 2u, 20u, 0u, 0u, 24u, 24u, glyph);
                        const uint32_t texture = get32(kData_Ptr_SjisBound_t197);
                        if (texture == bound)
                            (void)Gs_WriteRegister(0x3fu, 0u);
                        else
                        {
                            (void)Axl_SetRasterTextureState_C04711(texture, 0);
                            Axl_SetRect(0, 0, 24, 24);
                            bound = texture;
                        }
                        Axl_SetRecordCorners4_2cf4a0(id, cursor, y, cursor + height, y + height);
                        (void)Axl_CopyRecordTail_C04798();
                    }
                    cursor = cursor + step;
                    at += 2u;
                }
                else
                {
                    int32_t units = 10;
                    if (c >= 0x21u && c <= 0x7eu)
                    {
                        const uint32_t u = (c & 15u) * 16u, v = (c >> 4u) * 18u, w = 5u + (c % 11u);
                        const uint64_t clamp = (static_cast<uint64_t>(u) << 4u) | (static_cast<uint64_t>(v + 17u) << 34u) |
                                               (static_cast<uint64_t>(u + w - 1u) << 14u) | 10u |
                                               (static_cast<uint64_t>(v) << 24u);
                        units = static_cast<int32_t>(w) + 1;
                        if (get32(kData_Ptr_FontTexture_t197) == bound)
                            (void)Gs_SetClamp(0u, clamp);
                        else
                        {
                            (void)Axl_SetRasterTextureStateModified_C04712(get32(kData_Ptr_FontState_t197), 0, 8u, 0u, 0u, 0u,
                                                                           clamp);
                            bound = get32(kData_Ptr_FontState_t197);
                        }
                        Axl_SetRect(static_cast<int32_t>(u), static_cast<int32_t>(v), static_cast<int32_t>(w), 18);
                        Axl_SetRecordCorners4_2cf4a0(id, cursor, y, static_cast<float>(static_cast<int32_t>(w)) * unit + cursor,
                                                     unit * 18.0f + y);
                        (void)Axl_CopyRecordTail_C04798();
                    }
                    cursor = cursor + static_cast<float>(units) * narrow;
                    at += 1u;
                }
            }
            return cursor - x;
        }

        void sjisText197(Env &env)
        {
            const std::vector<uint8_t> strings[] = {
                {},
                {'A', ' ', '~', '!', 0x7f, 0x80, 'b'},
                {0x88, 0x9f, 0xe0, 0x40, 0x81, 0x40, 0x81, 0x41, 0x9f, 0x40, 0xfc, 0x41},
                {0x81, 0x40, 0x88, 0x9f, 0x88, 0x9f, 'A', 'B', 0x88, 0x9f, 'C'},
                {0xa0, 0xdf, 0xfd, 0x20, 'z'},
            };
            struct Words
            {
                uint32_t latin, state, glyph;
            };
            // the bound word starts at 0: a zero texture word takes the "already bound" arm at once
            const Words words[] = {{kState, kState, kGlyph}, {kLatin, kState, kGlyph}, {0u, kState, 0u}};
            int index = 0;
            for (const auto &text : strings)
                for (const auto &w : words)
                {
                    const bool guest = (index++ & 1) == 0;
                    uint32_t got = 1u, want = 2u;
                    const auto seed = [&] { seedSjis197(text, w.latin, w.state, w.glyph); };
                    same(env, seed,
                         [&] {
                             if (guest)
                             {
                                 invoke<&Common_DrawSjisText_C00278>(env, true, kAddr_Common_DrawSjisText_C00278, 0x123456u, 27,
                                                                     20, 0x80c0e0ffu, gptr<const uint8_t>(kText), 3.5f, -2.25f);
                                 got = floatBitsOf(env.ctx.f[0]);
                             }
                             else
                                 got = floatBitsOf(Common_DrawSjisText_C00278(0x123456u, 27, 20, 0x80c0e0ffu,
                                                                              gptr<const uint8_t>(kText), 3.5f, -2.25f));
                         },
                         [&] { want = floatBitsOf(modelSjis197(0x123456u, 27, 20, 0x80c0e0ffu, 3.5f, -2.25f)); }, __LINE__);
                    GA2T_CHECK(got == want);
                }
            // a lone ideographic space advances by `advance` without drawing; a space advances by 10 units
            seedSjis197({0x81, 0x40}, kState, kState, kGlyph);
            fresh(env);
            GA2T_CHECK(Common_DrawSjisText_C00278(0u, 18, 24, 0u, gptr<const uint8_t>(kText), 1.0f, 0.0f) == 24.0f);
            seedSjis197({' '}, kState, kState, kGlyph);
            fresh(env);
            const float unit = 36.0f * bitsF(0x3d638e38u);
            const float want = 10.0f * ((unit * 18.0f) / 36.0f);
            GA2T_CHECK(Common_DrawSjisText_C00278(0u, 36, 18, 0u, gptr<const uint8_t>(kText), 0.0f, 0.0f) == want);
        }

        // ------------------------------------------------------------------------------------------ C01100
        void screenTexture197(Env &env)
        {
            const uint32_t screen = kData_AxlBss - 0x2460u;
            const uint32_t sizes[][2] = {{640u, 448u}, {0x80000001u, 7u}, {3u, 0xfffffff0u}};
            for (int i = 0; i < 3; ++i)
            {
                const auto seed = [&] {
                    openPacket();
                    seedTexture(kTexA, 111u, 222u);
                    seedTexture(kTexB, 320u, 240u);
                    put32(kTable, kTexA);
                    put32(kTable + 4u, kTexB);
                    put32(screen + 0x8u, sizes[i][0]);
                    put32(screen + 0xcu, sizes[i][1]);
                };
                same(env, seed,
                     [&] {
                         invoke<&Common_DrawScreenTexture_C01100>(env, (i & 1) == 0, kAddr_Common_DrawScreenTexture_C01100,
                                                                  gptr<void>(kTable), 1u, 0x111u, 0x222u, 0x333u, 0x444u);
                     },
                     [&] {
                         (void)Gs_SetAlphaPreset(0u, 0u);
                         (void)Axl_SetRasterTextureState_C04711(kTexB, 0);
                         Axl_SetRectF(0.0f, 0.0f, 320.0f, 240.0f);
                         Axl_SetRecordBytes_2cf4a0(0x11u, 0x22u, 0x33u, 0x44u);
                         Axl_SetRecordCorners4_2cf4a0(0u, 0.0f, 0.0f, static_cast<float>(sizes[i][0]),
                                                      static_cast<float>(sizes[i][1]));
                         (void)Axl_CopyRecordTail_C04798();
                     },
                     __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------ C01120
        void rectangle197(uint32_t texture, float w, float h, float x, float y, uint32_t alpha)
        {
            (void)Gs_SetAlphaPreset(0u, 0u);
            (void)Axl_SetRasterTextureState_C04711(texture, 0);
            Axl_SetRectF(0.0f, 0.0f, w, h);
            Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, alpha);
            Axl_SetRecordCorners4_2cf4a0(0u, x, y, x + w, y + h);
            (void)Axl_CopyRecordTail_C04798();
        }
        void crossFade197(Env &env)
        {
            struct Time
            {
                float now, total;
                uint32_t alpha, inverted; // 128 t and 128 (1 - t), low byte
            };
            const Time times[] = {
                {1.0f, 4.0f, 32u, 96u},
                {3.0f, 4.0f, 96u, 32u},
                {16777216.0f, 1.0f, 0u, 0x80u},     // 128 t = 2^31: cvt of 0 | 0x80000000
                {16777218.0f, 1.0f, 0u, 0u},        // 2^31 + 256
                {1.0f, 0.0f, 0xffu, 0u},            // t = largest float: 128 t = inf saturates; 128 (1 - t) = -inf
            };
            const uint32_t under[] = {kTexA, kTexA, 0u, 0u};
            const uint32_t over[] = {kTexB, 0u, kTexB, 0u};
            int index = 0;
            for (const Time &t : times)
                for (int which = 0; which < 4; ++which)
                    for (const uint32_t kind : {0u, 3u})
                    {
                        const auto seed = [&] {
                            openPacket();
                            seedTexture(kTexA, 100u, 50u);
                            seedTexture(kTexB, 30u, 70u);
                            put32(kObj, kind);
                            put32(kObj + 0x44u, over[which]);
                            put32(kObj + 0x48u, under[which]);
                            putF(kObj + 0x4cu, t.total);
                            putF(kObj + 0x50u, t.now);
                            putF(kObj + 0x54u, 5.0f);
                            putF(kObj + 0x58u, 6.0f);
                            putF(kObj + 0x5cu, 7.0f);
                            putF(kObj + 0x60u, 8.0f);
                        };
                        const bool guest = (index++ & 1) == 0;
                        same(env, seed,
                             [&] {
                                 invoke<&Common_DrawCrossFade_C01120>(env, guest, kAddr_Common_DrawCrossFade_C01120,
                                                                      gptr<void>(kObj));
                             },
                             [&] {
                                 if (which == 0)
                                 {
                                     rectangle197(kTexA, 100.0f, 50.0f, 7.0f, 8.0f, 0x80u);
                                     rectangle197(kTexB, 30.0f, 70.0f, 5.0f, 6.0f, t.alpha);
                                 }
                                 else if (which == 1)
                                     rectangle197(kTexA, 100.0f, 50.0f, 7.0f, 8.0f, kind == 3u ? t.inverted : 0x80u);
                                 else if (which == 2)
                                     rectangle197(kTexB, 30.0f, 70.0f, 5.0f, 6.0f, t.alpha);
                             },
                             __LINE__);
                    }
        }

        // ------------------------------------------------------------------------------------------ C01611, C01612
        void scaledOrigin197()
        {
            putHalf(kData_AxlBss - 0x2cc0u, 0x6c00u);
            putHalf(kData_AxlBss - 0x2cc0u + 4u, 0x7900u);
        }
        void vertex197(uint32_t at, float x, float y, float u, float v)
        {
            putF(at, x);
            putF(at + 4u, y);
            put32(at + 8u, 0u);
            put32(at + 12u, 0x80808080u);
            putF(at + 16u, u);
            putF(at + 20u, v);
        }

        void wavy197(Env &env)
        {
            const float starts[] = {1.0f, 3.13f, -3.14f};
            int index = 0;
            for (const float start : starts)
            {
                const auto seed = [&] {
                    openPacket();
                    scaledOrigin197();
                    seedTexture(kTexA, 200u, 100u);
                    putF(kData_Word_WavePhaseA_t197, start);
                };
                const bool guest = (index++ & 1) == 0;
                same(env, seed,
                     [&] {
                         invoke<&Common_DrawWavyTexture_C01611>(env, guest, kAddr_Common_DrawWavyTexture_C01611, gptr<void>(kTexA),
                                                                10.0f, 20.0f, 300.0f, 200.0f);
                     },
                     [&] {
                         (void)Axl_GetScaledPair(0u, gptr<float>(kScratch), gptr<float>(kScratch + 4u));
                         const float u = 200.0f / 256.0f, bottom = 100.0f / 128.0f;
                         const float phase = Axl_WrapAngle(start + bitsF(0x3d0efa34u));
                         putF(kData_Word_WavePhaseA_t197, phase);
                         for (int i = 0; i < 33; ++i)
                         {
                             const float n = static_cast<float>(i);
                             const float shift = Axl_Sin(phase + n * bitsF(0x3ec90fdau)) * 64.0f;
                             const float v = n * (bottom * 0.03125f);
                             const float row = 20.0f + n * (200.0f * 0.03125f);
                             const uint32_t at = kScratch + 0x10u + 0x30u * static_cast<uint32_t>(i);
                             vertex197(at, 10.0f + shift, row, 0.0f, v);
                             vertex197(at + 0x18u, 310.0f + shift, row, u, v);
                         }
                         (void)Axl_SetRasterTextureState_C04711(kTexA, 0);
                         Common_DrawVertices(0x1cu, gptr<void>(kScratch + 0x10u), 66, getF(kScratch), getF(kScratch + 4u));
                     },
                     __LINE__);
                GA2T_CHECK(packetUsed());
            }
        }

        void jitter197(Env &env)
        {
            const std::vector<std::vector<int32_t>> cases = {
                {}, {100}, {0, -7, 200}, {0x7fffffff, 50}, // center + half wraps: that row draws nothing
            };
            int index = 0;
            for (const auto &rows : cases)
                for (const uint64_t random : {1ull, 0x123456789abcdefull})
                {
                    const auto seed = [&] {
                        openPacket();
                        scaledOrigin197();
                        seedTexture(kTexA, 200u, 100u);
                        putF(kData_Word_WavePhaseB_t197, 1.5f);
                        for (uint32_t i = 0; i < rows.size(); ++i)
                            put32(kRows + 4u * i, static_cast<uint32_t>(rows[i]));
                        // the generator's state, near its wrap
                        for (uint32_t i = 0; i < 0x209u; ++i)
                            put32(kData_RandomState + 4u * i, static_cast<uint32_t>((random + i) * 0x9e3779b97f4a7c15ull >> 29u));
                        put32(kData_RandomIndex, 0x206u);
                    };
                    const bool guest = (index++ & 1) == 0;
                    const int32_t count = static_cast<int32_t>(rows.size());
                    same(env, seed,
                         [&] {
                             invoke<&Common_DrawJitterLines_C01612>(env, guest, kAddr_Common_DrawJitterLines_C01612,
                                                                    gptr<void>(kTexA), gptr<int32_t>(kRows), count, 10.0f,
                                                                    20.0f, 300.0f, 200.0f);
                         },
                         [&] {
                             (void)Axl_GetScaledPair(0u, gptr<float>(kScratch), gptr<float>(kScratch + 4u));
                             const float uScale = 200.0f / 256.0f, vScale = 100.0f / 128.0f;
                             const float halfU = 0.5f / 256.0f, halfV = 0.5f / 128.0f;
                             putF(kData_Word_WavePhaseB_t197, Axl_WrapAngle(1.5f + bitsF(0x3d0efa34u)));
                             const float line = bitsF(0x3b088888u);
                             const float u1 = uScale + halfU, v1 = vScale + halfV;
                             const uint32_t q = kScratch + 0x10u;
                             vertex197(q, 10.0f, 20.0f, halfU, halfV);
                             vertex197(q + 0x18u, 310.0f, 20.0f, u1, halfV);
                             vertex197(q + 0x30u, 10.0f, 220.0f, halfU, v1);
                             vertex197(q + 0x48u, 310.0f, 220.0f, u1, v1);
                             (void)Axl_SetRasterTextureState_C04711(kTexA, 0);
                             Common_DrawVertices(0x1cu, gptr<void>(q), 4, getF(kScratch), getF(kScratch + 4u));
                             for (const int32_t center : rows)
                             {
                                 const int32_t r = static_cast<int32_t>(Common_RandomNext31());
                                 const int32_t half = (r % 63 + 1) / 2;
                                 const int64_t last = static_cast<int32_t>(static_cast<uint32_t>(center) + static_cast<uint32_t>(half));
                                 int32_t n = static_cast<int32_t>(static_cast<uint32_t>(center) - static_cast<uint32_t>(half));
                                 int vertices = 0;
                                 while (static_cast<int64_t>(n) <= last)
                                 {
                                     const int32_t shift = static_cast<int32_t>(Common_RandomNext31()) % 65 - 32;
                                     const float row = 20.0f + static_cast<float>(n) * (200.0f * line);
                                     const float v = static_cast<float>(n) * (vScale * line) + halfV;
                                     const uint32_t at = q + 0x18u * static_cast<uint32_t>(vertices);
                                     vertex197(at, 10.0f + static_cast<float>(shift), row, halfU, v);
                                     vertex197(at + 0x18u, 310.0f + static_cast<float>(shift), row, u1, v);
                                     vertices += 2;
                                     ++n;
                                 }
                                 Common_DrawVertices(0x1cu, gptr<void>(q), vertices, getF(kScratch), getF(kScratch + 4u));
                             }
                         },
                         __LINE__);
                    GA2T_CHECK(packetUsed());
                }
        }
    }

    int runW197Draw2d()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        fixedText197(env);
        sjisText197(env);
        screenTexture197(env);
        crossFade197(env);
        wavy197(env);
        jitter197(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW197Draw2d);
}
GA2_END_DISC_NS
