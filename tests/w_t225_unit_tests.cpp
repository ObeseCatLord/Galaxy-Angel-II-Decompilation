// t225 tests of CUnitEnemy's destructor (C02124): the native and the callee sequence of its listing from the same state.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t225.h"
#include "w_t181_support.h"
#include "w_t185_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t185test;

    namespace
    {
        constexpr uint32_t kHolder = 0x00600000u, kOwner225 = 0x00601000u, kSentinel225 = 0x00602000u,
                           kUnitSize = 0x1000u, kSnap225 = 0x01f00000u;

        void seedScene225()
        {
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
            t181test::seedDefaultHeap();
            put32(kData_Ptr_SceneHolder_t195, kHolder);
            put32(kData_Word_C01905, kHolder);
            put32(kHolder + 4u, kOwner225);
            put32(kOwner225 + 0x2cu, kSentinel225);
            put32(kSentinel225, kSentinel225);
            put32(kSentinel225 + 4u, kSentinel225);
        }

        void destroyCases225(Env &env)
        {
            // handles: eigou-1 only (which of +0xc8c / +0xc90 holds one, and whether the tables exist yet)
            for (const uint32_t flags : {0u, 1u, 2u})
                for (const uint32_t handles : {0u, 1u, 2u, 3u})
                    for (const bool tables : {true, false})
                    {
                        uint32_t self = 0u, taken = 0u, empty = 0u;
                        const auto seed = [&] {
                            clearArena();
                            stubs().reset();
                            env.prepare();
                            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
#ifdef runNative
                            ::origcheck::readOnlyData();
#endif
                            seedScene225();
                            empty = t181test::heapUsed();
                            self = t181test::heapTake(kUnitSize);
                            std::memset(mem(self), 0, kUnitSize);
                            env.prepare();
                            (void)Common_ConstructTaskBase_C00086(gptr<void>(self), 0x81u, 0u);
                            taken = t181test::heapUsed();
#if GA2_DISC_IS(EIGOU_1)
                            put32(kData_Word_NullHandle_t225, 0x0badc0deu);
                            put32(kData_Ptr_HandleTables_t225, tables ? 0x00700000u : 0u);
                            put32(self + 0xc8cu, (handles & 1u) != 0u ? 1u : 0x0badc0deu);
                            put32(self + 0xc90u, (handles & 2u) != 0u ? 2u : 0x0badc0deu);
#endif
                            env.prepare();
                        };
                        seed();
                        CUnitEnemy_vfn_1(gptr<void>(self), flags);
                        GA2T_CHECK(env.preserved());
                        const std::vector<uint8_t> got(mem(0), mem(0) + kSnap225);
                        if ((flags & 1u) == 0u)
                        {
                            // without the handle tables the destructor chain creates them (the base class releases handles too)
                            GA2T_CHECK(t181test::heapUsed() <= taken || !tables);
#if GA2_DISC_IS(EIGOU_1)
                            GA2T_CHECK(get32(self + 0xc8cu) == 0x0badc0deu && get32(self + 0xc90u) == 0x0badc0deu);
#endif
                        }
                        seed();
                        put32(self + 8u, kData_Vtbl_EnemyA_t225);
                        put32(self + 0x24u, kData_Vtbl_EnemyB_t225);
                        put32(self + 0x2cu, kData_Vtbl_EnemyC_t225);
#if GA2_DISC_IS(EIGOU_1)
                        for (const uint32_t offset : {0xc8cu, 0xc90u})
                        {
                            uint32_t handle = get32(self + offset);
                            if (handle == get32(kData_Word_NullHandle_t225))
                                continue;
                            uint32_t pointer = get32(kData_Ptr_HandleTables_t225);
                            if (pointer == 0u)
                            {
                                pointer = C00059(0x144cu).addr;
                                Common_InitRaHandleTables_C00077(gptr<void>(pointer));
                                put32(kData_Ptr_HandleTables_t225, pointer);
                            }
                            Common_QueueTreeOfHandle_C00102(static_cast<uint64_t>(pointer), handle);
                            put32(self + offset, get32(kData_Word_NullHandle_t225));
                        }
#endif
                        CUnit_vfn_1(gptr<void>(self), 0u);
                        if ((flags & 1u) != 0u)
                            (void)C00060(gptr<void>(self));
                        size_t i = 0;
                        while (i < kSnap225 && got[i] == mem(0)[i])
                            ++i;
                        GA2T_CHECK(i == kSnap225);
                        if (i != kSnap225)
                            std::fprintf(stderr, "t225 unit: first difference at %zx: got %02x want %02x\n", i, got[i],
                                         mem(0)[i]);
                        (void)empty;
                        if (flags == 0u && handles == 0u && tables)
                            GA2T_CHECK(get32(self + 8u) != 0u);
                    }
        }
    }

    int runW225Unit()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        destroyCases225(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW225Unit);
}
GA2_END_DISC_NS
