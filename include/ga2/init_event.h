#pragma once
#include "ga2/event_branch.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace init_event
{
    inline uint32_t upper(uint32_t word)
    {
        // LUI paired with a signed low displacement.
        return (word + 0x8000u) & 0xffff0000u;
    }

    inline void put(R5900Context &ctx, unsigned reg, uint32_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], static_cast<int32_t>(value));
    }

    inline void recordWordInit(uint32_t entry, int64_t kind, uint32_t word)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx || ctx->pc != entry)
            return;
        recordEventWordBranch(entry, kind);
        put(*ctx, 2, kind == 0xffff ? upper(word) : 1u);
    }

    // Multi-store initializers compare a0 against v1. Their first delay
    // slot leaves v0 unchanged at 0xffff on a kind mismatch.
    inline R5900Context *recordBlockInit(uint32_t entry, int64_t a0, int64_t a1,
                                         uint32_t word, uint32_t hitBranch, uint32_t result)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx || ctx->pc != entry)
            return nullptr;
        ctx->branch_pc = entry + (a1 != 0xffff ? 4u : a0 != 1 ? 0xcu : hitBranch);
        ctx->in_delay_slot = false;
        put(*ctx, 2, a1 != 0xffff ? 0xffffu : a0 != 1 ? upper(word) : result);
        put(*ctx, 3, 1u);
        return ctx;
    }
}
GA2_END_DISC_NS
