// t99, lib: eh_context_free (SDK symbol database), the null-checked tail call of Libc_Free.
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t reg64(const R5900Context *ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg]));
    }

    uint64_t sign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void setReg(R5900Context *ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx->r[reg], value);
    }
}

// orig zettai 0x0025fde0, mugen-1 0x0027b948, mugen-2 0x00261890, eigou-1 0x002886c8, eigou-2 0x0027c9b8; cluster C05518
// eh_context_free (SDK symbol database): when the whole register `payload` is zero it returns (v0 is left as the caller had it);
// otherwise it jumps (j, with the frame popped and ra reloaded) to Libc_Free (C05638) with the same argument. Libc_Free reads its
// argument, sp and ra from the guest context (it ignores its C++ parameter), so a0 is set to the payload here and, entered at the
// original's entry, the context is left as the J leaves it (sp restored, ra reloaded, branch_pc at the J) before that native runs
// and finishes the return; the same hand-over as Game_CallResolveTransitionIfNoCrossing_C01699 makes for its tail call.
void Libc_eh_context_free_C05518(uint64_t payload)
{
    constexpr uint32_t entry = kAddr_Libc_eh_context_free_C05518;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == entry)
    {
        const uint32_t sp = static_cast<uint32_t>(reg64(ctx, 29u));
        const uint64_t ra = reg64(ctx, 31u);
        const uint32_t frameSp = sp - 0x10u;
        setReg(ctx, 29u, sign32(frameSp));
        ::ga2::store<uint64_t>(frameSp, ra); // sd ra,0(sp) in the delay slot of the BEQZ
        setReg(ctx, 31u, ::ga2::load<uint64_t>(frameSp)); // ld ra,0(sp)
        setReg(ctx, 29u, sign32(frameSp + 0x10u)); // addiu sp,sp,0x10 (delay slot of the J / JR)
        ctx->in_delay_slot = false;
        if (payload == 0u)
        {
            ctx->branch_pc = entry + 0x1Cu; // the JR
            ctx->pc = static_cast<uint32_t>(ra);
            return;
        }
        ctx->branch_pc = entry + 0x10u; // the J
        ctx->pc = kAddr_Libc_Free;
    }
    else
    {
        if (payload == 0u)
            return;
        // a C++ caller has not set the argument register the callee reads
        if (ctx)
            setReg(ctx, 4u, payload);
    }
    Libc_Free(::ga2::gptr<void>(static_cast<uint32_t>(payload)));
}
GA2_END_DISC_NS
