// Interface callback installed by the adventure controller.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x1fee80, mugen-1 0x218520, mugen-2 0x200928, eigou-1 0x225120, eigou-2 0x219590; cluster C04066
// The callback receives the controller after the source object and event mode.
void Game_InterfaceEvent_C04066(::ga2::gptr<void> object, int64_t mode, ::ga2::gptr<void> controller)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame, 0, 31);
    C04051(controller, object, mode);
}
GA2_END_DISC_NS
