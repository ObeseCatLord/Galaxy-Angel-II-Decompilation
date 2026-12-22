#include "ga2gen.h"

#include "w_t152_kernel_leaf.h"

// libkernel leaves (thread, semaphore and system calls): addiu v1, zero, N; syscall; jr ra.
// Arguments are whole 64-bit registers: the stub hands a0..a3 to the kernel untouched.

GA2_BEGIN_DISC_NS

// orig zettai 0x26f520, mugen-1 0x28b120, mugen-2 0x270fe0, eigou-1 0x297ea0, eigou-2 0x28c1a0; cluster C05749
// CreateThread (kernel call 0x20); name: SDK symbol database match (dossier name hint).
int32_t CreateThread(uint64_t param)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x20, kAddr_CreateThread + 8u, {param}));
}

// orig zettai 0x26f530, mugen-1 0x28b130, mugen-2 0x270ff0, eigou-1 0x297eb0, eigou-2 0x28c1b0; cluster C05750
// DeleteThread (kernel call 0x21); name: SDK symbol database match (dossier name hint).
int32_t DeleteThread(uint64_t id)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x21, kAddr_DeleteThread + 8u, {id}));
}

#if !GA2_DISC_IS(EIGOU_2)
// orig zettai 0x26f570, mugen-1 0x28b170, mugen-2 0x271030, eigou-1 0x297ef0; cluster C05754
// TerminateThread (kernel call 0x25); name: SDK symbol database match (dossier name hint).
int32_t TerminateThread_C05754(uint64_t id)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x25, kAddr_TerminateThread_C05754 + 8u, {id}));
}
#endif

#if GA2_DISC_IS(EIGOU_2)
// orig eigou-2 0x28c1f0; cluster C07392
// TerminateThread (kernel call 0x25); name: SDK symbol database match (dossier name hint).
int32_t TerminateThread_C07392(uint64_t id)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x25, kAddr_TerminateThread_C07392 + 8u, {id}));
}
#endif

#if GA2_DISC_IS(EIGOU_2)
// orig eigou-2 0x28c200; cluster C07393
// iTerminateThread (kernel call -0x26); name: name of the port dispatcher's handler for this number.
int32_t iTerminateThread(uint64_t id)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(-0x26, kAddr_iTerminateThread + 8u, {id}));
}
#endif

// orig zettai 0x26f600, mugen-1 0x28b200, mugen-2 0x2710c0, eigou-1 0x297f80, eigou-2 0x28c280; cluster C05757
// iReleaseWaitThread (kernel call -0x2e); name: name of the port dispatcher's handler for this number.
int32_t iReleaseWaitThread(uint64_t id)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(-0x2e, kAddr_iReleaseWaitThread + 8u, {id}));
}

// orig zettai 0x26f620, mugen-1 0x28b220, mugen-2 0x2710e0, eigou-1 0x297fa0, eigou-2 0x28c2a0; cluster C05759
// ReferThreadStatus (kernel call 0x30); name: SDK symbol database match (dossier name hint).
int32_t ReferThreadStatus(uint64_t id, uint64_t info)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x30, kAddr_ReferThreadStatus + 8u, {id, info}));
}

// orig zettai 0x26f660, mugen-1 0x28b260, mugen-2 0x271120, eigou-1 0x297fe0, eigou-2 0x28c2e0; cluster C05762
// _iWakeupThread (kernel call -0x34); name: SDK symbol database match (dossier name hint).
int32_t _iWakeupThread(uint64_t id)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(-0x34, kAddr__iWakeupThread + 8u, {id}));
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x298000; cluster C05763
// iCancelWakeupThread (kernel call -0x36); name: name of the port dispatcher's handler for this number.
int32_t iCancelWakeupThread(uint64_t id)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(-0x36, kAddr_iCancelWakeupThread + 8u, {id}));
}
#endif

#if !GA2_DISC_IS(EIGOU_2)
// orig zettai 0x26f770, mugen-1 0x28b370, mugen-2 0x271230, eigou-1 0x2980f0; cluster C05772
// PollSema (kernel call 0x45); name: SDK symbol database match (dossier name hint).
int32_t PollSema_C05772(uint64_t id)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x45, kAddr_PollSema_C05772 + 8u, {id}));
}
#endif

#if GA2_DISC_IS(EIGOU_2)
// orig eigou-2 0x28c3f0; cluster C07394
// PollSema (kernel call 0x45); name: SDK symbol database match (dossier name hint).
int32_t PollSema_C07394(uint64_t id)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x45, kAddr_PollSema_C07394 + 8u, {id}));
}
#endif

#if GA2_DISC_IS(EIGOU_2)
// orig eigou-2 0x28c400; cluster C07395
// iPollSema (kernel call -0x46); name: name of the port dispatcher's handler for this number.
int32_t iPollSema(uint64_t id)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(-0x46, kAddr_iPollSema + 8u, {id}));
}
#endif

// orig zettai 0x26f7c0, mugen-1 0x28b3c0, mugen-2 0x271280, eigou-1 0x298140, eigou-2 0x28c440; cluster C05773
// SetOsdConfigParam (kernel call 0x4a); name: SDK symbol database match (dossier name hint).
int32_t SetOsdConfigParam(uint64_t param)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x4a, kAddr_SetOsdConfigParam + 8u, {param}));
}

