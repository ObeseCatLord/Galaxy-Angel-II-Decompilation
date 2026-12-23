// t224: C00095, 128 tasks in random groups with random key masks, then the sweep and queue passes. The native is compared
// (all memory below the stacks) with the listing's callee sequence written out here, from the same seeded state.
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t197_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace task224
    {
        using namespace t197test;

        constexpr uint32_t kHeap = 0x00900000u;

        uint32_t table() { return get32(kData_Ptr_HandleTables_t105); }

        void seed(uint32_t randomSeed)
        {
            ::t36test::seedHeap(kData_Heap_Default, kHeap, 0x40000u);
            uint32_t x = randomSeed;
            for (uint32_t i = 0; i < 0x209u; ++i)
            {
                x = x * 1103515245u + 12345u;
                put32(kData_RandomState + 4u * i, x ^ (x >> 15u));
            }
            put32(kData_RandomIndex, 0x200u); // the state is mixed on the way
            const uint32_t block = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(block));
            put32(kData_Ptr_HandleTables_t105, block);
            // the third base's vtable: the pass over the queued objects calls its entry at +8
            putHalf(kData_Vtbl_TaskBaseThird_t185 + 8u, 0u);
            put32(kData_Vtbl_TaskBaseThird_t185 + 0xcu, stubAddress(0));
            // the task's vtable: queueing an object calls its entry at +0x18 (C00119)
            putHalf(kData_Vtbl_TaskBase_t185 + 0x18u, 0u);
            put32(kData_Vtbl_TaskBase_t185 + 0x1cu, stubAddress(1));
        }

        uint32_t model(uint32_t self)
        {
            constexpr uint32_t key = kScratch, sweep = kScratch + 0x10u, range = kScratch + 0x20u;
            put32(key + 4u, 0u);
            for (int round = 0; round < 0x20; ++round)
            {
                const int32_t mask = static_cast<int32_t>(Common_RandomNext31()) % 16;
                const int32_t group = static_cast<int32_t>(Common_RandomNext31()) % 4;
                put32(key, 0u);
                put32(key + 4u, 0u);
                for (uint32_t index = 0; index < 4u; ++index)
                {
                    if ((mask & (1 << index)) != 0)
                        put32(key, get32(key) | (1u << index));
                    const uint32_t task = C00059(0x48u).addr;
                    (void)Common_ConstructTaskBase_C00086(gptr<void>(task), static_cast<uint32_t>(group), 0u);
                    Common_UpdateKeyedObjectGroups_C00094(gptr<void>(task), gptr<const uint32_t>(key));
                }
            }
            Common_WalkTreesOfVector16_C00141(gptr<void>(self + 0x143cu));
            put32(sweep + 4u, 1u);
            put32(sweep, self);
            Common_SweepLinkRows_C06082(gptr<void>(self), gptr<void>(sweep), 0, 0x100);
            Common_QueueNodeListsInRange_C06101(gptr<void>(self), range, 0, 1);
            Common_DrainPendingList_C00085(gptr<void>(self));
            Common_WalkTreesOfVector16_C00141(gptr<void>(self + 0x143cu));
            Common_SweepLinkRows_C06082(gptr<void>(self), gptr<void>(sweep), 0, 0x100);
            return 1u;
        }

        void cases()
        {
            for (const bool guest : {false, true})
                for (const uint32_t randomSeed : {1u, 0x5eedu})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    uint32_t result = 0, expected = 1;
                    std::vector<uint64_t> objects, wanted;
                    uint32_t inGroups = 0;
                    const auto calls = [] {
                        std::vector<uint64_t> out;
                        for (const Seen &s : stubs().seen)
                        {
                            out.push_back(s.a0);
                            out.push_back(s.a1);
                        }
                        return out;
                    };
                    same(
                        env, [&] { seed(randomSeed); },
                        [&] {
                            result = static_cast<uint32_t>(invoke<&Common_SpawnRandomTasks_C00095>(
                                env, guest, kAddr_Common_SpawnRandomTasks_C00095, gptr<void>(table())));
                            objects = calls();
                            inGroups = 0;
                            for (uint32_t g = 0; g < 4u; ++g)
                                inGroups += get32(table() + 0x30u + 12u * g + 8u);
                        },
                        [&] {
                            expected = model(table());
                            wanted = calls();
                        },
                        __LINE__);
                    GA2T_CHECK(result == expected);
                    GA2T_CHECK(objects == wanted);
                    GA2T_CHECK(inGroups != 0u && inGroups <= 128u);
                }
        }
    }

    int runW224Task()
    {
        const int before = ::ga2test::counters().failures;
        task224::cases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW224Task);
} // namespace tests
GA2_END_DISC_NS
