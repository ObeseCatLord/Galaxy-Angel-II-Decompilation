// t201: the variadic text drawer (C00392), the hexagon fan (C01269), the resize texture (C01624), the alpha quads
// (C03520) and the cursor cross-fade (C07195). The memory left by each native is compared with that of a model that calls
// the same callees with arguments worked out here.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_n5_v.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_n5_d.h"
#include "w_t185_support.h"
#include "w_t197_support.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t197test;

    namespace
    {
        constexpr uint32_t kText = 0x00600000u, kString = 0x00600100u, kOutText = 0x01fd0000u;
        constexpr uint32_t kTex = 0x00601000u, kEntry = 0x00a90000u, kWindow = 0x00602000u, kRows = 0x00603000u;

        constexpr uint32_t kRenderer = 0x006a0000u, kChunk = 0x006b0000u;

        // the primitive path: an open chunk, a renderer whose +0x20 reports room and whose other functions are stubs
        void seedPrimitive201()
        {
            put32(kData_PacketState_t171 + 4u, kPacket);
            const uint32_t state = kData_Obj_Chunks_C04762;
            put32(state + 4u, kChunk);
            put32(state + 8u, 100u);
            put32(kChunk + 8u, kChunk + 0x1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            put32(kData_AxlBss - 0x370u, kRenderer);
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kRenderer + o, stubAddress(1));
            put32(kRenderer + 0x20u, kRoom);
        }

        // the packet and the drawing state
        std::vector<uint8_t> drawn201(uint32_t size = 0x4000u)
        {
            std::vector<uint8_t> out(mem(kPacket), mem(kPacket) + size);
            out.insert(out.end(), mem(kData_StateBlock_7f8d20), mem(kData_StateBlock_7f8d20) + 0x70u);
            return out;
        }

        // ------------------------------------------------------------------------------------------ C00392
        void formattedCases(Env &env)
        {
            const auto seed = [] {
                clearState();
                stubs().reset();
                t185test::seedStdout();
                openPacket();
                seedTexture(kTex, 64u, 64u);
                put32(kData_Ptr_TextTexture_t197, kTex);
                put32(kData_Ptr_TextTexture_t197 + 4u, 0x40302010u);
                std::memcpy(mem(kText), "%d,%s,%c,%d,%d", 15u);
                std::memcpy(mem(kString), "hi", 3u);
            };
            for (const bool guest : {false, true})
            {
                const uint64_t words[5]{42u, kString, 'Z', static_cast<uint64_t>(-7), 123456u};
                float floats[8];
                for (int i = 0; i < 8; ++i)
                    floats[i] = 1.25f * static_cast<float>(i) - 3.0f;
                seed();
                fresh(env);
                invoke<&Common_DrawFixedTextFormatted_C00392>(
                    env, guest, kAddr_Common_DrawFixedTextFormatted_C00392, -3, 100, gptr<const char>(kText), words[0],
                    words[1], words[2], words[3], words[4], floats[0], floats[1], floats[2], floats[3], floats[4],
                    floats[5], floats[6], floats[7]);
                const std::vector<uint8_t> got = drawn201();
                const uint32_t frame = ::t115test::kStack - 0x470u;
                for (uint32_t i = 0; i < 5u; ++i)
                    GA2T_CHECK(get64(frame + 0x448u + 8u * i) == words[i]);
                for (uint32_t i = 0; i < 8u; ++i)
                    GA2T_CHECK(get32(frame + 0x428u + 4u * i) == floatBitsOf(floats[i]));
                seed();
                fresh(env);
                std::memcpy(mem(kOutText), "42,hi,Z,-7,123456", 18u);
                Common_DrawFixedText_C00393(-3, 100, gptr<const char>(kOutText));
                GA2T_CHECK(got == drawn201());
                GA2T_CHECK(packetUsed());
            }
        }

        // ------------------------------------------------------------------------------------------ C01269
        void hexagonCases(Env &env)
        {
            constexpr uint32_t kSelf = 0x00610000u, kFirst = 0x00611000u, kSecond = 0x00611100u, kRecordA = 0x00612000u,
                               kRecordB = 0x00612800u, kBuffers = 0x00620000u;
            const float radii[6]{10.0f, 20.0f, 30.0f, 40.0f, 50.0f, 60.0f};
            const auto seed = [&] {
                openPacket();
                seedPrimitive201();
                // the sine polynomial's coefficients in the program's data (c9 c7 c5 c3: the Taylor coefficients)
                const float sine[4]{2.7557319e-06f, -1.984127e-04f, 8.3333333e-03f, -1.6666667e-01f};
                for (uint32_t i = 0; i < 4u; ++i)
                    putF(kData_AxlSinCoefs + 4u * i, sine[i]);
                put32(kSelf, 0x1234u);
                put32(kSelf + 4u, kSecond);
                put32(kSelf + 8u, kFirst);
                for (uint32_t k = 0; k < 6u; ++k)
                    putF(kSelf + 0x10u + 8u * k, radii[k]);
                const uint32_t objects[2]{kFirst, kSecond}, records[2]{kRecordA, kRecordB};
                for (uint32_t i = 0; i < 2u; ++i)
                {
                    put32(objects[i] + 8u, 2u);
                    put32(objects[i] + 0x28u, records[i]);
                    put32(records[i] + 4u, 5u);
                    put32(records[i] + 0xcu, 64u);
                    put32(records[i] + 0x10u, kBuffers + 0x1000u * i);
                    put32(records[i] + 0x14u, kBuffers + 0x800u + 0x1000u * i);
                }
            };
            const auto native = [&] { Game_DrawHexagonAndRing_C01269(gptr<void>(kSelf)); };
            const auto model = [&] {
                const gptr<uint32_t> out(kScratch);
                const uint32_t first = Cg_GetData(gptr<void>(0x1234u), gptr<void>(kFirst), out).addr;
                put32(first, 0u);
                put32(first + 4u, 0u);
                put32(first + 8u, 0x600080ffu);
                for (int i = 0; i < 7; ++i)
                {
                    const float angle = static_cast<float>(i) / 6.0f * floatOf(0x40c90fdau);
                    const float c = Axl_Cos(angle), s = Axl_Sin(angle);
                    const uint32_t v = first + 0xcu * static_cast<uint32_t>(i + 1);
                    putF(v, s * radii[i % 6]);
                    putF(v + 4u, -c * radii[i % 6]);
                    put32(v + 8u, 0x600080ffu);
                }
                Common_FlipAndDrawPoints_C00584(0x1234u, kFirst, 8);
                const uint32_t ring = Cg_GetData(gptr<void>(0x1234u), gptr<void>(kSecond), out).addr;
                Game_BuildRingVertices(gptr<void>(kSelf), gptr<float>(ring));
                Common_FlipAndDrawPoints_C00584(0x1234u, kSecond, 0x15);
            };
            same(env, seed, native, model, __LINE__);
            clearState();
            fresh(env);
            seed();
            native();
            GA2T_CHECK(get32(kRecordA + 8u) == 8u && get32(kRecordB + 8u) == 0x15u);
            const uint32_t points = kRecordA + 0x1cu;
            for (int i = 0; i < 7; ++i)
            {
                const double a = i / 6.0 * 2.0 * 3.14159265358979;
                const uint32_t v = points + 0xcu * static_cast<uint32_t>(i + 1);
                GA2T_CHECK(std::fabs(getF(v) - std::sin(a) * radii[i % 6]) < 0.05);
                GA2T_CHECK(std::fabs(getF(v + 4u) + std::cos(a) * radii[i % 6]) < 0.05);
            }
        }

        // ------------------------------------------------------------------------------------------ C01624
        void resizeCases(Env &env)
        {
            const auto seed = [] {
                openPacket();
                for (uint32_t i = 0; i < 0xc0u; ++i)
                    *mem(Axl_AddrOf_7f8e10().addr + i) = static_cast<uint8_t>(i * 5u + 3u);
                put32(Axl_GetStateMember().addr + 0x28u, 0x8cu);
                put16(kData_BlockTable_7f96e8 + 0x2004u, 0u);
                put16(kData_BlockTable_7f96e8 + 0x2008u, 2u);
                put16(kData_BlockTable_7f96e8 + 0x200au, 0x100u);
                put16(kData_BlockTable_7f96e8 + 0x200cu, 2u);
                put32(kData_NodeList_7fb700, kData_NodeList_7fb700);
                put32(kData_NodeList_7fb700 + 4u, kData_NodeList_7fb700);
                AxlFixedMemPool_Init(gptr<void>(kData_TexPool), kEntry, 0x60, 0x60);
                seedTexture(kTex, 128u, 64u);
            };
            struct Case
            {
                uint64_t kind, width;
                int32_t height, x, y, w, h;
                bool guest;
            };
            const Case cases[] = {
                {0u, 256u, 128, 1, 2, 30, 40, false},   {1u, 100u, 60, -3, -4, 640, 448, true},
                {2u, 64u, 64, 0x7fffffff, 0, 1, -1, false}, {10u, 32u, 32, 0, 0, 0, 0, true},
                {3u, 256u, 128, 1, 2, 3, 4, false},     {11u, 256u, 128, 1, 2, 3, 4, true},
                {0x100000000ull, 256u, 128, 1, 2, 3, 4, false},
            };
            for (const Case &k : cases)
            {
                const bool accepted = k.kind < 3u || k.kind == 10u;
                uint64_t result = 1234u;
                const auto native = [&] {
                    if (!k.guest)
                    {
                        result = AxlTexCreateResizeTexture(0x55u, kTex, k.x, k.y, k.w, k.h, k.kind, k.width, k.height).addr;
                        return;
                    }
                    const uint64_t args[8]{0x55u, kTex, wide(static_cast<uint32_t>(k.x)), wide(static_cast<uint32_t>(k.y)),
                                           wide(static_cast<uint32_t>(k.w)), wide(static_cast<uint32_t>(k.h)), k.kind,
                                           k.width};
                    for (unsigned i = 0; i < 8u; ++i)
                        set(env.ctx, 4u + i, args[i]);
                    put64(::t115test::kStack, wide(static_cast<uint32_t>(k.height)));
                    env.ctx.pc = kAddr_AxlTexCreateResizeTexture;
                    ::ga2::abi::callin<&AxlTexCreateResizeTexture, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
                    result = get(env.ctx, 2u);
                    put64(::t115test::kStack, 0u);
                };
                const auto model = [&] {
                    if (!accepted)
                        return;
                    const uint32_t made = Axl_AllocTexture_C04708(gptr<const char>(0u), k.kind, k.width,
                                                                  static_cast<uint64_t>(static_cast<int64_t>(k.height)))
                                              .addr;
                    GA2T_CHECK(Game_WriteTextureRegisters_C01619(gptr<void>(made), 0u) != 0);
                    (void)Axl_SetRasterTextureStateModified_C04712(kTex, 0, 3u, 1u, 1u, 0u, 0u);
                    const auto fix = [](int64_t v, int64_t add) {
                        return static_cast<uint64_t>(static_cast<uint32_t>(static_cast<uint64_t>(v) * 16u + add));
                    };
                    const uint64_t list[10]{
                        0x116u, 0u, fix(k.x, 8) | (fix(k.y, 8) << 16), 3u, 0u, 5u,
                        fix(static_cast<int64_t>(k.x) + k.w, 8) | (fix(static_cast<int64_t>(k.y) + k.h, 8) << 16), 3u,
                        fix(static_cast<int64_t>(k.width), 0) | (fix(k.height, 0) << 16), 5u};
                    std::memcpy(mem(kScratch), list, sizeof list);
                    Gs_WriteRegisterList(gptr<void>(kScratch), 5);
                    Axl_SubmitGsStatePacket_C04663();
                };
                same(env, seed, native, model, __LINE__);
                GA2T_CHECK(result == (accepted ? kEntry : 0u));
            }
            { // no free texture entry
                const auto full = [&] {
                    seed();
                    AxlFixedMemPool_Init(gptr<void>(kData_TexPool), kEntry, 0, 0x60);
                };
                uint32_t result = 1234u;
                // the allocation takes its memory block before it finds no entry: the model makes the same call
                same(env, full,
                     [&] { result = AxlTexCreateResizeTexture(0u, kTex, 1, 2, 3, 4, 0u, 64u, 32).addr; },
                     [] { GA2T_CHECK(Axl_AllocTexture_C04708(gptr<const char>(0u), 0u, 64u, 32u).addr == 0u); }, __LINE__);
                GA2T_CHECK(result == 0u);
            }
        }

        // ------------------------------------------------------------------------------------------ C03520
        void quadCases(Env &env)
        {
            constexpr uint32_t kSelf = 0x00630000u, kHeader = 0x00631000u, kQuads = 0x00632000u;
            struct Case
            {
                uint32_t total;
                int32_t count;
                uint32_t live; // one bit per quad
                float alpha;
                bool debug;
            };
            const Case cases[] = {{7u, 5, 0x0du, 0.5f, true},   {7u, 5, 0x1fu, 1.0f, false}, {7u, 1, 0u, 0.25f, true},
                                  {7u, 0, 1u, 0.5f, true},      {7u, -3, 1u, 0.5f, true},    {0u, 5, 0x1fu, 0.5f, true},
                                  {7u, 5, 0x1fu, 0.0f, true},   {7u, 5, 0x1fu, -1.0f, true}};
            for (const Case &k : cases)
            {
                const auto seed = [&] {
                    t185test::seedStdout();
                    openPacket();
                    seedPrimitive201();
                    seedTexture(kTex, 64u, 64u);
                    put32(kSelf + 0x10u, kHeader);
                    put32(kSelf + 0x14u, kQuads);
                    put32(kSelf + 0x1cu, k.total);
                    put32(kHeader + 0xacu, kTex);
                    put32(kHeader + 0xc0u, static_cast<uint32_t>(k.count));
                    for (uint32_t q = 0; q < 5u; ++q)
                        for (uint32_t i = 0; i < 16u; ++i)
                            putF(kQuads + 0x40u * q + 4u * i,
                                 i == 3u ? ((k.live >> q) & 1u ? 1.0f : 0.0f) : static_cast<float>(q * 16u + i + 1u));
                    put32(kData_Word_DebugPageA_t201, 3u);
                    put32(kData_Word_DebugPageB_t201, k.debug ? 3u : 4u);
                    put32(kData_Word_DrawParam_t201, 0x00650000u);
                    std::memcpy(mem(kData_Str_DebugCount_t201), "%d/%d", 6u);
                    std::memset(mem(kData_Obj_DebugWindow_t201), 0, 0x40u);
                    put32(kData_Obj_DebugWindow_t201 + 0x14u, kRows);
                    put32(kData_Obj_DebugWindow_t201 + 0x0cu, 32u);
                    put32(kData_Obj_DebugWindow_t201 + 0x1cu, 4u);
                    put32(kData_Obj_DebugWindow_t201 + 0x10u, 4u);
                };
                const bool runs = k.total != 0u && !(k.alpha <= 0.0f);
                uint32_t live = 0u;
                for (int32_t q = 0; q < k.count; ++q)
                    live += (k.live >> q) & 1u;
                const auto native = [&] { Game_DrawAlphaQuads_C03520(gptr<void>(kSelf), k.alpha); };
                const auto model = [&] {
                    if (!runs)
                        return;
                    (void)Axl_SetRasterTextureState_C04711(kTex, 0);
                    (void)Gs_SetAlphaPreset(0u, 0u);
                    (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
                    sceVu0UnitMatrix(gptr<float>(kScratch));
                    AxlAddMatrix(1u, gptr<float>(kScratch));
                    (void)Axl_SetRenderParam7_C04746(0x00650000u);
                    AxlPlgSetPlugInID(1u);
                    (void)Gs_SetZState(6u, 0u);
                    (void)Gs_SetZState(5u, 0u);
                    (void)Gs_SetZState(4u, 0u);
                    for (const int32_t flag : {1, 3, 5, 6, 7, 8})
                        Axl_ClearFlag(flag);
                    Axl_SetFlag(2);
                    Axl_SetFlag(4);
                    Axl_BeginPrimitive_C04761(3u);
                    for (int32_t q = 0; q < k.count; ++q)
                        if ((k.live >> q) & 1u)
                            Common_DrawAlphaQuad_C03518(gptr<float>(kQuads + 0x40u * static_cast<uint32_t>(q)), k.alpha);
                    (void)Axl_CountAndFlush_C04764();
                    (void)Axl_EndDeferredState_C04603();
                    if (k.debug)
                        Common_AppendFormattedText_C00291(gptr<void>(kData_Obj_DebugWindow_t201),
                                                          gptr<const char>(kData_Str_DebugCount_t201), live, k.total, 0u,
                                                          0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                };
                same(env, seed, native, model, __LINE__);
                clearState();
                fresh(env);
                seed();
                native();
                const std::string expected = std::to_string(live) + "/" + std::to_string(k.total);
                GA2T_CHECK((std::memcmp(mem(kRows), expected.c_str(), expected.size()) == 0) == (runs && k.debug));
            }
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // ------------------------------------------------------------------------------------------ C07195
        constexpr uint32_t kCursor = 0x00640000u, kSpriteA = 0x00641000u, kSpriteB = 0x00642000u, kTarget = 0x00643000u,
                           kTexA = 0x00644000u, kTexB = 0x00645000u;

        void seedCursor201(float fade, bool first, bool second)
        {
            t185test::seedStdout();
            std::memcpy(mem(kData_Str_LoadFail1_t180), "W ", 3u);
            std::memcpy(mem(kData_Str_ClutUploadImage_t185), "I\n", 3u);
            openPacket();
            seedTexture(kTexA, 64u, 32u);
            seedTexture(kTexB, 16u, 8u);
            for (const uint32_t sprite : {kSpriteA, kSpriteB})
            {
                put32(sprite + 8u, sprite == kSpriteA ? kTexA : kTexB);
                put32(sprite + 0xcu, 7u);
                put32(sprite + 0x10u, 3u);
            }
            put32(kCursor + 0x10u, second ? kSpriteB : 0u);
            put32(kCursor + 0x14u, first ? kSpriteA : 0u);
            putF(kCursor + 0x1cu, 100.0f);
            putF(kCursor + 0x20u, 200.0f);
            putF(kCursor + 0x24u, 5.5f);
            putF(kCursor + 0x28u, -8.0f);
            putF(kCursor + 0x34u, 0.75f);
            putF(kCursor + 0x38u, fade);
        }

        void crossFadeCases(Env &env)
        {
            for (const float v : {-0.25f, 0.0f, 0.2f, 0.5f, 0.625f, 1.0f, 1.25f})
                for (const unsigned have : {0u, 1u, 2u, 3u})
                {
                    const bool first = (have & 1u) != 0u, second = (have & 2u) != 0u;
                    const float fadeIn = std::clamp(v + v, 0.0f, 1.0f);
                    const float fadeOut = std::clamp((1.0f - v) + (1.0f - v), 0.0f, 1.0f);
                    const auto seed = [&] { seedCursor201(v, first, second); };
                    const auto native = [&] { Game_DrawCursorCrossFade_C07195(gptr<void>(kCursor)); };
                    const auto model = [&] {
                        if (first)
                            Game_DrawCursorSprite_C07191(gptr<void>(kSpriteA), 0x00ffffffu, 105.5f, 192.0f, 0.75f * fadeOut);
                        if (second)
                            Game_DrawCursorSprite_C07191(gptr<void>(kSpriteB), 0x00ffffffu, 105.5f, 192.0f,
                                                         first ? 0.75f * fadeIn : 0.75f);
                    };
                    clearState();
                    stubs().reset();
                    fresh(env);
                    seed();
                    native();
                    const std::vector<uint8_t> got = drawn201();
                    clearState();
                    fresh(env);
                    seed();
                    model();
                    GA2T_CHECK(got == drawn201());
                    GA2T_CHECK(packetUsed() == (first || second));
                }
        }
#endif
    }

    int runW201Draw()
    {
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 0;
        GA2T_CHECK(env.scope.runtime.registerFunction(kRoom, &roomHandler));
        formattedCases(env);
        hexagonCases(env);
        resizeCases(env);
        quadCases(env);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        crossFadeCases(env);
#endif
        return 0;
    }
    GA2T_REGISTER(runW201Draw);
}
GA2_END_DISC_NS
