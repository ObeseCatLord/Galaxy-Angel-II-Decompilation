#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_n6_p.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x222e18, mugen-1 0x23c870, mugen-2 0x2248c8, eigou-1 0x249570, eigou-2 0x23d8e0; cluster C04554
// Copy four quadwords into the packet block and submit its preceding header.
void Axl_SubmitPacket64_C04554(::ga2::gptr<void> src)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    const uint32_t block = kData_SubmitBlock_7f8c20 + 0x90u;
    Sce_Copy64Bytes(::ga2::gptr<void>(block), src);
    (void)Axl_SubmitPacketCopy(::ga2::gptr<void>(block - 0x10u));
}
GA2_END_DISC_NS
