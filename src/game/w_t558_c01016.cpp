#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x13c458, mugen-1 0x13d540, mugen-2 0x13cff0, eigou-1 0x13d210, eigou-2 0x13e3c8; cluster C01016
// Entry thunk: restore its temporary RA frame and tail-enter the disc-local C01003 with the original arguments intact.
void C01016(gptr<void> self, gptr<::ga2::types::CIdxRead> reader)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame,0u,w114::kRa);
    }
    C01003(self, reader);
}
GA2_END_DISC_NS
