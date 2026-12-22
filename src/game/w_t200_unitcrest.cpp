// t200: CUnitCrest constructor and deleting destructor.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t200.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x17eab0, eigou-1 0x182930, eigou-2 0x17f5d0; cluster C01964
// CUnitCrest::CUnitCrest: the CUnit base, the three vtable words, +0xA80 = 3 and the cleared own words. On eigou-1 the
// own fields sit 0x100 higher.
void CUnitCrest_CUnitCrest(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    CUnit_CUnit(self);
    const uint32_t base = self.addr;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kShift = 0x100u;
#else
    constexpr uint32_t kShift = 0u;
#endif
    ::ga2::store<uint32_t>(base + 0x24u, kData_Vtbl_UnitCrestB_t200);
    ::ga2::store<uint32_t>(base + 0x8u, kData_Vtbl_UnitCrest_t200);
    ::ga2::store<uint32_t>(base + 0xa80u + kShift, 3u);
    ::ga2::store<uint32_t>(base + 0x2cu, kData_Vtbl_UnitCrestC_t200);
    for (const uint32_t offset : {0xa54u, 0xa58u, 0xa50u, 0xa5cu, 0xa60u, 0xa64u, 0xa68u, 0xa6cu, 0xa70u, 0xa74u,
                                  0xa78u, 0xa7cu, 0xa90u, 0xa94u, 0xa98u})
        ::ga2::store<uint32_t>(base + offset + kShift, 0u);
}
#endif

// orig zettai 0x173fe0, mugen-1 0x17eb40, mugen-2 0x175a80, eigou-1 0x1829c0, eigou-2 0x17f660; cluster C01965
// CUnitCrest::vfn_1: puts the three vtable words back, runs CUnit's vfn_1 without the release and, when bit 0 of
// `flags` is set, releases the object.
void CUnitCrest_vfn_1(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kRa);
        const uint32_t base = self.addr;
        ::ga2::store<uint32_t>(base + 0x8u, kData_Vtbl_UnitCrest_t200);
        ::ga2::store<uint32_t>(base + 0x24u, kData_Vtbl_UnitCrestB_t200);
        ::ga2::store<uint32_t>(base + 0x2cu, kData_Vtbl_UnitCrestC_t200);
        CUnit_vfn_1(self, 0u);
    }
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}

GA2_END_DISC_NS
