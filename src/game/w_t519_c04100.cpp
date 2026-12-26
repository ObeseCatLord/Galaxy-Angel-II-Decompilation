// orig zettai 0x2007a0, mugen-1 0x219e40, mugen-2 0x202248, eigou-1 0x226a40, eigou-2 0x21aeb0; cluster C04100
// Apply pending condition records once and clear the pending marker.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

void C04100(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t pending = load<uint32_t>(self.addr + 0x48u);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[2], static_cast<int32_t>(pending));
    if (pending == 0u)
        return;

    // This store is the jal delay slot and happens before C04092 runs.
    store<uint32_t>(self.addr + 0x48u, 0u);
    C04092(self);
}
GA2_END_DISC_NS
