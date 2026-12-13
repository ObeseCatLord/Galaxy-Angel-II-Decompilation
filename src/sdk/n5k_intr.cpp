// The interrupt enable pair of libkernel (N5): DIntr and EIntr, the two COP0 Status wrappers everything that touches DMA
// or the timers brackets its work with. COP0 as the reference has it (ga2/ee.h): DI/EI clear/set Status.EIE (bit 16),
// SYNC.P does nothing.
#include "ga2gen.h"

#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
namespace cop0 = ::ga2::cop0;
namespace
{
    void publishInterruptReturn(R5900Context &ctx, uint32_t pc, uint64_t result, uint64_t mask)
    {
        ::ga2::abi::setScalarReg(ctx.r[2], result);
        ::ga2::abi::setScalarReg(ctx.r[3], mask);
        ctx.branch_pc = pc;
        ctx.pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[31]));
        ctx.in_delay_slot = false;
    }
}

// orig zettai 0x00278d28, mugen-1 0x00294928, mugen-2 0x0027a7e8, eigou-1 0x002a16a8, eigou-2 0x002959a8; cluster 5959
// Disables interrupts; returns 1 if they were enabled (Status.EIE set), else 0 without touching Status. The original
// repeats DI until it reads EIE clear (the R5900 may take an interrupt between DI and its effect); in the reference
// one DI clears it, so the loop runs once.
int32_t DIntr()
{
    const uint32_t enabled = cop0::status() & 0x10000u;
    const bool wasEnabled = enabled != 0u;
    if (wasEnabled)
    {
        do
        {
            cop0::di();
            cop0::sync(); // sync.p
        } while ((cop0::status() & 0x10000u) != 0u);
    }
    if (R5900Context *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_DIntr)
    {
        ::ga2::abi::setScalarReg(ctx->r[4], wasEnabled ? 1u : 0u);
        publishInterruptReturn(*ctx, kAddr_DIntr + (wasEnabled ? 0x3cu : 0x48u), wasEnabled ? 1u : 0u, enabled);
    }
    return wasEnabled ? 1 : 0;
}

// orig zettai 0x00278d78, mugen-1 0x00294978, mugen-2 0x0027a838, eigou-1 0x002a16f8, eigou-2 0x002959f8; cluster 5960
// Enables interrupts; returns 1 if they were already enabled, else 0. (libkernel's EIntr: the counterpart of DIntr, which
// precedes it in the program; the symbol database matched DIntr only.)
int32_t EIntr()
{
    const uint32_t enabled = cop0::status() & 0x10000u;
    cop0::ei();
    if (R5900Context *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_EIntr)
        publishInterruptReturn(*ctx, kAddr_EIntr + 0x10u, enabled != 0u ? 1u : 0u, 0x10000u);
    return enabled != 0u ? 1 : 0;
}
GA2_END_DISC_NS
