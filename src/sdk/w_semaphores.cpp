#include "ga2gen.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x26f740, mugen-1 0x28b340, mugen-2 0x271200, eigou-1 0x2980c0, eigou-2 0x28c3c0; cluster C05769
// The registered libkernel leaf issues SignalSema (0x42) with its JR continuation at entry + 8.
int32_t SignalSema(uint64_t id)
{
    auto &env = ::ga2::g_env;
    R5900Context &context = *env.ctx;
    const uint32_t entryPc = context.pc;
    ::ga2::abi::setScalarReg(context.r[4], id);
    ::ga2::abi::setScalarReg(context.r[3], 0x42u);
    context.pc = kAddr_SignalSema + 8u;
    env.runtime->handleNativeSchedulerSyscall(env.rdram, &context,
                                              PS2Runtime::NativeSchedulerSyscall::SignalSema);
    context.pc = entryPc;
    return static_cast<int32_t>(_mm_cvtsi128_si32(context.r[2]));
}

// orig zettai 0x26f760, mugen-1 0x28b360, mugen-2 0x271220, eigou-1 0x2980e0, eigou-2 0x28c3e0; cluster C05771
// The registered libkernel leaf issues WaitSema (0x44) with its JR continuation at entry + 8.
int32_t WaitSema(uint64_t id)
{
    auto &env = ::ga2::g_env;
    R5900Context &context = *env.ctx;
    const uint32_t entryPc = context.pc;
    ::ga2::abi::setScalarReg(context.r[4], id);
    ::ga2::abi::setScalarReg(context.r[3], 0x44u);
    context.pc = kAddr_WaitSema + 8u;
    env.runtime->handleNativeSchedulerSyscall(env.rdram, &context,
                                              PS2Runtime::NativeSchedulerSyscall::WaitSema);
    context.pc = entryPc;
    return static_cast<int32_t>(_mm_cvtsi128_si32(context.r[2]));
}

// orig zettai 0x26f720, mugen-1 0x28b320, mugen-2 0x2711e0, eigou-1 0x2980a0, eigou-2 0x28c3a0; cluster C05767
// The raw leaf sets v1 to 0x40, issues the syscall, then continues at the jr ra at entry + 8.
int32_t CreateSema(uint64_t param)
{
    auto &env = ::ga2::g_env;
    R5900Context &context = *env.ctx;
    const uint32_t entryPc = context.pc;
    ::ga2::abi::setScalarReg(context.r[4], static_cast<int64_t>(param));
    ::ga2::abi::setScalarReg(context.r[3], 0x40);
    context.pc = kAddr_CreateSema + 8u;
    env.runtime->handleNativeSchedulerSyscall(env.rdram, &context,
                                              PS2Runtime::NativeSchedulerSyscall::CreateSema);
    context.pc = entryPc;
    return static_cast<int32_t>(_mm_cvtsi128_si32(context.r[2]));
}

// orig zettai 0x26f730, mugen-1 0x28b330, mugen-2 0x2711f0, eigou-1 0x2980b0, eigou-2 0x28c3b0; cluster C05768
// The raw leaf sets v1 to 0x41, issues the syscall, then continues at the jr ra at entry + 8.
int32_t DeleteSema(uint64_t id)
{
    auto &env = ::ga2::g_env;
    R5900Context &context = *env.ctx;
    const uint32_t entryPc = context.pc;
    ::ga2::abi::setScalarReg(context.r[4], static_cast<int64_t>(id));
    ::ga2::abi::setScalarReg(context.r[3], 0x41);
    context.pc = kAddr_DeleteSema + 8u;
    env.runtime->handleNativeSchedulerSyscall(env.rdram, &context,
                                              PS2Runtime::NativeSchedulerSyscall::DeleteSema);
    context.pc = entryPc;
    return static_cast<int32_t>(_mm_cvtsi128_si32(context.r[2]));
}

// orig zettai 0x26f750, mugen-1 0x28b350, mugen-2 0x271210, eigou-1 0x2980d0, eigou-2 0x28c3d0; cluster C05770
// ADDIU sign-extends -0x43 into v1; preserve that exact value for the interrupt-safe syscall dispatch.
int32_t iSignalSema(uint64_t id)
{
    auto &env = ::ga2::g_env;
    R5900Context &context = *env.ctx;
    const uint32_t entryPc = context.pc;
    ::ga2::abi::setScalarReg(context.r[4], static_cast<int64_t>(id));
    ::ga2::abi::setScalarReg(context.r[3], -0x43);
    context.pc = kAddr_iSignalSema + 8u;
    env.runtime->handleNativeSchedulerSyscall(env.rdram, &context,
                                              PS2Runtime::NativeSchedulerSyscall::ISignalSema);
    context.pc = entryPc;
    return static_cast<int32_t>(_mm_cvtsi128_si32(context.r[2]));
}

GA2_END_DISC_NS
