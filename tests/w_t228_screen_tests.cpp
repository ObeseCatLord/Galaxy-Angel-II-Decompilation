// t228: the two list screens (C06746, C01147) and the ripple gauge (C04206), compared over all guest memory with the
// callees of their listings run by hand.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t228.h"
#include "w_t157_support.h"
#include "w_t213_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w228l
    {
        using ::ga2::gptr;
        using namespace t213test;

        constexpr uint32_t kBase = 0x00630000u, kBaseSize = 0x10000u;
        constexpr uint32_t kVtable = kBase, kPanels = kBase + 0x1000u, kRecords = kBase + 0x3000u,
                           kTable = kBase + 0x5000u, kGlyphTextures = kBase + 0x6000u, kWindow = kScratch + 0x100u;
        constexpr uint32_t kAdjust = 8u;

        void seedScreen()
        {
            std::memset(mem(kBase), 0, kBaseSize);
            stubs().effect = nullptr;
            t157test::seedStdio();
            for (uint32_t c = 0x20u; c < 0x7fu; ++c)
            {
                const uint32_t slot = kData_Tab_GlyphAscii_t196 + (c - 0x20u) * 12u;
                put32(slot, (c & 15u) * 8u);
                put32(slot + 4u, c);
                put32(slot + 8u, 3u + c % 13u);
            }
            texture(kGlyphTextures, 128u, 128u);
            texture(kGlyphTextures + 0x80u, 128u, 64u);
            put32(kData_Word_GlyphUploadDbp_t196, 0x1234u);
            put32(kData_Word_GlyphTexture_t196, kGlyphTextures);
            put32(kData_Word_AsciiTexture_t196, kGlyphTextures + 0x80u);
            put32(kData_Word_AsciiTextureSeen_t196, 0u);
            put32(Axl_GetStateMember().addr + 0x1cu, 640u);
            put32(kSelf + 0x10u, kVtable);
            put16(kVtable + 0x28u, kAdjust);
            put32(kVtable + 0x2cu, stubAddress(0));
        }
        void text(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
        uint32_t skippedCall()
        {
            return ::ga2::call<uint32_t(uint32_t)>(stubAddress(0), kSelf + kAdjust);
        }
        uint32_t color(float alpha)
        {
            // alpha 2^24 reaches the unsigned conversion's upper half: 2^31 - 2^31 keeps only bit 31, which is shifted out
            if (alpha == 16777216.0f)
                return 0x00808080u;
            return (static_cast<uint32_t>(static_cast<int32_t>(alpha * 128.0f)) << 24) | 0x808080u;
        }
        void arrow(uint32_t texture, float x, float y, bool flipped, float alpha)
        {
            (void)Gs_SetAlphaPreset(0u, 0u);
            (void)Axl_SetRasterTextureState_C04711(uint64_t{texture}, 0);
            Common_DrawTexturedSprite_C00198(1u, x, y, 16.0f + x, 8.0f + y, 0.0f, flipped ? 8.0f : 0.0f, 16.0f,
                                             flipped ? 0.0f : 8.0f, alpha);
        }
        void line(uint32_t rgba, uint32_t at, float x, float y)
        {
            if (*mem(at) != 0u)
                (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x10, rgba, gptr<const uint8_t>(at), x, y);
        }

#if GA2_FAMILY_IS(A)
        // ------------------------------------------------------------------------------------------------- C06746
        void listCases()
        {
            struct Case
            {
                uint32_t skipped;
                int32_t first, count;
                float alpha;
            };
            const Case cases[] = {{1u, 1, 3, 1.0f},  {0u, 0, 3, 1.0f},  {0u, 1, 8, 0.5f},  {0u, 2, 10, 0.25f},
                                  {0u, 0, 0, 1.0f},  {0u, 1, -1, 0.0f}, {0u, 0, 7, 0.0f},  {0u, 0, 3, 16777216.0f}};
            // entry 0 lies above the window, 1 ends exactly on it, 2 is just inside, 3 starts on its lower end
            const float tops[] = {-500.0f, 71.0f, 71.5f, 451.0f, 450.5f, 200.0f, 210.0f, 220.0f, 230.0f, 240.0f};
            const bool visible[] = {false, false, true, false, true, true, true, true, true, true};
            for (const Case &k : cases)
                same(
                    [&] {
                        seedScreen();
                        stubs().results[0] = {k.skipped};
                        put32(kData_Ptr_PanelTextures_t228, kTable);
                        for (uint32_t i = 0; i < 4u; ++i)
                            put32(kTable + 4u * i, kTexA);
                        put32(kSelf + 0x34u, kTexB);
                        put32(kSelf + 0x3cu, 1u);
                        put32(kSelf + 0x40u, static_cast<uint32_t>(k.count));
                        put32(kSelf + 0x44u, static_cast<uint32_t>(k.first));
                        put32(kSelf + 0x58u, kPanels);
                        put32(kSelf + 0x5cu, 12u);
                        put32(kSelf + 0x64u, kRecords);
                        for (uint32_t i = 0; i < 10u; ++i)
                        {
                            putF(kPanels + 0x7cu * i + 0x5cu, tops[i]);
                            putF(kPanels + 0x7cu * i + 0x64u, 1.0f);
                        }
                        putF(kPanels + 0x68u, k.alpha);
                        const uint32_t page = kRecords + 0x9cu;
                        text(page + 0x14u, "AB");
                        text(page + 0x14u + 2u * 0x16u, "CD");
                        text(page + 0x56u + 0x16u, "EF");
                        text(page + 0x56u + 2u * 0x16u, "G");
                    },
                    [](Env &env) {
                        (void)invoke<&Game_DrawPagedRecordScreen_C06746>(
                            env, true, kAddr_Game_DrawPagedRecordScreen_C06746, gptr<void>(kSelf));
                        GA2T_CHECK(stubs().seen.size() >= 1u);
                    },
                    [&] {
                        if (skippedCall() != 0u)
                            return;
                        if (k.first > 0)
                            arrow(kTexB, 200.0f, 87.0f, false, k.alpha);
                        if (k.first + 7 < k.count)
                            arrow(kTexB, 200.0f, 449.0f, true, k.alpha);
                        (void)Unknown_C04634(0u, gptr<void>(kWindow));
                        (void)Gs_SetScissor(0u, 0u, 0x27fu, 0x67u, 0x1c4u);
                        for (int32_t i = 0; i < k.count; ++i)
                            if (visible[i])
                                Game_DrawNoticePanel_C06744(gptr<void>(kPanels + 0x7cu * static_cast<uint32_t>(i)));
                        (void)Gs_SetScissorValue(0u, get64(kWindow));
                        if (k.alpha == 0.0f)
                            return;
                        const uint32_t rgba = color(k.alpha), page = kRecords + 0x9cu;
                        for (uint32_t i = 0; i < 3u; ++i)
                            line(rgba, page + 0x14u + 0x16u * i, 444.0f, 238.0f + 23.0f * static_cast<float>(i));
                        for (uint32_t i = 0; i < 3u; ++i)
                            line(rgba, page + 0x56u + 0x16u * i, 444.0f, 314.0f + 23.0f * static_cast<float>(i));
                        (void)Common_DrawNumber_C00281(0u, 0x14, 0x80808080u, 0x11u, 0, 12, 604.0f, 430.0f);
                    });
        }
#else
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kList = 0xf8u, kCount = 0xe0u, kFirst = 0xe4u, kPage = 0xdcu, kLines = 0x108u,
                           kBest = 0x100u, kShown = 0xfcu, kStride = 0xbcu, kLine = 0x1au, kLeft = 0x1cu, kRight = 0x6au;
        constexpr uint32_t kPanelTextures = 0x002e7430u;
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kList = 0xd8u, kCount = 0xc0u, kFirst = 0xc4u, kPage = 0xbcu, kLines = 0xe8u, kBest = 0xe0u,
                           kShown = 0xdcu, kStride = 0xb8u, kLine = 0x1au, kLeft = 0x18u, kRight = 0x66u;
        constexpr uint32_t kPanelTextures = 0x002da458u;
#else
        constexpr uint32_t kList = 0xd8u, kCount = 0xc0u, kFirst = 0xc4u, kPage = 0xbcu, kLines = 0xe8u, kBest = 0xe0u,
                           kShown = 0xdcu, kStride = 0xa0u, kLine = 0x16u, kLeft = 0x18u, kRight = 0x5au;
        constexpr uint32_t kPanelTextures = 0x002d93b0u;
#endif
        // ------------------------------------------------------------------------------------------------- C01147
        void scoreCases()
        {
            struct Case
            {
                uint32_t skipped;
                int32_t first, count;
                float alpha;
                uint32_t best;
            };
            const Case cases[] = {{1u, 1, 3, 1.0f, 1234567u},  {0u, 0, 3, 1.0f, 0xffffffffu},
                                  {0u, 1, 6, 0.5f, 1234567u},  {0u, 0, 4, 0.25f, 9999u},
                                  {0u, 2, 7, 1.0f, 10000u},    {0u, 0, 0, 1.0f, 0x80000000u},
                                  {0u, 1, 3, 0.0f, 1234567u}};
            for (const Case &k : cases)
                same(
                    [&] {
                        seedScreen();
                        stubs().results[0] = {k.skipped};
                        put32(kPanelTextures, kTable);
                        for (uint32_t i = 0; i < 12u; ++i)
                            put32(kTable + 4u * i, kTexA);
                        put32(kSelf + 0x4cu, kTexB);
                        put32(kSelf + kList, kPanels);
                        put32(kSelf + kCount, static_cast<uint32_t>(k.count));
                        put32(kSelf + kFirst, static_cast<uint32_t>(k.first));
                        put32(kSelf + kPage, 1u);
                        put32(kSelf + kLines, kRecords);
                        put32(kSelf + kBest, k.best);
                        put32(kSelf + kShown, 34u);
                        for (uint32_t i = 0; i < 7u; ++i)
                        {
                            putF(kPanels + 0x8cu * i + 0x6cu, i == 0u ? -500.0f : 100.0f + 40.0f * static_cast<float>(i));
                            putF(kPanels + 0x8cu * i + 0x74u, 1.0f);
                        }
                        putF(kPanels + 0x78u, k.alpha);
                        const uint32_t page = kRecords + kStride;
                        text(page + kLeft, "AB");
                        text(page + kLeft + 2u * kLine, "CD");
                        text(page + kRight + kLine, "EF");
                        text(page + kRight + 2u * kLine, "G");
                        text(kData_Str_ScoreLong_t228, "L%d.%d.%d");
                        text(kData_Str_ScoreLong_t228 + 0x10u, "S%d.%d");
                    },
                    [](Env &env) {
                        (void)invoke<&Game_DrawPagedScoreScreen_C01147>(
                            env, true, kAddr_Game_DrawPagedScoreScreen_C01147, gptr<void>(kSelf));
                    },
                    [&] {
                        if (skippedCall() != 0u)
                            return;
                        (void)Unknown_C04634(0u, gptr<void>(kWindow));
                        (void)Gs_SetScissor(0u, 0u, 0x27fu, 0x5fu, 0x116u);
                        for (int32_t i = 0; i < k.count; ++i)
                        {
                            const gptr<void> entry(kPanels + 0x8cu * static_cast<uint32_t>(i));
                            if (Game_IsSpanInRange_C01136(entry, 103.0f, 451.0f) != 0)
                                Game_DrawNoticePanel_C01137(entry);
                        }
                        (void)Gs_SetScissorValue(0u, get64(kWindow));
                        if (k.first > 0)
                            arrow(kTexB, 305.0f, 83.0f, false, k.alpha);
                        if (k.first + 4 < k.count)
                            arrow(kTexB, 305.0f, 275.0f, true, k.alpha);
                        if (k.alpha == 0.0f)
                            return;
                        const uint32_t rgba = color(k.alpha), page = kRecords + kStride;
                        for (uint32_t i = 0; i < 3u; ++i)
                            line(rgba, page + kLeft + kLine * i, 198.0f, 360.0f + 23.0f * static_cast<float>(i));
                        for (uint32_t i = 0; i < 3u; ++i)
                            line(rgba, page + kRight + kLine * i, 416.0f, 360.0f + 23.0f * static_cast<float>(i));
                        if (k.best != 0xffffffffu)
                        {
                            const uint32_t high = k.best / 10000u, units = k.best % 10u,
                                           tens = (k.best - high * 10000u) / 10u;
                            const bool longForm = static_cast<int32_t>(high) > 0;
                            if (longForm)
                                put32(kStack, units); // the third value of the format goes on the stack
                            (void)Common_DrawAlignedSjisTextFormatted_C00280(
                                0u, 0x10, rgba, 0u, 1u,
                                gptr<const char>(kData_Str_ScoreLong_t228 + (longForm ? 0u : 0x10u)),
                                uint64_t{longForm ? high : tens}, uint64_t{longForm ? tens : units}, 449.0f, 59.0f,
                                0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                        }
                        (void)Common_DrawNumber_C00281(0u, 0x10, 0x80808080u, 0x11u, 0, 34, 600.0f, 59.0f);
                    });
        }
#endif

        // ------------------------------------------------------------------------------------------------- C04206
        void rippleCases()
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kFirstTexture = 0x88u, kNum = 0x9cu, kDen = 0xa0u, kMode = 0xa4u, kRatio = 0xd4u,
                               kShare = 0xd0u, kRadiusNum = 0xccu, kRadiusDen = 0xc8u, kScale = 0xbcu, kFreq = 0xc0u,
                               kPower = 0xc4u;
#else
            constexpr uint32_t kFirstTexture = 0x90u, kNum = 0xacu, kDen = 0xb0u, kMode = 0xb4u, kRatio = 0xe4u,
                               kShare = 0xe0u, kRadiusNum = 0xdcu, kRadiusDen = 0xd8u, kScale = 0xccu, kFreq = 0xd0u,
                               kPower = 0xd4u;
#endif
            struct Case
            {
                uint32_t flags;
                bool first, second;
                uint32_t mode;
                float ratio, num, share;
                float firstAlpha, secondAlpha; // below 0: that texture is not drawn
                bool disc;
            };
            const Case cases[] = {
                {1u, true, true, 0u, 0.0f, 25.0f, 0.9f, -1.0f, -1.0f, false},
                {2u, true, true, 0u, 0.0f, 25.0f, 0.9f, 1.0f, 0.5f, false},
                {3u, true, true, 0u, 0.0f, 80.0f, 0.9f, 1.0f - 0.8f + (1.0f - 0.8f), 1.0f, false},
                {2u, true, false, 1u, 0.5f, 20.0f, 0.9f, 1.0f - (0.4f + 0.4f), -1.0f, true},
                {2u, true, false, 0u, 0.5f, 75.0f, 0.9f, 0.0f, -1.0f, false},
                {2u, false, true, 1u, 0.25f, 30.0f, 0.9f, -1.0f, (0.4f + 0.4f) - 0.25f, true},
                {2u, false, true, 0u, 0.25f, 30.0f, 0.9f, -1.0f, 0.3f + 0.3f, false},
                {2u, false, true, 1u, 0.0f, 60.0f, 0.5f, -1.0f, 1.0f, false},
                {2u, false, false, 1u, 0.0f, 60.0f, 0.9f, -1.0f, -1.0f, false},
#if GA2_DISC_IS(EIGOU_1)
                {2u, true, true, 2u, 0.0f, 80.0f, 0.9f, 1.0f, 1.0f, false},
#endif
            };
            for (const Case &k : cases)
                same(
                    [&] {
                        seedScreen();
                        put32(kSelf + 0x48u, k.flags);
                        put32(kSelf + kFirstTexture, k.first ? kTexA : 0u);
                        put32(kSelf + 0x74u, k.second ? kTexB : 0u);
                        for (const uint32_t record : {kFirstTexture, 0x74u})
                        {
                            putF(kSelf + record + 4u, record == 0x74u ? 100.0f : 300.0f);
                            putF(kSelf + record + 8u, record == 0x74u ? 120.0f : 200.0f);
                            putF(kSelf + record + 0xcu, 1.0f);
                            put32(kSelf + record + 0x10u, 0x00806040u);
                        }
                        put32(kSelf + kMode, k.mode);
                        putF(kSelf + kRatio, k.ratio);
                        putF(kSelf + kNum, k.num);
                        putF(kSelf + kDen, 100.0f);
                        putF(kSelf + kShare, k.share);
                        putF(kSelf + kRadiusNum, 10.0f);
                        putF(kSelf + kRadiusDen, 2.0f);
                        putF(kSelf + kScale, 1.0f);
                        putF(kSelf + kFreq, 0.5f);
                        putF(kSelf + kPower, 2.0f);
                        // glyph rows with both indices negative draw nothing
                        put32(kSelf + 0x54u, k.mode);
                        put32(kSelf + 0x10u, 0xffffffffu);
                        put32(kSelf + 0x30u, 0xffffffffu);
                    },
                    [](Env &env) {
                        (void)invoke<&Game_DrawRippleGauge_C04206>(env, true, kAddr_Game_DrawRippleGauge_C04206,
                                                                   gptr<void>(kSelf));
                    },
                    [&] {
                        if ((k.flags & 2u) == 0u)
                            return;
                        (void)Gs_SetAlphaPreset(0u, 0u);
                        if (k.first && k.firstAlpha >= 0.0f)
                            Game_DrawCenteredTexture_C04207(kSelf, gptr<void>(kSelf + kFirstTexture), k.firstAlpha);
                        if (k.second && k.secondAlpha >= 0.0f)
                            Game_DrawCenteredTexture_C04207(kSelf, gptr<void>(kSelf + 0x74u), k.secondAlpha);
                        if (k.disc)
                        {
                            const uint32_t state = Axl_GetStateMember().addr;
                            const uint32_t screen = Axl_AllocTextureEntry(gptr<const char>(0u), 1).addr;
                            const uint32_t copy =
                                Axl_CreateTextureEntry(gptr<const char>(0u), 1u, 640u, 448u,
                                                       get32(state + 0x28u) << 5, 10u, 0u)
                                    .addr;
                            Common_DrawFrameRect_C00193(gptr<void>(copy), uint64_t{screen}, 0.0f, 0.0f, 640.0f, 448.0f,
                                                        0.5f, 0.5f, 640.0f, 448.0f);
                            (void)Axl_ReleaseTexture_C04692(gptr<void>(screen));
                            const float x = k.second ? 100.0f : 300.0f, y = k.second ? 120.0f : 200.0f;
                            const float reach = 50.0f * k.share;
                            Common_DrawRippleDisc_C04201(copy, 10.0f, x, y, x, y, 1.0f, 1.0f, 0.5f, 2.0f, reach, 2.0f,
                                                         k.num);
                            (void)Axl_ReleaseTexture_C04692(gptr<void>(copy));
                        }
                        if (k.mode != 0u)
                            Game_DrawGlyphRows_C04195(gptr<void>(kSelf));
                    });
        }
    }

    int runW228Screens()
    {
        const int before = ::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
        w228l::listCases();
#else
        w228l::scoreCases();
#endif
        w228l::rippleCases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW228Screens);
}
GA2_END_DISC_NS
