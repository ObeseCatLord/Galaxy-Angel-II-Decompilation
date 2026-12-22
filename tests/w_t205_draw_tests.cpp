// t205 tests: the drawing routines (C00168's neighbours C00288, C00582, C00557, C00297, C01002, C01268, C01617). Each
// native is compared with a model that calls the same callees with values worked out here by hand.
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

    namespace draw205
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
                std::fprintf(stderr, "t205 draw line %d: first difference at %zx: got %02x want %02x\n", line, i,
                             got.bytes[i], want.bytes[i]);
            GA2T_CHECK(i == kCompared);
            if (got.calls != want.calls)
                std::fprintf(stderr, "t205 draw line %d: calls got %zu want %zu\n", line, got.calls, want.calls);
            GA2T_CHECK(got.calls == want.calls);
            return got;
        }
        uint32_t wordOf(const Ran &ran, uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, ran.bytes.data() + at, 4u);
            return v;
        }

        // ---------------------------------------------------------------- C00288
        void textCases()
        {
            const auto seed = [](World &) {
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
                std::memcpy(mem(kText), "AB\0", 3u);
            };
            float got = 0.0f, want = 1.0f;
            (void)compare(
                seed,
                [&](World &) {
                    got = Common_DrawSjisTextNoOutline_C00288(0x00604000u, 36, 0x80402010u,
                                                              gptr<const uint8_t>(kText), 300.0f, 200.0f);
                },
                [&](World &) {
                    want = Common_DrawAlignedSjisText_C00277(0x00604000u, 36, 0x80402010u, 0u, 0u,
                                                             gptr<const uint8_t>(kText), 300.0f, 200.0f);
                },
                __LINE__);
            GA2T_CHECK(floatBitsOf(got) == floatBitsOf(want));
            GA2T_CHECK(got != 0.0f);
        }

        // ---------------------------------------------------------------- C00582
        void rectCases()
        {
            const auto seed = [](World &) { seedLists(); };
            const float x0 = -12.5f, y0 = 8.0f, x1 = 300.25f, y1 = -0.0f;
            const uint32_t color = 0x80c0a011u;
            uint32_t got = 0u, want = 1u;
            const Ran ran = compare(
                seed,
                [&](World &) {
                    got = Common_AddDisplayRect_C00582(gptr<void>(kRing), color, 0x1234u, x0, y0, x1, y1).addr;
                },
                [&](World &) {
                    const float corner[4][2]{{x0, y0}, {x0, y1}, {x1, y0}, {x1, y1}};
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        putF(kScratch + 0xcu * i, corner[i][0]);
                        putF(kScratch + 0xcu * i + 4u, corner[i][1]);
                        put32(kScratch + 0xcu * i + 8u, color);
                    }
                    want = Common_InsertSortedDisplayList_C00548(gptr<void>(kRing), 5, 4, gptr<const void>(kScratch),
                                                                 0x1234u)
                               .addr;
                },
                __LINE__);
            GA2T_CHECK(got == want && got != 0u);
            GA2T_CHECK(wordOf(ran, kRing) == got);
        }

        // ---------------------------------------------------------------- C00557
        void listCases()
        {
            struct Node
            {
                uint32_t flags;
                bool drawn;
            };
            const std::vector<std::vector<Node>> lists{
                {},
                {{0x60000000u, true}},
                {{0x20000000u, false}, {0x40000000u, false}, {0x60000001u, true}, {0u, false}, {0xe0000000u, true}},
            };
            for (const auto &list : lists)
                for (const bool closed : {true, false})
                {
                    if (list.empty() && !closed)
                        continue;
                    const auto seed = [&](World &) {
                        std::vector<uint32_t> ring{kRing};
                        for (uint32_t i = 0; i < list.size(); ++i)
                        {
                            const uint32_t node = kNodes + 0x100u * i;
                            std::memset(mem(node), 0, 0x80u);
                            put32(node + 0x10u, list[i].flags);
                            put32(node + 0x78u, stubAddress(1));
                            ring.push_back(node);
                        }
                        for (uint32_t i = 0; i < ring.size(); ++i)
                            put32(ring[i], i + 1u < ring.size() ? ring[i + 1u] : closed ? kRing : 0u);
                    };
                    size_t expected = 0u;
                    for (const Node &n : list)
                        expected += n.drawn ? 1u : 0u;
                    const Ran ran = compare(
                        seed, [](World &) { Common_DrawSpriteList_C00557(gptr<void>(kRing)); },
                        [&](World &) {
                            (void)Axl_GetEntry12(0u, gptr<uint32_t>(kScratch), gptr<uint32_t>(kScratch + 8u),
                                                 gptr<uint32_t>(kScratch + 4u));
                            (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
                            for (uint32_t i = 0; i < list.size(); ++i)
                                if (list[i].drawn)
                                    Common_DrawSpriteRecord_C00529(gptr<void>(kNodes + 0x100u * i), kRing);
                            (void)Gs_SetZStateContext(0u, get32(kScratch), get32(kScratch + 8u), get32(kScratch + 4u));
                        },
                        __LINE__);
                    GA2T_CHECK(ran.calls == expected);
                }
        }

        // ---------------------------------------------------------------- C00297
        void frameEndCases()
        {
            constexpr uint32_t kVtable = kSelf + 0x800u, kCounter = kSelf + 0x900u, kModeWord = kSelf + 0x904u,
                               kModePtr = kSelf + 0x908u;
            struct Case
            {
                uint32_t ticks, limit;
            };
            const Case cases[] = {{1000u, 0u}, {5000000u, 2u}, {10u, 0x7fffffffu}, {123456u, 0xffffffffu}};
            for (const Case &k : cases)
            {
                const auto seed = [&](World &w) {
                    const int sema = w.env.scope.runtime.eeScheduler().createSemaphore(8, 9, 0u, 0u);
                    GA2T_CHECK(sema > 0);
                    put32(kSemaphoreWord, static_cast<uint32_t>(sema));
                    put32(kSelf + 4u, kObject);
                    put32(kObject + 0x14u, kVtable);
                    put16(kVtable + 0x18u, static_cast<uint16_t>(-8));
                    put32(kVtable + 0x1cu, stubAddress(1));
                    put64(kSelf + 0x10u, 7u);
                    put32(kSelf + 0x18u, 0xeeeeeeeeu);
                    put32(kSelf + 0x20u, k.limit);
                    const uint32_t state = kData_StateBlock_7f8d20;
                    put32(state + 0x34u, 0u);
                    put32(state + 0x94u, 0u);
                    put32(state + 0x98u + 0x18u, 0xffffffffu); // the plain counter
                    put32(state + 0x98u + 4u, kCounter);
                    put32(state + 0x98u, kModePtr);
                    put32(kModePtr, kModeWord);
                    put32(kModeWord, 2u);
                    put32(kCounter, k.ticks);
                };
                const Ran ran = compare(
                    seed,
                    [](World &) { GA2T_CHECK(Common_FrameEnd_C00297(gptr<void>(kSelf)) == 1); },
                    [&](World &) {
                        Axl_SubmitGsStatePacket_C04663();
                        Axl_DrawFullScreenRect_C04662(0u, 0u, 0u, 0u, 0u, 1u, 1u);
                        ::ga2::call<void(uint32_t, uint32_t)>(stubAddress(1), kObject - 8u, kObject);
                        Axl_FinishPacketBuffer();
                        (void)Axl_UpdateBlockSlotState();
                        (void)sceGsSyncPath(0u);
                        const uint64_t now = Timer_ReadTicks(Axl_GetStateMember98OrNull());
                        const uint32_t mode = Axl_GetLow2BitsOfIndirectWord(Axl_GetStateMember98OrNull());
                        const float elapsed = Timer_ConvertTicksScaled(now - 7u, mode);
                        const uint32_t units =
                            static_cast<uint32_t>(::ga2::cvtWS(::ga2::fdivS(elapsed, 100.0f))) + 1u;
                        put32(kSelf + 0x18u, units < k.limit ? k.limit : units);
                        (void)Common_ExpireDelayedRecords_C00019(gptr<void>(kData_Obj_DelayedRecords_t205), 1);
                        (void)Game_C04835();
                        put64(kData_Word_FrameState_t205, Axl_GetState64());
                        (void)Game_FlipDisplay_C04649();
                        (void)Gs_KickPendingList_C04576(0u);
                    },
                    __LINE__);
                GA2T_CHECK(wordOf(ran, kSelf + 0x18u) != 0xeeeeeeeeu);
                GA2T_CHECK(ran.calls == 1u);
            }
        }

        // ---------------------------------------------------------------- C06908
        void rangePanelCases()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kHolder = kSelf + 0x1000u, kVector = kSelf + 0x2000u, kListWords = kSelf + 0x2400u;
            for (const uint32_t mode : {0u, 1u})
                for (const uint32_t word : {0u, 3u, 0xau, 0x32u, 0x33u, 0x38u, 0x39u, 0x3cu})
                {
                    const bool tinted = mode != 0u ? (word == 0x32u || (word >= 0x33u && word < 0x39u))
                                                   : (word >= 0xau && word < 0x32u);
                    const auto seed = [&](World &) {
                        seedLists();
                        std::memset(mem(kSelf), 0, 0x1000u);
                        std::memset(mem(kHolder), 0, 0x600u);
                        put32(kData_Ptr_Holder_t205, kHolder);
                        put32(kHolder + 0x54cu, mode);
                        put32(kHolder + 0x458u, kRing);
                        put32(kSelf + 0x168u, word);
                        put32(kSelf + 0x940u + 8u, kVector);
                        put32(kSelf + 0x940u + 0xcu, kVector + 0x40u);
                        put32(kSelf + 0x940u + 0x10u, 0u);
                        for (uint32_t i = 0; i < 8u; ++i)
                            putF(kData_Tbl_RangeCells_t205 + 4u * i, 10.0f * static_cast<float>(i) - 25.0f);
                        put32(kListWords, 0u);
                    };
                    const Ran ran = compare(
                        seed, [](World &) { Game_AddRangeCellPanel_C06908(gptr<void>(kSelf)); },
                        [&](World &) {
                            for (uint32_t i = 0; i < 4u; ++i)
                            {
                                putF(kScratch + 0xcu * i, 20.0f * static_cast<float>(i) - 25.0f);
                                putF(kScratch + 0xcu * i + 4u, 20.0f * static_cast<float>(i) - 15.0f);
                                put32(kScratch + 0xcu * i + 8u, tinted ? 0xc08060f0u : 0xfffffff0u);
                            }
                            const gptr<void> entry = Common_InsertSortedDisplayList_C00548(
                                gptr<void>(kRing), 5, 4, gptr<const void>(kScratch), 0x17b6u);
                            Game_AppendWordSelectFirst_C01631(gptr<void>(kSelf + 0x940u), entry.addr);
                        },
                        __LINE__);
                    GA2T_CHECK(wordOf(ran, kVector) != 0u);
                    GA2T_CHECK(wordOf(ran, kSelf + 0x948u) == kVector + 4u);
                }
#endif
        }

        // ---------------------------------------------------------------- C01002
        void backgroundCases()
        {
            constexpr uint32_t kManager = kSelf + 0x400u, kViewHolder = kSelf + 0x500u, kView = kSelf + 0x600u,
                               kHolders = kSelf + 0x800u, kClumps = kSelf + 0x900u, kNode = kSelf + 0xc00u,
                               kAtomics = kSelf + 0xe00u;
            for (const uint32_t set : {0u, 1u})
            {
                const auto seed = [&](World &) {
                    std::memset(mem(kSelf), 0, 0x100u);
                    for (uint32_t i = 0; i < 8u; ++i)
                        putF(kSelf + 4u * i, 1.5f * static_cast<float>(i) - 4.0f);
                    putF(kSelf + 0x20u, 0.75f);
                    putF(kSelf + 0x34u, 0.4f);
                    putF(kSelf + 0x38u, -1.1f);
                    put32(kSelf + 0x3cu, set);
                    put32(kData_Ptr_Scene_t205, kManager);
                    put32(kManager + 0xcu, kViewHolder);
                    put32(kViewHolder, kView);
                    put32(kViewHolder + 0x18u, 0u);
                    std::memset(mem(kView), 0, 0x100u);
                    put32(kData_Word_AtomicStride_t159, 0x20u);
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        const uint32_t holder = kHolders + 0x10u * i, clump = kClumps + 0x40u * i,
                                       node = kNode + 0x100u * (i & 1u);
                        put32(kSelf + 0x24u + 4u * i, holder);
                        put32(holder + 4u, clump);
                        std::memset(mem(clump), 0, 0x40u);
                        put32(clump + 0xcu, node);
                        put32(clump + 0x18u, kAtomics);
                        put32(clump + 0x1cu, i >> 1 == set ? 1u : 0u);
                    }
                    put32(kAtomics + 4u, stubAddress(1));
                    for (uint32_t n = 0; n < 2u; ++n)
                    {
                        std::memset(mem(kNode + 0x100u * n), 0, 0x100u);
                        for (uint32_t i = 0; i < 16u; ++i)
                            putF(kNode + 0x100u * n + 0x30u + 4u * i, static_cast<float>(i + n) * 0.5f);
                    }
                };
                const Ran ran = compare(
                    seed, [](World &) { Game_DrawBackgroundClumps_C01002(gptr<void>(kSelf)); },
                    [&](World &) {
                        Common_SetAngleA0AndScaleBC(gptr<void>(kView), 0.75f);
                        std::memcpy(mem(kView), mem(kSelf), 0x20u);
                        Common_SelectViewObject_C00463(gptr<void>(kViewHolder), 0);
                        (void)Gs_SetZState(5u, 1u);
                        (void)Gs_SetZState(4u, 1u);
                        (void)Gs_SetAlphaPreset(0u, 1u);
                        (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
                        for (uint32_t i = 0; i < 2u; ++i)
                        {
                            const uint32_t clump = kClumps + 0x40u * (2u * set + i);
                            std::memset(mem(kScratch), 0, 0x40u);
                            for (uint32_t d = 0; d < 4u; ++d)
                                putF(kScratch + 0x14u * d, 1.0f);
                            sceVu0RotMatrixY(gptr<float>(kScratch), gptr<float>(kScratch), i == 0u ? 0.4f : -1.1f);
                            (void)AxlClumpUpdateFrame(gptr<void>(clump), gptr<float>(kScratch));
                            AxlClumpRender(clump);
                        }
                    },
                    __LINE__);
                GA2T_CHECK(ran.calls == 2u);
            }
        }

        // ---------------------------------------------------------------- C01268
        void panelCases()
        {
            const auto seed = [](World &) {
                seedLists();
                const float sine[4]{2.7557319e-06f, -1.984127e-04f, 8.3333333e-03f, -1.6666667e-01f};
                for (uint32_t i = 0; i < 4u; ++i)
                    putF(kData_AxlSinCoefs + 4u * i, sine[i]);
                std::memset(mem(kSelf), 0x5a, 0x100u);
                put32(kSelf, kRing);
            };
            const Ran ran = compare(
                seed, [](World &) { Game_BuildHexagonPanel_C01268(gptr<void>(kSelf)); },
                [](World &) {
                    for (uint32_t i = 0; i < 6u; ++i)
                        for (uint32_t j = 0; j < 2u; ++j)
                            for (const uint32_t base : {0xcu, 0x3cu, 0x6cu})
                                put32(kSelf + base + 8u * i + 4u * j, 0u);
                    put32(kSelf + 0x9cu, floatBitsOf(1.0f));
                    put32(kScratch, 0u);
                    put32(kScratch + 4u, 0u);
                    put32(kScratch + 8u, 0x600080ffu);
                    for (uint32_t i = 0; i < 7u; ++i)
                    {
                        const float angle = static_cast<float>(i) / 6.0f * floatOf(0x40c90fdau);
                        const float c = Axl_Cos(angle), s = Axl_Sin(angle);
                        const uint32_t v = kScratch + 0xcu * (i + 1u);
                        // the radii were cleared above
                        putF(v, s * 0.0f);
                        putF(v + 4u, -c * 0.0f);
                        put32(v + 8u, 0x600080ffu);
                    }
                    const gptr<void> fill =
                        Common_InsertSortedDisplayList_C00548(gptr<void>(kRing), 6, 8, gptr<const void>(kScratch), 0x3e8u);
                    put32(kSelf + 8u, fill.addr);
                    (void)Cg_SetPosition(128.0f, 246.0f, gptr<void>(kRing), fill);
                    (void)Cg_SetVisible(gptr<void>(kRing), fill, 1);
                    Game_BuildRingVertices(gptr<void>(kSelf), gptr<float>(kScratch));
                    const gptr<void> line = Common_InsertSortedDisplayList_C00548(gptr<void>(kRing), 3, 0x15,
                                                                                  gptr<const void>(kScratch), 0x3e9u);
                    put32(kSelf + 4u, line.addr);
                    (void)Cg_SetPosition(128.0f, 246.0f, gptr<void>(kRing), line);
                    (void)Cg_SetVisible(gptr<void>(kRing), line, 1);
                },
                __LINE__);
            GA2T_CHECK(wordOf(ran, kSelf + 4u) != wordOf(ran, kSelf + 8u));
            GA2T_CHECK(wordOf(ran, kSelf + 0xcu) == 0u && wordOf(ran, kSelf + 0x98u) == 0u);
            GA2T_CHECK(wordOf(ran, kSelf + 0xa0u) == 0x5a5a5a5au);
        }

        // ---------------------------------------------------------------- C01617
        void composeCases()
        {
            struct Case
            {
                uint32_t flags, width, height;
                int32_t points, layers;
            };
            const Case cases[] = {{0u, 128u, 64u, 2, 2}, {2u, 128u, 64u, 3, 2}, {1u, 64u, 32u, 0, 3},
                                  {0u, 64u, 32u, -1, 1}, {2u, 100u, 50u, 1, 0}};
            for (const Case &k : cases)
            {
                const auto seed = [&](World &) {
                    put32(kSelf, k.flags);
                    put32(kSelf + 4u, k.width);
                    put32(kSelf + 8u, k.height);
                    put32(kSelf + 0xcu, kPoints);
                    put32(kSelf + 0x10u, static_cast<uint32_t>(k.points));
                    put32(kSelf + 0x14u, kValues);
                    put32(kSelf + 0x18u, kValues + 0x40u);
                    put32(kSelf + 0x1cu, static_cast<uint32_t>(k.layers));
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        putF(kPoints + 8u * i, 3.5f * static_cast<float>(i) - 2.0f);
                        putF(kPoints + 8u * i + 4u, 1.25f * static_cast<float>(i) + 0.5f);
                        putF(kValues + 4u * i, 1.0f + 0.5f * static_cast<float>(i));
                        putF(kValues + 0x40u + 4u * i, 0.25f * static_cast<float>(i + 1u));
                    }
                };
                uint32_t got = 1u, want = 2u;
                (void)compare(
                    seed,
                    [&](World &) { got = Game_ComposeLayeredTexture_C01617(gptr<void>(kSelf)).addr; },
                    [&](World &) {
                        const uint32_t regs = kScratch + 0x100u, saved = kScratch + 0x200u, offset = kScratch + 0x300u;
                        std::memcpy(mem(saved), mem(Axl_AddrOf_7f8e10().addr), 0xc0u);
                        std::memcpy(mem(regs), mem(saved), 0xc0u);
                        const gptr<void> texture =
                            Axl_AllocTexture_C04708(gptr<const char>(0u), 0u, k.width, k.height);
                        const gptr<void> copy =
                            AxlTexCreateFrameBufferCopyTexture(gptr<const char>(0u), 1, 0u, k.width, k.height);
                        const bool halved = (k.flags & 2u) != 0u;
                        uint32_t source = copy.addr;
                        if (halved)
                            source = AxlTexCreateResizeTexture(0u, copy.addr, 0, 0, static_cast<int32_t>(k.width),
                                                               static_cast<int32_t>(k.height), 0u, k.width / 2u,
                                                               static_cast<int32_t>(k.height / 2u))
                                         .addr;
                        const uint32_t base = Axl_GetLow14(gptr<uint64_t>(texture.addr));
                        Axl_SetupGsContextRegisters(gptr<void>(regs), 0u, base >> 5, k.width, k.height, 0u, 0u, 0x31u,
                                                    static_cast<float>(k.width) * 0.5f,
                                                    static_cast<float>(k.height) * 0.5f);
                        Gs_LoadRegisterBlock(gptr<void>(regs));
                        Axl_DrawRectSprite_C04660(0, 0, static_cast<int32_t>(k.width), static_cast<int32_t>(k.height),
                                                  0u, 0u, 0u, 0u, 0u, 1u, 0u);
                        (void)Axl_SetRasterTextureState_C04711(source, 0);
                        (void)Gs_SetAlphaPreset(0u, 1u);
                        (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
                        (void)Axl_GetScaledPair(0u, gptr<float>(offset), gptr<float>(offset + 4u));
                        const float ox = floatOf(get32(offset)), oy = floatOf(get32(offset + 4u));
                        const uint32_t tw = halved ? k.width / 2u : k.width, th = halved ? k.height / 2u : k.height;
                        for (int32_t layer = 0; layer < k.layers; ++layer)
                        {
                            const float scale = 1.0f + 0.5f * static_cast<float>(layer);
                            const float alpha = 0.25f * static_cast<float>(layer + 1);
                            for (int32_t p = 0; p < k.points; ++p)
                            {
                                const float x = (3.5f * static_cast<float>(p) - 2.0f) * scale + ox;
                                const float y = (1.25f * static_cast<float>(p) + 0.5f) * scale + oy;
                                Common_DrawSprite(1, x, y, x + static_cast<float>(k.width),
                                                  y + static_cast<float>(k.height), 0.5f, 0.5f,
                                                  static_cast<float>(tw) + 0.5f, static_cast<float>(th) + 0.5f, alpha);
                            }
                        }
                        if (halved)
                            (void)Axl_ReleaseTexture_C04692(gptr<void>(source));
                        (void)Axl_ReleaseTexture_C04692(copy);
                        Gs_LoadRegisterBlock(gptr<void>(saved));
                        want = texture.addr;
                    },
                    __LINE__);
                GA2T_CHECK(got == want && got != 0u);
            }
        }
    }

    int runW205Draw()
    {
        using namespace draw205;
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        textCases();
        rectCases();
        listCases();
        frameEndCases();
        backgroundCases();
        rangePanelCases();
        panelCases();
        composeCases();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW205Draw);
}
GA2_END_DISC_NS
