#include "ga2gen.h"

#include "w_t152_kernel_leaf.h"

// libkernel leaves (interrupt and DMA channel calls): addiu v1, zero, N; syscall; jr ra.
// Arguments are whole 64-bit registers: the stub hands a0..a3 to the kernel untouched.

GA2_BEGIN_DISC_NS

// orig zettai 0x26f400, mugen-1 0x28b000, mugen-2 0x270ec0, eigou-1 0x297d80, eigou-2 0x28c080; cluster C05735
// AddIntcHandler (kernel call 0x10); name: SDK symbol database match (dossier name hint).
int32_t AddIntcHandler(uint64_t cause, uint64_t handler, uint64_t next)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x10, kAddr_AddIntcHandler + 8u, {cause, handler, next}));
}

// orig zettai 0x26f410, mugen-1 0x28b010, mugen-2 0x270ed0, eigou-1 0x297d90, eigou-2 0x28c090; cluster C05736
// AddIntcHandler2 (kernel call 0x10); name: libkernel address order; callers set a3.
int32_t AddIntcHandler2(uint64_t cause, uint64_t handler, uint64_t next, uint64_t arg)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x10, kAddr_AddIntcHandler2 + 8u, {cause, handler, next, arg}));
}

// orig zettai 0x26f420, mugen-1 0x28b020, mugen-2 0x270ee0, eigou-1 0x297da0, eigou-2 0x28c0a0; cluster C05737
// RemoveIntcHandler (kernel call 0x11); name: SDK symbol database match (dossier name hint).
int32_t RemoveIntcHandler(uint64_t cause, uint64_t id)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x11, kAddr_RemoveIntcHandler + 8u, {cause, id}));
}

// orig zettai 0x26f430, mugen-1 0x28b030, mugen-2 0x270ef0, eigou-1 0x297db0, eigou-2 0x28c0b0; cluster C05738
// AddDmacHandler (kernel call 0x12); name: SDK symbol database match (dossier name hint).
int32_t AddDmacHandler(uint64_t channel, uint64_t handler, uint64_t next)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x12, kAddr_AddDmacHandler + 8u, {channel, handler, next}));
}

// orig zettai 0x26f440, mugen-1 0x28b040, mugen-2 0x270f00, eigou-1 0x297dc0, eigou-2 0x28c0c0; cluster C05739
// AddDmacHandler2 (kernel call 0x12); name: libkernel address order; callers set a3.
int32_t AddDmacHandler2(uint64_t channel, uint64_t handler, uint64_t next, uint64_t arg)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x12, kAddr_AddDmacHandler2 + 8u, {channel, handler, next, arg}));
}

// orig zettai 0x26f450, mugen-1 0x28b050, mugen-2 0x270f10, eigou-1 0x297dd0, eigou-2 0x28c0d0; cluster C05740
// RemoveDmacHandler (kernel call 0x13); name: SDK symbol database match (dossier name hint).
int32_t RemoveDmacHandler(uint64_t channel, uint64_t id)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x13, kAddr_RemoveDmacHandler + 8u, {channel, id}));
}

// orig zettai 0x26f460, mugen-1 0x28b060, mugen-2 0x270f20, eigou-1 0x297de0, eigou-2 0x28c0e0; cluster C05741
// _EnableIntc (kernel call 0x14); name: SDK symbol database match (dossier name hint).
int32_t _EnableIntc(uint64_t cause)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x14, kAddr__EnableIntc + 8u, {cause}));
}

// orig zettai 0x26f470, mugen-1 0x28b070, mugen-2 0x270f30, eigou-1 0x297df0, eigou-2 0x28c0f0; cluster C05742
// _DisableIntc (kernel call 0x15); name: SDK symbol database match (dossier name hint).
int32_t _DisableIntc(uint64_t cause)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x15, kAddr__DisableIntc + 8u, {cause}));
}

// orig zettai 0x26f480, mugen-1 0x28b080, mugen-2 0x270f40, eigou-1 0x297e00, eigou-2 0x28c100; cluster C05743
// _EnableDmac (kernel call 0x16); name: SDK symbol database match (dossier name hint).
int32_t _EnableDmac(uint64_t channel)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x16, kAddr__EnableDmac + 8u, {channel}));
}

// orig zettai 0x26f490, mugen-1 0x28b090, mugen-2 0x270f50, eigou-1 0x297e10, eigou-2 0x28c110; cluster C05744
// _DisableDmac (kernel call 0x17); name: SDK symbol database match (dossier name hint).
int32_t _DisableDmac(uint64_t channel)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x17, kAddr__DisableDmac + 8u, {channel}));
}

// orig zettai 0x26f4c0, mugen-1 0x28b0c0, mugen-2 0x270f80, eigou-1 0x297e40, eigou-2 0x28c140; cluster C05745
// _iEnableIntc (kernel call -0x1a); name: SDK symbol database match (dossier name hint).
int32_t _iEnableIntc(uint64_t cause)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(-0x1a, kAddr__iEnableIntc + 8u, {cause}));
}

// orig zettai 0x26f4d0, mugen-1 0x28b0d0, mugen-2 0x270f90, eigou-1 0x297e50, eigou-2 0x28c150; cluster C05746
// _iDisableIntc (kernel call -0x1b); name: SDK symbol database match (dossier name hint).
int32_t _iDisableIntc(uint64_t cause)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(-0x1b, kAddr__iDisableIntc + 8u, {cause}));
}

// orig zettai 0x26f4e0, mugen-1 0x28b0e0, mugen-2 0x270fa0, eigou-1 0x297e60, eigou-2 0x28c160; cluster C05747
// _iEnableDmac (kernel call -0x1c); name: SDK symbol database match (dossier name hint).
int32_t _iEnableDmac(uint64_t channel)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(-0x1c, kAddr__iEnableDmac + 8u, {channel}));
}

// orig zettai 0x26f4f0, mugen-1 0x28b0f0, mugen-2 0x270fb0, eigou-1 0x297e70, eigou-2 0x28c170; cluster C05748
// _iDisableDmac (kernel call -0x1d); name: SDK symbol database match (dossier name hint).
int32_t _iDisableDmac(uint64_t channel)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(-0x1d, kAddr__iDisableDmac + 8u, {channel}));
}

#if GA2_DISC_IS(MUGEN_1)
// orig mugen-1 0x28b500; cluster C07334
// DisableIntcHandler (kernel call 0x5d); name: name of the port dispatcher's handler for this number.
int32_t DisableIntcHandler(uint64_t id)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x5d, kAddr_DisableIntcHandler + 8u, {id}));
}
#endif

GA2_END_DISC_NS
