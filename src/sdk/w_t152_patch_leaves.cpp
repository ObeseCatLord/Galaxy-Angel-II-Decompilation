#include "ga2gen.h"

#include "w_t152_kernel_leaf.h"

// libkernel leaves (kernel patch helper calls): addiu v1, zero, N; syscall; jr ra.
// Arguments are whole 64-bit registers: the stub hands a0..a3 to the kernel untouched.

GA2_BEGIN_DISC_NS

// orig zettai 0x278e00, mugen-1 0x294a00, mugen-2 0x27a8c0, eigou-1 0x2a1780, eigou-2 0x295a80; cluster C05962
// Sce_Copy_C05962 (kernel call 0x5a); name: name of the port dispatcher's handler for this number.
int32_t Sce_Copy_C05962(uint64_t dest, uint64_t src, uint64_t size)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x5a, kAddr_Sce_Copy_C05962 + 8u, {dest, src, size}));
}

// orig zettai 0x279048, mugen-1 0x294c48, mugen-2 0x27ab08, eigou-1 0x2a19c8, eigou-2 0x295cc8; cluster C05971
// Sce_Copy_C05971 (kernel call 0x5a); name: name of the port dispatcher's handler for this number.
int32_t Sce_Copy_C05971(uint64_t dest, uint64_t src, uint64_t size)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x5a, kAddr_Sce_Copy_C05971 + 8u, {dest, src, size}));
}

// orig zettai 0x2791b8, mugen-1 0x294db8, mugen-2 0x27ac78, eigou-1 0x2a1b38, eigou-2 0x295e38; cluster C05976
// Sce_Copy_C05976 (kernel call 0x5a); name: name of the port dispatcher's handler for this number.
int32_t Sce_Copy_C05976(uint64_t dest, uint64_t src, uint64_t size)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x5a, kAddr_Sce_Copy_C05976 + 8u, {dest, src, size}));
}

// orig zettai 0x279468, mugen-1 0x295068, mugen-2 0x27af28, eigou-1 0x2a1de8, eigou-2 0x2960e8; cluster C05985
// Sce_Copy_C05985 (kernel call 0x5a); name: name of the port dispatcher's handler for this number.
int32_t Sce_Copy_C05985(uint64_t dest, uint64_t src, uint64_t size)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x5a, kAddr_Sce_Copy_C05985 + 8u, {dest, src, size}));
}

// orig zettai 0x27b278, mugen-1 0x296e78, mugen-2 0x27cd38, eigou-1 0x2a3bf8, eigou-2 0x297ef8; cluster C06044
// Sce_Copy_C06044 (kernel call 0x5a); name: name of the port dispatcher's handler for this number.
int32_t Sce_Copy_C06044(uint64_t dest, uint64_t src, uint64_t size)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x5a, kAddr_Sce_Copy_C06044 + 8u, {dest, src, size}));
}

// orig zettai 0x279090, mugen-1 0x294c90, mugen-2 0x27ab50, eigou-1 0x2a1a10, eigou-2 0x295d10; cluster C05973
// GetEntryAddress (kernel call 0x5b); name: name of the port dispatcher's handler for this number.
int32_t GetEntryAddress_C05973(uint64_t number)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x5b, kAddr_GetEntryAddress_C05973 + 8u, {number}));
}

// orig zettai 0x2794b0, mugen-1 0x2950b0, mugen-2 0x27af70, eigou-1 0x2a1e30, eigou-2 0x296130; cluster C05987
// GetEntryAddress (kernel call 0x5b); name: name of the port dispatcher's handler for this number.
int32_t GetEntryAddress_C05987(uint64_t number)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x5b, kAddr_GetEntryAddress_C05987 + 8u, {number}));
}

// orig zettai 0x27b2c0, mugen-1 0x296ec0, mugen-2 0x27cd80, eigou-1 0x2a3c40, eigou-2 0x297f40; cluster C06046
// GetEntryAddress (kernel call 0x5b); name: name of the port dispatcher's handler for this number.
int32_t GetEntryAddress_C06046(uint64_t number)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x5b, kAddr_GetEntryAddress_C06046 + 8u, {number}));
}

// orig zettai 0x279038, mugen-1 0x294c38, mugen-2 0x27aaf8, eigou-1 0x2a19b8, eigou-2 0x295cb8; cluster C05970
// SetSyscall (kernel call 0x74); name: SDK symbol database match (dossier name hint).
int32_t SetSyscall_C05970(uint64_t number, uint64_t handler)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x74, kAddr_SetSyscall_C05970 + 8u, {number, handler}));
}

// orig zettai 0x2791f8, mugen-1 0x294df8, mugen-2 0x27acb8, eigou-1 0x2a1b78, eigou-2 0x295e78; cluster C05978
// SetSyscall (kernel call 0x74); name: SDK symbol database match (dossier name hint).
int32_t SetSyscall_C05978(uint64_t number, uint64_t handler)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x74, kAddr_SetSyscall_C05978 + 8u, {number, handler}));
}

// orig zettai 0x279458, mugen-1 0x295058, mugen-2 0x27af18, eigou-1 0x2a1dd8, eigou-2 0x2960d8; cluster C05984
// SetSyscall (kernel call 0x74); name: SDK symbol database match (dossier name hint).
int32_t SetSyscall_C05984(uint64_t number, uint64_t handler)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x74, kAddr_SetSyscall_C05984 + 8u, {number, handler}));
}

// orig zettai 0x27b2d0, mugen-1 0x296ed0, mugen-2 0x27cd90, eigou-1 0x2a3c50, eigou-2 0x297f50; cluster C06047
// SetSyscall (kernel call 0x74); name: SDK symbol database match (dossier name hint).
int32_t SetSyscall_C06047(uint64_t number, uint64_t handler)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x74, kAddr_SetSyscall_C06047 + 8u, {number, handler}));
}

GA2_END_DISC_NS
