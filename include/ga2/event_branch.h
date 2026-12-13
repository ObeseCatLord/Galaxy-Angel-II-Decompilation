#pragma once
#include "ga2gen.h"

GA2_BEGIN_DISC_NS
// The JR delay slot is a nop. Only direct guest entries retain this BNE.
inline void recordEventWordBranch(uint32_t entry, int64_t kind)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == entry)
    {
        ctx->branch_pc = entry + (kind == 0xffff ? 0xcu : 4u);
        ctx->in_delay_slot = false;
    }
}
GA2_END_DISC_NS
