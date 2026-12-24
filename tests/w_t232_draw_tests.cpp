// t232: the event overlay callback (C03603), the stick ramps (C02582, C02711), the texture strip (C01616) and the history
// panel (C03649). The draws are compared over all guest memory (without the dead stack) with the listing's callee sequence
// written out here; the fixture follows w_t227_draw_tests.cpp.
#include "ga2gen.h"

#include "ga2/bits.h"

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
#include "ga2/data_addr_wave_t232.h"
#include "ga2/fpu.h"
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
        constexpr uint32_t kBuffer232d = 0x00a80000u, kTex232d = 0x00600000u, kText232d = 0x00605000u,
                           kSelf232d = 0x00606000u, kObj232d = 0x00608000u, kMessage232d = 0x00609000u,
                           kTable232d = 0x0060c000u, kSlots232d = 0x0060c100u, kGens232d = 0x0060c200u,
                           kMgr232d = 0x0060c300u, kDb232d = 0x0060c400u, kHeader232d = 0x0060c800u,
                           kRoot232d = 0x0060c900u, kValues232d = 0x0060ca00u, kRing232d = 0x0060d000u,
                           kMovie232d = 0x0060d100u, kEntry232d = 0x0060e000u;

        constexpr uint32_t perDisc232(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
        {
            const uint32_t values[5]{a, b, c, d, e}; // zettai, mugen-1, mugen-2, eigou-1, eigou-2
            return values[GA2_DISC];
        }


        inline uint32_t bits232(float f) { return ::ga2::bitsOfFloat(f); }
        inline float floatFromBits232(uint32_t b) { return ::ga2::floatFromBits(b); }
        void putF232d(uint32_t at, float f)
        {
            uint32_t bits;
            std::memcpy(&bits, &f, 4u);
            put32(at, bits);
        }
        void text232d(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
        uint32_t texture232d(uint32_t i) { return kTex232d + 0x80u * i; }

        void seedDraw232()
        {
            t172test::openPacketState(kBuffer232d);
            openPacket(kBuffer232d);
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
                const uint32_t at = texture232d(i);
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
            put32(kData_Word_GlyphTexture_t196, texture232d(10u));
            put32(kData_Word_AsciiTexture_t196, texture232d(11u));
            put32(kData_Word_AsciiTextureSeen_t196, 0u);
        }

        std::vector<uint8_t> run232d(const std::function<void()> &seed, const std::function<void()> &body)
        {
            World w;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            seedDraw232();
            seed();
            w.env.prepare();
            w.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            body();
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.data() + kStack - 0x3000u, 0, 0x3100u); // the dead stack
            return out;
        }

        void compare232d(const std::function<void()> &seed, const std::function<void()> &native,
                         const std::function<void()> &model, int line)
        {
            const std::vector<uint8_t> got = run232d(seed, native), want = run232d(seed, model);
            size_t i = 0;
            while (i < got.size() && got[i] == want[i])
                ++i;
            if (i != got.size())
                std::fprintf(stderr, "t232 draw line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i],
                             want[i]);
            GA2T_CHECK(i == got.size());
        }

        constexpr uint32_t kTitle232 = perDisc232(0xa0u, 0xa4u, 0xa0u, 0xccu, 0xa4u);
        constexpr uint32_t kMessageAt232 = perDisc232(0x67cu, 0x680u, 0x67cu, 0x6a8u, 0x680u);
        constexpr uint32_t kSelected232 = perDisc232(0x98u, 0x9cu, 0x98u, 0xc4u, 0x9cu);
        constexpr uint32_t kReady232 = GA2_DISC_IS(EIGOU_1) ? 0x1c0u : 0x1a8u,
                           kTime232 = GA2_DISC_IS(EIGOU_1) ? 0x1bcu : 0x1a4u,
                           kStateAt232 = GA2_DISC_IS(EIGOU_1) ? 0x1c4u : 0x1acu,
                           kModeAt232 = GA2_DISC_IS(EIGOU_1) ? 0x1c8u : 0x1b0u,
                           kIcon232 = GA2_DISC_IS(EIGOU_1) ? 0xdcu : 0xc4u;

        // the handle table and the interface manager, handle 4 being entry 2 (generation 3) of the table
        void seedHandle232()
        {
            put32(kData_Ptr_HandleTable_t104, kTable232d);
            put32(kData_Ptr_InterfaceMgr_t104, kMgr232d);
            std::memset(mem(kTable232d), 0, 0x400u);
            put32(kTable232d + 4u, kSlots232d);
            put32(kTable232d + 8u, kSlots232d + 0x20u);
            put32(kTable232d + 0x14u, kGens232d);
            put32(kGens232d + 8u, 3u);
            put32(kSlots232d + 8u, kObj232d);
            std::memset(mem(kMgr232d), 0, 0x80u);
            put32(kMgr232d + 0x14u, 0x00030002u);
        }

        void seedOverlay232(uint32_t flags, uint32_t ready, uint32_t state, uint32_t mode, const char *title)
        {
            t157test::seedStdio();
            seedHandle232();
            std::memset(mem(kObj232d), 0, 0x400u);
            put32(kObj232d + kReady232, ready);
            putF232d(kObj232d + kTime232, -1.0f);
            put32(kObj232d + kStateAt232, state);
            put32(kObj232d + kModeAt232, mode);
            put32(kObj232d + kIcon232, texture232d(3u));
            std::memset(mem(kSelf232d), 0, 0x700u);
            put32(kSelf232d + 0x48u, flags);
            put32(kSelf232d + kSelected232, 0xffffffffu);
            text232d(kSelf232d + kTitle232, title);
            put32(kSelf232d + kMessageAt232, kMessage232d);
            std::memset(mem(kMessage232d), 0, 0x2000u);
            for (uint32_t i = 0; i < 2u; ++i)
            {
                mem(kMessage232d + 8u * i + 1u)[0] = 18u;
                put16(kMessage232d + 8u * i + 2u, static_cast<uint16_t>('A' + i));
                put32(kMessage232d + 8u * i + 4u, 0x80808080u);
            }
            put32(kMessage232d + 0x1c08u, 2u);
            put32(kMessage232d + 0x1c0cu, 2u);
        }


        void overlayCase()
        {
            compare232d([] { seedOverlay232(0x10u, 1u, 0u, 0u, "Ti"); },
                        [] {
                            Game_DrawEventOverlayFromArg4_C03603(0x11u, 0x22u, 0x33u, 0x44u, gptr<void>(kSelf232d));
                        },
                        [] { Game_DrawEventOverlay_C03589(gptr<void>(kSelf232d)); }, __LINE__);
        }

        void ramps()
        {
            for (const int32_t x : {-300, -1, 0, 1, 0x40, 0x57, 0x58, 0x80, 0xa8, 0xa9, 0xc0, 0xfe, 0xff, 0x100, 1000})
                for (const bool guest : {false, true})
                {
                    ::t115test::Env env;
                    GA2T_CHECK(env.ok);
                    const float low = floatFromBits232(0x3df5b5f9u);
                    const float high1 = floatFromBits232(0x4047a3dbu), high2 = floatFromBits232(0x3ff5b5f9u);
                    env.prepare();
                    float got1, got2;
                    if (guest)
                    {
                        (void)::t115test::invoke<&Game_RampStickAxis_C02582>(env, true, kAddr_Game_RampStickAxis_C02582, x);
                        got1 = env.ctx.f[0];
                        GA2T_CHECK(env.preserved());
                        env.prepare();
                        (void)::t115test::invoke<&Game_RampStickAxis_C02711>(env, true, kAddr_Game_RampStickAxis_C02711, x);
                        got2 = env.ctx.f[0];
                    }
                    else
                    {
                        got1 = Game_RampStickAxis_C02582(x);
                        got2 = Game_RampStickAxis_C02711(x);
                    }
                    env.prepare();
                    GA2T_CHECK(bits232(got1) == bits232(Common_RampAroundCentre(x, 0x28, 0x10, low, high1)));
                    GA2T_CHECK(bits232(got2) == bits232(Common_RampAroundCentre(x, 0x28, 0x10, low, high2)));
                }
        }

        void textureStrip()
        {
            const auto seed = [] {};
            const auto native = [] { Game_DrawTextureAtBottom_C01616(gptr<void>(texture232d(3u))); };
            const auto model = [] {
                const gptr<void> texture(texture232d(3u));
                // 28 x 14 texels on a screen 448 lines high
                (void)Gs_SetAlphaPreset(0u, 3u);
                Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, 0x80u);
                Axl_SetRect(0, 0, 28, 14);
                Common_C04796(0, 434, 28, 448, 0xffffffu);
                (void)Axl_CopyRecordTail_C04798();
                (void)Gs_SetAlphaPreset(0u, 0u);
                (void)texture;
            };
            compare232d(seed, native, model, __LINE__);
        }

        constexpr uint32_t kHistory232 = 0x0060e800u, kList232 = 0x0060e900u, kNodes232 = 0x00610000u;

        // five entries of kind 3, 9, 3, 3, 9 (kind 3: one line, drawing item -7; kind 9: nothing, 22 pixels)
        void seedPanel232(uint32_t state, float scroll, int32_t last, float alpha, float wide, float high, uint32_t sign)
        {
            t157test::seedStdio();
            seedHandle232();
            std::memset(mem(kObj232d), 0, 0x400u);
            put32(kObj232d + kIcon232, texture232d(3u));
            put32(kObj232d + (GA2_DISC_IS(EIGOU_1) ? 0xf8u : 0xe0u), sign);
            const uint32_t x0 = GA2_DISC_IS(EIGOU_1) ? 0x10cu : 0xf4u, x1 = GA2_DISC_IS(EIGOU_1) ? 0xfcu : 0xe4u,
                           e0 = GA2_DISC_IS(EIGOU_1) ? 0x104u : 0xecu, scale = GA2_DISC_IS(EIGOU_1) ? 0x114u : 0xfcu;
            putF232d(kObj232d + x0, 100.0f);
            putF232d(kObj232d + x0 + 4u, 50.0f);
            putF232d(kObj232d + x1, 100.0f);
            putF232d(kObj232d + x1 + 4u, 50.0f);
            putF232d(kObj232d + e0, wide);
            putF232d(kObj232d + e0 + 4u, high);
            putF232d(kObj232d + scale, 1.0f);
            putF232d(kObj232d + scale + 4u, alpha);

            std::memset(mem(kSelf232d), 0, 0x100u);
            put32(kSelf232d + 0x4cu, state);
            for (uint32_t i = 0; i < 17u; ++i)
                put32(kSelf232d + 0x64u + 4u * i, texture232d(i % 10u));
            put32(kSelf232d + 0xa8u, static_cast<uint32_t>(last));
            putF232d(kSelf232d + 0xacu, 100.0f);
            putF232d(kSelf232d + 0xb8u, 200.0f);
            putF232d(kSelf232d + 0xc4u, 0.75f);
            putF232d(kSelf232d + 0xc8u, scroll);
            text232d(kData_Str_LogItemFormat_t227, "N%d");

            put32(kData_Ptr_HistoryMgr_t232, kHistory232);
            std::memset(mem(kHistory232), 0, 0x20u);
            put32(kHistory232 + 4u, kList232);
            std::memset(mem(kList232), 0, 0x40u);
            std::memset(mem(kNodes232), 0, 0x2000u);
            const uint32_t sentinel = kList232 + 0x10u;
            const uint16_t kinds[5]{3u, 9u, 3u, 3u, 9u};
            put32(kList232 + 0x18u, 5u);
            put32(sentinel, kNodes232);
            put32(sentinel + 4u, kNodes232 + 0x400u * 4u);
            for (uint32_t i = 0; i < 5u; ++i)
            {
                const uint32_t at = kNodes232 + 0x400u * i, part = at + 0x200u;
                put32(at, i == 4u ? sentinel : at + 0x400u);
                put32(at + 4u, i == 0u ? sentinel : at - 0x400u);
                put16(at + 8u, 2u);
                put16(at + 0xau, kinds[i]);
                put32(at + 0x10u, part);
                put32(part, at + 0x10u);
                put16(part + 0xau, 4u);
                put32(part + 0x14u, static_cast<uint32_t>(-7 - static_cast<int32_t>(i)));
            }
        }

        // the listing's calls after the state test, on the native's stack pointer
        void panelModel232(uint32_t state, int32_t row, float scroll, int32_t last, float alpha, float wide, float high,
                           bool active)
        {
            R5900Context &c = *::ga2::g_env.ctx;
            const uint64_t stack = get(c, 29u);
            const uint32_t sp = static_cast<uint32_t>(stack) - 0x90u;
            set(c, 29u, sp);
            (void)Unknown_C04634(0u, gptr<void>(sp));
            const gptr<void> self(kSelf232d);
            uint32_t node = Game_FindListNodeAtPosition_C03999(gptr<void>(kHistory232), row, gptr<int32_t>(sp + 8u),
                                                               gptr<int32_t>(sp + 0xcu)).addr;
            const bool windows = state == 5u || state == 6u;
            if (node != 0u)
            {
                float y = static_cast<float>(static_cast<int32_t>(get32(sp + 0xcu) * 22u + 24u)) - scroll;
                if (windows)
                    Common_DrawFourPieceWindow_C03648(gptr<void>(kSelf232d + 0x64u), 116.0f, 117.0f, 408.0f, 200.0f,
                                                      0.75f);
                const bool empty = !windows && (!active || wide <= 0.0f || high <= 0.0f);
                if (!empty)
                {
                    if (windows)
                        Game_DrawHistoryWindows_C03650(self, gptr<void>(node), static_cast<int32_t>(get32(sp + 8u)), last, y,
                                                       460.0f);
                    if (windows)
                        (void)Gs_SetScissor(0u, 0x7au, 0x209u, 0x18u, 0x1cbu);
                    else
                        (void)Gs_SetScissor(0u, 110u, 485u, 56u, 387u);
                    const uint32_t color = windows || alpha == 1.0f ? 0x80000000u : alpha == 0.5f ? 0x40000000u : 0u;
                    while (y < 460.0f && node != 0u && !(last < static_cast<int32_t>(get32(sp + 8u))))
                    {
                        y += Game_DrawLogEntry_C03647(self, color, gptr<void>(node), 122.0f, y);
                        node = Common_CallListNextOrNull_C04025(gptr<void>(kHistory232), gptr<gptr<void>>(node)).addr;
                        put32(sp + 8u, get32(sp + 8u) + 1u);
                    }
                    (void)Gs_SetScissorValue(0u, ::ga2::load<uint64_t>(sp));
                }
            }
            set(c, 29u, stack);
        }

        void historyPanel()
        {
            struct Case
            {
                uint32_t state;
                float scroll;
                int32_t row, last;
                float alpha, wide, high;
                uint32_t sign;
            };
            constexpr uint32_t kOn = 0xffffffffu;
            const Case cases[] = {
                {1u, 0.0f, 0, 100, 1.0f, 400.0f, 350.0f, kOn},   {2u, 0.0f, 0, 100, 0.5f, 400.0f, 350.0f, kOn},
                {4u, 44.0f, 2, 100, 20000000.0f, 400.0f, 350.0f, kOn}, {5u, 0.0f, 0, 100, 0.5f, 400.0f, 350.0f, 0u},
                {6u, 44.0f, 2, 3, 0.5f, 0.0f, 0.0f, 0u},         {5u, -5.0f, 0, -1, 1.0f, 400.0f, 350.0f, kOn},
                {1u, 0.0f, 0, 0, 1.0f, 400.0f, 350.0f, kOn},     {1u, -400.0f, 0, 100, 1.0f, 400.0f, 350.0f, kOn},
                {1u, 21.0f, 0, 100, 1.0f, 0.0f, 350.0f, kOn},    {1u, 0.0f, 0, 100, 1.0f, 400.0f, 0.0f, kOn},
                {1u, 0.0f, 0, 100, 1.0f, 400.0f, 350.0f, 0u},    {1u, 200.0f, 9, 100, 1.0f, 400.0f, 350.0f, kOn},
                {5u, 200.0f, 9, 100, 1.0f, 400.0f, 350.0f, kOn},
            };
            for (const Case &k : cases)
                compare232d(
                    [&] { seedPanel232(k.state, k.scroll, k.last, k.alpha, k.wide, k.high, k.sign); },
                    [] { Game_DrawHistoryPanel_C03649(gptr<void>(kSelf232d)); },
                    [&] {
                        panelModel232(k.state, k.row, k.scroll, k.last, k.alpha, k.wide, k.high,
                                      static_cast<int32_t>(k.sign) < 0);
                    },
                    __LINE__);
            // the states that draw nothing
            for (const uint32_t state : {0u, 3u, 7u, 0xffffffffu, 0x80000004u})
                compare232d([&] { seedPanel232(state, 0.0f, 100, 1.0f, 400.0f, 350.0f, kOn); },
                            [] { Game_DrawHistoryPanel_C03649(gptr<void>(kSelf232d)); }, [] {}, __LINE__);
        }
    }

    int runW232Draws()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        overlayCase();
        ramps();
        textureStrip();
        historyPanel();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW232Draws);
}
GA2_END_DISC_NS
