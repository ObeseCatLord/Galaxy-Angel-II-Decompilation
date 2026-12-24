// CUnitOldCrest virtual update forwards to its base class.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
GA2_BEGIN_DISC_NS
// orig zettai 0x176e80, mugen-1 0x181a60, mugen-2 0x178920, eigou-1 0x185970, eigou-2 0x182580; cluster C02008
void CUnitOldCrest_vfn_2(::ga2::gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,31);
    CUnitCrest_vfn_2(self,dt);
}
GA2_END_DISC_NS
