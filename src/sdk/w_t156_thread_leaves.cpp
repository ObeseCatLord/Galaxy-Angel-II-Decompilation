#include "ga2gen.h"

#include <cstdint>
#include <initializer_list>

// libkernel leaves that can block, switch or end threads: addiu v1, zero, N; syscall; jr ra.
// The helpers stay in this file on purpose: thunkgen looks for the literal scheduler call in each source file to decide
// that its natives (and their callers) run on EE fibers.

GA2_BEGIN_DISC_NS

namespace
{
    // Arguments (whole registers) into a0.., the sign-extended ADDIU value into v1, pc at the leaf's `jr ra`
    // (entry + 8). Another thread may run inside the call; the fiber brings control back here.
    void enterScheduler(int32_t number, uint32_t continuation, std::initializer_list<uint64_t> args)
    {
        auto &env = ::ga2::g_env;
        R5900Context &context = *env.ctx;
        unsigned reg = 4;
        for (const uint64_t value : args)
            ::ga2::abi::setScalarReg(context.r[reg++], value);
        ::ga2::abi::setScalarReg(context.r[3], static_cast<uint64_t>(static_cast<int64_t>(number)));
        context.pc = continuation;
        env.runtime->handleNativeSchedulerSyscall(
            env.rdram, &context,
            static_cast<PS2Runtime::NativeSchedulerSyscall>(static_cast<uint32_t>(number)));
    }

    // A call that comes back: v0 as the kernel (or the thread that ended the wait) left it.
    int32_t schedulerLeaf(int32_t number, uint32_t continuation, std::initializer_list<uint64_t> args)
    {
        R5900Context &context = *::ga2::g_env.ctx;
        const uint32_t entryPc = context.pc;
        enterScheduler(number, continuation, args);
        context.pc = entryPc;
        return static_cast<int32_t>(_mm_cvtsi128_si32(context.r[2]));
    }
}

// orig zettai 0x26f640, mugen-1 0x28b240, mugen-2 0x271100, eigou-1 0x297fc0, eigou-2 0x28c2c0; cluster C05760
// SleepThread (kernel call 0x32); name: SDK symbol database match (dossier name hint).
int32_t SleepThread()
{
    return schedulerLeaf(0x32, kAddr_SleepThread + 8u, {});
}

// orig zettai 0x27b3c8, mugen-1 0x296fc8, mugen-2 0x27ce88, eigou-1 0x2a3d48, eigou-2 0x298048; cluster C06049
// Kernel call 0x56, the event flag wait; name: SDK symbol database match, spelling as there.
int32_t RFU086_WaitEvnetFlag(uint64_t ef, uint64_t bits, uint64_t mode, uint64_t result)
{
    return schedulerLeaf(0x56, kAddr_RFU086_WaitEvnetFlag + 8u, {ef, bits, mode, result});
}

// orig zettai 0x26f5b0, mugen-1 0x28b1b0, mugen-2 0x271070, eigou-1 0x297f30, eigou-2 0x28c230; cluster C05755
// ChangeThreadPriority (kernel call 0x29). The cluster's range also holds an unreferenced leaf (-0x2a) at +0x10.
int32_t ChangeThreadPriority(uint64_t id, uint64_t priority)
{
    return schedulerLeaf(0x29, kAddr_ChangeThreadPriority + 8u, {id, priority});
}

// orig zettai 0x26f5d0, mugen-1 0x28b1d0, mugen-2 0x271090, eigou-1 0x297f50, eigou-2 0x28c250; cluster C05756
// RotateThreadReadyQueue (kernel call 0x2b). The range also holds unreferenced leaves (-0x2c, 0x2d) at +0x10, +0x20.
int32_t RotateThreadReadyQueue(uint64_t priority)
{
    return schedulerLeaf(0x2b, kAddr_RotateThreadReadyQueue + 8u, {priority});
}

// orig zettai 0x26f690, mugen-1 0x28b290, mugen-2 0x271150, eigou-1 0x298010, eigou-2 0x28c310; cluster C05764
// SuspendThread (kernel call 0x37); name: SDK symbol database match (dossier name hint).
int32_t SuspendThread(uint64_t id)
{
    return schedulerLeaf(0x37, kAddr_SuspendThread + 8u, {id});
}

// orig zettai 0x26f6a0, mugen-1 0x28b2a0, mugen-2 0x271160, eigou-1 0x298020, eigou-2 0x28c320; cluster C05765
// _iSuspendThread (kernel call -0x38). The range also holds unreferenced leaves (0x39, -0x3a, 0x3b, 0x3c, 0x3d) every
// 0x10 bytes after it.
int32_t _iSuspendThread(uint64_t id)
{
    return schedulerLeaf(-0x38, kAddr__iSuspendThread + 8u, {id});
}

// orig zettai 0x26f540, mugen-1 0x28b140, mugen-2 0x271000, eigou-1 0x297ec0, eigou-2 0x28c1c0; cluster C05751
// _StartThread (kernel call 0x22); name: SDK symbol database match (dossier name hint).
int32_t _StartThread(uint64_t id, uint64_t arg)
{
    return schedulerLeaf(0x22, kAddr__StartThread + 8u, {id, arg});
}

// The three exit calls end the calling thread: the kernel does not come back (its fiber is aborted, which unwinds the
// frames above). Nothing may follow the call. Should it ever return, the function returns as the leaf's `jr ra` does.

// orig zettai 0x26f550, mugen-1 0x28b150, mugen-2 0x271010, eigou-1 0x297ed0, eigou-2 0x28c1d0; cluster C05752
// ExitThread (kernel call 0x23); name: SDK symbol database match (dossier name hint).
void ExitThread()
{
    enterScheduler(0x23, kAddr_ExitThread + 8u, {});
}

// orig zettai 0x26f560, mugen-1 0x28b160, mugen-2 0x271020, eigou-1 0x297ee0, eigou-2 0x28c1e0; cluster C05753
// ExitDeleteThread (kernel call 0x24); name: SDK symbol database match (dossier name hint).
void ExitDeleteThread()
{
    enterScheduler(0x24, kAddr_ExitDeleteThread + 8u, {});
}

// orig zettai 0x26f340, mugen-1 0x28af40, mugen-2 0x270e00, eigou-1 0x297cc0, eigou-2 0x28bfc0; cluster C05730
// _Exit (kernel call 0x04; the runtime serves it as ExitThread). The range also holds an unreferenced leaf (5) at +0x10.
void _Exit(uint64_t status)
{
    enterScheduler(0x04, kAddr__Exit + 8u, {status});
}

GA2_END_DISC_NS
