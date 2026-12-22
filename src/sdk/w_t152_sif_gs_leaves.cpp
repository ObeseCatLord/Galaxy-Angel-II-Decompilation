#include "ga2gen.h"

#include "w_t152_kernel_leaf.h"

// libkernel leaves (cache, GS and SIF calls): addiu v1, zero, N; syscall; jr ra.
// Arguments are whole 64-bit registers: the stub hands a0..a3 to the kernel untouched.

GA2_BEGIN_DISC_NS

// orig zettai 0x26f9a0, mugen-1 0x28b5a0, mugen-2 0x271460, eigou-1 0x298320, eigou-2 0x28c620; cluster C05776
// FlushCache (kernel call 0x64); name: SDK symbol database match (dossier name hint).
int32_t FlushCache(uint64_t operation)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x64, kAddr_FlushCache + 8u, {operation}));
}

// orig zettai 0x26f9d0, mugen-1 0x28b5d0, mugen-2 0x271490, eigou-1 0x298350, eigou-2 0x28c650; cluster C05777
// iFlushCache (kernel call -0x68); name: SDK symbol database match (dossier name hint).
int32_t iFlushCache(uint64_t operation)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(-0x68, kAddr_iFlushCache + 8u, {operation}));
}

#if !GA2_DISC_IS(MUGEN_1)
// orig zettai 0x26f9f0, mugen-2 0x2714b0, eigou-1 0x298370, eigou-2 0x28c670; cluster C05778
// sceSifStopDma (kernel call 0x6b); name: SDK symbol database match (dossier name hint).
int32_t sceSifStopDma_C05778()
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x6b, kAddr_sceSifStopDma_C05778 + 8u, {}));
}
#endif

#if GA2_DISC_IS(MUGEN_1)
// orig mugen-1 0x28b5f0; cluster C07335
// sceSifStopDma (kernel call 0x6b); name: SDK symbol database match (dossier name hint).
int32_t sceSifStopDma_C07335()
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x6b, kAddr_sceSifStopDma_C07335 + 8u, {}));
}
#endif

// orig zettai 0x26fa40, mugen-1 0x28b640, mugen-2 0x271500, eigou-1 0x2983c0, eigou-2 0x28c6c0; cluster C05779
// GsGetIMR (kernel call 0x70); name: SDK symbol database match (dossier name hint).
uint64_t GsGetIMR()
{
    return ::ga2::t152::kernelLeaf(0x70, kAddr_GsGetIMR + 8u, {});
}

// orig zettai 0x26fa60, mugen-1 0x28b660, mugen-2 0x271520, eigou-1 0x2983e0, eigou-2 0x28c6e0; cluster C05780
// GsPutIMR (kernel call 0x71); name: SDK symbol database match (dossier name hint).
uint64_t GsPutIMR(uint64_t imr)
{
    return ::ga2::t152::kernelLeaf(0x71, kAddr_GsPutIMR + 8u, {imr});
}

// orig zettai 0x26fa90, mugen-1 0x28b690, mugen-2 0x271550, eigou-1 0x298410, eigou-2 0x28c710; cluster C05781
// SetVSyncFlag (kernel call 0x73); name: SDK symbol database match (dossier name hint).
int32_t SetVSyncFlag(uint64_t flag, uint64_t tick)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x73, kAddr_SetVSyncFlag + 8u, {flag, tick}));
}

// orig zettai 0x26fac0, mugen-1 0x28b6c0, mugen-2 0x271580, eigou-1 0x298440, eigou-2 0x28c740; cluster C05782
// sceSifDmaStat (kernel call 0x76); name: SDK symbol database match (dossier name hint).
int32_t sceSifDmaStat(uint64_t id)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x76, kAddr_sceSifDmaStat + 8u, {id}));
}

// orig zettai 0x26fae0, mugen-1 0x28b6e0, mugen-2 0x2715a0, eigou-1 0x298460, eigou-2 0x28c760; cluster C05783
// sceSifSetDma (kernel call 0x77); name: SDK symbol database match (dossier name hint).
int32_t sceSifSetDma(uint64_t dmat, uint64_t count)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x77, kAddr_sceSifSetDma + 8u, {dmat, count}));
}

// orig zettai 0x26faf0, mugen-1 0x28b6f0, mugen-2 0x2715b0, eigou-1 0x298470, eigou-2 0x28c770; cluster C05784
// isceSifSetDma (kernel call -0x77); name: SDK symbol database match (dossier name hint).
int32_t isceSifSetDma(uint64_t dmat, uint64_t count)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(-0x77, kAddr_isceSifSetDma + 8u, {dmat, count}));
}

// orig zettai 0x26fb00, mugen-1 0x28b700, mugen-2 0x2715c0, eigou-1 0x298480, eigou-2 0x28c780; cluster C05785
// sceSifSetDChain (kernel call 0x78); name: SDK symbol database match (dossier name hint).
int32_t sceSifSetDChain()
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x78, kAddr_sceSifSetDChain + 8u, {}));
}

// orig zettai 0x26fb10, mugen-1 0x28b710, mugen-2 0x2715d0, eigou-1 0x298490, eigou-2 0x28c790; cluster C05786
// isceSifSetDChain (kernel call -0x78); name: SDK symbol database match (dossier name hint).
int32_t isceSifSetDChain()
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(-0x78, kAddr_isceSifSetDChain + 8u, {}));
}

// orig zettai 0x26fb20, mugen-1 0x28b720, mugen-2 0x2715e0, eigou-1 0x2984a0, eigou-2 0x28c7a0; cluster C05787
// sceSifSetReg (kernel call 0x79); name: SDK symbol database match (dossier name hint).
int32_t sceSifSetReg(uint64_t reg, uint64_t value)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x79, kAddr_sceSifSetReg + 8u, {reg, value}));
}

// orig zettai 0x26fb30, mugen-1 0x28b730, mugen-2 0x2715f0, eigou-1 0x2984b0, eigou-2 0x28c7b0; cluster C05788
// sceSifGetReg (kernel call 0x7a); name: SDK symbol database match (dossier name hint).
int32_t sceSifGetReg(uint64_t reg)
{
    return static_cast<int32_t>(::ga2::t152::kernelLeaf(0x7a, kAddr_sceSifGetReg + 8u, {reg}));
}

GA2_END_DISC_NS
