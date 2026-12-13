#include "ga2gen.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x26f650, mugen-1 0x28b250, mugen-2 0x271110, eigou-1 0x297fd0, eigou-2 0x28c2d0; cluster C05761
// The registered libkernel leaf sets v1, issues syscall 0x33 and returns from its JR at entry + 8.
int32_t WakeupThread(uint64_t id)
{
    auto &env = ::ga2::g_env;
    R5900Context &context = *env.ctx;
    const uint32_t entryPc = context.pc;
    ::ga2::abi::setScalarReg(context.r[4], id);
    ::ga2::abi::setScalarReg(context.r[3], 0x33u);
    context.pc = kAddr_WakeupThread + 8u;
    env.runtime->handleNativeSchedulerSyscall(
        env.rdram, &context, PS2Runtime::NativeSchedulerSyscall::WakeupThread);
    context.pc = entryPc;
    return static_cast<int32_t>(_mm_cvtsi128_si32(context.r[2]));
}

GA2_END_DISC_NS
