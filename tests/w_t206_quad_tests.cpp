// t206: the quad builder C02199. The display list pool fixture is w_t200_list_tests.cpp's; the expected node comes from
// running the same two callees on points worked out here from the listing.
#include "ga2gen.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t197_support.h"
#include <vector>
#include "ga2/data_addr_wave_t206.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t197test;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    namespace
    {
        constexpr uint32_t kEntries206 = 0x00a00000u, kBlock206 = 0x00a10000u, kAllocator206 = 0x00a20000u,
                           kRenderer206 = 0x00a40000u, kChunk206 = 0x00dc0000u, kRing206 = 0x00a50000u,
                           kNode206 = 0x00a51000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kModes206 = 0x2da3c8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kModes206 = 0x2f6bd8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kModes206 = 0x2dbf48u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kModes206 = 0x304e58u;
#else
        constexpr uint32_t kModes206 = 0x2f7cd8u;
#endif

        // The display list pool with `free` (0 or 2) entries left, and what a creation asks of its callees.
        void seedPool206(uint32_t free)
        {
            openPacket();
            put32(kData_PacketState_t171 + 4u, kPacket);
            const uint32_t state = kData_Obj_Chunks_C04762;
            put32(state + 4u, kChunk206);
            put32(state + 8u, 100u);
            put32(kChunk206 + 8u, kChunk206 + 0x1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            put32(kData_AxlBss - 0x370u, kRenderer206);
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kRenderer206 + o, stubAddress(1));
            put32(kRenderer206 + 0x20u, kRoom);
            put32(kRenderer206 + 0x3cu, stubAddress(2));
            put32(kRenderer206 + 0x40u, stubAddress(3));
            put32(kData_Word_7fd7f8_t118, 3u);
            for (uint32_t i = 0; i < 8u; ++i)
            {
                put32(kData_Obj_PointTables_t190 + 0x30u + 4u * i, 1u);
                put32(kData_Obj_PointTables_t190 + 0x10u + 4u * i, 4u);
                put32(kModes206 + 4u * i, i == 2u ? 0x12u : 2u + i);
            }
            AxlFixedMemPool_Init(gptr<void>(kData_Obj_DisplayListPool_t197), kEntries206, 0x100u, 0x80u);
            while (get32(kData_Obj_DisplayListPool_t197 + 0xcu) > free)
                (void)AxlFixedMemPool_Alloc(gptr<void>(kData_Obj_DisplayListPool_t197));
            std::memset(mem(kEntries206), 0xa5, 0x100u);
            std::memset(mem(kBlock206), 0x5a, 0x1000u);
            if (free == 2u)
            {
                put32(kEntries206 + 0x80u, kEntries206); // the free list again after the fill: the last block first
                put32(kEntries206, 0u);
            }
            put32(kData_Ptr_DisplayListAlloc_t197, kAllocator206);
            put32(kAllocator206, 0x1234abcdu);
            put32(kAllocator206 + 4u, stubAddress(0));
            put32(kData_Word_DisplayListTag_t197, 0x44332211u);
            stubs().results[0] = {kBlock206};
            stubs().results[2] = {0x21u, 0x13u, 0x7u, 0x5u};
        }

        void quadCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kManager = 0x500u, kList = 0xb2cu;
            struct Case
            {
                uint32_t word, color;
            };
            const Case cases[] = {{0u, 0xf0b08020u}, {1u, 0xc08030a0u}, {2u, 0xc000a000u}, {3u, 0xf020a080u},
                                  {0xffffffffu, 0xf020a080u}};
            constexpr uint32_t kState = 0x178u;
#else
            constexpr uint32_t kManager = 0x460u, kList = 0xa24u;
            struct Case
            {
                uint32_t word, color;
            };
            const Case cases[] = {{0u, 0xfffffff0u}, {1u, 0xc08060f0u}, {0xffffffffu, 0xc08060f0u}};
            constexpr uint32_t kState = 0x174u;
#endif
            constexpr uint32_t kSelf = 0x00a60000u, kRootAt = 0x00a62000u, kSlots = 0x00a64000u, kPoints = 0x00a66000u;
            const uint32_t values[8] = {0x3f800000u, 0x40000000u, 0x40400000u, 0x40800000u,
                                        0x40a00000u, 0x40c00000u, 0x40e00000u, 0x41000000u};
            for (const Case &c : cases)
            {
                std::vector<uint8_t> images[2];
                for (int model = 0; model < 2; ++model)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    GA2T_CHECK(env.scope.runtime.registerFunction(kRoom, &roomHandler));
#ifdef runNative
                    ::origcheck::readOnlyData();
#endif
                    seedPool206(2u);
                    for (uint32_t i = 0; i < 8u; ++i)
                        put32(kData_Table_QuadPoints_t206 + 4u * i, values[i]);
                    put32(kData_Ptr_Root_t206, kRootAt);
                    put32(kRootAt + kManager, kRing206);
                    put32(kRing206, kRing206);
                    put32(kRing206 + 4u, kRing206);
                    put32(kRing206 + 0xcu, 0u);
                    std::memset(mem(kSelf), 0, 0x1000u);
                    put32(kSelf + kState, c.word);
                    // the object's list: room for one word, the selection already made
                    put32(kSelf + kList + 8u, kSlots);
                    put32(kSelf + kList + 0xcu, kSlots + 4u);
                    put32(kSelf + kList + 0x10u, 5u);
                    env.prepare();
                    if (model == 0)
                        Game_AddFrameQuad_C02199(gptr<void>(kSelf));
                    else
                    {
                        for (uint32_t i = 0; i < 4u; ++i)
                        {
                            put32(kPoints + 12u * i, values[2u * i]);
                            put32(kPoints + 12u * i + 4u, values[2u * i + 1u]);
                            put32(kPoints + 12u * i + 8u, c.color);
                        }
                        const uint32_t node = Common_InsertSortedDisplayList_C00548(
                                                  gptr<void>(kRing206), 5, 4, gptr<const void>(kPoints), 0x17b6u)
                                                  .addr;
                        Game_AppendWordSelectFirst_C01631(gptr<void>(kSelf + kList), node);
                        std::memset(mem(kPoints), 0, 0x30u);
                    }
                    GA2T_CHECK(get32(kSlots) == kEntries206 || get32(kSlots) == kEntries206 + 0x80u);
                    GA2T_CHECK(get32(kSelf + kList + 8u) == kSlots + 4u);
                    images[model].assign(mem(0u), mem(0u) + 0x2000000u);
                    std::memset(images[model].data() + kStack - 0x2000u, 0, 0x2100u);
                }
                GA2T_CHECK(images[0] == images[1]);
            }
        }
    }
#endif

    int runW206Quad()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        quadCases();
#endif
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW206Quad);
}
GA2_END_DISC_NS
