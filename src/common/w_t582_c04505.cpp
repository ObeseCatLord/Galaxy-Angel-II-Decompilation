#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x220878, mugen-1 0x23a298, mugen-2 0x222328, eigou-1 0x246f98, eigou-2 0x23b308; cluster C04505
// Tail-call the ASN VM with the wrapper's zero mode argument.
int32_t C04505(gptr<void> self)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame,0u,w114::kRa);
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[5],0u);
    }
    return C04494(self);
}
GA2_END_DISC_NS
