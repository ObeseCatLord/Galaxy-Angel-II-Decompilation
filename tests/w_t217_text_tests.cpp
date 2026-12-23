// t217: the slot text draws, the now loading and the disc change draws. The draw fixture is w_t205_draw_tests.cpp's;
// each native is compared with a model that calls the same callees with values worked out here from the listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_n5_d.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t217.h"
#include "ga2/fpu.h"
#include "w_t172_support.h"
#include "w_t183_support.h"
#include "w_t197_support.h"

#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace text217
    {
        using namespace t183test;

        constexpr uint32_t kDrawBuffer = 0x00a80000u, kTexA = 0x00600000u, kTexB = 0x00601000u, kText = 0x00605000u,
                           kSelf = 0x00606000u, kObject = 0x00609000u, kRing = 0x0060c000u, kNodes = 0x0060d000u,
                           kPoints = 0x0060e000u, kValues = 0x0060f000u;
        constexpr uint32_t kEntries = 0x00c00000u, kBlock = 0x00c10000u, kAllocator = 0x00c20000u,
                           kRenderer = 0x00c40000u, kChunk = 0x00c50000u;
        // the model's copies of the original's frame locals: outside the compared memory
        constexpr uint32_t kScratch = 0x01fd0000u, kCompared = 0x01f00000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kModes = 0x2da3c8u, kSemaphoreWord = 0x002cf77cu;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kModes = 0x2f6bd8u, kSemaphoreWord = 0x002ebd7cu;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kModes = 0x2dbf48u, kSemaphoreWord = 0x002d127cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kModes = 0x304e58u, kSemaphoreWord = 0x002f9e7cu;
#else
        constexpr uint32_t kModes = 0x2f7cd8u, kSemaphoreWord = 0x002ece3cu;
#endif

        void putF(uint32_t at, float f) { put32(at, floatBitsOf(f)); }

        void texture(uint32_t at, uint32_t width, uint32_t height)
        {
            std::memset(mem(at), 0, 0x60u);
            put32(at, 0x76543210u);
            put32(at + 4u, 0x00000002u);
            put32(at + 8u, 0x21u);
            mem(at + 0x5au)[0] = 0x10u;
            put16(at + 0x54u, static_cast<uint16_t>(width));
            put16(at + 0x56u, static_cast<uint16_t>(height));
        }

        // an open packet, the register block, the video memory tables and a texture pool of eight entries
        void seedDraw()
        {
            t172test::openPacketState(kDrawBuffer);
            openPacket(kDrawBuffer);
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
            texture(kTexA, 64u, 32u);
            texture(kTexB, 16u, 8u);
        }

        // the display list pool and what a creation asks of its callees
        void seedLists()
        {
            const uint32_t state = kData_Obj_Chunks_C04762;
            put32(state + 4u, kChunk);
            put32(state + 8u, 100u);
            put32(kChunk + 8u, kChunk + 0x1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            put32(kData_AxlBss - 0x370u, kRenderer);
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kRenderer + o, stubAddress(1));
            put32(kRenderer + 0x20u, t197test::kRoom);
            put32(kRenderer + 0x3cu, stubAddress(2));
            put32(kRenderer + 0x40u, stubAddress(3));
            put32(kData_Word_7fd7f8_t118, 3u);
            for (uint32_t i = 0; i < 8u; ++i)
            {
                put32(kData_Obj_PointTables_t190 + 0x30u + 4u * i, 1u);
                put32(kData_Obj_PointTables_t190 + 0x10u + 4u * i, 4u);
                put32(kModes + 4u * i, i == 2u ? 0x12u : 2u + i);
            }
            AxlFixedMemPool_Init(gptr<void>(kData_Obj_DisplayListPool_t197), kEntries, 0x400u, 0x80u);
            std::memset(mem(kEntries), 0, 0x40u);
            put32(kData_Ptr_DisplayListAlloc_t197, kAllocator);
            put32(kAllocator, 0x1234abcdu);
            put32(kAllocator + 4u, stubAddress(0));
            put32(kData_Word_DisplayListTag_t197, 0x44332211u);
            stubs().results[0] = {kBlock, kBlock + 0x2000u};
            stubs().results[2] = {0x21u, 0x13u, 0x7u, 0x5u};
            put32(kRing, kRing);
            put32(kRing + 4u, kRing);
        }

        // every byte below the compared end (the stack lies above it)
        std::vector<uint8_t> memory()
        {
            std::vector<uint8_t> out(mem(0u), mem(0u) + kCompared);
            return out;
        }

        struct Ran
        {
            std::vector<uint8_t> bytes;
            size_t calls;
        };
        Ran run(const std::function<void(World &)> &seed, const std::function<void(World &)> &body)
        {
            World w;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            GA2T_CHECK(w.env.scope.runtime.registerFunction(t197test::kRoom, &t197test::roomHandler));
            seedDraw();
            seed(w);
            w.env.prepare();
            w.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            ::ga2::g_env.ctx = &w.env.ctx;
            stubs().seen.clear();
            body(w);
            return Ran{memory(), stubs().seen.size()};
        }
        Ran compare(const std::function<void(World &)> &seed, const std::function<void(World &)> &native,
                    const std::function<void(World &)> &model, int line)
        {
            const Ran got = run(seed, native);
            const Ran want = run(seed, model);
            size_t i = 0;
            while (i < kCompared && got.bytes[i] == want.bytes[i])
                ++i;
            if (i != kCompared)
                std::fprintf(stderr, "t217 text line %d: first difference at %zx: got %02x want %02x\n", line, i,
                             got.bytes[i], want.bytes[i]);
            GA2T_CHECK(i == kCompared);
            if (got.calls != want.calls)
                std::fprintf(stderr, "t217 text line %d: calls got %zu want %zu\n", line, got.calls, want.calls);
            GA2T_CHECK(got.calls == want.calls);
            return got;
        }
        uint32_t wordOf(const Ran &ran, uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, ran.bytes.data() + at, 4u);
            return v;
        }

        // ---------------------------------------------------------------- C01431, C01432, C01433
        constexpr uint32_t kWindow = 0x00606000u, kItem = 0x00607000u, kStrings = 0x00605100u;

        void seedText217(World &)
        {
            for (const uint32_t code : {0x41u, 0x42u})
            {
                const uint32_t slot = kData_Tab_GlyphAscii_t196 + (code - 0x20u) * 12u;
                put32(slot, code - 0x30u);
                put32(slot + 4u, code);
                put32(slot + 8u, code - 0x39u);
            }
            put32(kData_Word_GlyphUploadDbp_t196, 0x1234u);
            put32(kData_Word_GlyphTexture_t196, kTexA);
            put32(kData_Word_AsciiTexture_t196, kTexB);
            put32(kData_Word_AsciiTextureSeen_t196, 0u);
        }

        struct Window
        {
            float x, y, w, h, anchorX, anchorY;
        };
        void putWindow(const Window &v)
        {
            putF(kWindow + 0x14u, v.x);
            putF(kWindow + 0x18u, v.y);
            putF(kWindow + 0x24u, v.w);
            putF(kWindow + 0x28u, v.h);
            putF(kWindow + 0x38u, v.anchorX);
            putF(kWindow + 0x3cu, v.anchorY);
        }
        void draw217(uint32_t text, int32_t x, int32_t y)
        {
            (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x13, 0xffffffffu, gptr<const uint8_t>(text),
                                                      static_cast<float>(x), static_cast<float>(y));
        }

        void titleCases()
        {
            const Window windows[] = {{100.75f, 50.25f, 200.5f, 100.75f, 0.3f, 0.6f},
                                      {-30.5f, -10.75f, 77.25f, 33.5f, -0.4f, 1.5f}};
            // (21 - length) * 19 pixels, a quarter rounded toward zero; -1: no string
            const struct
            {
                int length;
                int32_t pixels;
            } cases[] = {{-1, 0}, {0, 99}, {1, 95}, {2, 90}, {20, 4}, {21, 0}, {22, -4}, {23, -9}};
            for (const Window &v : windows)
                for (const auto &c : cases)
                {
                    const auto seed = [&](World &w) {
                        seedText217(w);
                        putWindow(v);
                        const std::string s(c.length < 0 ? 0 : static_cast<size_t>(c.length), 'A');
                        std::memcpy(mem(kStrings), s.c_str(), s.size() + 1u);
                        put32(kItem + 0x3cu, c.length < 0 ? 0u : kStrings);
                    };
                    const int32_t x = static_cast<int32_t>(v.x + v.w) - static_cast<int32_t>(v.w * v.anchorX) + c.pixels;
                    const int32_t y = static_cast<int32_t>(v.y + v.h) - static_cast<int32_t>(v.h * v.anchorY);
                    (void)compare(
                        seed,
                        [](World &w) {
                            invoke<&Game_DrawSlotTitle_C01431>(w.env, true, kAddr_Game_DrawSlotTitle_C01431, 1u, 2u, 3u,
                                                               gptr<void>(kWindow), gptr<void>(kItem));
                            GA2T_CHECK(w.env.preserved());
                        },
                        [&](World &) {
                            if (c.length >= 0)
                                draw217(kStrings, x, y);
                        },
                        __LINE__);
                }
        }

        void linesCases()
        {
            const Window windows[] = {{100.75f, 50.25f, 200.5f, 100.75f, 0.3f, 0.6f},
                                      {3.5f, -10.75f, 4.75f, 33.5f, -0.4f, 1.5f}};
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            constexpr float kInset = 9.0f;
#else
            constexpr float kInset = 0.0f;
#endif
            for (const Window &v : windows)
                for (const uint32_t first : {0x40u, 0x4cu})
                    for (uint32_t present = 0; present < 8u; ++present)
                    {
                        const auto seed = [&](World &w) {
                            seedText217(w);
                            putWindow(v);
                            // the other group and the title hold strings too
                            for (const uint32_t at : {0x3cu, 0x40u, 0x44u, 0x48u, 0x4cu, 0x50u, 0x54u, 0x58u})
                                put32(kItem + at, kStrings + 0x60u);
                            std::memcpy(mem(kStrings + 0x60u), "BB", 3u);
                            const char *const names[3] = {"A", "AB", "BAA"};
                            for (uint32_t i = 0; i < 3u; ++i)
                            {
                                std::memcpy(mem(kStrings + 0x10u * i), names[i], std::strlen(names[i]) + 1u);
                                put32(kItem + first + 4u * i, (present >> i) & 1u ? kStrings + 0x10u * i : 0u);
                            }
                        };
                        const int32_t x = static_cast<int32_t>((v.x + v.w) - kInset) - static_cast<int32_t>(v.w * v.anchorX);
                        const int32_t y = static_cast<int32_t>(v.y + v.h) - static_cast<int32_t>(v.h * v.anchorY);
                        (void)compare(
                            seed,
                            [&](World &w) {
                                if (first == 0x40u)
                                    invoke<&Game_DrawSlotLines40_C01432>(w.env, true, kAddr_Game_DrawSlotLines40_C01432,
                                                                         1u, 2u, 3u, gptr<void>(kWindow), gptr<void>(kItem));
                                else
                                    invoke<&Game_DrawSlotLines4C_C01433>(w.env, true, kAddr_Game_DrawSlotLines4C_C01433,
                                                                         1u, 2u, 3u, gptr<void>(kWindow), gptr<void>(kItem));
                                GA2T_CHECK(w.env.preserved());
                            },
                            [&](World &) {
                                for (uint32_t i = 0; i < 3u; ++i)
                                    if ((present >> i) & 1u)
                                        draw217(kStrings + 0x10u * i, x, y + 0x13 * static_cast<int32_t>(i));
                            },
                            __LINE__);
                    }
        }

        // ---------------------------------------------------------------- C01422, C01442
        // two sprite lists, each with one drawn record whose callback is stub 1
        void seedLists217(World &)
        {
            seedLists();
            for (uint32_t i = 0; i < 2u; ++i)
            {
                const uint32_t ring = kRing + 0x100u * i, node = kNodes + 0x100u * i;
                std::memset(mem(node), 0, 0x80u);
                put32(node + 0x10u, 0x60000000u);
                put32(node + 0x78u, stubAddress(1));
                put32(ring, node);
                put32(node, ring);
            }
        }

        void loadingCases()
        {
            for (uint32_t list = 0; list < 2u; ++list)
            {
                const auto seed = [&](World &w) {
                    seedLists217(w);
                    put32(kSelf + 8u, kRing + 0x100u * list);
                };
                const Ran ran = compare(
                    seed,
                    [](World &w) {
                        invoke<&CScene_SlgNowLoading_vfn_3>(w.env, true, kAddr_CScene_SlgNowLoading_vfn_3, gptr<void>(kSelf));
                        GA2T_CHECK(w.env.preserved());
                    },
                    [&](World &) { Common_DrawSpriteList_C00557(gptr<void>(kRing + 0x100u * list)); }, __LINE__);
                GA2T_CHECK(ran.calls == 1u);
            }
        }

