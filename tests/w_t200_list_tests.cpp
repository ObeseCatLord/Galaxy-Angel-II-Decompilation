// t200: the sorted display list insertion (C00548). The entry comes from the real CalcDisplayListBufferSize; the ring
// links are checked word by word.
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

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t197test;

    namespace
    {
        constexpr uint32_t kEntries200 = 0x00a00000u, kBlock200 = 0x00a10000u, kAllocator200 = 0x00a20000u,
                           kRenderer200 = 0x00a40000u, kChunk200 = 0x00dc0000u, kRing200 = 0x00a50000u,
                           kNode200 = 0x00a51000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kModes200 = 0x2da3c8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kModes200 = 0x2f6bd8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kModes200 = 0x2dbf48u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kModes200 = 0x304e58u;
#else
        constexpr uint32_t kModes200 = 0x2f7cd8u;
#endif

        // The display list pool with `free` (0 or 2) entries left, and what a creation asks of its callees.
        void seedPool200(uint32_t free)
        {
            openPacket();
            put32(kData_PacketState_t171 + 4u, kPacket);
            const uint32_t state = kData_Obj_Chunks_C04762;
            put32(state + 4u, kChunk200);
            put32(state + 8u, 100u);
            put32(kChunk200 + 8u, kChunk200 + 0x1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            put32(kData_AxlBss - 0x370u, kRenderer200);
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kRenderer200 + o, stubAddress(1));
            put32(kRenderer200 + 0x20u, kRoom);
            put32(kRenderer200 + 0x3cu, stubAddress(2));
            put32(kRenderer200 + 0x40u, stubAddress(3));
            put32(kData_Word_7fd7f8_t118, 3u);
            for (uint32_t i = 0; i < 8u; ++i)
            {
                put32(kData_Obj_PointTables_t190 + 0x30u + 4u * i, 1u);
                put32(kData_Obj_PointTables_t190 + 0x10u + 4u * i, 4u);
                put32(kModes200 + 4u * i, i == 2u ? 0x12u : 2u + i);
            }
            AxlFixedMemPool_Init(gptr<void>(kData_Obj_DisplayListPool_t197), kEntries200, 0x100u, 0x80u);
            while (get32(kData_Obj_DisplayListPool_t197 + 0xcu) > free)
                (void)AxlFixedMemPool_Alloc(gptr<void>(kData_Obj_DisplayListPool_t197));
            std::memset(mem(kEntries200), 0xa5, 0x100u);
            std::memset(mem(kBlock200), 0x5a, 0x1000u);
            if (free == 2u)
            {
                put32(kEntries200 + 0x80u, kEntries200); // the free list again after the fill: the last block first
                put32(kEntries200, 0u);
            }
            put32(kData_Ptr_DisplayListAlloc_t197, kAllocator200);
            put32(kAllocator200, 0x1234abcdu);
            put32(kAllocator200 + 4u, stubAddress(0));
            put32(kData_Word_DisplayListTag_t197, 0x44332211u);
            stubs().results[0] = {kBlock200};
            stubs().results[2] = {0x21u, 0x13u, 0x7u, 0x5u};
        }

        // head -> the nodes in order -> head
        void seedRing200(const std::vector<uint32_t> &values)
        {
            std::vector<uint32_t> ring{kRing200};
            for (uint32_t i = 0; i < values.size(); ++i)
            {
                ring.push_back(kNode200 + 0x40u * i);
                put32(kNode200 + 0x40u * i + 0xcu, values[i]);
            }
            for (uint32_t i = 0; i < ring.size(); ++i)
            {
                put32(ring[i], ring[(i + 1u) % ring.size()]);
                put32(ring[i] + 4u, ring[(i + ring.size() - 1u) % ring.size()]);
            }
        }

        void insertCases200(Env &env)
        {
            struct Case
            {
                std::vector<uint32_t> values;
                uint64_t value;
                uint32_t at; // the entry goes in front of this many nodes
            };
            const Case cases[] = {
                {{}, 5u, 0u},
                {{10u}, 5u, 0u},
                {{10u}, 10u, 1u},
                {{10u, 20u, 30u}, 5u, 0u},
                {{10u, 20u, 30u}, 25u, 2u},
                {{10u, 20u, 30u}, 20u, 2u},
                {{10u, 20u, 30u}, 40u, 3u},
                // the node word is sign-extended and compared unsigned
                {{10u, 0x80000000u}, 0x7fffffffu, 1u},
                {{10u, 0x80000000u}, 0xffffffff90000000ull, 2u},
                {{10u, 0x80000000u}, 0xffffffff7fffffffull, 1u},
                // upper bits of the value count in the comparison, the stored word is the lower half
                {{10u, 20u}, 0x100000005ull, 2u},
            };
            int index = 0;
            for (const Case &c : cases)
                for (const uint32_t free : {2u, 0u})
                {
                    const bool guest = (index++ & 1) == 0;
                    clearState();
                    stubs().reset();
                    fresh(env);
                    seedPool200(free);
                    seedRing200(c.values);
                    const uint32_t got = static_cast<uint32_t>(invoke<&Common_InsertSortedDisplayList_C00548>(
                        env, guest, kAddr_Common_InsertSortedDisplayList_C00548, gptr<void>(kRing200), int64_t{1},
                        int64_t{3}, gptr<const void>(0u), c.value));
                    const uint32_t entry = got;
                    GA2T_CHECK(free == 2u ? entry == kEntries200 + 0x80u : entry == 0u);
                    std::vector<uint32_t> want{kRing200};
                    for (uint32_t i = 0; i < c.values.size(); ++i)
                        want.push_back(kNode200 + 0x40u * i);
                    want.insert(want.begin() + 1 + c.at, entry);
                    GA2T_CHECK(get32(entry + 0xcu) == static_cast<uint32_t>(c.value));
                    for (uint32_t i = 0; i < want.size(); ++i)
                    {
                        const uint32_t next = want[(i + 1u) % want.size()];
                        const uint32_t previous = want[(i + want.size() - 1u) % want.size()];
                        const bool good = get32(want[i]) == next && get32(want[i] + 4u) == previous;
                        if (!good)
                            std::fprintf(stderr, "t200 ring case %d node %u: %x %x want %x %x\n", index, i,
                                         get32(want[i]), get32(want[i] + 4u), next, previous);
                        GA2T_CHECK(good);
                    }
                    if (free == 2u)
                        GA2T_CHECK(get32(entry + 0x28u) == kBlock200);
                }
        }
    }

    int runW200List()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        GA2T_CHECK(env.scope.runtime.registerFunction(kRoom, &roomHandler));
        insertCases200(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW200List);
}
GA2_END_DISC_NS
