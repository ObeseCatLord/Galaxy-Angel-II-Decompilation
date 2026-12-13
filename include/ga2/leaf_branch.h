#pragma once
#include "ga2gen.h"

GA2_BEGIN_DISC_NS
// Only a direct guest entry owns the branch recorded by its delay slot.
inline void recordLeafBranch(uint32_t entry, uint32_t offset)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == entry)
    {
        ctx->branch_pc = entry + offset;
        ctx->in_delay_slot = false;
    }
}
GA2_END_DISC_NS
