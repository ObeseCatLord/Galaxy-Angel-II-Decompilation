// t203: the drawing routines (C02543, C02605, C02614, C00277). Each native is compared with a model that calls the same
// drawing callees with values worked out here by hand. The packet and font fixture is w_t196_draw_tests.cpp's.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t203.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t172_support.h"
#include "w_t183_support.h"

#include <cmath>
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
                           kTarget = 0x00604000u, kText = 0x00605000u, kSelf = 0x00606000u, kHolder = 0x00607000u,
                           kManagerAt = 0x00608000u, kObject = 0x00609000u, kDesc = 0x0060a000u, kColors = 0x0060b000u;

        void putF(uint32_t at, float f) { put32(at, floatBitsOf(f)); }
        float getF(uint32_t at) { return floatOf(get32(at)); }

        void texture203(uint32_t at, uint32_t width, uint32_t height)
        {
            std::memset(mem(at), 0, 0x60u);
            put32(at, 0x76543210u);
            put32(at + 4u, 0x00000002u);
            put32(at + 8u, 0x21u);
            mem(at + 0x5au)[0] = 0x10u; // a render target of neither buffer: always usable
            put16(at + 0x54u, static_cast<uint16_t>(width));
            put16(at + 0x56u, static_cast<uint16_t>(height));
        }

        void seedDraw203()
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
            texture203(kTexA, 64u, 32u);
            texture203(kTexB, 16u, 8u);
            texture203(kTexC, 24u, 12u);
            texture203(kTexD, 48u, 40u);
        }

        std::vector<uint8_t> memory203()
        {
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.data() + kStack - 0x2000u, 0, 0x2100u); // the dead stack
            return out;
        }

        // Runs `seed` then `body` in a fresh world and returns the memory left.
        std::vector<uint8_t> run203(const std::function<void()> &seed, const std::function<void()> &body)
        {
            World w;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            seedDraw203();
            seed();
            w.env.prepare();
            body();
            return memory203();
        }
        void same203(const std::function<void()> &seed, const std::function<void()> &native,
                     const std::function<void()> &model)
        {
            const std::vector<uint8_t> got = run203(seed, native);
            const std::vector<uint8_t> want = run203(seed, model);
            GA2T_CHECK(got == want);
        }

        // ---------------------------------------------------------------- C02543
        void spriteCases()
        {
            struct Case
            {
                uint8_t bytes[4];     // +0x10..+0x13
                uint32_t halved[4];   // as the record colour call gets them
                float f[8];           // u +0x14, left +0x18, v +0x1c, right +0x20, anchor +0x24/+0x28, scale +0x38/+0x3c
                float corners[4];
            };
            const Case cases[] = {
                {{1, 4, 255, 0}, {1, 2, 128, 0}, {10, 20, 30, 60, 4, 8, 2, 0.5f}, {6, 24, 46, 44}},
                {{0x80, 0x7f, 2, 0xff}, {0x40, 0x40, 1, 0x80}, {0, 0, 1, 1, 0, 0, 1, 1}, {0, 0, 1, 1}},
                {{3, 5, 7, 9}, {2, 3, 4, 5}, {8, 1, 2, 3, -2, 4, -1, 2}, {4, -3, 10, 1}},
            };
            for (const Case &k : cases)
            {
                const auto seed = [&] {
                    std::memset(mem(kSelf), 0, 0x40u);
                    std::memcpy(mem(kSelf + 0x10u), k.bytes, 4u);
                    const uint32_t offsets[8] = {0x14u, 0x18u, 0x1cu, 0x20u, 0x24u, 0x28u, 0x38u, 0x3cu};
                    for (uint32_t i = 0; i < 8u; ++i)
                        putF(kSelf + offsets[i], k.f[i]);
                };
                same203(
                    seed, [] { Game_DrawScaledSprite_C02543(gptr<const void>(kSelf), gptr<void>(kTexA)); },
                    [&] {
                        (void)Axl_SetRasterTextureState_C04711(kTexA, 0);
                        Axl_SetRecordBytes_2cf4a0(k.halved[0], k.halved[1], k.halved[2], k.halved[3]);
                        Axl_SetRect(0, 0, 64, 32);
                        Axl_SetRecordCorners4_2cf4a0(0u, k.corners[0], k.corners[1], k.corners[2], k.corners[3]);
                        (void)Axl_CopyRecordTail_C04798();
                    });
            }
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        // ---------------------------------------------------------------- C02605, C02614
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kManagerSlot = 0x500u;
#else
        constexpr uint32_t kManagerSlot = 0x460u;
#endif

        // the constants atanf reads: atanhi[4], atanlo[4], aT[11]
        void seedAtan203()
        {
            static const float atanhi[4] = {4.6364760399e-01f, 7.8539812565e-01f, 9.8279368877e-01f, 1.5707962513e+00f};
            static const float atanlo[4] = {5.0121582440e-09f, 3.7748947079e-08f, 3.4473217170e-08f, 7.5497894159e-08f};
            static const float aT[11] = {3.3333334327e-01f,  -2.0000000298e-01f, 1.4285714924e-01f,  -1.1111110449e-01f,
                                         9.0908870101e-02f,  -7.6918758452e-02f, 6.6610731184e-02f,  -5.8335702866e-02f,
                                         4.9768779427e-02f,  -3.6531571299e-02f, 1.6285819933e-02f};
            std::memcpy(mem(kData_AtanTable), atanhi, sizeof atanhi);
            std::memcpy(mem(kData_AtanTable + 0x10u), atanlo, sizeof atanlo);
            std::memcpy(mem(kData_AtanTable + 0x20u), aT, sizeof aT);
        }

        void lineCases()
        {
            const float kPi = floatOf(0x40490fdau);
            struct Case
            {
                float dx, dy, extra;
                uint32_t on;
                bool visible;
                float reach, fade, angle;
            };
            const Case cases[] = {
                {30, 40, 0, 0, false, 0, 0, 0},                             // switched off
                {0, 20, 3.5f, 1, false, 0, 0, 0},                           // 23.5 is below 24
                {0, -20, 4, 1, true, 24, 0.0f, kPi},                        // -pi turns into pi
                {-0.0f, -36, 0, 1, true, 36, 0.5f, kPi},                    // the other side of the cut
                {0, 48, 0, 1, true, 48, 1.0f, 0.0f},
                {30, 40, 0, 1, true, 50, 1.0f, -std::atan2(30.0f, 40.0f)},
                {-30, 40, -20, 1, true, 30, 0.25f, std::atan2(30.0f, 40.0f)},
                {30, 0, 0, 1, true, 30, 0.25f, -kPi / 2},
            };
            const float cx = 100.0f, cy = 200.0f;
            for (const bool second : {false, true})
                for (const Case &k : cases)
                {
                    World w;
                    seedDraw203();
                    seedAtan203();
                    put32(kData_Ptr_PointSprites_t203, kHolder);
                    put32(kHolder + kManagerSlot, kManagerAt);
                    put32(kSelf + 0x60u, kObject);
                    put32(kSelf + 0x64u, k.on);
                    std::memset(mem(kObject), 0, 0x80u);
                    std::memset(mem(kDesc), 0, 0x200u);
                    put32(kObject + 8u, 2u);
                    put32(kObject + 0x10u, k.visible ? 1u : 0x20000001u);
                    put32(kObject + 0x28u, kDesc);
                    put32(kDesc + 0xcu, 3u);
                    put32(kDesc + 0x10u, kColors);
                    put32(kDesc + 0x14u, kColors);
                    putF(kObject + 0x54u, 7.0f);
                    w.env.prepare();
                    if (second)
                        Game_UpdateDirectionLineB_C02614(gptr<void>(kSelf), cx + k.dx, cy + k.dy, cx, cy, k.extra);
                    else
                        Game_UpdateDirectionLineA_C02605(gptr<void>(kSelf), cx + k.dx, cy + k.dy, cx, cy, k.extra);
                    if (!k.visible)
                    {
                        GA2T_CHECK(get32(kObject + 0x10u) == 1u);
                        GA2T_CHECK(getF(kObject + 0x54u) == 7.0f && get32(kDesc + 0x68u) == 0u);
                        continue;
                    }
                    const uint32_t data = kDesc + 0x1cu;
                    GA2T_CHECK(get32(kObject + 0x10u) == 0x20000001u); // the points were drawn: their flag is clear again
                    GA2T_CHECK(get32(kDesc + 8u) == 3u);
                    const float inset = k.reach - k.fade * 32.0f, width = k.fade * 8.0f + 8.0f;
                    GA2T_CHECK(getF(data + 0x4cu) == k.reach);
                    GA2T_CHECK(getF(data + 0x40u) == inset && getF(data + 0x1cu) == inset &&
                               getF(data + 0x28u) == inset && getF(data + 0x34u) == inset);
                    GA2T_CHECK(getF(data + 0x3cu) == width && getF(data + 0x30u) == -width);
                    GA2T_CHECK(get32(kObject + 0x54u) == 0u && get32(kObject + 0x58u) == 0u);
                    const float turn = std::remainder(getF(kObject + 0x5cu) - k.angle, 2.0f * kPi);
                    if (!(std::fabs(turn) < 1.0e-4f))
                        std::fprintf(stderr, "turn %g %g: got %g want %g\n", k.dx, k.dy, getF(kObject + 0x5cu), k.angle);
                    GA2T_CHECK(std::fabs(turn) < 1.0e-4f);
                    GA2T_CHECK(getF(kObject + 0x3cu) == cx && getF(kObject + 0x40u) == cy);
                }
        }
#endif

        // ---------------------------------------------------------------- C00277
        struct Ascii
        {
            uint32_t code, u, v, w;
        };
        void seedFonts()
        {
            for (const Ascii &g : {Ascii{'A', 10u, 20u, 7u}, Ascii{'B', 40u, 60u, 17u}, Ascii{'!', 0u, 0u, 8u},
                                   Ascii{'~', 3u, 5u, 1u}})
            {
                const uint32_t slot = kData_Tab_GlyphAscii_t196 + (g.code - 0x20u) * 12u;
                put32(slot, g.u);
                put32(slot + 4u, g.v);
                put32(slot + 8u, g.w);
            }
            put32(kData_Word_GlyphUploadDbp_t196, 0x1234u);
            put32(kData_Word_GlyphTexture_t196, kTexA);
            put32(kData_Word_AsciiTexture_t196, kTexB);
            put32(kData_Word_AsciiTextureSeen_t196, 0u);
        }

        void textCases()
        {
            // size 36: one of the 18 glyph units is 2; widths worked out by hand
            struct Text
            {
                std::vector<uint8_t> bytes;
                float fixed, proportional;
            };
            const Text texts[] = {
                {{'A', 'B', 0x82, 0xa0, 0xe0, 0x41, 0x1f, 0xb1, '!', '~', 'A', 0}, 202.0f, 220.0f},
                {{0x81, 0x41, 0x9f, 0x41, 0xfc, 0x41, 0}, 108.0f, 108.0f},
                {{'A', 0}, 16.0f, 18.0f},
                {{0x20, 0x7f, 0xa0, 0}, 60.0f, 60.0f},
            };
            const float x = 300.0f, y = 200.0f;
            for (const Text &t : texts)
                for (uint32_t flags = 0; flags < 16u; ++flags)
                {
                    const float width = (flags & 4u) != 0u ? t.proportional : t.fixed;
                    const float at = (flags & 3u) == 1u ? x - width : (flags & 3u) == 2u ? x - width * 0.5f : x;
                    const int32_t proportional = static_cast<int32_t>((flags >> 2) & 1u);
                    float result = 0.0f, want = 1.0f;
                    const auto seed = [&] {
                        seedFonts();
                        std::memcpy(mem(kText), t.bytes.data(), t.bytes.size());
                    };
                    same203(
                        seed,
                        [&] {
                            result = Common_DrawAlignedSjisText_C00277(kTarget, 36, 0x80402010u, 0x01020304u, flags,
                                                                       gptr<const uint8_t>(kText), x, y);
                        },
                        [&] {
                            const auto draw = [&](uint32_t color, float px, float py) {
                                return Common_DrawSjisText_C00276(kTarget, 36, color, proportional,
                                                                  gptr<const uint8_t>(kText), px, py);
                            };
                            Axl_SetRect(0, 0, 24, 24);
                            if ((flags & 8u) != 0u)
                            {
                                (void)draw(0x01020304u, at + 1.0f, 201.0f);
                                (void)draw(0x01020304u, at + 1.0f, 199.0f);
                                (void)draw(0x01020304u, at - 1.0f, 201.0f);
                                (void)draw(0x01020304u, at - 1.0f, 199.0f);
                            }
                            want = draw(0x80402010u, at, 200.0f) - at;
                        });
                    GA2T_CHECK(floatBitsOf(result) == floatBitsOf(want));
                }
            // the empty string draws nothing
            float result = 1.0f;
            same203([] { seedFonts(); put32(kText, 0u); },
                    [&] {
                        result = Common_DrawAlignedSjisText_C00277(kTarget, 36, 1u, 2u, 0xbu, gptr<const uint8_t>(kText),
                                                                   3.0f, 4.0f);
                    },
                    [] {});
            GA2T_CHECK(floatBitsOf(result) == 0u);
        }
    }

    int runW203Draw()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        spriteCases();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        lineCases();
#endif
        textCases();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW203Draw);
}
GA2_END_DISC_NS
