// t200 drawing tests (C00527, C01614, C03282, C03408, C07014, C07016). The memory below the stacks after the native is
// compared with that after a model that calls the same callees with arguments written out here by hand.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t183.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t190.h"
#include "w_t197_support.h"

#include <cmath>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t197test;

    namespace
    {
        constexpr uint32_t kObj200 = 0x00600000u, kSource200 = 0x00601000u, kTex200 = 0x00602000u, kRows200 = 0x00603000u;

        // ------------------------------------------------------------------------------------------------ C00527
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kLimits200 = 0x2da3e8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kLimits200 = 0x2f6bf8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kLimits200 = 0x2dbf68u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kLimits200 = 0x304e78u;
#else
        constexpr uint32_t kLimits200 = 0x2f7cf8u;
#endif
        constexpr uint32_t kInfo200 = 0x00664100u, kClump200 = 0x00664200u, kColors200 = 0x00664400u,
                           kContext200 = 0x00664500u;

        struct Sprite
        {
            uint32_t kind, mode;
            float angleX, angleY, angleZ;
        };

        void seedModelWorld200()
        {
            const uint32_t block = kData_Obj_CgDrawDefaults_t187;
            put32(kInfo200 + 4u, 3u);
            put32(kLimits200 + 12u, 10u);
            put32(kInfo200 + 8u, 11u);
            *mem(kInfo200 + 0x18u) = 0u;
            put32(kInfo200 + 0x10u, kClump200);
            put32(kClump200 + 0xcu, 1u);
            for (uint32_t o = 0; o < 0x1a0u; o += 4u)
                putF(block + o, static_cast<float>(o) + 0.5f);
            put32(kData_Ptr_CgDrawColors_t187, kColors200);
            for (uint32_t o = 0; o < 0x40u; o += 4u)
                put32(kColors200 + o, 0x11110000u + o);
            const uint32_t screen = kData_AxlBss - 0x2460u;
            put32(screen + 8u, 640u);
            put32(screen + 0xcu, 448u);
            put32(kData_Ptr_CgDrawContext_t187, kContext200);
            put32(kContext200 + 0xcu, kContext200 + 0x40u);
        }

        void seedSprite(const Sprite &c)
        {
            openPacket();
            seedTexture(kTex200, 200u, 100u);
            seedModelWorld200();
            std::memset(mem(kObj200), 0x77, 0x100u);
            put32(kObj200, c.kind);
            put32(kObj200 + 4u, kSource200);
            put32(kObj200 + 8u, c.mode);
            put32(kObj200 + 0xcu, kTex200);
            *mem(kObj200 + 0x10u) = 0x12u;
            *mem(kObj200 + 0x11u) = 0x34u;
            *mem(kObj200 + 0x12u) = 0x56u;
            *mem(kObj200 + 0x13u) = 0x98u;
            putF(kObj200 + 0x14u, 10.0f);
            putF(kObj200 + 0x18u, 20.0f);
            putF(kObj200 + 0x1cu, 110.0f);
            putF(kObj200 + 0x20u, 220.0f);
            putF(kObj200 + 0x24u, 4.0f);
            putF(kObj200 + 0x28u, 8.0f);
            putF(kObj200 + 0x2cu, c.angleX);
            putF(kObj200 + 0x30u, c.angleY);
            putF(kObj200 + 0x34u, c.angleZ);
            putF(kObj200 + 0x38u, 2.0f);
            putF(kObj200 + 0x3cu, 0.5f);
            for (uint32_t o = 0; o < 0x60u; o += 4u)
                putF(kSource200 + o, 0.125f * static_cast<float>(o + 4u));
            put32(kSource200, kInfo200);
            for (uint32_t i = 0; i < 0x60u; i += 4u)
                put32(kData_StateBlock_7f8d20 + 0x200u + i, 0u);
        }

        constexpr uint32_t kColour200 = 0x98123456u; // A = +0x13, R = +0x10, G = +0x11, B = +0x12

        void modelSprite(const Sprite &c)
        {
            if (c.kind != 0u && c.kind != 2u)
                return;
            const uint32_t low = c.mode & 0xfu;
            const auto blend = [low] {
                if (low == 2u)
                    (void)Gs_SetAlphaPreset(0u, 2u);
                else if (low == 1u)
                    (void)Gs_SetAlphaPreset(0u, 1u);
                else if (low != 3u)
                    (void)Gs_SetAlphaPreset(0u, 0u);
            };
            if (c.kind == 0u)
            {
                blend();
                // width 100 * 2, height 200 * 0.5, pivot (4, 8) scaled to (8, 4)
                if (c.angleX == 0.0f && c.angleY == 0.0f && c.angleZ == 0.0f)
                    (void)Common_DrawQuad_C00519(kTex200, kColour200, 0u, 6.0f, 24.0f, 200.0f, 100.0f);
                else if (c.angleX == 0.0f && c.angleY == 0.0f)
                    (void)Common_DrawRotatedQuad_C00520(kTex200, kColour200, 0u, 14.0f, 28.0f, 200.0f, 100.0f, 8.0f, 4.0f,
                                                        c.angleZ);
                else
                    (void)Common_DrawSpunQuad_C00521(kTex200, kColour200, 0u, 14.0f, 28.0f, 200.0f, 100.0f, 8.0f, 4.0f,
                                                     c.angleX, c.angleY, c.angleZ);
                return;
            }
            const uint32_t record = kScratch + 0x1000u;
            std::memcpy(mem(record), mem(kSource200), 0x58u);
            put32(record + 0x10u, kColour200);
            putF(record + 0x14u, 10.0f);
            putF(record + 0x18u, 20.0f);
            putF(record + 0x2cu, c.angleX);
            putF(record + 0x30u, c.angleY);
            putF(record + 0x34u, c.angleZ);
            putF(record + 0x38u, 2.0f);
            putF(record + 0x3cu, 0.5f);
            blend();
            Common_DrawModelObject_C00524(gptr<void>(record));
        }

        void spriteCases200(Env &env)
        {
            const float nan = std::numeric_limits<float>::quiet_NaN();
            std::vector<Sprite> cases = {
                {1u, 0u, 0.0f, 0.0f, 0.0f},  {3u, 2u, 0.0f, 0.0f, 0.0f},  {0u, 0u, 0.0f, 0.0f, 0.5f},
                {0u, 0u, 0.25f, 0.0f, 0.0f}, {0u, 0u, 0.0f, -0.5f, 0.0f}, {0u, 0u, 0.25f, 0.5f, 0.75f},
                {0u, 0u, -0.0f, 0.0f, -0.0f}, {0u, 0u, nan, 0.0f, 0.0f},
            };
            for (const uint32_t mode : {0u, 1u, 2u, 3u, 4u, 0x11u, 0x102u, 0xfu})
            {
                cases.push_back({0u, mode, 0.0f, 0.0f, 0.0f});
                cases.push_back({2u, mode, 0.1f, 0.2f, 0.3f});
            }
            int index = 0;
            for (const Sprite &c : cases)
            {
                const bool guest = (index++ & 1) == 0;
                same(env, [&] { seedSprite(c); },
                     [&] {
                         invoke<&Common_DrawSpriteObject_C00527>(env, guest, kAddr_Common_DrawSpriteObject_C00527,
                                                                 gptr<void>(kObj200));
                     },
                     [&] { modelSprite(c); }, __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------------ C01614
        void seedSnapshot(uint32_t stateBit, uint32_t width, uint32_t height, const std::vector<int32_t> &rows)
        {
            openPacket();
            put32(kData_AxlBss - 0x2dd0u, stateBit); // Axl_PushStateWord_C04604 refuses while bit 0 is set
            putHalf(kData_AxlBss - 0x2cc0u, 0x6c00u);
            putHalf(kData_AxlBss - 0x2cc0u + 4u, 0x7900u);
            seedTexture(kTex200, 200u, 100u);
            putF(kData_Word_WavePhaseB_t197, 1.5f);
            for (uint32_t i = 0; i < rows.size(); ++i)
                put32(kRows200 + 4u * i, static_cast<uint32_t>(rows[i]));
            for (uint32_t i = 0; i < 0x209u; ++i)
                put32(kData_RandomState + 4u * i, 0x1234567u * (i + 3u));
            put32(kData_RandomIndex, 0x206u);
            AxlFixedMemPool_Init(gptr<void>(kData_TexPool), 0x00a90000u, 0x60 * 4, 0x60);
            put32(kData_TexList, kData_TexList);
            put32(kData_TexList + 4u, kData_TexList);
            for (uint32_t i = 0; i < 0xc0u; ++i)
                *mem(Axl_AddrOf_7f8e10().addr + i) = static_cast<uint8_t>(i * 5u + 3u);
            const uint32_t state = Axl_GetStateMember().addr;
            put32(state + 4u, 0u);
            put32(state + 0x14u, 2u);
            put32(state + 0x18u, width);
            put32(state + 0x1cu, height);
            put32(state + 0x20u, 0x8cu);
            put32(state + 0x28u, 0x118u);
        }

        float unsignedValue(uint32_t v) { return static_cast<float>(static_cast<double>(v)); }

        void snapshotCases200(Env &env)
        {
            struct Case
            {
                uint32_t bit, width, height;
                std::vector<int32_t> rows;
            };
            const Case cases[] = {{1u, 640u, 448u, {5}},          {0u, 640u, 448u, {}},
                                  {0u, 640u, 448u, {0, -7, 200}}, {0u, 512u, 224u, {100}},
                                  {0u, 0x80000001u, 448u, {}},    {0u, 640u, 0x80000001u, {}}};
            int index = 0;
            for (const Case &c : cases)
            {
                const bool guest = (index++ & 1) == 0;
                same(env, [&] { seedSnapshot(c.bit, c.width, c.height, c.rows); },
                     [&] {
                         invoke<&Game_DrawJitterSnapshot_C01614>(env, guest, kAddr_Game_DrawJitterSnapshot_C01614,
                                                                 gptr<int32_t>(kRows200),
                                                                 static_cast<int32_t>(c.rows.size()));
                     },
                     [&] {
                         if ((c.bit & 1u) != 0u)
                             return;
                         const uint32_t buffer = kData_Buf_JitterPacket_t200;
                         GA2T_CHECK(Axl_PushStateWord_C04604(buffer) == 1);
                         const uint32_t saved = kScratch, local = kScratch + 0x200u;
                         std::memcpy(mem(saved), mem(Axl_AddrOf_7f8e10().addr), 0xc0u);
                         std::memcpy(mem(local), mem(saved), 0xc0u);
                         const float wide = unsignedValue(c.width), high = unsignedValue(c.height);
                         Axl_SetupGsContextRegisters(gptr<void>(local), 0u, 0x8cu, c.width, c.height, 2u, 0x118u, 0x31u,
                                                     wide * 0.5f, high * 0.5f);
                         Gs_LoadRegisterBlock(gptr<void>(local));
                         (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
                         const gptr<void> texture = Axl_AllocTextureEntry(gptr<const char>(0u), 1);
                         Common_DrawJitterLines_C01612(texture, gptr<int32_t>(kRows200),
                                                       static_cast<int32_t>(c.rows.size()), 0.0f, 0.0f, wide, high);
                         (void)Axl_ReleaseTexture_C04692(texture);
                         const uint32_t end = Axl_EndPacketRecord_C04605(1u, 0x70000000u).addr;
                         Axl_SetSlotHeader(buffer, (end - buffer) / 16u);
                         Gs_LoadRegisterBlock(gptr<void>(saved));
                     },
                     __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------------ C03282
        constexpr uint32_t kText200 = 0x00610000u, kTarget200 = 0x00604000u, kTexA200 = 0x00600000u,
                           kTexB200 = 0x00601000u;

        void texture200(uint32_t at, uint32_t width, uint32_t height)
        {
            std::memset(mem(at), 0, 0x60u);
            put32(at, 0x76543210u);
            put32(at + 4u, 2u);
            put32(at + 8u, 0x21u);
            *mem(at + 0x5au) = 0x10u;
            putHalf(at + 0x54u, width);
            putHalf(at + 0x56u, height);
        }

        void seedTextWorld()
        {
            constexpr uint32_t kDrawBuffer = 0x00a80000u;
            put32(kData_StateBlock_7f8d20, 1u);
            put32(kData_AxlBss - 0x2dd0u, 1u);
            put32(kData_StateBlock_7f8d20 + 0x64u, kDrawBuffer);
            put32(kData_PacketState_t171 + 4u, kDrawBuffer);
            for (uint32_t i = 0; i < 0xc0u; ++i)
                *mem(Axl_AddrOf_7f8e10().addr + i) = static_cast<uint8_t>(i * 5u + 3u);
            put32(Axl_GetStateMember().addr + 8u, 640u);
            put32(Axl_GetStateMember().addr + 0xcu, 448u);
            put32(Axl_GetStateMember().addr + 0x28u, 0x8cu);
            constexpr uint32_t table = kData_BlockTable_7f96e8;
            putHalf(table + 0x2004u, 0u);
            putHalf(table + 0x2008u, 2u);
            putHalf(table + 0x200au, 0x100u);
            putHalf(table + 0x200cu, 2u);
            put32(kData_NodeList_7fb700, kData_NodeList_7fb700);
            put32(kData_NodeList_7fb700 + 4u, kData_NodeList_7fb700);
            AxlFixedMemPool_Init(gptr<void>(kData_TexPool), 0x00a90000u, 0x60 * 4, 0x60);
            put32(kData_TexList, kData_TexList);
            put32(kData_TexList + 4u, kData_TexList);
            texture200(kTexA200, 64u, 32u);
            texture200(kTexB200, 16u, 8u);
        }

        void seedText(uint32_t mode, int32_t count, int32_t shown)
        {
            seedTextWorld();
            for (const uint32_t code : {uint32_t{'A'}, uint32_t{'B'}})
            {
                const uint32_t slot = kData_Tab_GlyphAscii_t196 + (code - 0x20u) * 12u;
                put32(slot, code);
                put32(slot + 4u, 20u);
                put32(slot + 8u, code == 'A' ? 7u : 17u);
            }
            put32(kData_Word_GlyphUploadDbp_t196, 0x1234u);
            put32(kData_Word_GlyphTexture_t196, kTexA200);
            put32(kData_Word_AsciiTexture_t196, kTexB200);
            put32(kData_Word_AsciiTextureSeen_t196, 0x5555u);
            const uint32_t records[] = {'A', 'B', 'A'};
            for (uint32_t i = 0; i < 3u; ++i)
            {
                *mem(kText200 + 8u * i) = 0u;
                *mem(kText200 + 8u * i + 1u) = 36u;
                putHalf(kText200 + 8u * i + 2u, records[i]);
                put32(kText200 + 8u * i + 4u, 0x80402010u);
            }
            put32(kText200 + 0x1c00u, mode);
            put32(kText200 + 0x1c08u, static_cast<uint32_t>(count));
            put32(kText200 + 0x1c0cu, static_cast<uint32_t>(shown));
        }

        void textCases200(Env &env)
        {
            struct Case
            {
                uint32_t mode;
                int32_t count, shown;
                uint32_t align;
            };
            const Case cases[] = {{0u, 3, 3, 0u},          {1u, 3, 3, 1u},  {2u, 3, 3, 2u},  {3u, 3, 3, 0u},
                                  {5u, 3, 3, 1u},          {6u, 3, 2, 2u},  {0xfffffffcu, 2, 3, 0u},
                                  {1u, 3, 0, 1u},          {2u, 3, -1, 2u}, {1u, 3, std::numeric_limits<int32_t>::min(), 1u}};
            int index = 0;
            for (const Case &c : cases)
            {
                const bool guest = (index++ & 1) == 0;
                same(env, [&] { seedText(c.mode, c.count, c.shown); },
                     [&] {
                         invoke<&Game_DrawObjectText_C03282>(env, guest, kAddr_Game_DrawObjectText_C03282,
                                                             gptr<const uint8_t>(kText200), kTarget200, 500.0f, 100.0f);
                     },
                     [&] {
                         if (c.shown > 0)
                             Common_DrawTextRun_C00282(kTarget200, gptr<const uint8_t>(kText200), c.count, c.shown, c.align,
                                                       500.0f, 100.0f, 4.0f);
                     },
                     __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------------ C03408
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kBars200 = 0x00620000u, kPrevious200 = 0x00621000u, kCurrent200 = 0x00622000u;

        struct Fade
        {
            uint32_t previous, current;
            float a34, a38, a3c;
            float previousAlpha, currentAlpha; // expected; negative: that call is not made
        };

        void seedPortraitObject(uint32_t at, uint32_t texture, float alpha)
        {
            std::memset(mem(at), 0, 0x100u);
            put32(at + 8u, texture);
            put32(at + 0xcu, 7u);
            put32(at + 0x10u, 3u);
            put32(at + 0x14u, 0xffffffffu);
            put32(at + 0x18u, 0xffffffffu);
            putF(at + 0x1cu, alpha);
        }

        void seedFade(const Fade &c)
        {
            seedTextWorld();
            seedPortraitObject(kPrevious200, kTexA200, 0.0f);
            seedPortraitObject(kCurrent200, kTexB200, 0.0f);
            std::memset(mem(kBars200), 0x33, 0x100u);
            put32(kBars200 + 0x10u, c.current);
            put32(kBars200 + 0x14u, c.previous);
            putF(kBars200 + 0x1cu, 90.0f);
            putF(kBars200 + 0x20u, 180.0f);
            putF(kBars200 + 0x24u, 10.0f);
            putF(kBars200 + 0x28u, 20.0f);
            putF(kBars200 + 0x34u, c.a34);
            putF(kBars200 + 0x38u, c.a38);
            putF(kBars200 + 0x3cu, c.a3c);
        }

        void fadeCases200(Env &env)
        {
            const float nan = std::numeric_limits<float>::quiet_NaN();
            std::vector<Fade> cases = {{0u, 0u, 1.0f, 0.5f, 0.5f, -1.0f, -1.0f},
                                       {0u, kCurrent200, 0.75f, 0.25f, 0.5f, -1.0f, 0.75f}};
#if GA2_DISC_IS(EIGOU_1)
            // both below 1: square root of +0x3C in, one minus it out (the outgoing base is +0x38)
            cases.push_back({kPrevious200, kCurrent200, 0.5f, 0.75f, 0.25f, 0.75f * 0.75f, 0.5f * 0.5f});
            cases.push_back({kPrevious200, kCurrent200, 0.5f, 0.75f, -0.25f, 0.75f * 1.25f, 0.5f * 0.5f});
            cases.push_back({kPrevious200, 0u, 0.5f, 0.75f, 0.5625f, 0.75f * 0.4375f, -1.0f});
            // otherwise 2x and 2(1 - x), held in [0, 1]
            for (const float a34 : {1.0f, 0.5f, nan})
            {
                const float a38 = a34 == 1.0f ? 0.5f : a34 == 0.5f ? 1.0f : 0.5f;
                const float one = a34 == a34 ? a34 : 1.0f;
                const float base34 = a34 == a34 ? one : 0.0f;
                if (a34 != a34)
                    continue;
                cases.push_back({kPrevious200, kCurrent200, a34, a38, -0.5f, a38, base34 * 0.0f});
                cases.push_back({kPrevious200, kCurrent200, a34, a38, 0.25f, a38, base34 * 0.5f});
                cases.push_back({kPrevious200, kCurrent200, a34, a38, 0.5f, a38, base34});
                cases.push_back({kPrevious200, kCurrent200, a34, a38, 0.75f, a38 * 0.5f, base34});
                cases.push_back({kPrevious200, kCurrent200, a34, a38, 2.0f, a38 * 0.0f, base34});
            }
            cases.push_back({kPrevious200, kCurrent200, 1.0f, 0.5f, nan, 0.5f, 1.0f});
            cases.push_back({kPrevious200, 0u, 1.0f, 0.5f, 0.25f, 0.5f, -1.0f});
#else
            // +0x38 drives both; the base of both is +0x34
            const float t[] = {-0.5f, 0.0f, 0.25f, 0.5f, 0.75f, 1.0f, 2.0f, nan};
            const float out[] = {1.0f, 1.0f, 1.0f, 1.0f, 0.5f, 0.0f, 0.0f, 1.0f};
            const float in[] = {0.0f, 0.0f, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
            for (unsigned i = 0; i < 8u; ++i)
            {
                cases.push_back({kPrevious200, kCurrent200, 0.75f, t[i], 0.125f, 0.75f * out[i], 0.75f * in[i]});
                cases.push_back({kPrevious200, 0u, 0.5f, t[i], 0.125f, 0.5f * out[i], -1.0f});
            }
#endif
            int index = 0;
            for (const Fade &c : cases)
                for (const uint32_t window : {0u, 0x00623000u})
                {
                    const bool guest = (index++ & 1) == 0;
                    const auto seed = [&] {
                        seedFade(c);
                        std::memset(mem(0x00623000u), 0, 0x40u);
                        *mem(0x00623013u) = 255u;
                        putF(0x00623014u, 10.0f);
                        putF(0x00623018u, 20.0f);
                        putF(0x0062301cu, 110.0f);
                        putF(0x00623020u, 270.0f);
                    };
                    same(env, seed,
                         [&] {
                             invoke<&Game_DrawCrossfadePortrait_C03408>(env, guest, kAddr_Game_DrawCrossfadePortrait_C03408,
                                                                        gptr<void>(kBars200), gptr<void>(window));
                         },
                         [&] {
                             if (c.previousAlpha >= 0.0f)
                                 Game_DrawPortrait_C03308(gptr<void>(c.previous), 0xffffffu, gptr<void>(window), 100.0f,
                                                          200.0f, c.previousAlpha);
                             if (c.currentAlpha >= 0.0f)
                                 Game_DrawPortrait_C03308(gptr<void>(c.current), 0xffffffu, gptr<void>(window), 100.0f,
                                                          200.0f, c.currentAlpha);
                         },
                         __LINE__);
                }
        }
#endif

        // ------------------------------------------------------------------------------------------ C07014, C07016
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kMarker200 = 0x00630000u, kCg200 = 0x00631000u, kDesc200 = 0x00632000u,
                           kGame200 = 0x00634000u, kManager200 = 0x00636000u;

        struct Marker
        {
            float x, y, cx, cy, bias;
            uint32_t gate;
            float distance, fade; // expected; fade < 0: hidden
        };

        void seedMarker(const Marker &c)
        {
            openPacket();
            std::memset(mem(kMarker200), 0x11, 0x100u);
            put32(kMarker200 + 0x60u, kCg200);
            put32(kMarker200 + 0x64u, c.gate);
            std::memset(mem(kCg200), 0, 0x100u);
            put32(kCg200 + 8u, 2u);
            put32(kCg200 + 0x10u, 0x20000000u);
            put32(kCg200 + 0x28u, kDesc200);
            std::memset(mem(kDesc200), 0, 0x200u);
            put32(kDesc200 + 4u, 0u);
            put32(kDesc200 + 0x10u, 0x00633000u);
            put32(kDesc200 + 0x14u, 0x00633100u);
            put32(kData_Ptr_Game_t200, kGame200);
            put32(kGame200 + 0x458u, kManager200);
            // what the drawing C00584 does reads: the point tables, the chunk, and the pipeline's functions
            put32(kData_Obj_PointTables_t190 + 0x30u, 2u);
            put32(kData_Obj_PointTables_t190 + 0x10u, 4u);
            put32(kData_PacketState_t171 + 4u, kPacket);
            put32(kData_Obj_Chunks_C04762 + 4u, 0x00dc0000u);
            put32(kData_Obj_Chunks_C04762 + 8u, 100u);
            put32(0x00dc0008u, 0x00dc1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            put32(kData_AxlBss - 0x370u, 0x00630000u);
            for (const uint32_t o : {0x1cu, 0x20u, 0x24u, 0x30u, 0x34u, 0x74u})
                put32(0x00630000u + o, ::t115test::stubAddress(0));
        }

        void modelMarker(const Marker &c)
        {
            if (c.fade < 0.0f)
            {
                put32(kCg200 + 0x10u, get32(kCg200 + 0x10u) & 0xdfffffffu);
                return;
            }
            // direction: -atan2(dx, dy), as a fraction of a turn and back, wrapped
            const float twoPi = floatOf(0x40c90fdau), pi = floatOf(0x40490fdau);
            const float turns = -Libc_Atan2fWrapper_C05484(c.x - c.cx, c.y - c.cy) / twoPi;
            float angle = turns * twoPi; // |turns| is below 1: it is its own fraction
            if (pi < angle)
                angle -= twoPi;
            else if (angle <= -pi)
                angle += twoPi;
            angle = Axl_WrapAngle(angle);
            put32(kCg200 + 0x10u, get32(kCg200 + 0x10u) | 0x20000000u | 0x10000u);
            const uint32_t data = kDesc200 + 0x1cu;
            const float at = c.distance - c.fade * 32.0f, width = c.fade * 8.0f + 8.0f;
            putF(data + 0x4cu, c.distance);
            putF(data + 0x40u, at);
            putF(data + 0x3cu, width);
            putF(data + 0x1cu, at);
            putF(data + 0x28u, at);
            putF(data + 0x34u, at);
            putF(data + 0x30u, -width);
            Common_FlipAndDrawPoints_C00584(kManager200, kCg200, 0);
            putF(kCg200 + 0x54u, 0.0f);
            putF(kCg200 + 0x58u, 0.0f);
            putF(kCg200 + 0x5cu, angle);
            putF(kCg200 + 0x3cu, c.cx);
            putF(kCg200 + 0x40u, c.cy);
        }

        void markerCases200(Env &env)
        {
            const float nan = std::numeric_limits<float>::quiet_NaN();
            std::vector<Marker> cases = {
                // (6, 8) is 10 long
                {106.0f, 208.0f, 100.0f, 200.0f, 14.0f, 1u, 24.0f, 0.0f},
                {106.0f, 208.0f, 100.0f, 200.0f, 13.5f, 1u, 23.5f, -1.0f},
                {106.0f, 208.0f, 100.0f, 200.0f, 26.0f, 1u, 36.0f, 0.5f},
                {106.0f, 208.0f, 100.0f, 200.0f, 38.0f, 1u, 48.0f, 1.0f},
                {106.0f, 208.0f, 100.0f, 200.0f, 50.0f, 1u, 60.0f, 1.0f},
                {106.0f, 208.0f, 100.0f, 200.0f, 26.0f, 0u, 36.0f, -1.0f},
                {106.0f, 208.0f, 100.0f, 200.0f, nan, 1u, 0.0f, -1.0f},
                // the four directions, one of them where the angle comes out as -pi
                {100.0f, 230.0f, 100.0f, 200.0f, 6.0f, 1u, 36.0f, 0.5f},
                {100.0f, 170.0f, 100.0f, 200.0f, 6.0f, 1u, 36.0f, 0.5f},
                {130.0f, 200.0f, 100.0f, 200.0f, 6.0f, 1u, 36.0f, 0.5f},
                {70.0f, 200.0f, 100.0f, 200.0f, 6.0f, 1u, 36.0f, 0.5f},
                {94.0f, 192.0f, 100.0f, 200.0f, 26.0f, 7u, 36.0f, 0.5f},
            };
            int index = 0;
            for (const Marker &c : cases)
                for (const bool second : {false, true})
                {
                    const bool guest = (index++ & 2) == 0;
                    same(env, [&] { seedMarker(c); },
                         [&] {
                             if (second)
                                 invoke<&Game_PlaceMarker_C07016>(env, guest, kAddr_Game_PlaceMarker_C07016,
                                                                  gptr<void>(kMarker200), c.x, c.y, c.cx, c.cy, c.bias);
                             else
                                 invoke<&Game_PlaceMarker_C07014>(env, guest, kAddr_Game_PlaceMarker_C07014,
                                                                  gptr<void>(kMarker200), c.x, c.y, c.cx, c.cy, c.bias);
                             if (c.fade >= 0.0f && c.x == c.cx && c.y < c.cy)
                                 GA2T_CHECK(std::fabs(std::fabs(getF(kCg200 + 0x5cu)) - 3.1415927f) < 1.0e-3f);
                             if (c.fade >= 0.0f && c.x > c.cx && c.y == c.cy)
                                 GA2T_CHECK(std::fabs(getF(kCg200 + 0x5cu) + 1.5707964f) < 1.0e-3f);
                         },
                         [&] { modelMarker(c); }, __LINE__);
                }
        }
#endif
    }

    int runW200Draw()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        spriteCases200(env);
        snapshotCases200(env);
        textCases200(env);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        fadeCases200(env);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        markerCases200(env);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW200Draw);
}
GA2_END_DISC_NS