#if !GA2_DISC_IS(ZETTAI)
        void discChangeCases()
        {
#if GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kIndex = 0x44u, kOther = 0x5cu;
#else
            constexpr uint32_t kIndex = 0x5cu, kOther = 0x44u;
#endif
            for (const int32_t index : {0, 3, -1, static_cast<int32_t>(0x80000000u)})
            {
                const auto seed = [&](World &w) {
                    seedLists217(w);
                    put32(kSelf + kIndex, static_cast<uint32_t>(index));
                    put32(kSelf + kOther, index < 0 ? 1u : 0xffffffffu);
                    for (uint32_t i = 0; i < 4u; ++i)
                        put32(kSelf + 0x2cu + 4u * i, (i & 1u) ? kTexB : kTexA);
                    put32(kData_Word_SpriteList_t217, kRing + 0x100u);
                };
                const Ran ran = compare(
                    seed,
                    [](World &w) {
                        invoke<&CScene_DiscChange_vfn_3>(w.env, true, kAddr_CScene_DiscChange_vfn_3, gptr<void>(kSelf));
                        GA2T_CHECK(w.env.preserved());
                    },
                    [&](World &) {
                        if (index >= 0)
                            (void)Game_DrawSlotTexture_C01438(gptr<void>(kSelf), index, 0x80u, 0x80u, 0x80u, 0x80u);
                        Common_DrawSpriteList_C00557(gptr<void>(kRing + 0x100u));
                    },
                    __LINE__);
                GA2T_CHECK(ran.calls == 1u);
            }
        }
#endif
    }

    int runW217Text()
    {
        const int before = ::ga2test::counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        text217::titleCases();
        text217::linesCases();
        text217::loadingCases();
#if !GA2_DISC_IS(ZETTAI)
        text217::discChangeCases();
#endif
        ::ga2::g_env = saved;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW217Text);
}
GA2_END_DISC_NS
