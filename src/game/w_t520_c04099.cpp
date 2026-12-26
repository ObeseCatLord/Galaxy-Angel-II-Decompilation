// orig zettai 0x200760, mugen-1 0x219e00, mugen-2 0x202208, eigou-1 0x226a00, eigou-2 0x21ae70; cluster C04099
// Evaluate pending condition records once and set the completion marker.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

void C04099(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t complete = load<uint32_t>(self.addr + 0x48u);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[2], static_cast<int32_t>(complete));
    if (complete != 0u)
        return;

    // The jal delay slot sets v0; C04091 is void and leaves this marker value
    // available for the following store in the listing.
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[2], 1u);
    C04091(self);
    store<uint32_t>(self.addr + 0x48u, 1u);
}
GA2_END_DISC_NS
