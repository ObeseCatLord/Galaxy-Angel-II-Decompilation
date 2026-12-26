// orig zettai 0x1fa9b8, mugen-1 0x213f68, mugen-2 0x1fc460, eigou-1 0x2208e0, eigou-2 0x214cc8; cluster C03989
// Forward the output pointer to C03975 while preserving the saved return address.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;

void C03989(gptr<void> out)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    C03975(out);
}
GA2_END_DISC_NS
#endif
