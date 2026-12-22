// Wave t157, axl: clump / atomic / animation routines that assert through printf (axl_anim.c, axl_clump.c). After the break
// the original goes on with the failed value, and so do these.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    // jal printf(format, file, line, function, expression); break.
    void assertFailed(uint32_t format, uint32_t file, uint32_t line, uint32_t function, uint32_t expression,
                      uint32_t breakAddress)
    {
        (void)Libc_printf(::ga2::gptr<const char>(format), file, line, function, expression, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f,
                          0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
        {
            const uint32_t pc = ctx->pc;
            ctx->pc = breakAddress;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
            ctx->pc = pc;
        }
    }

    uint32_t load32(uint32_t address) { return ::ga2::load<uint32_t>(address); }
    void store32(uint32_t address, uint32_t value) { ::ga2::store<uint32_t>(address, value); }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kGetFrameLine = 0x4d4u, kPlugInLine = 0x610u, kAtomicLine = 0x509u;
#else
    constexpr uint32_t kGetFrameLine = 0x4d7u, kPlugInLine = 0x613u, kAtomicLine = 0x50cu;
#endif
}

// orig zettai 0x23c4b0, mugen-1 0x255f30, mugen-2 0x23df60, eigou-1 0x262c30, eigou-2 0x256fa0; cluster C04890
// AxlAnimDestroy (assert name): releases anim through the allocator record at +0x10 (context word +0, function +8); v0 is the
// callee's.
uint64_t AxlAnimDestroy(uint64_t anim)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    const uint32_t self = static_cast<uint32_t>(anim);
    if (anim == 0u)
        assertFailed(kData_Str_AnimDestroyFmt_t157, kData_Str_AnimFile_t157, 0x202u, kData_Str_AnimDestroyFunc_t157,
                     kData_Str_AnimDestroyExpr_t157, kAddr_AxlAnimDestroy + 0x40u);
    const uint32_t record = load32(self + 0x10u);
    const uint32_t release = load32(record + 8u);
    return ::ga2::call<uint64_t(uint32_t, uint64_t, uint32_t, uint32_t)>(release, load32(record), anim,
                                                                         kData_Str_AnimFile_t157, 0x204u);
}

// orig zettai 0x239818, mugen-1 0x253298, mugen-2 0x23b2c8, eigou-1 0x25ff98, eigou-2 0x254308; cluster C04855
// AxlClumpGetFrameByUserId (assert name): the frame (0xc0 bytes each, array +4, count +8, user id +4) with the id, else 0.
// The id is compared as a whole register.
::ga2::gptr<void> AxlClumpGetFrameByUserId(uint64_t clump, uint64_t id)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    const uint32_t self = static_cast<uint32_t>(clump);
    if (clump == 0u)
        assertFailed(kData_Str_ClumpFmt_t157, kData_Str_ClumpFile_t157, kGetFrameLine, kData_Str_GetFrameFunc_t157,
                     kData_Str_GetFrameExpr_t157, kAddr_AxlClumpGetFrameByUserId + 0x44u);
    const uint32_t count = load32(self + 8u);
    uint32_t entry = load32(self + 4u);
    for (uint32_t i = 0u; i < count; ++i, entry += 0xc0u)
    {
        if (static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(load32(entry + 4u)))) == id)
            return ::ga2::gptr<void>(entry);
    }
    return ::ga2::gptr<void>(0u);
}

// orig zettai 0x239c08, mugen-1 0x253688, mugen-2 0x23b6b8, eigou-1 0x260388, eigou-2 0x2546f8; cluster C04859
// AxlClumpSetPlugInOption (assert name): when the word +0x48 is set, hands the clump the next 8 bytes of one cursor (+0x4c)
// and the next 4 of another (+0x50).
void AxlClumpSetPlugInOption(uint64_t clump)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    const uint32_t self = static_cast<uint32_t>(clump);
    if (clump == 0u)
        assertFailed(kData_Str_ClumpFmt_t157, kData_Str_ClumpFile_t157, kPlugInLine, kData_Str_PlugInFunc_t157,
                     kData_Str_PlugInExpr_t157, kAddr_AxlClumpSetPlugInOption + 0x3cu);
    if (load32(self + 0x48u) != 0u)
    {
        const uint32_t first = load32(kData_Ptr_ClumpOptionA_t157);
        const uint32_t second = load32(kData_Ptr_ClumpOptionB_t157);
        store32(self + 0x4cu, first);
        store32(kData_Ptr_ClumpOptionA_t157, first + 8u);
        store32(self + 0x50u, second);
        store32(kData_Ptr_ClumpOptionB_t157, second + 4u);
    }
}

// orig zettai 0x239e50, mugen-1 0x2538d0, mugen-2 0x23b900, eigou-1 0x2605d0, eigou-2 0x254940; cluster C04862
// AxlAtomicRender (assert name; the second assert is the inlined AxlAtomicCheckFlag of axl_clump.h). An atomic without the
// render flag (bit 0 of +0) is returned as is; with it, the current object (+0xc) must have a render callback (+0x70) that
// answers non-zero, else 0.
uint64_t AxlAtomicRender(uint64_t atomic)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x18, w114::kRa);
    const uint32_t self = static_cast<uint32_t>(atomic);
    if (atomic == 0u)
    {
        assertFailed(kData_Str_ClumpFmt_t157, kData_Str_ClumpFile_t157, kAtomicLine, kData_Str_AtomicFunc_t157,
                     kData_Str_AtomicExpr_t157, kAddr_AxlAtomicRender + 0x4cu);
        assertFailed(kData_Str_ClumpFmt_t157, kData_Str_AtomicHeaderFile_t157, 0x200u, kData_Str_AtomicHeaderFunc_t157,
                     kData_Str_AtomicExpr_t157, kAddr_AxlAtomicRender + 0x70u);
    }
    if ((load32(self) & 1u) == 0u)
        return atomic;
    const uint32_t object = load32(self + 0xcu);
    if (object == 0u)
        return 0u;
    Axl_SetCurrentObject_C04725(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(object))));
    if (load32(Axl_GetObjectPtr().addr + 0x70u) == 0u)
        return 0u;
    const uint32_t render = load32(Axl_GetObjectPtr().addr + 0x70u);
    return ::ga2::call<uint64_t(uint64_t)>(render, atomic) != 0u ? atomic : 0u;
}
GA2_END_DISC_NS
