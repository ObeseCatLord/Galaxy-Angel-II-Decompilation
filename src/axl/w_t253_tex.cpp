// t253: reset the texture register state.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t161.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x00240238, mugen-1 0x00259ea0, mugen-2 0x00241ce8, eigou-1 0x00266ba0, eigou-2 0x0025af10; cluster C04954
// Clears the three words at +4, +0xc and +0x10, then submits zero texture registers with the flag set.
int32_t Axl_ResetTex2Regs_C04954()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const uint32_t state = kData_Obj_ClumpPlg_t161;
    ::ga2::store<uint32_t>(state + 0x10u, 0u);
    ::ga2::store<uint32_t>(state + 4u, 0u);
    ::ga2::store<uint32_t>(state + 0xcu, 0u);
    (void)Axl_SubmitTex2Regs_C04953(0u, 0u, 1u, 0.0f);
    return 1;
}
GA2_END_DISC_NS
