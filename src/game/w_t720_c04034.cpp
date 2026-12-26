#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
// orig zettai 0x1fc930, mugen-1 0x215ee0, mugen-2 0x1fe3d8, eigou-1 0x222858, eigou-2 0x216c40; cluster C04034
// Dispatch event type 2 with the payload following the 32-byte header.
void C04034(uint64_t, gptr<void> record, uint64_t skip, int64_t immediate)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame,0u,w114::kRa);
    C03982(2u,gptr<void>(record.addr+0x20u),skip,immediate);
}
GA2_END_DISC_NS