// orig zettai 0x26f7d0, mugen-1 0x28b3d0, mugen-2 0x271290, eigou-1 0x298150, eigou-2 0x28c450; cluster C05774
// GetOsdConfigParam (kernel call 0x4b); name: SDK symbol database match (dossier name hint).
int32_t GetOsdConfigParam(uint64_t param)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x4b, kAddr_GetOsdConfigParam + 8u, {param}));
}

// orig zettai 0x26fb50, mugen-1 0x28b750, mugen-2 0x271610, eigou-1 0x2984d0, eigou-2 0x28c7d0; cluster C05790
// Deci2Call (kernel call 0x7c); name: SDK symbol database match (dossier name hint).
int32_t Deci2Call(uint64_t call, uint64_t param)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x7c, kAddr_Deci2Call + 8u, {call, param}));
}

// orig zettai 0x26f320, mugen-1 0x28af20, mugen-2 0x270de0, eigou-1 0x297ca0, eigou-2 0x28bfa0; cluster C05729
// SetGsCrt (kernel call 0x02); name: SDK symbol database match (dossier name hint).
int32_t SetGsCrt(uint64_t interlaced, uint64_t mode, uint64_t field)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x02, kAddr_SetGsCrt + 8u, {interlaced, mode, field}));
}

// orig zettai 0x26f360, mugen-1 0x28af60, mugen-2 0x270e20, eigou-1 0x297ce0, eigou-2 0x28bfe0; cluster C05731
// _LoadExecPS2 (kernel call 0x06); name: SDK symbol database match (dossier name hint).
int32_t _LoadExecPS2(uint64_t path, uint64_t argc, uint64_t argv)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x06, kAddr__LoadExecPS2 + 8u, {path, argc, argv}));
}

// orig zettai 0x26f370, mugen-1 0x28af70, mugen-2 0x270e30, eigou-1 0x297cf0, eigou-2 0x28bff0; cluster C05732
// ExecPS2 (kernel call 0x07); name: syscall 7 is ExecPS2 in the port's unimplemented-syscall notes.
int32_t ExecPS2(uint64_t entry, uint64_t gp, uint64_t argc, uint64_t argv)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x07, kAddr_ExecPS2 + 8u, {entry, gp, argc, argv}));
}

// orig zettai 0x26f3d0, mugen-1 0x28afd0, mugen-2 0x270e90, eigou-1 0x297d50, eigou-2 0x28c050; cluster C05733
// SetVTLBRefillHandler (kernel call 0x0d); name: SDK symbol database match (dossier name hint).
int32_t SetVTLBRefillHandler(uint64_t cause, uint64_t handler)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x0d, kAddr_SetVTLBRefillHandler + 8u, {cause, handler}));
}

// orig zettai 0x26f3e0, mugen-1 0x28afe0, mugen-2 0x270ea0, eigou-1 0x297d60, eigou-2 0x28c060; cluster C05734
// Sce_Syscall0E_C05734 (kernel call 0x0e); name: no SDK name; neutral name from the call number.
int32_t Sce_Syscall0E_C05734(uint64_t a0, uint64_t a1)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x0e, kAddr_Sce_Syscall0E_C05734 + 8u, {a0, a1}));
}

#if !GA2_DISC_IS(MUGEN_1)
// orig zettai 0x26f800, mugen-2 0x2712c0, eigou-1 0x298180, eigou-2 0x28c480; cluster C05775
// Sce_Syscall4E_C05775 (kernel call 0x4e); name: no SDK name; neutral name from the call number.
int32_t Sce_Syscall4E_C05775(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x4e, kAddr_Sce_Syscall4E_C05775 + 8u, {a0, a1, a2, a3}));
}
#endif

#if GA2_DISC_IS(MUGEN_1)
// orig mugen-1 0x28b400; cluster C07333
// Sce_Syscall4E_C07333 (kernel call 0x4e); name: no SDK name; neutral name from the call number.
int32_t Sce_Syscall4E_C07333(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x4e, kAddr_Sce_Syscall4E_C07333 + 8u, {a0, a1, a2, a3}));
}
#endif

#if GA2_DISC_IS(MUGEN_1)
// orig mugen-1 0x28b600; cluster C07336
// Sce_Syscall6C_C07336 (kernel call 0x6c); name: no SDK name; neutral name from the call number.
int32_t Sce_Syscall6C_C07336(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x6c, kAddr_Sce_Syscall6C_C07336 + 8u, {a0, a1, a2, a3}));
}
#endif

// orig zettai 0x26fb40, mugen-1 0x28b740, mugen-2 0x271600, eigou-1 0x2984c0, eigou-2 0x28c7c0; cluster C05789
// _ExecOSD (kernel call 0x7b); name: SDK symbol database match (dossier name hint).
int32_t _ExecOSD(uint64_t argc, uint64_t argv)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x7b, kAddr__ExecOSD + 8u, {argc, argv}));
}

// orig zettai 0x26fb80, mugen-1 0x28b780, mugen-2 0x271640, eigou-1 0x298500, eigou-2 0x28c800; cluster C05791
// GetMemorySize (kernel call 0x7f); name: SDK symbol database match (dossier name hint).
int32_t GetMemorySize()
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x7f, kAddr_GetMemorySize + 8u, {}));
}

// orig zettai 0x26fb90, mugen-1 0x28b790, mugen-2 0x271650, eigou-1 0x298510, eigou-2 0x28c810; cluster C05792
// _InitTLB (kernel call 0x82); name: SDK symbol database match (dossier name hint).
int32_t _InitTLB()
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x82, kAddr__InitTLB + 8u, {}));
}

GA2_END_DISC_NS
