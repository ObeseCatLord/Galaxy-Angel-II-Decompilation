#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t119.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x1565c0, mugen-1 0x15c250, mugen-2 0x158058, eigou-1 0x15e2b8, eigou-2 0x15cc80; cluster C01469
// Release the existing word at +0x160 when present, then load and store the replacement model.
void C01469(gptr<void> self, gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,w114::kS0); w114::save(frame,0x08u,w114::kS1); w114::save(frame,0x10u,w114::kRa);
    if(::ga2::load<uint32_t>(self.addr+0x160u)!=0u) Game_ReleaseWord160_C01470(self);
    const uint32_t holder=::ga2::load<uint32_t>(kData_Ptr_2b6640_t119);
    const gptr<void> model=C00419(gptr<void>(::ga2::load<uint32_t>(holder+4u)),path,0u);
    ::ga2::store<uint32_t>(self.addr+0x160u,model.addr);
}
GA2_END_DISC_NS
