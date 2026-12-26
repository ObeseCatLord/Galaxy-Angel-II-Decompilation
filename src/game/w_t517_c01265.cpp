// t517: route the state-owner global and incoming motion arguments to C04058.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t104.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

// orig zettai 0x149588, mugen-1 0x14c7f0, mugen-2 0x149df0, eigou-1 0x14dc90, eigou-2 0x14d408; cluster C01265
// Loads the state-owner pointer and forwards the incoming name and motion name to C04058.
void Game_CallC04058OnStateOwner_C01265(uint64_t unusedA0, gptr<const char> name, uint64_t motionName)
{
    (void)unusedA0;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    C04058(gptr<void>(load<uint32_t>(kData_Ptr_StateOwner_t104)), name, motionName);
}
GA2_END_DISC_NS
