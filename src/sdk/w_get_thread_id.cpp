#include "ga2gen.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x26f610, mugen-1 0x28b210, mugen-2 0x2710d0, eigou-1 0x297f90, eigou-2 0x28c290; cluster C05758
// The SDK's GetThreadId leaf reads the scheduler's current thread via syscall 0x2f.
int32_t GetThreadId()
{
    auto &env = ::ga2::g_env;
    R5900Context &context = *env.ctx;
    const uint32_t entryPc = context.pc;
    ::ga2::abi::setScalarReg(context.r[3], 0x2fu);
    context.pc = kAddr_GetThreadId + 8u;
    env.runtime->handleSyscall(env.rdram, &context);
    context.pc = entryPc;
    return static_cast<int32_t>(_mm_cvtsi128_si32(context.r[2]));
}

GA2_END_DISC_NS
