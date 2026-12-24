#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x262110, mugen-1 0x27dd18, mugen-2 0x263bc0, eigou-1 0x28aa98, eigou-2 0x27ed88; cluster C05559
// Allocate the registration record and tail dispatch with guest argument registers set.
void Libgcc_RegisterFrame_C05559(uint64_t frameInfo)
{
    gptr<void> node;
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kS0);
        w114::save(frame, 8u, w114::kRa);
        node = Libc_Malloc(0x18u);
    }
    auto *ctx = ::ga2::g_env.ctx;
    ::ga2::abi::setScalarReg(ctx->r[4], frameInfo);
    ::ga2::abi::setScalarReg(ctx->r[5], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(node.addr))));
    Libgcc_RegisterFrameInfoTable(gptr<const void>(static_cast<uint32_t>(frameInfo)), node);
}

GA2_END_DISC_NS
