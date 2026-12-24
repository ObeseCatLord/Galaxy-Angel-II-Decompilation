#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
// orig zettai 0x0027b3d8, mugen-1 0x00296fd8, mugen-2 0x0027ce98, eigou-1 0x002a3d58, eigou-2 0x00298058; cluster C06050
// SDK symbol match: SetTLBEntry. The unsigned word test admits 13..47; the
// accepted path calls the adjacent syscall 0x56 leaf with all four registers.
int64_t SetTLBEntry(uint64_t index, uint64_t bits, uint64_t mode, uint64_t result)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const uint32_t offset = static_cast<uint32_t>(index) - 0xdu;
    if (offset >= 0x23u)
        return -1;
    auto &ctx = *::ga2::g_env.ctx;
    const uint64_t ra = w114::reg(w114::kRa);
    ::ga2::abi::setScalarReg(ctx.r[31], kAddr_SetTLBEntry + 0x24u);
    const int32_t value = RFU086_WaitEvnetFlag(index, bits, mode, result);
    ::ga2::abi::setScalarReg(ctx.r[31], ra);
    return value;
}
GA2_END_DISC_NS
