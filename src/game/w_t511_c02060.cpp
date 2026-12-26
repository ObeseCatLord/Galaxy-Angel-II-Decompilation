#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x179e88, mugen-1 0x184b80, mugen-2 0x17b928, eigou-1 0x188aa0, eigou-2 0x1856a0; cluster C02060
// CUnitOCKungFu update forwards its receiver and delta time to CUnitOldCrest.
void CUnitOCKungFu_vfn_2(::ga2::gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, 31u);
    CUnitOldCrest_vfn_2(self, dt);
}
GA2_END_DISC_NS
