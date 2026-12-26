#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t104.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
#if GA2_DISC_IS(EIGOU_2)
// orig eigou-2 0x219360; cluster C07373
// Reset the adventure state and select post-effect key 3, index 0.
void C07373(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0, 31);
    C04045(self);
    (void)Game_SelectPostEffect_C04044(gptr<void>(::ga2::load<uint32_t>(kData_Ptr_StateOwner_t104)), 0, 3, 0);
}
#endif
GA2_END_DISC_NS
