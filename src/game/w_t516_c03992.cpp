// Gate an event-mode resource request on the saved-state flag.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x1faa18, mugen-1 0x213fc8, mugen-2 0x1fc4c0, eigou-1 0x220940, eigou-2 0x214d28; cluster C03992
void C03992(gptr<const int16_t> values, uint64_t skip)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame,0u,31u);
    if (skip == 0u) Game_RequestEventModeResource_C03976(values);
}
GA2_END_DISC_NS
