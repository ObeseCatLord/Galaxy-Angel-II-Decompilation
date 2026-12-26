// orig zettai 0x1fa9f8, mugen-1 0x213fa8, mugen-2 0x1fc4a0, eigou-1 0x220920, eigou-2 0x214d08; cluster C03991
// Forward the output pointer to C03975 while preserving the saved return address.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;

void C03991(gptr<void> out)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    C03975(out);
}
GA2_END_DISC_NS
#endif
