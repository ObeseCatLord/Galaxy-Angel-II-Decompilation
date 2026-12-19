// t121: art-free test of CLODModel::vfn_1 (C01777), the deleting destructor. The heap release runs for real on the seeded heap
// of tests/w_t57_env.h, in the listing's order, on the same memory image (as tests/w_t77_tests.cpp does).
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t121.h"
#include "test_support.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        uint32_t read32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void restoreHeap121(const std::vector<uint8_t> &img)
        {
            std::memcpy(mem(kData_Heap_Default - 0x100u), img.data(), 0x300u);
            std::memcpy(mem(t57env::kBlock57), img.data() + 0x300u, img.size() - 0x300u);
        }
    }

    int runW121LodModelDelete()
    {
        const int before = counters().failures;
        using namespace t57env;
        // the vtable constants of the listing's lui / addiu pairs, per disc
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_CLODModelVtable == 0x2d0000u + 0x4ee8u && kData_Vtbl_ISLGModel_t121 == 0x2d0000u + 0x4fa0u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_CLODModelVtable == 0x2f0000u + 0x15e0u && kData_Vtbl_ISLGModel_t121 == 0x2f0000u + 0x1698u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_CLODModelVtable == 0x2d0000u + 0x6a30u && kData_Vtbl_ISLGModel_t121 == 0x2d0000u + 0x6ae8u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_CLODModelVtable == 0x300000u - 0x890u && kData_Vtbl_ISLGModel_t121 == 0x300000u - 0x7d8u);
#else
        GA2T_CHECK(kData_CLODModelVtable == 0x2f0000u + 0x26a0u && kData_Vtbl_ISLGModel_t121 == 0x2f0000u + 0x2758u);
#endif
        for (uint32_t flags : {0u, 1u, 2u, 3u, 0xfffffffeu, 0xffffffffu})
        {
            Env57 env;
            const uint32_t self = allocate57(0x40u).addr;
            std::memset(mem(self), 0x44, 0x40);
            std::memset(mem(self + 4u), 0, 4); // CLODModel::vfn_3 has nothing to release (the word at +4 is zero)
            const auto start = heapImage57();
            const auto selfStart = snapshot57(self, 0x40u);
            // the listing: [self] = CLODModel vtable; vfn_3 (nothing); [self] = ISLGModel vtable; C00060(self) when bit 0 is set
            uint64_t expectedResult = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kData_Vtbl_ISLGModel_t121)));
            std::memcpy(mem(self), &kData_Vtbl_ISLGModel_t121, 4);
            if (flags & 1u)
                expectedResult = C00060(gptr<void>(self));
            const auto expected = heapImage57();
            const auto selfExpected = snapshot57(self, 0x40u);
            restoreHeap121(start);
            std::memcpy(mem(self), selfStart.data(), selfStart.size());
            const uint64_t got = CLODModel_vfn_1(gptr<void>(self), flags);
            GA2T_CHECK(got == expectedResult);
            GA2T_CHECK(heapImage57() == expected);
            if (!(flags & 1u))
            {
                GA2T_CHECK(read32(self) == kData_Vtbl_ISLGModel_t121);
                GA2T_CHECK(read32(self + 4u) == 0u && read32(self + 8u) == 0x44444444u);
            }
            else
                GA2T_CHECK(heapImage57() != start);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW121LodModelDelete);
}
GA2_END_DISC_NS
