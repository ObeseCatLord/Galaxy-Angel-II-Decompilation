// t208: the drawing routines (C04201, C02640, C00465, C01438). The whole memory image after the native is compared with
// that after a model which calls the same drawing callees with arguments worked out here.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_n5_v.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t174.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t208.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t85.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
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
        constexpr uint32_t kTexA = 0x00601000u, kDrawBuffer208 = 0x00a80000u, kVertices208 = 0x00608000u, kModel208 = 0x0060a000u,
                           kSelf208 = 0x0060c000u, kPicture208 = 0x00700000u;

        void texture208(uint32_t at, uint32_t width, uint32_t height)
        {
            std::memset(mem(at), 0, 0x60u);
            put32(at, 0x76543210u);
            put32(at + 4u, 2u);
            put32(at + 8u, 0x21u);
            mem(at + 0x5au)[0] = 0x10u;
            put16(at + 0x54u, static_cast<uint16_t>(width));
            put16(at + 0x56u, static_cast<uint16_t>(height));
        }

        void seedDraw208()
        {
            t172test::openPacketState(kDrawBuffer208);
            openPacket(kDrawBuffer208);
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
            texture208(kTexA, 64u, 32u);
            // the descriptor word of kTexA: 2^7 by 2^6 texels
            put64(kTexA, (uint64_t{7u} << 26) | (uint64_t{6u} << 30) | 0x123u);
            put16(kData_AxlBss - 0x2cc0u, 0x6c00u);
            put16(kData_AxlBss - 0x2cc0u + 4u, 0x7200u);
            // libvu0's sine polynomial (read by sceVu0RotMatrix*; an ordinary run does not load the program's data)
            constexpr uint32_t coefficients[4] = {0x362e9c14u, 0xb94fb21fu, 0x3c08873eu, 0xbe2aaaa4u};
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kData_Vu0SinCoefs + 4u * i, coefficients[i]);
        }

        std::vector<uint8_t> run208(const std::function<void()> &seed, const std::function<void(Env &)> &body)
        {
            World w;
            seedDraw208();
            seed();
            w.env.prepare();
            w.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            body(w.env);
            std::memset(mem(kModel208), 0, 0x200u);
            std::memset(mem(kVertices208), 0, 24u * 34u);
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.data() + kStack - 0x2000u, 0, 0x2100u); // the dead stack
            return out;
        }
        void same208(int line, const std::function<void()> &seed, const std::function<void(Env &)> &native,
                     const std::function<void(Env &)> &model)
        {
            const std::vector<uint8_t> got = run208(seed, native);
            const std::vector<uint8_t> want = run208(seed, model);
            if (got != want)
            {
                size_t i = 0;
                while (got[i] == want[i])
                    ++i;
                std::fprintf(stderr, "t208 line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i], want[i]);
            }
            GA2T_CHECK(got == want);
        }
        inline float f208(uint32_t bits) { return floatOf(bits); }
        void putF208(uint32_t at, float v) { put32(at, floatBitsOf(v)); }

        // ---------------------------------------------------------------- C04201
        void discCases()
        {
            struct Case
            {
                float radius, cx, cy, u, v, alpha, scale, freq, power, range, period, distance;
                uint32_t level;
                bool guest;
            };
            const Case cases[] = {
                // edges 0, 5, .. 80 against distance 40 and range 30: the edges 3 to 7 are inside the wave
                {160.0f, 320.0f, 224.0f, 40.0f, 20.0f, 1.0f, 0.5f, 0.25f, 2.0f, 30.0f, 2.0f, 40.0f, 128u, false},
                {160.0f, 320.0f, 224.0f, 40.0f, 20.0f, 1.0f, 0.5f, 0.25f, 2.0f, 30.0f, 2.0f, 40.0f, 128u, true},
                {48.0f, -10.0f, 7.0f, 3.0f, 5.0f, 0.5f, 2.0f, -1.5f, 1.0f, 100.0f, 0.5f, 90.0f, 64u, true},
                {32.0f, 5.0f, 5.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 2.0f, 8.0f, 1.0f, -1.0f, 0u, false},
            };
            for (const Case &c : cases)
            {
                same208(
                    __LINE__, [] {},
                    [&](Env &env) {
                        if (!c.guest)
                        {
                            Common_DrawRippleDisc_C04201(kTexA, c.radius, c.cx, c.cy, c.u, c.v, c.alpha, c.scale, c.freq,
                                                         c.power, c.range, c.period, c.distance);
                            return;
                        }
                        set(env.ctx, 4u, kTexA);
                        const float regs[8] = {c.radius, c.cx, c.cy, c.u, c.v, c.alpha, c.scale, c.freq};
                        for (unsigned i = 0; i < 8u; ++i)
                            env.ctx.f[12u + i] = regs[i];
                        const float stacked[4] = {c.power, c.range, c.period, c.distance};
                        for (uint32_t i = 0; i < 4u; ++i)
                            putF208(kStack + 8u * i, stacked[i]);
                        env.ctx.pc = kAddr_Common_DrawRippleDisc_C04201;
                        ::ga2::abi::callin<&Common_DrawRippleDisc_C04201, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
                        GA2T_CHECK(env.preserved());
                    },
                    [&](Env &) {
                        const float perU = 1.0f / 128.0f, perV = 1.0f / 64.0f;
                        const float step = c.radius / 16.0f;
                        const float amplitude = step * c.scale;
                        const float centreU = (c.u + 0.5f) * perU, centreV = (c.v + 0.5f) * perV;
                        const uint32_t colour = (c.level << 24) | 0x808080u;
                        (void)Axl_SetRasterTextureState_C04711(kTexA, 0);
                        for (int ring = 0; ring < 16; ++ring)
                        {
                            float shift[2];
                            for (int side = 0; side < 2; ++side)
                            {
                                const int edge = ring + side;
                                const float d = c.distance - step * static_cast<float>(edge) / c.period;
                                shift[side] = 0.0f;
                                if (d > 0.0f && c.range > d)
                                {
                                    const float p = Libc_PowfTail_C05486(::ga2::fdivS(c.range - d, c.range), c.power);
                                    const float weight = (amplitude * static_cast<float>(16 - ring - side)) * 0.0625f;
                                    shift[side] = (Axl_Sin(c.freq * d) * weight) * p;
                                }
                            }
                            for (int i = 0; i < 17; ++i)
                            {
                                const float angle = static_cast<float>(i) * f208(0x3ec90fdau);
                                const float s = Axl_Sin(angle);
                                const float co = Axl_Cos(angle);
                                for (int side = 0; side < 2; ++side)
                                {
                                    const float radius = static_cast<float>(ring + side) * step;
                                    const float texel = radius + shift[side];
                                    const uint32_t at = kVertices208 + 24u * static_cast<uint32_t>(2 * i + side);
                                    putF208(at, c.cx + radius * co);
                                    putF208(at + 4u, c.cy + radius * s);
                                    put32(at + 8u, 0u);
                                    put32(at + 0xcu, colour);
                                    putF208(at + 0x10u, centreU + (texel * co) * perU);
                                    putF208(at + 0x14u, centreV + (texel * s) * perV);
                                }
                            }
                            Common_DrawVertices(0x5cu, gptr<void>(kVertices208), 34, 0x6c00 * 0.0625f, 0x7200 * 0.0625f);
                        }
                    });
            }
        }

        // ---------------------------------------------------------------- C02640
        void quadCases()
        {
            struct Case
            {
                bool textured, guest;
                uint32_t modulate, red, green, blue, alpha, colour;
                float x, y, w, h, px, py, ax, ay, az;
            };
            const float pi = f208(0x40490fdbu), halfPi = f208(0x3fc90fdbu);
            const Case cases[] = {
                {false, false, 0xff804001u, 64u, 32u, 1u, 128u, 0x80808080u, 100.0f, 50.0f, 40.0f, 30.0f, 8.0f, 4.0f, 0.0f,
                 0.0f, 0.0f},
                {true, false, 0x00ff0203u, 128u, 1u, 2u, 0u, 0x11223344u, 10.0f, 20.0f, 64.0f, 32.0f, 3.0f, 5.0f, 0.0f, 0.0f,
                 0.0f},
                {false, true, 0x7f7f7f7fu, 64u, 64u, 64u, 64u, 0x55u, 200.0f, 100.0f, 17.0f, 9.0f, 2.0f, 1.0f, pi, 0.0f,
                 halfPi},
                {true, true, 0xfefefefeu, 127u, 127u, 127u, 127u, 0xffffffffu, -5.0f, 7.0f, 33.0f, 11.0f, -4.0f, 6.0f, 0.3f,
                 1.1f, 7.5f},
            };
            for (const Case &c : cases)
            {
                uint32_t gotResult = 0u, wantResult = 1u;
                same208(
                    __LINE__, [] {},
                    [&](Env &env) {
                        const uint64_t texture = c.textured ? kTexA : 0u;
                        if (!c.guest)
                        {
                            gotResult = Common_DrawRotatedQuad_C02640(texture, c.modulate, c.colour, c.x, c.y, c.w, c.h,
                                                                      c.px, c.py, c.ax, c.ay, c.az)
                                            .addr;
                            return;
                        }
                        set(env.ctx, 4u, texture);
                        set(env.ctx, 5u, c.modulate);
                        set(env.ctx, 6u, c.colour);
                        const float regs[8] = {c.x, c.y, c.w, c.h, c.px, c.py, c.ax, c.ay};
                        for (unsigned i = 0; i < 8u; ++i)
                            env.ctx.f[12u + i] = regs[i];
                        putF208(kStack, c.az);
                        env.ctx.pc = kAddr_Common_DrawRotatedQuad_C02640;
                        ::ga2::abi::callin<&Common_DrawRotatedQuad_C02640, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
                        gotResult = static_cast<uint32_t>(get(env.ctx, 2u));
                        GA2T_CHECK(env.preserved());
                    },
                    [&](Env &) {
                        const float aboutX = Axl_WrapAngle(c.ax), aboutY = Axl_WrapAngle(c.ay), aboutZ = Axl_WrapAngle(c.az);
                        const uint32_t matrix = kModel208, corners = kModel208 + 0x40u, offset = kModel208 + 0x80u;
                        for (uint32_t i = 0; i < 16u; ++i)
                            putF208(matrix + 4u * i, i % 5u == 0u ? 1.0f : 0.0f);
                        sceVu0RotMatrixZ(gptr<float>(matrix), gptr<float>(matrix), aboutZ);
                        sceVu0RotMatrixX(gptr<float>(matrix), gptr<float>(matrix), aboutX);
                        sceVu0RotMatrixY(gptr<float>(matrix), gptr<float>(matrix), aboutY);
                        const float xs[4] = {-c.px, -c.px, c.w - c.px, c.w - c.px};
                        const float ys[4] = {-c.py, c.h - c.py, -c.py, c.h - c.py};
                        for (uint32_t i = 0; i < 4u; ++i)
                        {
                            putF208(corners + 0x10u * i, xs[i]);
                            putF208(corners + 0x10u * i + 4u, ys[i]);
                            put32(corners + 0x10u * i + 8u, 0u);
                            putF208(corners + 0x10u * i + 0xcu, 1.0f);
                        }
                        sceVu0MulMatrix(gptr<float>(corners), gptr<float>(matrix), gptr<float>(corners));
                        putF208(offset, c.x);
                        putF208(offset + 4u, c.y);
                        put32(offset + 8u, 0u);
                        put32(offset + 0xcu, 0u);
                        float at[8];
                        for (uint32_t i = 0; i < 4u; ++i)
                        {
                            const uint32_t corner = corners + 0x10u * i;
                            Vu0_AddVector(gptr<float>(corner), gptr<float>(corner), gptr<float>(offset));
                            at[2u * i] = floatOf(get32(corner));
                            at[2u * i + 1u] = floatOf(get32(corner + 4u));
                        }
                        // the angle-free cases: the corners are the plain rectangle
                        if (c.ax == 0.0f && c.ay == 0.0f && c.az == 0.0f)
                            for (uint32_t i = 0; i < 4u; ++i)
                                GA2T_CHECK(at[2u * i] == c.x + xs[i] && at[2u * i + 1u] == c.y + ys[i]);
                        // z first then x: (dx, dy) goes to about (-dy, -dx); the other order would give (dy, dx)
                        if (c.az == halfPi && c.ax == pi)
                        {
                            GA2T_CHECK(at[0] > c.x - 0.5f - ys[0] && at[0] < c.x + 0.5f - ys[0]);
                            GA2T_CHECK(at[1] > c.y - 0.5f - xs[0] && at[1] < c.y + 0.5f - xs[0]);
                        }
                        if (c.textured)
                        {
                            (void)Axl_SetRasterTextureState_C04711(kTexA, 0);
                            Axl_SetRecordBytes_2cf690(c.red, c.green, c.blue, c.alpha);
                            const float u = 0.5f, v = 0.5f; // 64 of 128 texels, 32 of 64
                            Axl_SetFloatBlock_2cf690(0.0f, 0.0f, 0.0f, v, u, 0.0f, u, v, 1.0f);
                            Axl_SetRecordCorners8_2cf690(c.colour, c.colour, c.colour, c.colour, at[0], at[1], at[2], at[3],
                                                         at[4], at[5], at[6], at[7]);
                            wantResult = Axl_CopyFloatBlock6ToPacket().addr;
                        }
                        else
                        {
                            Axl_SetRecordBytes_2cf5f0(c.red, c.green, c.blue, c.alpha);
                            Axl_SetRecordCorners8_2cf5f0(c.colour, c.colour, c.colour, c.colour, at[0], at[1], at[2], at[3],
                                                         at[4], at[5], at[6], at[7]);
                            wantResult = Axl_CopyRecordToPacket_C04783().addr;
                        }
                    });
                GA2T_CHECK(gotResult == wantResult);
            }
        }

        // ---------------------------------------------------------------- C00465
        void movieCases()
        {
            struct Case
            {
                uint32_t wanted, shown, state, pool, blit;
                uint32_t newShown;
            };
            const Case cases[] = {
                {5u, 5u, 1u, 0xffffffffu, 0u, 5u},   // nothing new, no pool
                {7u, 3u, 0u, 0xffffffffu, 0u, 7u},   // the stream is stopped: the wanted frame
                {7u, 3u, 1u, 0x80000000u, 0u, 0x42u}, // the stream plays: its own word
                {9u, 9u, 1u, 0u, 1u, 9u},            // drawn
            };
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    put32(kSelf208 + 0x1cu, c.wanted);
                    put32(kSelf208 + 0x20u, c.shown);
                    put32(kSelf208 + 0x24u, 0x0001fff0u);
                    put32(kSelf208 + 0x28u, 0x00020030u);
                    put32(kSelf208 + 0x34u, 0u);
                    put32(kData_Word_2ce0f4_t85, 4u);
                    mem(kData_Bytes_7ed708_t85)[0] = static_cast<uint8_t>(c.state);
                    put32(kData_Words_7edc40_t85, 0x42u);
                    put32(kData_TexPool_t208, c.pool);
                    const uint32_t state = kData_MovieState_t208;
                    put32(state + 8u, 32u);
                    put32(state + 0xcu, 32u);
                    put32(state + 0x1d0u, 0u);
                    put32(state + 0x1ccu, 0x40u);
                    put32(state + 0x1d8u, 0u);
                    put32(state + 0x1d4u, 0x20u);
                    put32(kData_BlitState_2cfa28, c.blit);
                    put32(kData_BlitState_2cfa28 + 0x110u, 0u);
                };
                int32_t got = 0, want = 1;
                same208(
                    __LINE__, seed,
                    [&](Env &env) {
                        got = static_cast<int32_t>(invoke<&Common_DrawMovieFrame_C00465>(
                            env, c.pool == 0u, kAddr_Common_DrawMovieFrame_C00465, gptr<void>(kSelf208)));
                        GA2T_CHECK(get32(kSelf208 + 0x20u) == c.newShown);
                    },
                    [&](Env &) {
                        put32(kSelf208 + 0x20u, c.newShown);
                        Common_C00480(c.newShown);
                        Common_ResumeIpuFeed_C00477();
                        if (static_cast<int32_t>(c.pool) < 0)
                            return;
                        const uint32_t size = Axl_TexSizeCount(0u, 32u, 32u);
                        const uint32_t blocks = static_cast<uint32_t>(Axl_ReserveBlockRange((size + 0x1fu) >> 5u));
                        put32(kSelf208 + 0xcu, blocks);
                        const uint32_t texture =
                            Axl_CreateTextureEntry(gptr<const char>(kData_StrMovieName_t208), 0u, 32, 32, blocks, 1u,
                                                   static_cast<uint64_t>(blocks + size))
                                .addr;
                        put32(kSelf208 + 0x14u, texture);
                        const uint32_t picture = static_cast<uint32_t>(Unknown_GetIndexedAddress_C05045(c.pool));
                        Common_UploadClippedTiles_C00470(kSelf208, blocks, picture);
                        (void)Axl_SetRasterTextureState_C04711(texture, 0);
                        (void)Gs_SetZStateContext(0u, 1u, 1u, 0u);
                        Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, 0x80u);
                        Axl_SetRect(0, 0, 32, 32);
                        Common_C04796(0, 0, -16, 0x30, 0u);
                        (void)Axl_CopyRecordTail_C04798();
                        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                        (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
                        Axl_ReleaseBlockEntries(static_cast<int32_t>(blocks));
                        if (Axl_GetBlitModeResult() != 0u)
                            (void)Game_ResetIpuInput_C05030();
                    });
                GA2T_CHECK(got == want);
            }
        }

        // ---------------------------------------------------------------- C03650
        constexpr uint32_t kManager208 = 0x00610000u, kRecord208 = 0x00610100u, kEntry208 = 0x00611000u,
                           kView208 = 0x00614000u;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kLinesAt208 = 0x6au;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kLinesAt208 = 0x9eu;
