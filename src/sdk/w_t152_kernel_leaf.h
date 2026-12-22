#pragma once
// The body shared by the t152 libkernel leaves: `addiu v1, zero, N; syscall; jr ra`.
// Include after ga2gen.h.

#include <cstdint>
#include <initializer_list>

namespace ga2::t152
{
    // Loads the typed arguments into a0.. and N (sign-extended, as ADDIU leaves it) into v1, then enters the kernel
    // with pc at the leaf's `jr ra` (entry + 8). Returns the whole of v0 as the kernel left it. Only for calls that
    // never switch threads.
    inline uint64_t kernelLeaf(int32_t number, uint32_t continuation, std::initializer_list<uint64_t> args)
    {
        auto &env = ::ga2::g_env;
        R5900Context &context = *env.ctx;
        const uint32_t entryPc = context.pc;
        unsigned index = 0;
        for (const uint64_t value : args)
            ::ga2::abi::setIntReg(&context, index++, value);
        ::ga2::abi::setScalarReg(context.r[3], static_cast<uint64_t>(static_cast<int64_t>(number)));
        context.pc = continuation;
        env.runtime->handleSyscall(env.rdram, &context);
        context.pc = entryPc;
        return static_cast<uint64_t>(_mm_cvtsi128_si64(context.r[2]));
    }
}
