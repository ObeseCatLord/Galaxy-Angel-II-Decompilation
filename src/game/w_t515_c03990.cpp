// Gate an event-mode resource request on the saved-state flag.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x1fa9d8, mugen-1 0x213f88, mugen-2 0x1fc480, eigou-1 0x220900, eigou-2 0x214ce8; cluster C03990
void C03990(gptr<const int16_t> values, uint64_t skip)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame,0u,31u);
    if (skip == 0u) Game_RequestEventModeResource_C03976(values);
}
GA2_END_DISC_NS
