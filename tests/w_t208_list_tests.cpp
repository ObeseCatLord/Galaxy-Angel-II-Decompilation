// t208: the list node creation (C00545), the spoke chart (C01278) and the pulsing panel (C01976).
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/fpu.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t208.h"
#include "ga2/data_addr_wave_t3.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t162_support.h"
#include "w_t197_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t197test;

    namespace
    {
        constexpr uint32_t pick208L(uint32_t z, uint32_t m1, uint32_t m2, uint32_t e1, uint32_t e2)
        {
            const uint32_t values[5] = {z, m1, m2, e1, e2};
            return values[GA2_DISC];
        }

        // ---------------------------------------------------------------- C00545
        constexpr uint32_t kPoolMemory = 0x00a00000u, kTemplate = 0x00a10000u, kBlock = 0x00a11000u, kCopy = 0x00a12000u,
                           kAllocator = 0x00a13000u, kHead = 0x00a14000u, kKeyed = 0x00a15000u;

        void listNodeCases(Env &env)
        {
            struct Case
            {
                uint64_t flag;
                uint32_t type, key;
                std::vector<uint32_t> keys;
                uint32_t before; // the new node goes in front of the node with this index (keys.size(): at the end)
                bool full;
            };
            const Case cases[] = {
                {0u, 1u, 5u, {}, 0u, false},
                {1u, 1u, 5u, {10u, 20u}, 0u, false},
                {0x100000000ull, 2u, 10u, {10u, 20u}, 1u, false},
                {0u, 1u, 25u, {10u, 20u}, 2u, false},
                {0u, 1u, 0x80000000u, {10u, 20u}, 2u, false},
                {0u, 1u, 5u, {10u}, 0u, true},
            };
            int index = 0;
            for (const Case &k : cases)
            {
                const bool guest = (index++ & 1) == 0;
                clearState();
                stubs().reset();
                fresh(env);
                AxlFixedMemPool_Init(gptr<void>(kData_MemPool_t208), kPoolMemory, 0x100u, 0x80u);
                if (k.full)
                {
                    (void)AxlFixedMemPool_Alloc(gptr<void>(kData_MemPool_t208));
                    (void)AxlFixedMemPool_Alloc(gptr<void>(kData_MemPool_t208));
                }
                for (uint32_t i = 0; i < 0x80u; i += 4u)
                    put32(kTemplate + i, 0x77000000u + i);
                put32(kTemplate + 8u, k.type);
                put32(kTemplate + 0xcu, k.key);
                put32(kTemplate + 0x10u, 0x123456a5u);
                put32(kTemplate + 0x28u, kBlock);
                for (uint32_t i = 0; i < 0x40u; i += 4u)
                    put32(kBlock + i, 0x0b000000u + i);
                put32(kBlock + 4u, 0u);
                put32(kBlock + 8u, 0u); // no points to draw
                put32(kBlock + 0x10u, kBlock + 0x40u);
                put32(kBlock + 0x14u, kBlock + 0x48u);
                *mem(kBlock + 0x19u) = 2u;
                // C00523's least point count of kind 0: with it the type 2 node's 0 points are not drawn
                put32(kData_Obj_PointTables_t190 + 0x30u, 1u);
                put32(kData_AllocatorPtr_t208, kAllocator);
                put32(kAllocator, 0x89abcdefu);
                put32(kAllocator + 4u, stubAddress(0));
                stubs().results[0] = {kCopy};
                std::vector<uint32_t> ring{kHead};
                for (uint32_t i = 0; i < k.keys.size(); ++i)
                {
                    ring.push_back(kKeyed + 0x40u * i);
                    put32(ring.back() + 0xcu, k.keys[i]);
                }
                for (uint32_t i = 0; i < ring.size(); ++i)
                {
                    put32(ring[i], ring[(i + 1u) % ring.size()]);
                    put32(ring[i] + 4u, ring[(i + ring.size() - 1u) % ring.size()]);
                }
                const uint32_t node = static_cast<uint32_t>(invoke<&Common_CreateListNode_C00545>(
                    env, guest, kAddr_Common_CreateListNode_C00545, gptr<void>(kHead), gptr<const void>(kTemplate),
                    static_cast<int64_t>(k.flag)));
                GA2T_CHECK(!guest || env.preserved());
                if (k.full)
                {
                    GA2T_CHECK(node == 0u && stubs().seen.empty());
                    continue;
                }
                GA2T_CHECK(node >= kPoolMemory && node < kPoolMemory + 0x100u);
                GA2T_CHECK(stubs().seen.size() == 1u);
                GA2T_CHECK(stubs().seen[0].a0 == wide(0x89abcdefu) && stubs().seen[0].a1 == 0x40u + 2u * 8u);
                GA2T_CHECK(stubs().seen[0].a2 == 0x10u && stubs().seen[0].a3 == kData_StrAllocFile_t208);
                GA2T_CHECK(get32(node + 8u) == k.type && get32(node + 0xcu) == k.key);
                GA2T_CHECK(get32(node + 0x10u) == (0xa0u | (k.flag != 0u ? 0x60000000u : 0x40000000u)));
                GA2T_CHECK(get32(node + 0x14u) == 0u && get32(node + 0x28u) == kCopy);
                GA2T_CHECK(get32(node + 0x6cu) == 0u && get32(node + 0x70u) == 0u && get32(node + 0x74u) == 0u);
                for (uint32_t at = 0x18u; at < 0x80u; at += 4u)
                    if (at != 0x28u && (at < 0x6cu || at > 0x74u))
                        GA2T_CHECK(get32(node + at) == 0x77000000u + at);
                GA2T_CHECK(get32(kCopy) == 1u && get32(kCopy + 0x10u) == kCopy + 0x40u);
                GA2T_CHECK(get32(kCopy + 0x14u) == kCopy + 0x48u);
                GA2T_CHECK(get32(kCopy + 0x20u) == 0x0b000020u && get32(kCopy + 0x3cu) == 0x0b00003cu);
                GA2T_CHECK(get32(kCopy + 0x40u) == 0u);
                // only type 2 writes +0x18, the next buffer index (byte 0x19 + 1) & 1; else the copied byte stays
                GA2T_CHECK(*mem(kCopy + 0x18u) == (k.type == 2u ? 1u : 0x18u));
                ring.insert(ring.begin() + 1 + k.before, node);
                for (uint32_t i = 0; i < ring.size(); ++i)
                {
                    GA2T_CHECK(get32(ring[i]) == ring[(i + 1u) % ring.size()]);
                    GA2T_CHECK(get32(ring[i] + 4u) == ring[(i + ring.size() - 1u) % ring.size()]);
                }
            }
        }

        // ---------------------------------------------------------------- C01278
        constexpr uint32_t kEntries = 0x00b00000u, kPoints = 0x00b10000u, kDisplayAllocator = 0x00b20000u,
                           kRenderer = 0x00b40000u, kChunk = 0x00b50000u, kRing = 0x00b60000u, kChart = 0x00b70000u,
                           kObject = 0x00b80000u, kArrays = 0x00b90000u, kOldNode = 0x00ba0000u, kCgPool = 0x00ba1000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kModes = 0x2da3c8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kModes = 0x2f6bd8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kModes = 0x2dbf48u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kModes = 0x304e58u;
#else
        constexpr uint32_t kModes = 0x2f7cd8u;
#endif

        void seedChart(uint32_t count, bool old)
        {
            openPacket();
            put32(kData_PacketState_t171 + 4u, kPacket);
            put32(kData_Obj_Chunks_C04762 + 4u, kChunk);
            put32(kData_Obj_Chunks_C04762 + 8u, 100u);
            put32(kChunk + 8u, kChunk + 0x1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            put32(kData_AxlBss - 0x370u, kRenderer);
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kRenderer + o, stubAddress(1));
            put32(kRenderer + 0x20u, kRoom);
            put32(kRenderer + 0x3cu, stubAddress(2));
            put32(kRenderer + 0x40u, stubAddress(3));
            put32(kData_Word_7fd7f8_t118, 3u);
            for (uint32_t i = 0; i < 8u; ++i)
            {
                put32(kData_Obj_PointTables_t190 + 0x30u + 4u * i, 1u);
                put32(kData_Obj_PointTables_t190 + 0x10u + 4u * i, 4u);
                put32(kModes + 4u * i, 2u + i);
            }
            AxlFixedMemPool_Init(gptr<void>(kData_Obj_DisplayListPool_t197), kEntries, 0x100u, 0x80u);
            put32(kData_Ptr_DisplayListAlloc_t197, kDisplayAllocator);
            put32(kDisplayAllocator, 0x1234abcdu);
            put32(kDisplayAllocator + 4u, stubAddress(0));
            put32(kData_Word_DisplayListTag_t197, 0x44332211u);
            stubs().results[0] = {kPoints};
            stubs().results[2] = {0x21u, 0x13u, 0x7u, 0x5u};
            put32(kRing, kRing);
            put32(kRing + 4u, kRing);

            std::memset(mem(kChart), 0, 0x2000u);
            std::memset(mem(kObject), 0, 0x3000u);
            put32(kChart + 0x48u, kRing);
            put32(kChart + 0x58u, kObject); // of a kind that takes no reference
            put32(kObject + 8u, 1u);
            put32(kChart + 0x96cu, kObject + 0x400u);
            put32(kChart + 0x970u, kObject + 0x800u);
            put32(kChart + 0xe34u, kObject + 0xc00u);
            put32(kChart + 0xe38u, kObject + 0x1000u);
            put32(kChart + 0xe68u, kObject + 0x1400u);
            put32(kChart + 0xe6cu, kObject + 0x1800u);
            // each array: a small first word (the refresh routine's indices), then words naming the array and the entry
            for (uint32_t a = 0; a < 6u; ++a)
                for (uint32_t i = 0; i < 8u; ++i)
                    put32(kArrays + 0x40u * a + 4u * i, i == 0u ? (a == 0u ? 1u : 0u) : 0x100u * a + i);
            (void)count;
            if (old)
            {
                AxlFixedMemPool_Init(gptr<void>(kData_Pool_CgNodes_t173), kCgPool, 0x400u, 0x40u);
                put32(kOldNode, kOldNode + 0x20u);
                put32(kOldNode + 4u, kOldNode + 0x30u);
                put32(kOldNode + 8u, 3u);
                put32(kChart + pick208L(0x5cu, 0x70u, 0x5cu, 0x74u, 0x70u), kOldNode);
            }
        }

        void chartCases(Env &env)
        {
            GA2T_CHECK(env.scope.runtime.registerFunction(kRoom, &roomHandler));
            struct Case
            {
                uint32_t count;
                bool old, guest;
            };
            const Case cases[] = {{6u, false, false}, {5u, true, true}, {4u, false, true}};
            const uint32_t a[6] = {kArrays,          kArrays + 0x40u,  kArrays + 0x80u,
                                   kArrays + 0xc0u, kArrays + 0x100u, kArrays + 0x140u};
            const uint32_t nodeAt = pick208L(0x5cu, 0x70u, 0x5cu, 0x74u, 0x70u);
            const uint32_t countAt = pick208L(0x15cu, 0x184u, 0x15cu, 0x194u, 0x184u);
            const uint32_t values = pick208L(0xe0u, 0xf0u, 0xe0u, 0x100u, 0xf0u);
            const uint32_t cleared = pick208L(0x174u, 0x19cu, 0x174u, 0x1acu, 0x19cu);
            for (const Case &c : cases)
            {
                same(
                    env, [&] { seedChart(c.count, c.old); },
                    [&] {
#if GA2_FAMILY_IS(A)
                        (void)invoke<&Game_BuildSpokeChart_C01278>(env, c.guest, kAddr_Game_BuildSpokeChart_C01278,
                                                                   gptr<void>(kChart), a[0], a[1], a[2], a[3], a[4],
                                                                   c.count, uint32_t{0u});
#else
                        (void)invoke<&Game_BuildSpokeChart_C01278>(env, c.guest, kAddr_Game_BuildSpokeChart_C01278,
                                                                   gptr<void>(kChart), a[0], a[1], a[2], a[3], a[4], a[5],
                                                                   c.count);
#endif
                    },
                    [&] {
                        const uint32_t points = kScratch;
                        const float step = ::ga2::fdivS(floatOf(0x40c90fdau), static_cast<float>(c.count));
                        for (uint32_t i = 0; i <= c.count; ++i)
                        {
                            const float angle = step * static_cast<float>(i);
                            const float up = -Axl_Cos(angle);
                            const float across = Axl_Sin(angle);
                            const uint32_t at = points + 0x18u * i;
                            putF(at, across * 159.0f);
                            putF(at + 4u, up * 159.0f);
                            put32(at + 8u, 0x6064c800u);
                            putF(at + 0xcu, across * 153.0f);
                            putF(at + 0x10u, up * 153.0f);
                            put32(at + 0x14u, 0x6064c800u);
                        }
                        if (c.old)
                            Common_ReleaseCgNode_C00549(gptr<void>(kRing), gptr<void>(kOldNode));
                        const uint32_t node = Common_InsertSortedDisplayList_C00548(
                                                  gptr<void>(kRing), 5, static_cast<int32_t>(2u * c.count + 2u),
                                                  gptr<const void>(points), 0x3e8u)
                                                  .addr;
                        put32(kChart + nodeAt, node);
                        (void)Cg_SetPosition(432.0f, 240.0f, gptr<void>(kRing), gptr<void>(node));
                        (void)Cg_SetVisible(gptr<void>(kRing), gptr<void>(node), 1);
                        put32(kChart + countAt, c.count);
                        // array n goes to +0x18 * n (+0, +0x18, +0x30, +0x48, +0x60 and, with six arrays, +0x78)
#if GA2_FAMILY_IS(A)
                        constexpr uint32_t arrays = 5u;
#else
                        constexpr uint32_t arrays = 6u;
#endif
                        for (uint32_t i = 0; i < c.count; ++i)
                            for (uint32_t n = 0; n < arrays; ++n)
                                put32(kChart + values + 0x18u * n + 4u * i, get32(a[n] + 4u * i));
                        put32(kChart + cleared, 0u);
#if GA2_FAMILY_IS(A)
                        Game_RefreshSlotDisplay_C06762(gptr<void>(kChart));
#elif GA2_DISC_IS(EIGOU_1)
                        Game_RefreshEntryReference_C01279(gptr<void>(kChart));
#else
                        Game_LoadAxisScalesForSlot_C07287(gptr<void>(kChart));
#endif
                    },
                    __LINE__);
                GA2T_CHECK(get32(kChart + countAt) == c.count);
            }
        }

        // ---------------------------------------------------------------- C01976
        constexpr uint32_t kGame = 0x00620000u, kPanel = 0x00bc0000u, kManager = 0x00bc4000u, kNodesA = 0x00bc5000u,
                           kNodesB = 0x00bc5100u, kObjectA = 0x00bc5200u, kObjectB = 0x00bc5300u, kRows = 0x00bd0000u;

        void seedPanel(float phase, uint32_t mode, uint32_t running, float step)
        {
            std::memset(mem(kPanel), 0, 0x1000u);
            std::memset(mem(kGame), 0, 0x1000u);
            std::memset(mem(kRows), 0, 0x4000u);
            put32(kData_GamePtr_t208, kGame);
            put32(kData_GamePtr_2cca6c, kGame);
#if GA2_FAMILY_IS(A)
            put32(kGame + 0x458u, kManager);
#elif GA2_DISC_IS(EIGOU_1)
            put32(kGame + 0x500u, kManager);
#else
            put32(kGame + 0x460u, kManager);
#endif
            const uint32_t listA = pick208L(0xaf0u, 0xcc0u, 0xaf0u, 0xdc0u, 0xcc0u);
            const uint32_t listB = pick208L(0xb14u, 0xce4u, 0xb14u, 0xde4u, 0xce4u);
            const uint32_t lists[2][3] = {{listA, kNodesA, kObjectA}, {listB, kNodesB, kObjectB}};
            for (const auto &l : lists)
            {
                std::memset(mem(l[2]), 0, 0x100u);
                put32(l[1], l[2]);
                put32(kPanel + l[0] + 4u, l[1]);
                put32(kPanel + l[0] + 8u, l[1] + 4u);
                put32(l[2] + 0x38u, 0xc0112233u);
            }
            putF(kGame + pick208L(0x170u, 0x174u, 0x170u, 0x174u, 0x174u), phase);
            put32(kGame + pick208L(0x5f8u, 0xa84u, 0x5f8u, 0xb90u, 0xa84u), running);
            put32(kPanel + pick208L(0x16cu, 0x170u, 0x16cu, 0x170u, 0x170u), mode);
            putF(kPanel + pick208L(0xae8u, 0xcb8u, 0xae8u, 0xdb8u, 0xcb8u), 10.0f);
            putF(kPanel + pick208L(0xb38u, 0xd08u, 0xb38u, 0xe08u, 0xd08u), step);
            // the wave table: -0.25 in the first half turn, 0.25 in the second
            for (uint32_t i = 0; i < 0x400u; ++i)
                putF(kData_Table1024Anchor + 0x10u + 4u * i, i < 0x200u ? -0.25f : 0.25f);
            for (uint32_t i = 0; i < 0x10u; ++i)
            {
                const uint32_t slot = kGame + i * 4u;
#if GA2_FAMILY_IS(A)
                put32(slot + 0x174u, kRows + 0x400u * i);
#else
                put32(slot + 0x178u, kRows + 0x400u * i);
#endif
            }
        }

        void panelCases(Env &env)
        {
            struct Case
            {
                float phase;
                uint32_t alpha, mode, running;
                float step, elapsed;
                bool guest, fires;
            };
            const Case cases[] = {
                {0.25f, 48u, 1u, 0u, 5.0f, 0.5f, false, false},  // the third mode: colour only
                {0.75f, 80u, 1u, 1u, 0.0f, 0.5f, true, false},   // the timer runs
                {-0.25f, 80u, 2u, 0u, 2.75f, 0.5f, true, false}, // not running: the step does not move
                {-0.75f, 48u, 2u, 1u, 2.0f, 0.5f, false, false}, // below three seconds
                {0.25f, 48u, 2u, 1u, 2.5f, 0.5f, true, true},    // three seconds exactly
                {0.25f, 48u, 3u, 0u, 4.0f, 0.5f, false, true},
            };
            const uint32_t timerAt = pick208L(0xae8u, 0xcb8u, 0xae8u, 0xdb8u, 0xcb8u);
            const uint32_t stepAt = pick208L(0xb38u, 0xd08u, 0xb38u, 0xe08u, 0xd08u);
            // current, limit, after one step of limit / 10 capped at limit
            const int32_t rows[5][3] = {{0, 100, 10}, {95, 100, 100}, {-50, 39, -47}, {5, -25, -25}, {100, 7, 7}};
            for (const Case &c : cases)
            {
                const uint32_t dest = c.mode == 2u ? pick208L(0x1dcu, 0x210u, 0x1dcu, 0x21cu, 0x210u)
                                                   : pick208L(0x1d0u, 0x204u, 0x1d0u, 0x208u, 0x204u);
                const uint32_t limit = c.mode == 2u ? pick208L(0x1d8u, 0x20cu, 0x1d8u, 0x218u, 0x20cu)
                                                    : pick208L(0x1ccu, 0x200u, 0x1ccu, 0x200u, 0x200u);
                const uint32_t end = c.mode == 2u ? pick208L(5u, 7u, 5u, 0xdu, 7u) : pick208L(6u, 8u, 6u, 0xeu, 8u);
                clearState();
                stubs().reset();
                fresh(env);
                seedPanel(c.phase, c.mode, c.running, c.step);
                for (uint32_t i = 0; i < 0x10u; ++i)
                {
                    put32(kRows + 0x400u * i + dest, static_cast<uint32_t>(rows[i % 5u][0]));
                    put32(kRows + 0x400u * i + limit, static_cast<uint32_t>(rows[i % 5u][1]));
                }
                (void)invoke<&Game_UpdatePulsingPanel_C01976>(env, c.guest, kAddr_Game_UpdatePulsingPanel_C01976,
                                                              gptr<void>(kPanel), c.elapsed);
                GA2T_CHECK(!c.guest || env.preserved());
                GA2T_CHECK(get32(kObjectB + 0x38u) == (0x00112233u | (c.alpha << 24u)));
                GA2T_CHECK(get32(kObjectA + 0x38u) == 0xc0112233u);
                GA2T_CHECK(getF(kPanel + timerAt) == (c.running != 0u ? 10.0f + c.elapsed : 10.0f));
                const bool stepped = (c.mode == 2u || c.mode == 3u) && c.running != 0u;
                GA2T_CHECK(getF(kPanel + stepAt) == (c.fires ? 0.0f : stepped ? c.step + c.elapsed : c.step));
                for (uint32_t i = 0; i < 0x10u; ++i)
                {
                    const bool moved = c.fires && i >= 1u && i < end;
                    GA2T_CHECK(get32(kRows + 0x400u * i + dest) == static_cast<uint32_t>(rows[i % 5u][moved ? 2 : 0]));
                }
            }
        }
        // the model system C02432 builds in (the seeding of the t197 suite)
        constexpr uint32_t kSystem = 0x00610000u, kList = 0x00611000u, kSentinel = 0x00611100u, kOwner = 0x00620000u,
                           kTable = 0x00630000u, kDesc = 0x00800000u, kClump = 0x00801000u, kFrames = 0x00802000u,
                           kMaterials = 0x00803000u, kElements = 0x00804000u, kAtomics = 0x00805000u, kKeys = 0x00806000u,
                           kMotion = 0x00808000u, kState = 0x00807000u, kObjects = 0x00810000u, kAtoms = 0x00820000u,
                           kHeap = 0x00900000u, kMatrix = 0x00640000u;
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kDescSlot = 0x5b4u, kPools = 0x5c0u, kDescAt = 0x1cu;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kDescSlot = 0x664u, kPools = 0x670u, kDescAt = 0x18u;
#else
        constexpr uint32_t kDescSlot = 0x728u, kPools = 0x734u, kDescAt = 0x18u;
#endif

        void seedObjects197()
        {
            seedHeap(kData_Heap_Default, kHeap, 0x10000u);
            // the handle tables of the object base
            constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u;
            const uint32_t words[][2] = {{kPool + 4u, kSlots},      {kPool + 8u, kSlots + 0x10u}, {kPool + 0x14u, kTags},
                                         {kPool + 0x18u, kTags + 0x10u}, {kPool + 0x20u, kFree},  {kPool + 0x24u, kFree},
                                         {kPool + 0x28u, kFree + 0x10u}, {kPool + 0x2cu, kFree + 0x20u}};
            for (const auto &w : words)
                put32(w[0], w[1]);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            // the model system's list, the owner and its descriptor
            put32(kData_Ptr_ModelSystem_t197, kSystem);
            put32(kSystem + 4u, kList);
            put32(kList + 0x2cu, kSentinel);
            put32(kSentinel, kSentinel);
            put32(kSentinel + 4u, kSentinel);
            put32(kData_Word_ModelSerial_t197, 41u);
            put32(kData_Ptr_ModelOwner_t197, kOwner);
            put32(kOwner + kDescSlot, kTable);
            put32(kTable + kDescAt, kDesc);
            put32(kOwner + 0x448u, 0xfeed1234u);
            // the clone's pools and the descriptor: two atomics, frames and materials
            put32(kData_Word_2cf7a4, 0x21u);
            put32(kData_Word_2cf78c, 0x31u);
            AxlFixedMemPool_Init(gptr<void>(kOwner + kPools), kObjects, 0x800u, 0x400u);
            AxlFixedMemPool_Init(gptr<void>(kOwner + kPools + 0x18u), kAtoms, 0x2000u, 0x800u);
            put32(kDesc + 0xcu, kClump);
            put32(kDesc + 0x1cu, kMotion);
            put32(kMotion + 0x10u, 0x5f544d41u);
            put32(kMotion + 0x14u, 1u);
            put32(kClump + 4u, kFrames);
            put32(kClump + 8u, 2u);
            put32(kClump + 0x10u, kMaterials);
            put32(kClump + 0x14u, 2u);
            put32(kClump + 0x18u, kAtomics);
            put32(kClump + 0x1cu, 2u);
            put32(kClump + 0x20u, kState);
            for (uint32_t i = 0; i < 2u; ++i)
            {
                const uint32_t frame = kFrames + 0xc0u * i, material = kMaterials + 0x80u * i, element = kElements + 0x100u * i;
                put32(frame, i + 1u);
                put32(frame + 0xcu, i == 0u ? 0u : 1u);
                put32(frame + 0x1cu, i == 0u ? 2u : 0u);
                put32(material, 0xaa01u + i);
                put32(material + 0x50u, element + 0x10u);
                put32(material + 0x54u, element + 0x10u);
                put32(material + 0x58u, 1u);
                put32(element + 0x10u, material + 0x50u);
                put32(kAtomics + 0x40u * i + 0x10u, kKeys);
                put32(kAtomics + 0x40u * i + 0x14u, kKeys + 4u);
            }
            put32(kKeys, 1u);
            put32(kKeys + 4u, 0xaa01u);
            for (uint32_t i = 0; i < 16u; ++i)
                put32(kMatrix + 4u * i, 0x40000000u + i * 0x111u);
        }

        void panelBuildCases(Env &env)
        {
            for (const uint32_t mode : {1u, 4u})
                for (const bool guest : {false, true})
                {
                    clearState();
                    stubs().reset();
                    fresh(env);
                    seedPanel(0.25f, mode, 0u, 0.0f);
                    seedObjects197();
                    const uint32_t build = pick208L(0xaecu, 0xcbcu, 0xaecu, 0xdbcu, 0xcbcu);
                    const uint32_t listA = pick208L(0xaf0u, 0xcc0u, 0xaf0u, 0xdc0u, 0xcc0u);
                    const uint32_t listB = pick208L(0xb14u, 0xce4u, 0xb14u, 0xde4u, 0xce4u);
                    put32(kPanel + build, 1u);
                    (void)invoke<&Game_UpdatePulsingPanel_C01976>(env, guest, kAddr_Game_UpdatePulsingPanel_C01976,
                                                                  gptr<void>(kPanel), 0.5f);
                    GA2T_CHECK(!guest || env.preserved());
                    GA2T_CHECK(get32(kPanel + build) == 0u);
                    GA2T_CHECK(get32(kData_Word_ModelSerial_t197) == 42u);
                    GA2T_CHECK(get32(kPanel + listA + 0x1cu) == 1u && get32(kPanel + listB + 0x1cu) == 1u);
                    GA2T_CHECK(get32(kObjectB + 0x38u) == 0x30112233u);
                }
        }
    }

    int runW208Lists()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        listNodeCases(env);
        chartCases(env);
        panelCases(env);
        panelBuildCases(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW208Lists);
}
GA2_END_DISC_NS
