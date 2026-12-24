// t241: deleting destructors (siblings of the t213 ones). Each stores the class vtables, runs the base destructor
// without the release and, when bit 0 of flags is set, releases the object (a tail call, after the frame).
// Frame 0x20: s0 +0, s1 +8, ra +0x10.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t213.h"
#include "ga2/data_addr_wave_t230.h"
#include "ga2/data_addr_wave_t241.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    template <class Base>
    uint64_t destroy241(gptr<void> self, uint32_t flags, uint32_t first, uint32_t second, uint32_t third, Base base)
    {
        uint64_t result;
        {
            ::ga2::GuestFrame frame(0x20u);
            w114::save(frame, 0x0u, w114::kS0);
            w114::save(frame, 0x8u, w114::kS1);
            w114::save(frame, 0x10u, w114::kRa);
            ::ga2::store<uint32_t>(self.addr + 8u, first);
            ::ga2::store<uint32_t>(self.addr + 0x24u, second);
            ::ga2::store<uint32_t>(self.addr + 0x2cu, third);
            result = base(self);
        }
        if ((flags & 1u) != 0u)
            return C00060(self);
        return result;
    }
    uint64_t taskBase241(gptr<void> self) { return CTaskBase_vfn_1(self, 0u); }
}

// orig zettai 0x0028a088, mugen-1 0x002a6330, mugen-2 0x0028bb98, eigou-1 0x002b40d0, eigou-2 0x002a73b0; cluster C06358
// CSLGCGManTask::vfn_1 (vtable name hint); the base is CObjBase.
uint64_t CSLGCGManTask_vfn_1(gptr<void> self, uint32_t flags)
{
    return destroy241(self, flags, kData_Vtbl_CgManTaskA_t241, kData_Vtbl_CgManTaskB_t241, kData_Vtbl_CgManTaskC_t241,
                      [](gptr<void> object) { return CObjBase_vfn_1(object, 0u); });
}

// orig zettai 0x00294960, mugen-1 0x002b0e10, mugen-2 0x00296470, eigou-1 0x002bee58, eigou-2 0x002b1e90; cluster C06594
// AdvMode::CRamblingObj::vfn_1 (vtable name hint).
uint64_t AdvMode_CRamblingObj_vfn_1(gptr<void> self, uint32_t flags)
{
    return destroy241(self, flags, kData_Vtbl_RamblingA_t213, kData_Vtbl_RamblingB_t213, kData_Vtbl_RamblingC_t213,
                      taskBase241);
}

// orig zettai 0x002960c0, mugen-1 0x002b2578, mugen-2 0x00297bd0, eigou-1 0x002c05c0, eigou-2 0x002b35f8; cluster C06619
// AdvMode::CDebugMenuBase::vfn_1 (vtable name hint). The tables are the ones w_t230 calls the CVarMenu base's.
uint64_t AdvMode_CDebugMenuBase_vfn_1(gptr<void> self, uint32_t flags)
{
    return destroy241(self, flags, kData_Vt_VarMenuBaseA_t230, kData_Vt_VarMenuBaseB_t230, kData_Vt_VarMenuBaseC_t230,
                      taskBase241);
}

// orig zettai 0x00296e80, mugen-1 0x002b3338, mugen-2 0x00298990, eigou-1 0x002c13a8, eigou-2 0x002b43b8; cluster C06633
// AdvMode::CRmbChara::vfn_1 (vtable name hint). It stores the CRamblingObj tables, as C06594 does.
uint64_t AdvMode_CRmbChara_vfn_1(gptr<void> self, uint32_t flags)
{
    return destroy241(self, flags, kData_Vtbl_RamblingA_t213, kData_Vtbl_RamblingB_t213, kData_Vtbl_RamblingC_t213,
                      taskBase241);
}
GA2_END_DISC_NS