#else
        constexpr uint32_t kLinesAt208 = 0x5eu;
#endif

        // entry i: type, lines (read when the type is 1), speaker (0: no kind 4 record)
        void seedHistory208()
        {
            struct Entry
            {
                uint16_t type, lines;
                uint32_t speaker;
            };
            const Entry entries[5] = {{2u, 9u, 5u}, {1u, 2u, 5u}, {1u, 1u, 6u}, {3u, 9u, 6u}, {1u, 1u, 7u}};
            const uint32_t sentinel = kRecord208 + 0x10u;
            std::memset(mem(kEntry208), 0, 0x2000u);
            put32(kData_HistoryMgr_t208, kManager208);
            put32(kManager208 + 4u, kRecord208);
            for (uint32_t i = 0; i < 5u; ++i)
            {
                const uint32_t at = kEntry208 + 0x400u * i, part = at + 0x200u;
                put32(at, i == 4u ? sentinel : at + 0x400u);
                put32(at + 4u, i == 0u ? sentinel : at - 0x400u);
                put16(at + 8u, 2u);
                put16(at + 0xau, entries[i].type);
                put16(at + kLinesAt208, entries[i].lines);
                put32(at + 0x10u, part);
                put32(part, at + 0x10u);
                put16(part + 0xau, 4u);
                put32(part + 0x10u, entries[i].speaker != 0u ? 1u : 0xffffffffu);
                put32(part + 0x14u, entries[i].speaker);
            }
            std::memset(mem(kView208), 0, 0x100u);
            for (uint32_t i = 0; i < 0x14u; ++i)
                put32(kView208 + 0x74u + 4u * i, kTexA);
            putF208(kView208 + 0xc4u, 0.5f);
        }

        void historyCases()
        {
            struct Window
            {
                float top, height;
            };
            struct Case
            {
                uint32_t start;
                int64_t index, last;
                float y, limit;
                bool guest;
                std::vector<Window> windows;
            };
            const Case cases[] = {
                // entry heights 44 (type 2), 66, 44, 44 (type 3, no speaker), 44
                {0u, 0, 100, 100.0f, 300.0f, false, {{93.0f, 98.0f}, {203.0f, 32.0f}, {291.0f, 32.0f}}},
                // the entry in front of the second one: one line further up
                {1u, 1, 100, 144.0f, 300.0f, true, {{93.0f, 98.0f}, {203.0f, 32.0f}, {291.0f, 32.0f}}},
                // no entry past `last`
                {0u, 0, 1, 100.0f, 300.0f, true, {{93.0f, 98.0f}}},
                {0u, 5, 4, 100.0f, 300.0f, false, {}},
                // clipped at 17 and at 467
                {0u, 0, 1, 10.0f, 300.0f, false, {{17.0f, 84.0f}}},
                {0u, 0, 1, 440.0f, 900.0f, false, {{433.0f, 34.0f}}},
                // the limit: 22 below it the walk goes on
                {0u, 0, 100, 100.0f, 80.0f, true, {{93.0f, 32.0f}}},
            };
            for (const Case &c : cases)
            {
                same208(
                    __LINE__, seedHistory208,
                    [&](Env &env) {
                        (void)invoke<&Game_DrawHistoryWindows_C03650>(
                            env, c.guest, kAddr_Game_DrawHistoryWindows_C03650, gptr<void>(kView208),
                            gptr<void>(kEntry208 + 0x400u * c.start), c.index, c.last, c.y, c.limit);
                        GA2T_CHECK(!c.guest || env.preserved());
                    },
                    [&](Env &) {
                        for (const Window &w : c.windows)
                            Common_DrawFourPieceWindow_C03648(gptr<void>(kView208 + 0x74u), 116.0f, w.top, 408.0f, w.height,
                                                              0.5f);
                    });
            }
        }

