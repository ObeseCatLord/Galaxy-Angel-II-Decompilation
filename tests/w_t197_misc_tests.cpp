// t197: the static clear calls, the CG and background releases and the model matrix normalisation.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t124.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t197.h"
#include "w_t197_support.h"

#include <cmath>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t197test;

    namespace
    {
        constexpr uint32_t kObj197 = 0x00600000u, kList = 0x00601000u, kSentinel = 0x00602000u, kNodes = 0x00700000u,
                           kRecords = 0x00710000u, kHeap = 0x00800000u, kModel = 0x00610000u;

        template <auto Fn>
        void staticClear197(Env &env, uint32_t entry, uint32_t word)
        {
            const uint64_t values[] = {0u, 1u, 0xffffu, 0x1ffffu, 0x100000001ull, 0xffffffff0000ffffull};
            int index = 0;
            for (const uint64_t initialize : values)
                for (const uint64_t priority : values)
                {
                    put32(word, 0x12345678u);
                    put32(word + 4u, 0x9abcdef0u);
                    fresh(env);
                    invoke<Fn>(env, (index++ & 1) == 0, entry, initialize, priority);
                    GA2T_CHECK(get32(word) == (initialize == 1u && priority == 0xffffu ? 0u : 0x12345678u));
                    GA2T_CHECK(get32(word + 4u) == 0x9abcdef0u);
                }
        }

        void putNode197(uint32_t node, uint32_t next, uint32_t previous)
        {
            put32(node, next);
            put32(node + 4u, previous);
            put32(node + 8u, 3u); // a kind with nothing to release
        }
        // nodes 0..n-1 linked in a ring with the sentinel
        void seedNodes197(uint32_t n)
        {
            const uint32_t pool = kData_Pool_CgNodes_t173;
            put32(pool, kNodes);
            put32(pool + 4u, 0x40u);
            put32(pool + 8u, 64u);
            put32(pool + 0xcu, 0u);
            put32(pool + 0x10u, 0u);
            uint32_t previous = kSentinel;
            for (uint32_t i = 0; i < n; ++i)
            {
                const uint32_t node = kNodes + 0x40u * i;
                putNode197(node, i + 1u < n ? node + 0x40u : kSentinel, previous);
                previous = node;
            }
            put32(kSentinel, n != 0u ? kNodes : kSentinel);
            put32(kSentinel + 4u, previous);
        }
        uint32_t node197(uint32_t i) { return kNodes + 0x40u * i; }

        // ------------------------------------------------------------------------------------------ C03423
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSlots = 0x80u, kGroups = 5u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kSlots = 0x70u, kGroups = 3u;
#else
        constexpr uint32_t kSlots = 0x68u, kGroups = 3u;
#endif

        // Record i of slot i: bit 0 of `mask` a node, bits 1 and 2 the panels; slots whose bit of `empty` is set stay 0.
        std::array<uint32_t, 30> seedSlots197(uint32_t empty)
        {
            std::array<uint32_t, 30> panels{};
            seedHeap(kData_Heap_Default, kHeap, 0x10000u);
            seedNodes197(12u);
            const uint32_t pool = kData_Obj_CgSlotPool_t197;
            put32(pool, kRecords);
            put32(pool + 4u, 0x40u);
            put32(pool + 8u, 16u);
            put32(pool + 0xcu, 0u);
            put32(pool + 0x10u, 0u);
            std::memset(mem(kObj197), 0, 0x200u);
            for (uint32_t i = 0; i < 2u * kGroups; ++i)
            {
                if ((empty & (1u << i)) != 0u)
                    continue;
                const uint32_t record = kRecords + 0x40u * i, mask = i % 8u;
                put32(kObj197 + kSlots + 8u * (i / 2u) + 4u * (i % 2u), record);
                put32(record + 4u, kList);
                if ((mask & 1u) != 0u)
                    put32(record + 0x18u, node197(i));
                for (uint32_t p = 0; p < 2u; ++p)
                    if ((mask & (2u << p)) != 0u)
                    {
                        const uint32_t panel = C00059(0x80u).addr;
                        std::memset(mem(panel), 0, 0x80u);
                        put32(record + 0x10u + 4u * p, panel);
                        panels[2u * i + p] = panel;
                    }
            }
            return panels;
        }

        void releaseSlots197(Env &env)
        {
            const uint32_t masks[] = {0u, 0x3ffu, 0x2u, 0x15u, 0x2au};
            int index = 0;
            for (const uint32_t empty : masks)
            {
                const bool guest = (index++ & 1) == 0;
                same(env, [&] { (void)seedSlots197(empty); },
                     [&] {
                         invoke<&Common_ReleaseCgSlots_C03423>(env, guest, kAddr_Common_ReleaseCgSlots_C03423,
                                                              gptr<void>(kObj197));
                     },
                     [&] {
                         for (uint32_t i = 0; i < 2u * kGroups; ++i)
                         {
                             const uint32_t slot = kObj197 + kSlots + 8u * (i / 2u) + 4u * (i % 2u);
                             const uint32_t record = get32(slot);
                             if (record == 0u)
                                 continue;
                             if (get32(record + 0x18u) != 0u)
                                 Common_ReleaseCgNode_C00549(gptr<void>(kList), gptr<void>(get32(record + 0x18u)));
                             if (get32(record + 0x10u) != 0u)
                                 Game_DestroyPanel_C03311(gptr<void>(get32(record + 0x10u)), 3u);
                             if (get32(record + 0x14u) != 0u)
                                 Game_DestroyPanel_C03311(gptr<void>(get32(record + 0x14u)), 3u);
                             put32(record + 0x10u, 0u);
                             put32(record + 0x14u, 0u);
                             put32(record + 0x18u, 0u);
                             AxlFixedMemPool_Free(gptr<void>(kData_Obj_CgSlotPool_t197), gptr<void>(record));
                             put32(slot, 0u);
                         }
                     },
                     __LINE__);
                if (empty == 0u)
                {
                    // every record went back to the pool, the last first in the list
                    GA2T_CHECK(get32(kData_Obj_CgSlotPool_t197 + 0xcu) == 2u * kGroups);
                    GA2T_CHECK(get32(kData_Obj_CgSlotPool_t197 + 0x10u) == kRecords + 0x40u * (2u * kGroups - 1u));
                }
            }
        }

        // ------------------------------------------------------------------------------------------ C03370
        void releaseBg197(Env &env)
        {
            const uint32_t offsets[] = {0x90u, 0x50u, 0x54u, 0xccu, 0xd0u};
            int index = 0;
            for (uint32_t mask = 0; mask < 32u; ++mask)
            {
                const auto seed = [&] {
                    seedNodes197(5u);
                    std::memset(mem(kObj197), 0, 0x200u);
                    put32(kObj197 + 0x4cu, kList);
                    put32(kData_Word_C03348_Count_t124, 0u);
                    for (uint32_t i = 0; i < 5u; ++i)
                        if ((mask & (1u << i)) != 0u)
                            put32(kObj197 + offsets[i], node197(i));
                };
                const bool guest = (index++ & 1) == 0;
                same(env, seed,
                     [&] {
                         invoke<&Game_ReleaseBgModels_C03370>(env, guest, kAddr_Game_ReleaseBgModels_C03370,
                                                              gptr<void>(kObj197));
                     },
                     [&] {
                         Game_DeleteBgModelPair_C03400(gptr<void>(kObj197));
                         for (uint32_t i = 0; i < 5u; ++i)
                             if ((mask & (1u << i)) != 0u)
                             {
                                 Common_ReleaseCgNode_C00549(gptr<void>(kList), gptr<void>(node197(i)));
                                 put32(kObj197 + offsets[i], 0u);
                             }
                         Game_ReleaseEntryTable_C03348();
                     },
                     __LINE__);
                GA2T_CHECK(get32(kData_Pool_CgNodes_t173 + 0xcu) == static_cast<uint32_t>(__builtin_popcount(mask)));
            }
        }

        // ------------------------------------------------------------------------------------------ C03051
        void modelMatrix197(Env &env)
        {
            const float rows[][4][4] = {
                {{3.0f, 4.0f, 0.0f, 9.0f}, {0.0f, -2.0f, 0.0f, 8.0f}, {1.0f, 2.0f, 3.0f, 7.0f}, {5.0f, 6.0f, 7.0f, 8.0f}},
                {{0.0f, 0.0f, 0.0f, 1.0f}, {1e-20f, 1e-20f, 0.0f, 0.0f}, {-7.5f, 0.25f, 100.0f, 0.0f}, {-1.0f, -2.0f, -3.0f, -4.0f}},
            };
            int index = 0;
            for (const auto &matrix : rows)
                for (const uint32_t flag : {0u, 1u, 7u})
                {
                    const auto seed = [&] {
                        std::memset(mem(kObj197), 0, 0x200u);
                        std::memset(mem(kModel), 0, 0x200u);
                        put32(kObj197 + 0x54u, kModel);
                        put32(kModel + 0xd0u, flag);
                        for (uint32_t r = 0; r < 4u; ++r)
                            for (uint32_t c = 0; c < 4u; ++c)
                                putF(kObj197 + 0x60u + 16u * r + 4u * c, matrix[r][c]);
                    };
                    const bool guest = (index++ & 1) == 0;
                    same(env, seed,
                         [&] {
                             invoke<&Common_UpdateModelMatrix_C03051>(env, guest, kAddr_Common_UpdateModelMatrix_C03051,
                                                                      gptr<void>(kObj197), 0.5f);
                         },
                         [&] {
                             if (flag == 0u)
                                 put32(kModel + 0xd0u, 1u);
                             for (uint32_t r = 0; r < 3u; ++r)
                             {
                                 const float x = matrix[r][0], y = matrix[r][1], z = matrix[r][2];
                                 const float length = std::sqrt(x * x + y * y + z * z);
                                 const float q = length != 0.0f ? 1.0f / length : 3.402823466e+38f;
                                 putF(kObj197 + 0x60u + 16u * r, x * q);
                                 putF(kObj197 + 0x64u + 16u * r, y * q);
                                 putF(kObj197 + 0x68u + 16u * r, z * q);
                                 put32(kObj197 + 0x6cu + 16u * r, 0u);
                             }
                             std::memcpy(mem(kModel + 0x90u), mem(kObj197 + 0x60u), 0x40u);
                             Common_UpdateModelMotion_C00398(gptr<void>(kModel), 0.5f);
                         },
                         __LINE__);
                }
            // the first row by hand: (3, 4, 0) has length 5
            GA2T_CHECK(true);
            clearArena();
            fresh(env);
            put32(kObj197 + 0x54u, kModel);
            putF(kObj197 + 0x60u, 3.0f);
            putF(kObj197 + 0x64u, 4.0f);
            Common_UpdateModelMatrix_C03051(gptr<void>(kObj197), 0.0f);
            GA2T_CHECK(getF(kObj197 + 0x60u) == 3.0f * (1.0f / 5.0f) && getF(kObj197 + 0x64u) == 4.0f * (1.0f / 5.0f));
            GA2T_CHECK(getF(kModel + 0x90u) == getF(kObj197 + 0x60u) && get32(kModel + 0xd0u) == 1u);
        }
    }

    int runW197Misc()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        clearArena();
        staticClear197<&Common_StaticClear_C02648>(env, kAddr_Common_StaticClear_C02648, kData_Word_DebugDrawA_t197);
        staticClear197<&Common_StaticClear_C02687>(env, kAddr_Common_StaticClear_C02687, kData_Word_DebugDrawB_t197);
        staticClear197<&Common_StaticClear_C02768>(env, kAddr_Common_StaticClear_C02768, kData_Word_DebugDrawC_t197);
        releaseSlots197(env);
        releaseBg197(env);
        modelMatrix197(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW197Misc);
}
GA2_END_DISC_NS
