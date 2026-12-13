#include "ga2gen.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x0026f700, mugen-1 0x0028b300, mugen-2 0x002711c0, eigou-1 0x00298080, eigou-2 0x0028c380; cluster C05766
// The registered SDK leaf calls numeric syscall 0x3e, then returns with a NOP delay slot.
::ga2::gptr<void> EndOfHeap()
{
    auto &env = ::ga2::g_env;
    auto &ctx = *env.ctx;
    ::ga2::abi::setScalarReg(ctx.r[3], 0x3eu);
    ctx.pc = kAddr_EndOfHeap + 8u;
    env.runtime->handleSyscall(env.rdram, &ctx);
    ctx.pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[31]));
    return ::ga2::gptr<void>(static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[2])));
}

GA2_END_DISC_NS