#if !GA2_DISC_IS(ZETTAI)
        // ---------------------------------------------------------------- C01438
        void slotCases()
        {
            struct Case
            {
                int32_t index;
                bool filled, guest;
                uint32_t red, green, blue, alpha;
            };
            const Case cases[] = {{0, false, true, 1u, 2u, 3u, 4u},
                                  {2, true, true, 0x1ffu, 0x80u, 0u, 0xabcdef40u},
                                  {1, true, false, 0x10u, 0x20u, 0x30u, 0x40u}};
            for (const Case &c : cases)
            {
                const uint32_t slot = kSelf208 + 0x2cu + 4u * static_cast<uint32_t>(c.index);
                uint32_t got = 7u, want = 0u;
                same208(
                    __LINE__,
                    [&] {
                        std::memset(mem(kSelf208), 0, 0x100u);
                        if (c.filled)
                            put32(slot, kTexA);
                    },
                    [&](Env &env) {
                        got = static_cast<uint32_t>(invoke<&Game_DrawSlotTexture_C01438>(
                            env, c.guest, kAddr_Game_DrawSlotTexture_C01438, gptr<void>(kSelf208), c.index, c.red, c.green,
                            c.blue, c.alpha));
                        GA2T_CHECK(!c.guest || env.preserved());
                    },
                    [&](Env &) {
                        if (!c.filled)
                            return;
                        (void)Gs_SetAlphaPreset(0u, 0u);
                        (void)Axl_SetRasterTextureState_C04711(kTexA, 0);
                        Axl_SetRectF(0.0f, 0.0f, 64.0f, 32.0f);
                        Axl_SetRecordBytes_2cf4a0(c.red & 0xffu, c.green & 0xffu, c.blue & 0xffu, c.alpha & 0xffu);
                        Axl_SetRecordCorners4_2cf4a0(0u, 0.0f, 0.0f, 640.0f, 448.0f);
                        want = Axl_CopyRecordTail_C04798().addr;
                    });
                GA2T_CHECK(got == want);
            }
        }
#endif
    }

    int runW208Draw()
    {
        const int before = counters().failures;
        discCases();
        quadCases();
        movieCases();
        historyCases();
#if !GA2_DISC_IS(ZETTAI)
        slotCases();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW208Draw);
}
GA2_END_DISC_NS
